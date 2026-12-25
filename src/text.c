#include "gex.h"

/* In the font file: a list with the places of the palette and of the letters, 0 = end */
#define FONT_FILE_PALETTE 0
#define FONT_FILE_GLYPHS 1
/* A letter: way to the next one, height, x offset (below 0: nothing to draw), y offset, pixc, the cel */
#define GLYPH_ADVANCE 0
#define GLYPH_X_OFFSET 8
#define GLYPH_Y_OFFSET 12
#define GLYPH_PIXC 16
#define GLYPH_CEL 20

/* 0x6E78C
   Loads a font
   [OFFICIAL_ALPHA] name verified against alpha 0x50224 (also a retail tracer name) */
void TXT_LoadFont(FONTType *font, int fileNo)
{
    FontGlyph *glyph;
    const byte *file;
    uint size;
    uint pos;
    int i;

    file = CDIO_LoadPart(pRootDirectory, fileNo, &size);
    if (file == NULL || size < (FONT_FILE_GLYPHS + NUM_FONT_GLYPHS) * 4) {
        ERR_Fatal("The font is damaged");
    }
    font->firstChar = ' ';
    font->lastChar = 126;
    font->charXAdjust = GEX_POS(-1);
    font->charHeight = 7;
    pos = UTL_ReadU32(file + FONT_FILE_PALETTE);
    for (i = 0; i < COUNT_OF(font->plut); i++) {
        font->plut[i] = pos <= size - 2 ? UTL_ReadU16(file + pos) : 0;
        pos += 2;
    }
    for (i = 0; i < NUM_FONT_GLYPHS; i++) {
        glyph = &font->glyphs[i];
        pos = UTL_ReadU32(file + (FONT_FILE_GLYPHS + i) * 4);
        if (pos == 0 || pos > size || size - pos < GLYPH_CEL + 8) {
            ERR_Fatal("The font is damaged");
        }
        glyph->fgl_advance = (int)UTL_ReadU32(file + pos + GLYPH_ADVANCE);
        glyph->fgl_xOffset = (int)UTL_ReadU32(file + pos + GLYPH_X_OFFSET);
        glyph->fgl_yOffset = (int)UTL_ReadU32(file + pos + GLYPH_Y_OFFSET);
        glyph->fgl_pixc = UTL_ReadU32(file + pos + GLYPH_PIXC);
        CEL_InitSource(&glyph->fgl_source, file + pos + GLYPH_CEL, size - pos - GLYPH_CEL);
    }
    if (pLoadedFontType == NULL) {
        pLoadedFontType = font;
    }
}

/* The letter of a character, NULL = the font does not have it */
static FontGlyph *TXT_GetGlyph(char character)
{
    uint ch;

    ch = (byte)character;
    if (ch < pLoadedFontType->firstChar || ch > pLoadedFontType->lastChar) {
        return NULL;
    }
    return &pLoadedFontType->glyphs[ch - pLoadedFontType->firstChar];
}

/* 0x6E884
   Draws str at (iTxtDrawX, iTxtDrawY). pixc 0 = that of the letters
   [OFFICIAL_ALPHA] name verified against alpha 0x5031c (also a retail tracer name) */
void TXT_DrawPrint(const char *str, uint pixc)
{
    FontGlyph *glyph;
    GexCel *cel;

    for (; *str != '\0'; str++) {
        glyph = TXT_GetGlyph(*str);
        if (glyph == NULL) {
            continue;
        }
        if (glyph->fgl_xOffset >= 0) {
            cel = CEL_Add(iTxtDrawX + glyph->fgl_xOffset, iTxtDrawY + glyph->fgl_yOffset);
            cel->source = &glyph->fgl_source;
            cel->plut = pLoadedFontType->plut;
            cel->pixc = pixc != 0 ? pixc : glyph->fgl_pixc;
        }
        iTxtDrawX += glyph->fgl_advance + pLoadedFontType->charXAdjust;
    }
}

/* 0x6EA28
   Draws a text at a position in 16.16 pixels
   [OFFICIAL_ALPHA] name verified against alpha 0x504c0 (also a retail tracer name) */
void TXT_DrawPrintP(int x, int y, const char *txt, uint pixc)
{
    iTxtDrawX = x;
    iTxtDrawY = y;
    TXT_DrawPrint(txt, pixc);
}

/* 0x6EAE8
   Printf at a position in 16.16 pixels, at most 99 characters
   [OFFICIAL_ALPHA] name verified against alpha 0x50580 (also a retail tracer name) */
void TXT_DrawPrintFP(int x, int y, const char *txt, ...)
{
    va_list args;
    char buf[100];

    va_start(args, txt);
    vsnprintf(buf, sizeof(buf), txt, args);
    va_end(args);
    TXT_DrawPrintP(x, y, buf, 0);
}

/* 0x6EB4C
   Width of a text in 16.16 pixels
   [OFFICIAL_ALPHA] name verified against alpha 0x505e4 (also a retail tracer name) */
int TXT_PixelLength(const char *text)
{
    FontGlyph *glyph;
    int width;

    width = 0;
    for (; *text != '\0'; text++) {
        glyph = TXT_GetGlyph(*text);
        if (glyph != NULL) {
            width += glyph->fgl_advance + pLoadedFontType->charXAdjust;
        }
    }
    return width;
}
