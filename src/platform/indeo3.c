/* Decoder for Indeo Video 3 (IV32), the format of the first two videos.

   A picture has three planes with 7 bits per pixel; the two colour planes have a quarter of the width and height. Every plane
   is divided into cells by a tree. The pixels of a cell are the line above them, or a piece of the previous picture, plus
   differences from a codebook. Description: https://wiki.multimedia.cx/index.php/Indeo_3 */
#include "gex.h"

#include "indeo3_tables.h"

#define MAX_WIDTH 640
#define MAX_HEIGHT 480
#define NUM_PLANES 3
#define PLANE_Y 0
#define PLANE_V 1
#define PLANE_U 2
#define COLOUR_DIVISOR 4 /* size of the colour planes */
#define BLOCK_PIXELS 4 /* cells are measured in blocks */
#define STRIP_WIDTH (160 / BLOCK_PIXELS)
#define PREDICTION_START 0x40 /* the line above the picture */
#define PIXEL_MASK 0x7f
#define MAX_PAIRS 195

#define FRAME_HEADER_SIZE 16
#define PICTURE_HEADER_SIZE 48
#define EMPTY_PICTURE_BITS 128 /* the previous picture stays */

/* Flags of a picture */
#define PCF_KEY (1 << 0 | 1 << 2)
#define PCF_UNSUPPORTED (1 << 1 | 1 << 4 | 1 << 5) /* 8 bits per pixel, half pixels of motion */
#define PCF_SECOND_BUFFER (1 << 9)

/* Codes of the tree: 2 bits */
enum { TREE_SPLIT_HEIGHT, TREE_SPLIT_WIDTH, TREE_INTRA, TREE_INTER, TREE_COPY = 2, TREE_DATA = 3 };

/* Codes instead of differences */
enum {
    RUN_SKIP_2_BLOCKS = 0xf9,
    RUN_SKIP_BLOCK = 0xfa,
    RUN_BLOCKS = 0xfb, /* number of blocks in the next byte */
    RUN_2_BLOCKS = 0xfc,
    RUN_REST_OF_BLOCK = 0xfd,
    RUN_TO_LINE_3 = 0xfe,
    RUN_TO_LINE_2 = 0xff
};
#define FIRST_RUN_CODE 0xf8
#define RUN_COUNT_MASK 0x1f
#define RUN_LEAVE_BLOCKS 0x20

typedef struct Plane {
    int pln_width; /* pixels */
    int pln_height;
    byte *pln_buffers[2]; /* the picture and the previous one, each with one more line at the top */
} Plane;

typedef struct Cell {
    int cel_x; /* in blocks */
    int cel_y;
    int cel_width;
    int cel_height;
} Cell;

struct Indeo3 {
    int iv3_width;
    int iv3_height;
    Plane iv3_planes[NUM_PLANES];
    signed char iv3_pairs[COUNT_OF(aCodebooks)][MAX_PAIRS][2];
    byte iv3_requantized[8][128];
    int iv3_buffer; /* the one that gets the new picture */
    /* The data of the plane */
    const byte *iv3_data;
    const byte *iv3_end;
    uint iv3_treeBits;
    int iv3_nTreeCodes; /* left in iv3_treeBits */
    const signed char *iv3_vectors;
    uint iv3_nVectors;
    uint iv3_codebookOffset;
    const byte *iv3_codebookPairs;
    bool iv3_bDamaged;
};

/* How a cell is stored */
typedef struct CellMode {
    bool cmo_bDoubleWidth; /* each difference counts for two pixels */
    bool cmo_bDoubleHeight; /* one line of differences for two lines of pixels */
    bool cmo_bIntra; /* prediction = line above */
    bool cmo_bCopied; /* the piece of the previous picture is already there */
} CellMode;

static void IV3_MakePairs(Indeo3 *dec)
{
    const Codebook *book;
    const DeltaGroup *group;
    signed char (*pair)[2];
    int i;
    int n;

    for (i = 0; i < COUNT_OF(aCodebooks); i++) {
        book = &aCodebooks[i];
        pair = dec->iv3_pairs[i];
        for (n = 0; n < book->cb_nGroups; n++) {
            group = &book->cb_groups[n];
            pair[0][0] = group->dg_a;
            pair[0][1] = group->dg_b;
            if (group->dg_nPairs >= 2) {
                pair[1][0] = -group->dg_a;
                pair[1][1] = -group->dg_b;
            }
            if (group->dg_nPairs == 4) {
                pair[2][0] = group->dg_b;
                pair[2][1] = group->dg_a;
                pair[3][0] = -group->dg_b;
                pair[3][1] = -group->dg_a;
            }
            pair += group->dg_nPairs;
        }
    }
}

/* Codebooks 8-15 have steps of 2-9: the line above a cell is rounded to the same steps */
static void IV3_MakeRequantTable(Indeo3 *dec)
{
    static const signed char aOffsets[8] = {1, 1, 2, -3, -3, 3, 4, 4};
    static const signed char aStarts[8] = {0, 1, 0, 4, 4, 1, 0, 1};
    int step;
    int value;
    int i;
    int pixel;

    for (i = 0; i < 8; i++) {
        step = i + 2;
        for (pixel = 0; pixel < 128; pixel++) {
            value = (pixel + aOffsets[i]) / step * step + aStarts[i];
            while (value > PIXEL_MASK) {
                value -= step;
            }
            dec->iv3_requantized[i][pixel] = (byte)value;
        }
    }
    /* The decoder of Intel does it like this */
    dec->iv3_requantized[1][7] = 10;
    dec->iv3_requantized[1][119] = 118;
    dec->iv3_requantized[1][120] = 118;
    dec->iv3_requantized[4][8] = 10;
}

Indeo3 *IV3_Open(int width, int height)
{
    Indeo3 *dec;
    Plane *plane;
    size_t size;
    int i;
    int k;

    if (width < 16 || width > MAX_WIDTH || height < 16 || height > MAX_HEIGHT ||
        (width | height) % (BLOCK_PIXELS * COLOUR_DIVISOR) != 0) {
        return NULL;
    }
    dec = calloc(1, sizeof(*dec));
    if (dec == NULL) {
        return NULL;
    }
    dec->iv3_width = width;
    dec->iv3_height = height;
    for (i = 0; i < NUM_PLANES; i++) {
        plane = &dec->iv3_planes[i];
        plane->pln_width = i == PLANE_Y ? width : width / COLOUR_DIVISOR;
        plane->pln_height = i == PLANE_Y ? height : height / COLOUR_DIVISOR;
        size = (size_t)plane->pln_width * (plane->pln_height + 1);
        for (k = 0; k < 2; k++) {
            plane->pln_buffers[k] = calloc(1, size);
            if (plane->pln_buffers[k] == NULL) {
                IV3_Close(dec);
                return NULL;
            }
            memset(plane->pln_buffers[k], PREDICTION_START, plane->pln_width);
        }
    }
    IV3_MakePairs(dec);
    IV3_MakeRequantTable(dec);
    return dec;
}

void IV3_Close(Indeo3 *dec)
{
    int i;

    if (dec != NULL) {
        for (i = 0; i < NUM_PLANES; i++) {
            free(dec->iv3_planes[i].pln_buffers[0]);
            free(dec->iv3_planes[i].pln_buffers[1]);
        }
        free(dec);
    }
}

static int IV3_GetByte(Indeo3 *dec)
{
    if (dec->iv3_data >= dec->iv3_end) {
        dec->iv3_bDamaged = true;
        return 0;
    }
    return *dec->iv3_data++;
}

/* The codes of the tree come in bytes with four codes; the data of the cells is between these bytes */
static int IV3_GetTreeCode(Indeo3 *dec)
{
    if (dec->iv3_nTreeCodes == 0) {
        dec->iv3_treeBits = IV3_GetByte(dec);
        dec->iv3_nTreeCodes = 4;
    }
    dec->iv3_nTreeCodes--;
    return dec->iv3_treeBits >> (dec->iv3_nTreeCodes * 2) & 3;
}

/* First pixel of a cell. Line -1 exists */
static byte *IV3_GetPixels(const Plane *plane, int buffer, const Cell *cell)
{
    return plane->pln_buffers[buffer] + (cell->cel_y * BLOCK_PIXELS + 1) * plane->pln_width +
           cell->cel_x * BLOCK_PIXELS;
}

/* The piece of the previous picture that a cell comes from. NULL = outside */
static const byte *IV3_GetMovedPixels(Indeo3 *dec, const Plane *plane, const Cell *cell, const signed char *vector)
{
    int x;
    int y;

    y = cell->cel_y * BLOCK_PIXELS + vector[0];
    x = cell->cel_x * BLOCK_PIXELS + vector[1];
    if (x < 0 || x + cell->cel_width * BLOCK_PIXELS > plane->pln_width || y < -1 ||
        y + cell->cel_height * BLOCK_PIXELS > plane->pln_height) {
        dec->iv3_bDamaged = true;
        return NULL;
    }
    return IV3_GetPixels(plane, dec->iv3_buffer ^ 1, cell) + vector[0] * plane->pln_width + vector[1];
}

static void IV3_CopyCell(Indeo3 *dec, const Plane *plane, const Cell *cell, const signed char *vector)
{
    const byte *src;
    byte *dst;
    int y;

    src = IV3_GetMovedPixels(dec, plane, cell, vector);
    if (src != NULL) {
        dst = IV3_GetPixels(plane, dec->iv3_buffer, cell);
        for (y = 0; y < cell->cel_height * BLOCK_PIXELS; y++) {
            memcpy(dst, src, cell->cel_width * BLOCK_PIXELS);
            dst += plane->pln_width;
            src += plane->pln_width;
        }
    }
}

/* One line of a block. deltas: differences for its 4 pixels, or pairs of pixels. ref: prediction. bFirstLine: the first line of
   the cell */
static void IV3_PutLine(const CellMode *mode, byte *dst, const byte *ref, int pitch, const signed char *deltas,
                        bool bFirstLine, bool bTopOfPicture)
{
    byte *lower;
    int delta;
    int predicted;
    int width;
    int x;

    width = mode->cmo_bDoubleWidth ? 2 * BLOCK_PIXELS : BLOCK_PIXELS;
    lower = mode->cmo_bDoubleHeight ? dst + pitch : dst;
    for (x = 0; x < width; x++) {
        delta = deltas[mode->cmo_bDoubleWidth ? x / 2 : x];
        if (mode->cmo_bCopied) {
            /* Both lines get the difference */
            dst[x] = (dst[x] + delta) & PIXEL_MASK;
            lower[x] = (lower[x] + delta) & PIXEL_MASK;
            continue;
        }
        predicted = ref[mode->cmo_bDoubleWidth && bFirstLine ? x & ~1 : x];
        lower[x] = (predicted + delta) & PIXEL_MASK;
        if (mode->cmo_bDoubleHeight) {
            /* The line between is the average */
            dst[x] = bFirstLine && bTopOfPicture ? lower[x] : (ref[x] + lower[x]) >> 1;
        }
    }
}

/* Reads the differences for one line: one code for the whole line, or two for its halves */
static void IV3_GetLineDeltas(Indeo3 *dec, int code, uint book, signed char *deltas)
{
    const Codebook *info;
    int left;
    int right;

    info = &aCodebooks[book];
    if (code < info->cb_nPairs) {
        right = code;
        left = IV3_GetByte(dec);
        if (left >= info->cb_nPairs) {
            dec->iv3_bDamaged = true;
            return;
        }
    }
    else {
        code -= info->cb_nPairs;
        left = code / info->cb_nLinePairs;
        right = code % info->cb_nLinePairs;
        if (left >= info->cb_nPairs) {
            dec->iv3_bDamaged = true;
            return;
        }
        if (book >= 16) {
            code = left;
            left = right;
            right = code;
        }
    }
    deltas[0] = dec->iv3_pairs[book][left][0];
    deltas[1] = dec->iv3_pairs[book][left][1];
    deltas[2] = dec->iv3_pairs[book][right][0];
    deltas[3] = dec->iv3_pairs[book][right][1];
}

/* books: codebooks for the even and the odd lines */
static void IV3_DecodeBlocks(Indeo3 *dec, const Plane *plane, const Cell *cell, const CellMode *mode, const byte *ref,
                             const uint *books)
{
    static const signed char aNoDeltas[4] = {0, 0, 0, 0};
    signed char aDeltas[4];
    byte *dst;
    int pitch;
    int blockWidth;
    int lineStep;
    int nRunBlocks;
    int nRunLines;
    int code;
    int x;
    int y;
    int line;
    bool bLeaveRun; /* the blocks of the run stay as they are */
    bool bLeave;

    pitch = plane->pln_width;
    dst = IV3_GetPixels(plane, dec->iv3_buffer, cell);
    blockWidth = mode->cmo_bDoubleWidth ? 2 : 1;
    lineStep = mode->cmo_bDoubleHeight ? 2 * pitch : pitch;
    nRunBlocks = 0;
    bLeaveRun = false;
    for (y = 0; y < cell->cel_height; y += mode->cmo_bDoubleHeight ? 2 : 1) {
        for (x = 0; x < cell->cel_width; x += blockWidth) {
            for (line = 0; line < 4 && !dec->iv3_bDamaged; line += nRunLines) {
                memcpy(aDeltas, aNoDeltas, sizeof(aDeltas));
                nRunLines = 4 - line;
                bLeave = false;
                if (nRunBlocks > 0) {
                    /* Block of a run */
                    nRunBlocks--;
                    bLeave = bLeaveRun;
                }
                else {
                    code = IV3_GetByte(dec);
                    switch (code) {
                    case RUN_TO_LINE_2:
                    case RUN_TO_LINE_3:
                    case RUN_REST_OF_BLOCK:
                        nRunLines = RUN_TO_LINE_2 + 2 - code - line;
                        break;
                    case RUN_2_BLOCKS:
                        nRunBlocks = 1;
                        bLeaveRun = false;
                        break;
                    case RUN_BLOCKS:
                        code = IV3_GetByte(dec);
                        nRunBlocks = (code & RUN_COUNT_MASK) - 1;
                        bLeaveRun = (code & RUN_LEAVE_BLOCKS) != 0 && mode->cmo_bIntra && !mode->cmo_bDoubleWidth;
                        bLeave = bLeaveRun;
                        break;
                    case RUN_SKIP_2_BLOCKS:
                    case RUN_SKIP_BLOCK:
                        nRunBlocks = code == RUN_SKIP_2_BLOCKS ? 1 : 0;
                        bLeaveRun = mode->cmo_bIntra && !mode->cmo_bDoubleWidth;
                        bLeave = mode->cmo_bIntra;
                        break;
                    case FIRST_RUN_CODE:
                        dec->iv3_bDamaged = true;
                        break;
                    default:
                        nRunLines = 1;
                        IV3_GetLineDeltas(dec, code, books[line & 1], aDeltas);
                    }
                    if (nRunLines <= 0 || nRunBlocks < 0) {
                        dec->iv3_bDamaged = true;
                    }
                }
                if (dec->iv3_bDamaged) {
                    return;
                }
                if (!bLeave) {
                    for (code = line; code < line + nRunLines; code++) {
                        IV3_PutLine(mode, dst + x * BLOCK_PIXELS + code * lineStep,
                                    ref + x * BLOCK_PIXELS + code * lineStep, pitch, aDeltas, y == 0 && code == 0,
                                    cell->cel_y == 0);
                    }
                }
            }
        }
        dst += 4 * lineStep;
        ref += 4 * lineStep;
    }
}

/* vector = NULL: predicted from the line above */
static void IV3_DecodeCell(Indeo3 *dec, const Plane *plane, const Cell *cell, const signed char *vector)
{
    CellMode mode;
    byte *above;
    const byte *ref;
    uint books[2];
    int code;
    int number;
    int x;

    code = IV3_GetByte(dec);
    number = code >> 4;
    code &= 15;
    memset(&mode, 0, sizeof(mode));
    mode.cmo_bIntra = vector == NULL;
    mode.cmo_bDoubleHeight = number >= 3;
    mode.cmo_bDoubleWidth = number == 10;
    mode.cmo_bCopied = number >= 10 && vector != NULL;
    /* Modes 3 and 4 are only for intra cells, mode 11 is only for the others */
    if (!(number <= 1 || ((number == 3 || number == 4) && vector == NULL) || number == 10 ||
          (number == 11 && vector != NULL)) ||
        (mode.cmo_bDoubleHeight && cell->cel_height % 2 != 0) || (mode.cmo_bDoubleWidth && cell->cel_width % 2 != 0)) {
        dec->iv3_bDamaged = true;
        return;
    }
    if (number == 1 || number == 4) {
        /* Two codebooks that take turns */
        books[0] = (dec->iv3_codebookPairs[code] & 15) + dec->iv3_codebookOffset;
        books[1] = (dec->iv3_codebookPairs[code] >> 4) + dec->iv3_codebookOffset;
    }
    else {
        code += dec->iv3_codebookOffset;
        books[0] = code;
        books[1] = code;
    }
    if (books[0] >= COUNT_OF(aCodebooks) || books[1] >= COUNT_OF(aCodebooks)) {
        dec->iv3_bDamaged = true;
        return;
    }
    if (mode.cmo_bIntra) {
        above = IV3_GetPixels(plane, dec->iv3_buffer, cell) - plane->pln_width;
        if (code >= 8) {
            for (x = 0; x < cell->cel_width * BLOCK_PIXELS; x++) {
                above[x] = dec->iv3_requantized[code & 7][above[x]];
            }
        }
        ref = above;
    }
    else {
        ref = IV3_GetMovedPixels(dec, plane, cell, vector);
        if (ref == NULL) {
            return;
        }
        if (mode.cmo_bCopied) {
            IV3_CopyCell(dec, plane, cell, vector);
        }
    }
    IV3_DecodeBlocks(dec, plane, cell, &mode, ref, books);
}

/* Half of a cell, in whole groups of 2 blocks if possible */
static int IV3_GetHalf(int size)
{
    return size > 2 ? (size + 2) / 4 * 2 : 1;
}

/* A tree of cells. First it says where the prediction of the cells comes from (bPredictionKnown = false), then below that how
   they are stored */
static void IV3_DecodeTree(Indeo3 *dec, const Plane *plane, int stripWidth, Cell cell, bool bPredictionKnown,
                           const signed char *vector)
{
    Cell rest;
    uint n;
    int code;

    code = IV3_GetTreeCode(dec);
    rest = cell;
    if (!dec->iv3_bDamaged && code == TREE_SPLIT_HEIGHT && cell.cel_height > 1) {
        cell.cel_height = IV3_GetHalf(cell.cel_height);
        rest.cel_y += cell.cel_height;
        rest.cel_height -= cell.cel_height;
        IV3_DecodeTree(dec, plane, stripWidth, cell, bPredictionKnown, vector);
        IV3_DecodeTree(dec, plane, stripWidth, rest, bPredictionKnown, vector);
    }
    else if (!dec->iv3_bDamaged && code == TREE_SPLIT_WIDTH && cell.cel_width > 1) {
        if (cell.cel_width > stripWidth) {
            /* A wide picture consists of strips */
            cell.cel_width = cell.cel_width > 2 * stripWidth ? 2 * stripWidth : stripWidth;
        }
        else {
            cell.cel_width = IV3_GetHalf(cell.cel_width);
        }
        rest.cel_x += cell.cel_width;
        rest.cel_width -= cell.cel_width;
        IV3_DecodeTree(dec, plane, stripWidth, cell, bPredictionKnown, vector);
        IV3_DecodeTree(dec, plane, stripWidth, rest, bPredictionKnown, vector);
    }
    else if (dec->iv3_bDamaged || code < TREE_INTRA) {
        dec->iv3_bDamaged = true;
    }
    else if (!bPredictionKnown) {
        if (code == TREE_INTER) {
            n = IV3_GetByte(dec);
            if (n >= dec->iv3_nVectors) {
                dec->iv3_bDamaged = true;
                return;
            }
            vector = dec->iv3_vectors + n * 2;
        }
        IV3_DecodeTree(dec, plane, stripWidth, cell, true, vector);
    }
    else if (code == TREE_DATA) {
        IV3_DecodeCell(dec, plane, &cell, vector);
    }
    else {
        /* Nothing to add to the previous picture */
        if (IV3_GetTreeCode(dec) != 0 || vector == NULL) {
            dec->iv3_bDamaged = true;
            return;
        }
        IV3_CopyCell(dec, plane, &cell, vector);
    }
}

static void IV3_DecodePlane(Indeo3 *dec, const Plane *plane, int stripWidth, const byte *data, const byte *end)
{
    Cell cell;

    if (end - data < 4) {
        dec->iv3_bDamaged = true;
        return;
    }
    dec->iv3_nVectors = UTL_ReadU32(data);
    data += 4;
    if (dec->iv3_nVectors > 256 || (ptrdiff_t)dec->iv3_nVectors * 2 > end - data) {
        dec->iv3_bDamaged = true;
        return;
    }
    dec->iv3_vectors = (const signed char *)data;
    dec->iv3_data = data + dec->iv3_nVectors * 2;
    dec->iv3_end = end;
    dec->iv3_nTreeCodes = 0;
    cell.cel_x = 0;
    cell.cel_y = 0;
    cell.cel_width = plane->pln_width / BLOCK_PIXELS;
    cell.cel_height = plane->pln_height / BLOCK_PIXELS;
    IV3_DecodeTree(dec, plane, stripWidth, cell, false, NULL);
}

static byte IV3_Clamp(int value)
{
    return (byte)min(max(value, 0), 255);
}

static int IV3_Average(int a, int b)
{
    return (a + b + 1) / 2;
}

/* The samples of the colour planes are at pixel 2 of every 4. Pixels between two samples get their average, those between that
   and a sample again the average */
static int IV3_Between(int before, int here, int after, int place)
{
    switch (place) {
    case 0:
        return IV3_Average(before, here);
    case 1:
        return IV3_Average(IV3_Average(before, here), here);
    case 2:
        return here;
    default:
        return IV3_Average(here, IV3_Average(here, after));
    }
}

/* One line of a colour plane in full width, with 8 bits per pixel */
static void IV3_MakeColourLine(const Indeo3 *dec, int planeNo, int y, int *line)
{
    const Plane *plane;
    const byte *samples;
    const byte *above;
    const byte *below;
    int last;
    int row;
    int x;
    int k;
    int before;
    int here;
    int after;

    plane = &dec->iv3_planes[planeNo];
    row = y / COLOUR_DIVISOR;
    samples = plane->pln_buffers[dec->iv3_buffer] + (row + 1) * plane->pln_width;
    above = row > 0 ? samples - plane->pln_width : samples;
    below = row < plane->pln_height - 1 ? samples + plane->pln_width : samples;
    last = plane->pln_width - 1;
    here = IV3_Between(above[0] * 2, samples[0] * 2, below[0] * 2, y % COLOUR_DIVISOR);
    before = here;
    for (x = 0; x <= last; x++) {
        k = min(x + 1, last);
        after = IV3_Between(above[k] * 2, samples[k] * 2, below[k] * 2, y % COLOUR_DIVISOR);
        for (k = 0; k < COLOUR_DIVISOR; k++) {
            line[x * COLOUR_DIVISOR + k] = IV3_Between(before, here, after, k);
        }
        before = here;
        here = after;
    }
}

/* Colours of the finished picture, 0xRRGGBB */
static void IV3_MakePicture(const Indeo3 *dec, uint *picture)
{
    int aLineU[MAX_WIDTH];
    int aLineV[MAX_WIDTH];
    const byte *lineY;
    int luma;
    int u;
    int v;
    int x;
    int y;

    lineY = dec->iv3_planes[PLANE_Y].pln_buffers[dec->iv3_buffer] + dec->iv3_width;
    for (y = 0; y < dec->iv3_height; y++) {
        IV3_MakeColourLine(dec, PLANE_U, y, aLineU);
        IV3_MakeColourLine(dec, PLANE_V, y, aLineV);
        for (x = 0; x < dec->iv3_width; x++) {
            /* The usual conversion for videos, with 8 bits after the point */
            luma = (lineY[x] * 2 - 16) * 298 + 128;
            u = aLineU[x] - 128;
            v = aLineV[x] - 128;
            *picture = (uint)IV3_Clamp((luma + 409 * v) / 256) << 16 |
                       (uint)IV3_Clamp((luma - 100 * u - 208 * v) / 256) << 8 | IV3_Clamp((luma + 516 * u) / 256);
            picture++;
        }
        lineY += dec->iv3_width;
    }
}

/* Decodes the next picture. false = the data is damaged, picture stays as it is */
bool IV3_Decode(Indeo3 *dec, const byte *data, uint size, uint *picture)
{
    const byte *header;
    uint flags;
    uint offset;
    int i;

    if (size < FRAME_HEADER_SIZE + PICTURE_HEADER_SIZE) {
        return size == 0;
    }
    header = data + FRAME_HEADER_SIZE;
    size -= FRAME_HEADER_SIZE;
    if (UTL_ReadU32(header + 4) == EMPTY_PICTURE_BITS) {
        return true;
    }
    flags = UTL_ReadU16(header + 2);
    if ((flags & PCF_UNSUPPORTED) != 0 || UTL_ReadU16(header + 12) != (uint)dec->iv3_height ||
        UTL_ReadU16(header + 14) != (uint)dec->iv3_width) {
        return false;
    }
    dec->iv3_buffer = (flags & PCF_SECOND_BUFFER) != 0;
    dec->iv3_codebookOffset = header[8];
    dec->iv3_codebookPairs = header + 32;
    dec->iv3_bDamaged = false;
    for (i = 0; i < NUM_PLANES && !dec->iv3_bDamaged; i++) {
        offset = UTL_ReadU32(header + 16 + i * 4);
        if (offset >= size) {
            return false;
        }
        IV3_DecodePlane(dec, &dec->iv3_planes[i], i == PLANE_Y ? STRIP_WIDTH : STRIP_WIDTH / COLOUR_DIVISOR,
                        header + offset, header + size);
    }
    if (dec->iv3_bDamaged) {
        return false;
    }
    IV3_MakePicture(dec, picture);
    return true;
}
