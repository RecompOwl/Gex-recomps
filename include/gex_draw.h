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
#define PIXC_SNAKE_SHADOW 0x82000081
/* Sparks of the electric breath: only the 3DO half is transparent, here it is the same as PIXC_NORMAL */
#define PIXC_SPARK 0x1f801f00
/* Ice block: transparent, in the colour of the screen fade */
#define PIXC_ICE 0x90c090c1

/* Colours of the pictures: 5 bits each, red in the lowest ones */
#define RGB555_RED 0x001f
#define RGB555_GREEN 0x03e0
#define RGB555_BLUE 0x7c00
#define RGB555_R(colour) ((colour) & 31)
#define RGB555_G(colour) (((colour) >> 5) & 31)
#define RGB555_B(colour) (((colour) >> 10) & 31)
#define MAKE_RGB555(r, g, b) ((r) | ((g) << 5) | ((b) << 10))
/* The colours of DrawARect and GFX_DrawBackground have red and blue the other way round. Their parts with 8 bits */
#define MAKE_RECT_COLOUR(r, g, b) MAKE_RGB555(b, g, r)
#define RECT_COLOUR_R(colour) (RGB555_B(colour) << 3)
#define RECT_COLOUR_G(colour) (RGB555_G(colour) << 3)
#define RECT_COLOUR_B(colour) (RGB555_R(colour) << 3)
/* This colour is transparent when the primitive is */
#define RGB555_TRANSPARENT 0x8000
#define RGB555_WHITE 0x7fff
/* Every part of the colour divided by 2: the sum of two such colours is the mix of both */
#define RGB555_HALF(colour) (((colour) >> 1) & 0x3def)

/* 16-bit colours of Windows: 5 bits each, or 6 for green. Blue is in the lowest bits */
#define WIN555_RED 0x7c00
#define WIN555_GREEN 0x03e0
#define WIN555_BLUE 0x001f
#define WIN565_RED 0xf800
#define WIN565_GREEN 0x07e0
#define MAKE_WIN555(r, g, b) ((b) | ((g) << 5) | ((r) << 10))
#define MAKE_WIN565(r, g, b) ((b) | ((g) << 6) | ((r) << 11))
/* 256 colours: 10 colours of Windows at each end, between them all mixes of these levels */
#define SYSTEM_COLOURS 10
#define LAST_SYSTEM_COLOURS (256 - SYSTEM_COLOURS)
#define RED_LEVELS 6
#define GREEN_LEVELS 9
#define BLUE_LEVELS 4

/* aPausedImage and aBannerImage */
#define PAUSED_IMAGE_WIDTH 138
#define PAUSED_IMAGE_HEIGHT 27
#define BANNER_IMAGE_WIDTH 160
#define BANNER_IMAGE_HEIGHT 21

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
/* A line of the picture that is shown next, and of the copy below it (frozen picture of the pause) */
#define FRAME_LINE(y) (pDibBits + (y) * VRAM_WIDTH)
#define SAVED_FRAME_LINE(y) FRAME_LINE(SCREEN_HEIGHT + (y))
/* The game draws 240 lines, but a window shows only 224: 8 are missing at the top and at the bottom */
#define PICTURE_TOP 8
#define PICTURE_HEIGHT 224
#define PICTURE_BOTTOM (PICTURE_TOP + PICTURE_HEIGHT)

#define TEXTURE_CACHE_X 320
#define CLUT_CACHE_Y 480
/* The texture cache has 44 columns and 15 rows of slots with this size. A slot has room for 64 x 32 texels with 4 bits */
#define TEXTURE_SLOT_WIDTH 16
#define TEXTURE_SLOT_HEIGHT 32
#define NUM_TEXTURE_SLOTS 660
/* Palettes are one pixel high: 12 columns for 16 colours, then 2 columns for 256 colours */
#define CLUT_16_X 320
#define CLUT_256_X 512
#define NUM_CLUT_16_SLOTS 384
#define NUM_CLUT_256_SLOTS 64
/* cdi_cacheSlot, plut[-1]: not in the cache */
#define NOT_CACHED (-1)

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
#define TPAGE_STEP 64
#define TPAGE_HEIGHT 256
#define TPAGE_LOWER_HALF 0x10
#define TPAGE_ADD 0x20
#define TPAGE(x, y, depth) ((((x) >> 6) & 0xf) | (((y) >> 4) & TPAGE_LOWER_HALF) | ((depth) << 7))
#define TPAGE_X(tpage) (((tpage) & 0xf) * 64)
#define TPAGE_DEPTH(tpage) (((tpage) >> 7) & 3)
/* u16LastTPage: the next primitive needs a DR_MODE in any case */
#define TPAGE_NONE 0xffff

/* Number of a palette: they start at every 16th pixel. And its first colour */
#define CLUT_ID(x, y) ((((x) >> 4) & 0x3f) | ((y) << 6))
#define CLUT_COLOURS(clut) (pVram + (clut) * 16)

/* r0, g0, b0 of a primitive: brightness of its texture, this one changes nothing */
#define PRIM_COLOUR_NORMAL 0x80
/* The three as one number, red in the lowest byte */
#define MAKE_RGB24(r, g, b) ((r) | ((g) << 8) | ((b) << 16))
#define RGB24_NORMAL MAKE_RGB24(PRIM_COLOUR_NORMAL, PRIM_COLOUR_NORMAL, PRIM_COLOUR_NORMAL)
#define RGB24_R(rgb) ((uchar)(rgb))
#define RGB24_G(rgb) ((uchar)((rgb) >> 8))
#define RGB24_B(rgb) ((uchar)((rgb) >> 16))
/* Tag of a primitive: address of the next one, its length in the highest byte */
#define PRIM_ADDRESS_MASK 0xffffff
#define PRIM_LIST_END 0xffffff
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

/* Colours for PAL_StartFade */
#define FADE_TO_NORMAL 0, 255, 0, 255, 0, 255
#define FADE_TO_BLACK 0, 0, 0, 0, 0, 0
#define FADE_TO_WHITE 255, 255, 255, 255, 255, 255

/* Size of a primitive for DRAW_AllocPrim, which counts in words of 32 bits */
#define PRIM_WORDS(type) (sizeof(type) / 4)

#endif
