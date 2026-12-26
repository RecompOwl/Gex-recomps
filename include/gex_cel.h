/* Pictures of the 3DO ("cels") and the list of them that makes a frame */
#ifndef GEX_CEL_H
#define GEX_CEL_H

#include "gex_base.h"

/* The pixels of a cel. In the files: the preambles, then rows of 32-bit big endian words */
typedef struct CelSource {
    uint cso_pre0;
    uint cso_pre1; /* packed cels do not have it */
    bool cso_bPacked;
    const byte *cso_pixels;
    uint cso_size; /* bytes that can be read there: up to the end of the file */
    const ushort *cso_screen; /* instead: a picture in the memory, SCREEN_WIDTH pixels per row */
} CelSource;

/* One cel to draw. Its top left corner is at (x, y). The next pixel of a row is at (hdx, hdy) from there and the
   next row at (vdx, vdy). hdx and hdy change by hddx and hddy in each row. So it can be flipped, scaled, rotated and
   bent */
typedef struct GexCel {
    const CelSource *source; /* NULL = one pixel with this colour */
    ushort colour;
    ushort flags;
    const ushort *plut; /* 32 colours, or 16 for pictures with 4 bits per pixel */
    int x; /* 16.16 */
    int y;
    int hdx; /* 12.20 */
    int hdy;
    int vdx; /* 16.16 */
    int vdy;
    int hddx; /* 12.20 */
    int hddy;
    uint pixc; /* how the pixels are mixed with the picture behind */
} GexCel;

/* flags */
enum E_CELFLAG {
    CEL_SKIP = 1,       /* do not draw it */
    CEL_BACKGROUND = 2  /* colour 0 is black and not transparent (BGND) */
};

#define CEL_ONE 0x100000 /* hdx: 1 pixel */
#define CEL_H_FROM_FIXED(value) ((value) * 16) /* 16.16 -> 12.20 */

/* Preamble 0 */
#define PRE0_FILE_PACKED 0x80000000u /* only in the files of Gex, the cel engine knows it from the flags */
#define PRE0_SKIP_PIXELS(pre0) ((pre0) >> 24 & 0xf)
#define PRE0_ROWS(pre0) (((pre0) >> 6 & 0x3ff) + 1)
#define PRE0_ROWS_SHIFT 6
#define PRE0_UNCODED 0x10
#define PRE0_REPLICATE 8
#define PRE0_DEPTH(pre0) ((pre0) & 7)
/* Preamble 1 */
#define PRE1_ROW_WORDS_SHORT(pre1) (((pre1) >> 24) + 2) /* up to 6 bits per pixel */
#define PRE1_ROW_WORDS_LONG(pre1) (((pre1) >> 16 & 0x3ff) + 2)
#define PRE1_COLUMNS(pre1) (((pre1) & 0x7ff) + 1)

/* PRE0_DEPTH */
enum E_CELDEPTH { CED_1BIT = 1, CED_2BIT = 2, CED_4BIT = 3, CED_6BIT = 4, CED_8BIT = 5, CED_16BIT = 6 };

/* A row of a packed cel: distance to the next row, then packets. Bits 7-6 of a packet: its kind, 5-0: number of
   pixels - 1 */
enum E_CELPACKET { CPK_END = 0, CPK_LITERAL = 1, CPK_TRANSPARENT = 2, CPK_REPEAT = 3 };

/* pixc: two halves with the same meaning. Bit 15 of a pixel chooses the high one.
   Result = (first * (multiplier + 1) / divider + second) / (1 or 2) */
#define PIXC_FIRST_IS_SCREEN 0x8000
#define PIXC_MULTIPLIER_FROM(half) ((half) >> 13 & 3)
#define PIXC_MULTIPLIER(half) ((half) >> 10 & 7)
#define PIXC_DIVIDER(half) ((half) >> 8 & 3)
#define PIXC_SECOND(half) ((half) >> 6 & 3)
#define PIXC_VALUE(half) ((half) >> 1 & 0x1f)
#define PIXC_HALVE 1
enum E_PIXC_MULTIPLIER { PXM_PIXC, PXM_PICTURE, PXM_COLOUR_WITH_DIVIDER, PXM_COLOUR };
enum E_PIXC_SECOND { PXS_NOTHING, PXS_VALUE, PXS_SCREEN, PXS_PICTURE };
#define PIXC_OPAQUE_HALF 0x1f00 /* the picture as it is */

/* Colours have 5 bits each: red, green, blue */
#define RGB555_RED(colour) ((colour) >> 10 & 0x1f)
#define RGB555_GREEN(colour) ((colour) >> 5 & 0x1f)
#define RGB555_BLUE(colour) ((colour) & 0x1f)
#define RGB555_COLOUR(r, g, b) ((ushort)((r) << 10 | (g) << 5 | (b)))
#define RGB555_MASK 0x7fff

/* cel_engine.c */
void CEL_InitSource(CelSource *source, const byte *data, uint size);
void CEL_InitScreenSource(CelSource *source, const ushort *pixels, int width, int height);
void CEL_DrawToScreen(const GexCel *cel, ushort *screen);

#endif
