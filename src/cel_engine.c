/* The cel engine of the 3DO, in software. It takes a picture row by row, unpacks it, looks up the colours and projects
   each pixel as a small quadrangle into the screen */
#include "gex.h"

#define MAX_COLUMNS 2048
#define PIXEL_IS_MODE_1 0x8000 /* takes the high half of pixc */
#define FULL_MULTIPLIER 0x49 /* 3 bits for each colour: 1 */

/* A row of a picture, ready to be drawn */
typedef struct CelRow {
    int nPixels;
    ushort colours[MAX_COLUMNS];
    ushort multipliers[MAX_COLUMNS]; /* 3 bits for red, green and blue */
    bool bVisible[MAX_COLUMNS];
} CelRow;

/* Reads numbers with any count of bits */
typedef struct BitReader {
    const byte *data;
    uint size;
    uint bitPos;
} BitReader;

/* Everything that stays the same for a whole cel */
typedef struct CelDrawing {
    const GexCel *cel;
    ushort *screen;
    int bitsPerPixel;
    bool bCoded;
    bool bOpaque;
} CelDrawing;

/* A corner of a pixel on the screen, 16.16 */
typedef struct CelCorner {
    int x;
    int y;
} CelCorner;

static const byte aBitsPerPixel[8] = {0, 1, 2, 4, 6, 8, 16, 0};

/* Reads the preambles in front of the pixels */
void CEL_InitSource(CelSource *source, const byte *data, uint size)
{
    memset(source, 0, sizeof(*source));
    if (size < 8) {
        return;
    }
    source->cso_pre0 = UTL_ReadU32(data) & ~PRE0_FILE_PACKED;
    source->cso_bPacked = (UTL_ReadU32(data) & PRE0_FILE_PACKED) != 0;
    if (source->cso_bPacked) {
        source->cso_pixels = data + 4;
        source->cso_size = size - 4;
    }
    else {
        source->cso_pre1 = UTL_ReadU32(data + 4);
        source->cso_pixels = data + 8;
        source->cso_size = size - 8;
    }
}

/* A picture in the memory with SCREEN_WIDTH pixels per row, for example a part of the screen */
void CEL_InitScreenSource(CelSource *source, const ushort *pixels, int width, int height)
{
    memset(source, 0, sizeof(*source));
    source->cso_pre0 = (uint)(height - 1) << PRE0_ROWS_SHIFT | PRE0_UNCODED | CED_16BIT;
    source->cso_pre1 = (uint)(width - 1);
    source->cso_screen = pixels;
}

static uint CEL_ReadBits(BitReader *reader, int nBits)
{
    uint value;
    uint bytePos;
    int i;

    /* 24 bits from the current byte on are enough: never more than 16 are read */
    value = 0;
    bytePos = reader->bitPos >> 3;
    for (i = 0; i < 3; i++) {
        value = value << 8 | (bytePos + i < reader->size ? reader->data[bytePos + i] : 0u);
    }
    value = value >> (24 - (reader->bitPos & 7) - nBits) & ((1u << nBits) - 1);
    reader->bitPos += nBits;
    return value;
}

/* A pixel as it is in the file -> its colour, multiplier and whether it can be seen */
static void CEL_DecodePixel(const CelDrawing *drawing, CelRow *row, int column, uint value)
{
    const GexCel *cel;
    uint colour;
    uint multiplier;
    int r;
    int g;
    int b;

    cel = drawing->cel;
    multiplier = FULL_MULTIPLIER;
    if (!drawing->bCoded) {
        colour = value;
        if (drawing->bitsPerPixel == 8) {
            /* 3 bits red, 3 bits green, 2 bits blue */
            r = (int)(value >> 5 & 7);
            g = (int)(value >> 2 & 7);
            b = (int)(value & 3);
            if ((cel->source->cso_pre0 & PRE0_REPLICATE) != 0) {
                colour = RGB555_COLOUR(r << 2 | r >> 1, g << 2 | g >> 1, b << 3 | b << 1 | b >> 1);
            }
            else {
                colour = RGB555_COLOUR(r << 2, g << 2, b << 3);
            }
        }
    }
    else {
        colour = cel->plut[value & (drawing->bitsPerPixel >= 6 ? 0x1f : (1u << drawing->bitsPerPixel) - 1)];
        /* The bits that are not needed for the number of the colour */
        switch (drawing->bitsPerPixel) {
        case 6:
            colour = (colour & RGB555_MASK) | ((value & 0x20) != 0 ? PIXEL_IS_MODE_1 : 0);
            break;
        case 8:
            multiplier = (value >> 5) * FULL_MULTIPLIER;
            break;
        case 16:
            colour = (colour & RGB555_MASK) | (value & PIXEL_IS_MODE_1);
            multiplier = value >> 5 & 0x1ff;
            break;
        }
    }
    row->colours[column] = (ushort)colour;
    row->multipliers[column] = (ushort)multiplier;
    row->bVisible[column] = (colour & RGB555_MASK) != 0 || (cel->flags & CEL_BACKGROUND) != 0;
}

/* Unpacks the row at pos. Returns the position of the next one */
static uint CEL_ReadPackedRow(const CelDrawing *drawing, CelRow *row, uint pos)
{
    const CelSource *source;
    BitReader reader;
    uint nextRow;
    uint kind;
    uint value;
    int nPixels;
    int column;

    source = drawing->cel->source;
    if (pos >= source->cso_size) {
        row->nPixels = 0;
        return pos;
    }
    reader.data = source->cso_pixels + pos;
    reader.size = source->cso_size - pos;
    reader.bitPos = 0;
    /* Number of words up to the next row, 2 less */
    nextRow = CEL_ReadBits(&reader, drawing->bitsPerPixel >= 8 ? 16 : 8);
    nextRow = pos + ((nextRow & 0x3ff) + 2) * 4;
    reader.size = min(reader.size, nextRow - pos);
    column = 0;
    value = 0;
    while (reader.bitPos / 8 < reader.size && (kind = CEL_ReadBits(&reader, 2)) != CPK_END) {
        nPixels = (int)CEL_ReadBits(&reader, 6) + 1;
        if (kind == CPK_REPEAT) {
            value = CEL_ReadBits(&reader, drawing->bitsPerPixel);
        }
        for (; nPixels > 0 && column < MAX_COLUMNS; nPixels--, column++) {
            if (kind == CPK_TRANSPARENT) {
                row->bVisible[column] = false;
                continue;
            }
            if (kind == CPK_LITERAL) {
                value = CEL_ReadBits(&reader, drawing->bitsPerPixel);
            }
            CEL_DecodePixel(drawing, row, column, value);
        }
    }
    row->nPixels = column;
    return nextRow;
}

/* A row that is not packed */
static uint CEL_ReadPlainRow(const CelDrawing *drawing, CelRow *row, uint pos)
{
    const CelSource *source;
    BitReader reader;
    int column;

    source = drawing->cel->source;
    reader.data = source->cso_pixels;
    reader.size = source->cso_size;
    reader.bitPos = pos * 8 + PRE0_SKIP_PIXELS(source->cso_pre0) * drawing->bitsPerPixel;
    row->nPixels = PRE1_COLUMNS(source->cso_pre1);
    for (column = 0; column < row->nPixels; column++) {
        CEL_DecodePixel(drawing, row, column, CEL_ReadBits(&reader, drawing->bitsPerPixel));
    }
    return pos + 4 * (drawing->bitsPerPixel >= 8 ? PRE1_ROW_WORDS_LONG(source->cso_pre1)
                                                 : PRE1_ROW_WORDS_SHORT(source->cso_pre1));
}

/* One of the three colours of a pixel */
static int CEL_MixComponent(uint half, int picture, int screen, int multiplier)
{
    int first;
    int second;
    int divider;
    int result;

    divider = PIXC_DIVIDER(half) == 0 ? 4 : PIXC_DIVIDER(half);
    first = (half & PIXC_FIRST_IS_SCREEN) != 0 ? screen : picture;
    switch (PIXC_MULTIPLIER_FROM(half)) {
    case PXM_PIXC:
        multiplier = PIXC_MULTIPLIER(half);
        break;
    case PXM_PICTURE:
        break;
    case PXM_COLOUR_WITH_DIVIDER:
        multiplier = picture & 7;
        divider = picture >> 3 == 0 ? 4 : picture >> 3;
        break;
    case PXM_COLOUR:
        multiplier = picture & 7;
        break;
    }
    switch (PIXC_SECOND(half)) {
    case PXS_VALUE:
        second = PIXC_VALUE(half);
        break;
    case PXS_SCREEN:
        second = screen;
        break;
    case PXS_PICTURE:
        second = picture;
        break;
    default:
        second = 0;
        break;
    }
    result = (first * (multiplier + 1) >> divider) + second;
    if ((half & PIXC_HALVE) != 0) {
        result >>= 1;
    }
    return min(result, 0x1f);
}

static ushort CEL_MixPixel(uint pixc, uint colour, uint screen, uint multipliers)
{
    uint half;

    half = (colour & PIXEL_IS_MODE_1) != 0 ? pixc >> 16 : pixc & 0xffff;
    return RGB555_COLOUR(CEL_MixComponent(half, RGB555_RED(colour), RGB555_RED(screen), multipliers >> 6 & 7),
                         CEL_MixComponent(half, RGB555_GREEN(colour), RGB555_GREEN(screen), multipliers >> 3 & 7),
                         CEL_MixComponent(half, RGB555_BLUE(colour), RGB555_BLUE(screen), multipliers & 7));
}

/* Fills the pixels left..right-1 of a line */
static void CEL_DrawSpan(const CelDrawing *drawing, int y, int left, int right, uint colour, uint multipliers)
{
    ushort *pixel;
    int x;

    left = max(left, 0);
    right = min(right, SCREEN_WIDTH);
    pixel = drawing->screen + y * SCREEN_WIDTH + left;
    if (drawing->bOpaque) {
        for (x = left; x < right; x++) {
            *pixel++ = (ushort)(colour & RGB555_MASK);
        }
        return;
    }
    for (x = left; x < right; x++) {
        *pixel = CEL_MixPixel(drawing->cel->pixc, colour, *pixel, multipliers);
        pixel++;
    }
}

/* The point in a pixel that decides whether it is drawn: its last one at the lower right. So the edges are cut off
   to whole numbers, as in cels that are not rotated */
#define LAST_POINT(pixel) (FIXED(pixel) + FIXED(1) - 1)

/* Fills a quadrangle. The pixel belongs to it when that point is inside, so neighbours leave no gaps */
static void CEL_DrawQuad(const CelDrawing *drawing, const CelCorner *corners, uint colour, uint multipliers)
{
    const CelCorner *from;
    const CelCorner *to;
    int64_t edgeX;
    int64_t left;
    int64_t right;
    int top;
    int bottom;
    int y;
    int i;
    bool bFound;

    top = min(min(corners[0].y, corners[1].y), min(corners[2].y, corners[3].y));
    bottom = max(max(corners[0].y, corners[1].y), max(corners[2].y, corners[3].y));
    top = max(top >> 16, 0);
    bottom = min(bottom >> 16, SCREEN_HEIGHT);
    for (y = top; y < bottom; y++) {
        bFound = false;
        left = 0;
        right = 0;
        for (i = 0; i < 4; i++) {
            from = &corners[i];
            to = &corners[(i + 1) % 4];
            if (from->y > to->y) {
                from = to;
                to = &corners[i];
            }
            if (LAST_POINT(y) < from->y || LAST_POINT(y) >= to->y) {
                continue;
            }
            edgeX = from->x + (int64_t)(LAST_POINT(y) - from->y) * (to->x - from->x) / (to->y - from->y);
            left = bFound ? min(left, edgeX) : edgeX;
            right = bFound ? max(right, edgeX) : edgeX;
            bFound = true;
        }
        if (bFound) {
            CEL_DrawSpan(drawing, y, (int)(left >> 16), (int)(right >> 16), colour, multipliers);
        }
    }
}

/* Place of the left corner of a pixel */
static CelCorner CEL_ProjectCorner(int x, int y, int hdx, int hdy, int column)
{
    CelCorner corner;

    corner.x = x + (int)((int64_t)hdx * column >> 4);
    corner.y = y + (int)((int64_t)hdy * column >> 4);
    return corner;
}

/* A row of a cel that is not rotated: all its pixels lie in the same lines */
static void CEL_DrawStraightRow(const CelDrawing *drawing, const CelRow *row, int x, int y)
{
    const GexCel *cel;
    int firstLine;
    int lastLine;
    int from;
    int to;
    int line;
    int column;

    cel = drawing->cel;
    firstLine = max(min(y, y + cel->vdy) >> 16, 0);
    lastLine = min(max(y, y + cel->vdy) >> 16, SCREEN_HEIGHT);
    if (firstLine >= lastLine) {
        return;
    }
    for (column = 0; column < row->nPixels; column++) {
        if (!row->bVisible[column]) {
            continue;
        }
        from = (x + (int)((int64_t)cel->hdx * column >> 4)) >> 16;
        to = (x + (int)((int64_t)cel->hdx * (column + 1) >> 4)) >> 16;
        for (line = firstLine; line < lastLine; line++) {
            CEL_DrawSpan(drawing, line, min(from, to), max(from, to), row->colours[column], row->multipliers[column]);
        }
    }
}

/* Reads the pixels of one row. pos = where a row of a picture file starts; returns the start of the next one */
static uint CEL_ReadRow(const CelDrawing *drawing, CelRow *row, int rowNo, uint pos)
{
    const GexCel *cel;
    int column;

    cel = drawing->cel;
    if (cel->source == NULL) {
        /* One pixel in one colour, stretched to a rectangle */
        row->nPixels = 1;
        CEL_DecodePixel(drawing, row, 0, cel->colour);
        return pos;
    }
    if (cel->source->cso_screen != NULL) {
        /* A piece of a screen */
        row->nPixels = PRE1_COLUMNS(cel->source->cso_pre1);
        for (column = 0; column < row->nPixels; column++) {
            CEL_DecodePixel(drawing, row, column, cel->source->cso_screen[rowNo * SCREEN_WIDTH + column]);
        }
        return pos;
    }
    return cel->source->cso_bPacked ? CEL_ReadPackedRow(drawing, row, pos) : CEL_ReadPlainRow(drawing, row, pos);
}

/* A row of a cel that is rotated or distorted: every pixel is a small quadrangle */
static void CEL_DrawSlantedRow(const CelDrawing *drawing, const CelRow *row, int x, int y, int hdx, int hdy)
{
    const GexCel *cel;
    CelCorner corners[4];
    int nextX;
    int nextY;
    int nextHdx;
    int nextHdy;
    int column;

    cel = drawing->cel;
    nextX = x + cel->vdx;
    nextY = y + cel->vdy;
    nextHdx = hdx + cel->hddx;
    nextHdy = hdy + cel->hddy;
    for (column = 0; column < row->nPixels; column++) {
        if (!row->bVisible[column]) {
            continue;
        }
        corners[0] = CEL_ProjectCorner(x, y, hdx, hdy, column);
        corners[1] = CEL_ProjectCorner(x, y, hdx, hdy, column + 1);
        corners[2] = CEL_ProjectCorner(nextX, nextY, nextHdx, nextHdy, column + 1);
        corners[3] = CEL_ProjectCorner(nextX, nextY, nextHdx, nextHdy, column);
        CEL_DrawQuad(drawing, corners, row->colours[column], row->multipliers[column]);
    }
}

/* Draws one cel */
void CEL_DrawToScreen(const GexCel *cel, ushort *screen)
{
    static CelRow row;
    CelDrawing drawing;
    uint pos;
    int nRows;
    int rowNo;
    int x;
    int y;
    int hdx;
    int hdy;
    bool bStraight;

    if ((cel->flags & CEL_SKIP) != 0) {
        return;
    }
    drawing.cel = cel;
    drawing.screen = screen;
    drawing.bitsPerPixel = 16;
    drawing.bCoded = false;
    drawing.bOpaque = cel->pixc == (PIXC_OPAQUE_HALF << 16 | PIXC_OPAQUE_HALF);
    nRows = 1;
    if (cel->source != NULL) {
        drawing.bitsPerPixel = aBitsPerPixel[PRE0_DEPTH(cel->source->cso_pre0)];
        drawing.bCoded = (cel->source->cso_pre0 & PRE0_UNCODED) == 0;
        nRows = PRE0_ROWS(cel->source->cso_pre0);
        if (drawing.bitsPerPixel == 0 || (drawing.bCoded && cel->plut == NULL)) {
            return;
        }
    }
    bStraight = cel->hdy == 0 && cel->vdx == 0 && cel->hddx == 0 && cel->hddy == 0;
    x = cel->x;
    y = cel->y;
    hdx = cel->hdx;
    hdy = cel->hdy;
    pos = 0;
    for (rowNo = 0; rowNo < nRows; rowNo++) {
        pos = CEL_ReadRow(&drawing, &row, rowNo, pos);
        if (bStraight) {
            CEL_DrawStraightRow(&drawing, &row, x, y);
        }
        else {
            CEL_DrawSlantedRow(&drawing, &row, x, y, hdx, hdy);
        }
        x += cel->vdx;
        y += cel->vdy;
        hdx += cel->hddx;
        hdy += cel->hddy;
    }
}
