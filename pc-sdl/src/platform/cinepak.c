/* Decoder for Cinepak, the format of the ending video.

   A picture is divided into strips. Each strip has two codebooks with pieces of 2 x 2 pixels, V1 and V4. A block of 4 x 4 pixels
   is one enlarged piece from V1 or four pieces from V4. All numbers have the highest byte first.
   Description: https://multimedia.cx/mirror/cinepak.txt */
#include "gex.h"

#define MAX_STRIPS 32
#define CODEBOOK_SIZE 256
#define FRAME_HEADER_SIZE 10
#define STRIP_HEADER_SIZE 12
#define CHUNK_HEADER_SIZE 4
#define FRAME_KEEPS_CODEBOOKS_APART 1 /* else a strip starts with the codebooks of the one above */

/* Chunks of a strip. In the kinds with these bits: */
#define CHUNK_CODEBOOK 0x20
#define CHUNK_BLOCKS 0x30
#define CHUNK_KIND_MASK 0xf0
#define CODEBOOK_PARTIAL 0x01 /* a bit for each entry: is there a new one? */
#define CODEBOOK_V1 0x02
#define CODEBOOK_GREY 0x04
#define BLOCKS_PARTIAL 0x01 /* a bit for each block: is it new? */
#define BLOCKS_ONLY_V1 0x02

/* 2 x 2 pixels with their finished colours */
typedef struct Piece {
    uint pce_colours[4];
} Piece;

typedef struct Strip {
    Piece stp_v1[CODEBOOK_SIZE];
    Piece stp_v4[CODEBOOK_SIZE];
} Strip;

struct Cinepak {
    int cvd_width;
    int cvd_height;
    Strip cvd_strips[MAX_STRIPS];
};

/* A row of bits in words of 32, highest bit first; other data can be between the words */
typedef struct BitReader {
    const byte *brd_data;
    const byte *brd_end;
    uint brd_bits;
    uint brd_mask;
    bool brd_bDamaged;
} BitReader;

static uint CVID_ReadU16(const byte *data)
{
    return (uint)data[0] << 8 | data[1];
}

static uint CVID_ReadU24(const byte *data)
{
    return (uint)data[0] << 16 | (uint)data[1] << 8 | data[2];
}

Cinepak *CVID_Open(int width, int height)
{
    Cinepak *dec;

    if (width <= 0 || height <= 0 || width % 4 != 0 || height % 4 != 0) {
        return NULL;
    }
    dec = calloc(1, sizeof(*dec));
    if (dec != NULL) {
        dec->cvd_width = width;
        dec->cvd_height = height;
    }
    return dec;
}

void CVID_Close(Cinepak *dec)
{
    free(dec);
}

static uint CVID_GetByte(BitReader *in)
{
    if (in->brd_data >= in->brd_end) {
        in->brd_bDamaged = true;
        return 0;
    }
    return *in->brd_data++;
}

static bool CVID_GetBit(BitReader *in)
{
    in->brd_mask >>= 1;
    if (in->brd_mask == 0) {
        in->brd_bits = CVID_GetByte(in) << 24;
        in->brd_bits |= CVID_GetByte(in) << 16;
        in->brd_bits |= CVID_GetByte(in) << 8;
        in->brd_bits |= CVID_GetByte(in);
        in->brd_mask = 0x80000000u;
    }
    return (in->brd_bits & in->brd_mask) != 0;
}

static uint CVID_Clamp(int value)
{
    return (uint)min(max(value, 0), 255);
}

static void CVID_ReadPiece(BitReader *in, Piece *piece, bool bGrey)
{
    int aLuma[4];
    int u;
    int v;
    int i;

    for (i = 0; i < 4; i++) {
        aLuma[i] = CVID_GetByte(in);
    }
    u = bGrey ? 0 : (signed char)CVID_GetByte(in);
    v = bGrey ? 0 : (signed char)CVID_GetByte(in);
    for (i = 0; i < 4; i++) {
        piece->pce_colours[i] =
            CVID_Clamp(aLuma[i] + 2 * v) << 16 | CVID_Clamp(aLuma[i] - u / 2 - v) << 8 | CVID_Clamp(aLuma[i] + 2 * u);
    }
}

static void CVID_ReadCodebook(Strip *strip, uint chunk, const byte *data, const byte *end)
{
    BitReader in = {data, end, 0, 0, false};
    Piece *pieces;
    int i;

    pieces = (chunk & CODEBOOK_V1) != 0 ? strip->stp_v1 : strip->stp_v4;
    for (i = 0; i < CODEBOOK_SIZE && in.brd_data < in.brd_end; i++) {
        if ((chunk & CODEBOOK_PARTIAL) == 0 || CVID_GetBit(&in)) {
            CVID_ReadPiece(&in, &pieces[i], (chunk & CODEBOOK_GREY) != 0);
        }
    }
}

/* An enlarged piece from V1 */
static void CVID_PutV1(uint *dst, int pitch, const Piece *piece)
{
    int x;
    int y;

    for (y = 0; y < 4; y++) {
        for (x = 0; x < 4; x++) {
            dst[y * pitch + x] = piece->pce_colours[y / 2 * 2 + x / 2];
        }
    }
}

/* A quarter of a block, from V4 */
static void CVID_PutV4(uint *dst, int pitch, const Piece *piece)
{
    dst[0] = piece->pce_colours[0];
    dst[1] = piece->pce_colours[1];
    dst[pitch] = piece->pce_colours[2];
    dst[pitch + 1] = piece->pce_colours[3];
}

static bool CVID_ReadBlocks(const Cinepak *dec, const Strip *strip, uint chunk, const byte *data, const byte *end,
                            int top, int bottom, uint *picture)
{
    BitReader in = {data, end, 0, 0, false};
    uint *dst;
    int pitch;
    int x;
    int y;
    int i;

    pitch = dec->cvd_width;
    for (y = top; y < bottom; y += 4) {
        for (x = 0; x < dec->cvd_width; x += 4) {
            if (in.brd_data >= in.brd_end && in.brd_mask <= 1) {
                /* The rest does not change */
                return !in.brd_bDamaged;
            }
            if ((chunk & BLOCKS_PARTIAL) != 0 && !CVID_GetBit(&in)) {
                continue;
            }
            dst = picture + y * pitch + x;
            if ((chunk & BLOCKS_ONLY_V1) == 0 && CVID_GetBit(&in)) {
                for (i = 0; i < 4; i++) {
                    CVID_PutV4(dst + i / 2 * 2 * pitch + i % 2 * 2, pitch, &strip->stp_v4[CVID_GetByte(&in)]);
                }
            }
            else {
                CVID_PutV1(dst, pitch, &strip->stp_v1[CVID_GetByte(&in)]);
            }
        }
    }
    return !in.brd_bDamaged;
}

/* Decodes the next picture. It changes the previous one, which must be in picture. false = the data is damaged */
bool CVID_Decode(Cinepak *dec, const byte *data, uint size, uint *picture)
{
    const byte *end;
    const byte *stripEnd;
    Strip *strip;
    uint chunk;
    uint chunkSize;
    uint stripSize;
    uint flags;
    int nStrips;
    int top;
    int bottom;
    int i;

    if (size < FRAME_HEADER_SIZE) {
        return size == 0;
    }
    flags = data[0];
    end = data + min(size, CVID_ReadU24(data + 1));
    nStrips = CVID_ReadU16(data + 8);
    if (nStrips > MAX_STRIPS || CVID_ReadU16(data + 4) != (uint)dec->cvd_width ||
        CVID_ReadU16(data + 6) != (uint)dec->cvd_height) {
        return false;
    }
    data += FRAME_HEADER_SIZE;
    top = 0;
    for (i = 0; i < nStrips; i++) {
        if (end - data < STRIP_HEADER_SIZE) {
            return false;
        }
        strip = &dec->cvd_strips[i];
        if (i > 0 && (flags & FRAME_KEEPS_CODEBOOKS_APART) == 0) {
            *strip = dec->cvd_strips[i - 1];
        }
        stripSize = CVID_ReadU16(data + 2);
        /* The height is behind the place of the top left corner. Every strip has the full width */
        bottom = top + CVID_ReadU16(data + 8);
        if (stripSize < STRIP_HEADER_SIZE || (ptrdiff_t)stripSize > end - data || bottom > dec->cvd_height ||
            bottom % 4 != 0) {
            return false;
        }
        stripEnd = data + stripSize;
        data += STRIP_HEADER_SIZE;
        while (stripEnd - data >= CHUNK_HEADER_SIZE) {
            chunk = data[0];
            chunkSize = CVID_ReadU24(data + 1);
            if (chunkSize < CHUNK_HEADER_SIZE || (ptrdiff_t)chunkSize > stripEnd - data) {
                return false;
            }
            if ((chunk & CHUNK_KIND_MASK) == CHUNK_CODEBOOK) {
                CVID_ReadCodebook(strip, chunk, data + CHUNK_HEADER_SIZE, data + chunkSize);
            }
            else if ((chunk & CHUNK_KIND_MASK) == CHUNK_BLOCKS &&
                     !CVID_ReadBlocks(dec, strip, chunk, data + CHUNK_HEADER_SIZE, data + chunkSize, top, bottom,
                                      picture)) {
                return false;
            }
            data += chunkSize;
        }
        data = stripEnd;
        top = bottom;
    }
    return true;
}
