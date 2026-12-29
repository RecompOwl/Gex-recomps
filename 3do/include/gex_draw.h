/* Drawing: the pixc of a picture, colours, fades. The cels themselves are in gex_cel.h */
#ifndef GEX_DRAW_H
#define GEX_DRAW_H

#include "gex_cel.h"

/* gob_pixc, gximg_pixc: how a picture is mixed with the background, see E_PIXC_MULTIPLIER */
#define PIXC_NORMAL 0x1f001f00
#define PIXC_DOUBLE_BRIGHT 0x1d001d00
/* The brightness is added to the background: all of it, or half of it */
#define PIXC_GLOW 0x1f801f80
#define PIXC_GLOW_HALF 0x1f801c80
/* The background gets darker, the picture only gives the shape */
#define PIXC_SHADOW 0x00810081
#define PIXC_SNAKE_SHADOW 0x82008200
/* The dark picture behind the title */
#define PIXC_DARK_BACKGROUND 0x97c097c0
/* Half of the picture and half of the background */
#define PIXC_HALF_AND_HALF 0x1f811f81
/* Ice block: the background, tinted by the picture */
#define PIXC_ICE 0x90c090c1

/* DrawARect and GFX_DrawBackground */
#define NO_CLEAR_COLOUR 0xffffffffu
#define MAKE_RECT_COLOUR(r, g, b) RGB555_COLOUR(r, g, b)
#define RGB555_WHITE 0x7fff
/* Every part of the colour divided by 2: the sum of two such colours is the mix of both */
#define RGB555_HALF(colour) (((colour) >> 1) & 0x3def)

/* Palettes have 32 colours. Pictures with 4 bits per pixel only use the first 16 */
#define NUM_PLUT_COLOURS 32
/* TXT_DrawObjectFontString: the letters keep their own colours. Else 0xRRGGBB */
#define TEXT_COLOUR_NORMAL 0
/* End of a list of colours */
#define COLOUR_LIST_END 0xffff

/* Tiles wait in two lists until it is their turn: those behind the objects and those in front of them. The list for one
   frame has the cels of the objects and all tiles */
#define MAX_TILE_CELS 250
#define MAX_CELS 1000

/* TV static: 32-bit words with 2 pixels, in rows of 1024. The 3DO fills one page of its video memory and copies it
   to the whole screen */
#define VRAM_PAGE_SIZE 2048
#define VRAM_PAGE_WORDS (VRAM_PAGE_SIZE / 4)
/* Palettes for letters in other colours. They must stay until the frame is drawn, so every letter takes the next one */
#define NUM_LETTER_PLUTS 64

/* Colours for PAL_StartFade: red, green and blue each from darkness to light */
#define FADE_TO_NORMAL 0, 255, 0, 255, 0, 255
#define FADE_TO_BLACK 0, 0, 0, 0, 0, 0
#define FADE_TO_WHITE 255, 255, 255, 255, 255, 255

/* Characters in the font */
#define NUM_FONT_GLYPHS 95

/* A colour of the fades, 16.16 for each part */
typedef struct PalEntry {
    int r;
    int g;
    int b;
} PalEntry;
#define NUM_PAL_ENTRIES 32

#endif
