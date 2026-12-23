/* Drawing: the pixc of a picture, colours, video memory and the primitives. The PC version draws like the PlayStation: its
   video memory (VRAM) is a normal block of memory, and DrawPrim does the work of the graphics chip */
#ifndef GEX_DRAW_H
#define GEX_DRAW_H

/* gob_pixc, gximg_pixc: how a picture is drawn. The number was made for the 3DO, with two halves for each pixel. This
   version only uses the lower half */
#define PIXC_TRANSPARENT 0x8080
/* Transparent pictures: with this bit half picture and half background, without it both added. Only the PlayStation knows
   the difference: DrawPrim always mixes half and half */
#define PIXC_HALF_AND_HALF 0x0001
/* Index into aPixcBrightness */
#define PIXC_BRIGHTNESS(pixc) (((pixc) & 0x1f00) >> 8)
/* The brightness is the colour of the screen fade, or half of it */
#define PIXC_FADE 0x8000
#define PIXC_FADE_FULL 0xc0

/* Half and half, with this brightness (31 = normal) */
#define PIXC_MIX(brightness) (((brightness) << 8) | 0x80 | PIXC_HALF_AND_HALF)
#define PIXC_NORMAL 0x1f001f00
#define PIXC_DOUBLE_BRIGHT 0x1d001d00
/* Transparent, with full and with half brightness */
#define PIXC_GLOW 0x1f801f80
#define PIXC_GLOW_HALF 0x1f801c80
/* Transparent and almost black */
#define PIXC_SHADOW 0x00810081
/* Sparks of the electric breath: only the 3DO half is transparent, here it is the same as PIXC_NORMAL */
#define PIXC_SPARK 0x1f801f00
/* Ice block: transparent, in the colour of the screen fade */
#define PIXC_ICE 0x90c090c1

/* Colours of the pictures: 5 bits each, red in the lowest ones */
#define RGB555_RED 0x001f
#define RGB555_GREEN 0x03e0
#define RGB555_BLUE 0x7c00
/* This colour is transparent when the primitive is */
#define RGB555_TRANSPARENT 0x8000
/* Every part of the colour divided by 2: the sum of two such colours is the mix of both */
#define RGB555_HALF(colour) (((colour) >> 1) & 0x3def)

/* A palette has a header in front of its first colour. colours[-2]: number of colours, colours[-1]: its number in the
   palette cache. PLUT_NOT_CACHED for both at once: the colours are new and must be loaded */
#define PLUT_HEADER 2
#define PLUT_IS_16 0
#define PLUT_IS_256 1
#define PLUT_NOT_CACHED 0xffffff00
/* End of a list of colours */
#define COLOUR_LIST_END 0xffff

/* VRAM in pixels with 16 bits. The two pictures are on the left, then the texture cache, below it the palettes */
#define VRAM_WIDTH 1024
#define VRAM_HEIGHT 512
#define TEXTURE_CACHE_X 320
#define CLUT_CACHE_Y 480

/* cdi_flags */
#define IMG_DEPTH_MASK 0x03
#define IMG_PACKED 0x04
#define IMG_STATIC_TEXTURE 0x40

/* Bits per pixel of a texture: iTexDepth, cdi_flags & IMG_DEPTH_MASK */
enum E_TEXDEPTH {
    TEX_4BIT = 0,
    TEX_8BIT = 1,
    TEX_16BIT = 2
};

/* Texture page: a part of the VRAM with 256 x 256 texels, and the depth of its texels. It starts at x = 0, 64, 128 ... and
   y = 0 or 256 */
#define TPAGE_LOWER_HALF 0x10
#define TPAGE_ADD 0x20
#define TPAGE(x, y, depth) ((((x) >> 6) & 0xf) | (((y) >> 4) & TPAGE_LOWER_HALF) | ((depth) << 7))
#define TPAGE_X(tpage) (((tpage) & 0xf) * 64)
#define TPAGE_DEPTH(tpage) (((tpage) >> 7) & 3)

/* Codes of the primitives */
enum E_PRIM {
    PRIM_TRANSPARENT = 0x02,
    PRIM_POLY_FT4 = 0x2c,
    PRIM_TILE = 0x60,
    PRIM_SPRT = 0x64,
    PRIM_TILE_1 = 0x68,
    PRIM_TILE_8 = 0x70,
    PRIM_TILE_16 = 0x78,
    PRIM_DR_MODE = 0xe1
};

/* Size of a primitive for DRAW_AllocPrim, which counts in words of 32 bits */
#define PRIM_WORDS(type) (sizeof(type) / 4)

#endif
