#include "gex.h"

/* Place of the font in VRAM: lower right corner of the texture cache */
#define FONT_X 1008
#define FONT_Y 384
/* In the file: palette with its header, letters (u, v, width, height), size of the picture, pixels with 4 bits */
#define FILE_FONT_GLYPHS 36
#define FILE_FONT_SIZE (FILE_FONT_GLYPHS + NUM_FONT_GLYPHS * 8)
#define FILE_FONT_PIXELS (FILE_FONT_SIZE + 4)

/* 0x43F700
   Loads a font (part fileNo) and copies its picture to VRAM
   [OFFICIAL_ALPHA] name verified against alpha 0x50224 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x50224
   3DO retail (LaunchMe) address: 0x6E78C */
void TXT_LoadFont(FONTType *font, int fileNo)
{
    CDIO_Directory dir;
    FontGlyph *glyph;
    RectT rect;
    byte *data;
    byte *pixels;
    uint size;
    int i;

    memset(&dir, 0, sizeof(dir));
    CDIO_OpenDirectory(&dir, fileNo);
    data = CDIO_GetPart(&dir, 0, &size);
    pixels = data + FILE_FONT_PIXELS;
    if (data == NULL || size < FILE_FONT_PIXELS) {
        ERR_Fatal("The font is damaged");
    }
    font->firstChar = ' ';
    font->lastChar = 127;
    font->charXAdjust = -1;
    for (i = 0; i < (int)COUNT_OF(font->colours); i++) {
        font->colours[i] = UTL_ReadU16(data + i * 2);
    }
    font->plut = &font->colours[PLUT_HEADER];
    for (i = 0; i < NUM_FONT_GLYPHS; i++) {
        glyph = &font->glyphs[i];
        glyph->fgl_u = (short)UTL_ReadU16(data + FILE_FONT_GLYPHS + i * 8);
        glyph->fgl_v = (short)UTL_ReadU16(data + FILE_FONT_GLYPHS + i * 8 + 2);
        glyph->fgl_width = (short)UTL_ReadU16(data + FILE_FONT_GLYPHS + i * 8 + 4);
        glyph->fgl_height = (short)UTL_ReadU16(data + FILE_FONT_GLYPHS + i * 8 + 6);
    }
    if (pLoadedFontType == NULL) {
        pLoadedFontType = font;
    }
    rect.x = FONT_X;
    rect.y = FONT_Y;
    /* 4 letter pixels with 4 bits in one of the VRAM */
    rect.width = UTL_ReadU16(data + FILE_FONT_SIZE) / 4;
    rect.height = UTL_ReadU16(data + FILE_FONT_SIZE + 2);
    if (rect.x + rect.width > VRAM_WIDTH || rect.y + rect.height > VRAM_HEIGHT ||
        rect.width * rect.height * sizeof(ushort) > size - FILE_FONT_PIXELS) {
        ERR_Fatal("The font is damaged");
    }
    GFX_CopyBlockToVram(&rect, pixels);
    u8FontU = DRAW_TexelColumn(rect.x, TEX_4BIT);
    u8FontV = (uchar)rect.y;
    u16FontTPage = TPAGE(rect.x, rect.y, TEX_4BIT);
    DRAW_ClearOverlappingSlots(&rect, 1);
    CDIO_CloseDirectory(&dir);
}

/* 0x43F7F0
   Draws str at (iTxtDrawX, iTxtDrawY) with the loaded font, tinted by the fade colour
   [OFFICIAL_ALPHA] name verified against alpha 0x5031c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x5031C
   3DO retail (LaunchMe) address: 0x6E884 */
void TXT_DrawPrint(char *str)
{
    FontGlyph *glyph;
    DR_MODE *mode;
    SPRT *sprt;
    ushort clut;
    byte ch;
    short halfDx;
    short halfDy;
    ObjectPlace place;

    /* Select the font palette and texture page */
    mode = DRAW_AllocPrim(2 * sizeof(DR_MODE));
    clut = DRAW_CacheClut(pLoadedFontType->plut);
    SetDrawMode(mode, 0, 1, u16FontTPage);
    u16LastTPage = u16FontTPage;
    mode[1] = mode[0];
    DRAW_LinkPrims(&mode[0].tag, &mode[1].tag);
    /* List B is the in-between frame: shift the text by half of the object and camera movement */
    halfDx = 0;
    halfDy = 0;
    if (pGobToDrawPrint != NULL && (uint)pGobToDrawPrint->gob_lastShown == uTimer - 1) {
        halfDx = GEX_POS_PIXEL(pGobToDrawPrint->gob_xpos - pGobToDrawPrint->gob_last_x) / 2 - i16CamHalfDX;
        halfDy = GEX_POS_PIXEL(pGobToDrawPrint->gob_ypos - pGobToDrawPrint->gob_last_y) / 2 - i16CamHalfDY;
        /* Moved more than 100 px in total: a jump, do not interpolate */
        if (abs(halfDx) + abs(halfDy) > 100) {
            halfDx = 0;
            halfDy = 0;
        }
    }
    if (pGobToDrawPrint != NULL) {
        place = LOOK_GetObjectPlace(pGobToDrawPrint, FIXED(1), FIXED(1), 0);
        if (bLookingAhead) {
            /* The text goes with its object */
            iTxtDrawX += GEX_POS_PIXEL(place.opl_pos.xy_x) - GEX_POS_PIXEL(pGobToDrawPrint->gob_xpos - iCameraX);
            iTxtDrawY += GEX_POS_PIXEL(place.opl_pos.xy_y) - GEX_POS_PIXEL(pGobToDrawPrint->gob_ypos - iCameraY);
        }
    }
    for (; *str != '\0'; str++) {
        ch = *str;
        /* The a-z glyphs in the font are never drawn */
        if (ch >= 'a' && ch <= 'z') {
            ch -= 'a' - 'A';
        }
        if (ch < pLoadedFontType->firstChar || ch > pLoadedFontType->lastChar) {
            continue;
        }
        glyph = &pLoadedFontType->glyphs[ch - pLoadedFontType->firstChar];
        sprt = DRAW_AllocPrim(2 * sizeof(SPRT));
        sprt->tag.code = PRIM_SPRT;
        sprt->x0 = (short)iTxtDrawX;
        sprt->y0 = (short)iTxtDrawY;
        sprt->w = glyph->fgl_width;
        sprt->h = glyph->fgl_height;
        sprt->tag.r0 = u8FadeR;
        sprt->tag.g0 = u8FadeG;
        sprt->tag.b0 = u8FadeB;
        sprt->u0 = (uchar)glyph->fgl_u + u8FontU;
        sprt->v0 = (uchar)glyph->fgl_v + u8FontV;
        sprt->clut = clut;
        sprt[1] = sprt[0];
        sprt[1].x0 -= halfDx;
        sprt[1].y0 -= halfDy;
        DRAW_LinkPrims(&sprt[0].tag, &sprt[1].tag);
        /* Move the pen; charXAdjust is -1, so letters overlap by 1 px */
        iTxtDrawX += pLoadedFontType->charXAdjust + glyph->fgl_width;
    }
}

/* 0x43FA70
   Draws a text at a position in 16.16 pixels
   [OFFICIAL_ALPHA] name verified against alpha 0x504c0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x504C0
   3DO retail (LaunchMe) address: 0x6EA28 */
void TXT_DrawPrintP(int x, int y, char *txt)
{
    iTxtDrawX = GEX_POS_PIXEL(x);
    iTxtDrawY = GEX_POS_PIXEL(y);
    TXT_DrawPrint(txt);
}

/* 0x43FAA0
   Printf at a position in 16.16 pixels, at most 99 characters
   [OFFICIAL_ALPHA] name verified against alpha 0x50580 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x50580
   3DO retail (LaunchMe) address: 0x6EAE8 */
void TXT_DrawPrintFP(int x, int y, char *txt, ...)
{
    va_list args;
    char buf[100];

    va_start(args, txt);
    TXT_FormatString(buf, txt, args);
    va_end(args);
    TXT_DrawPrintP(x, y, buf);
}

/* 0x43FAE0
   Width of a text in 16.16 pixels
   [OFFICIAL_ALPHA] name verified against alpha 0x505e4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x505E4
   3DO retail (LaunchMe) address: 0x6EB4C */
int TXT_PixelLength(char *text)
{
    FONTType *font;
    int width;
    uint ch;

    font = pLoadedFontType;
    width = 0;
    for (; *text != '\0'; text++) {
        ch = (uint)*text;
        if (ch >= font->firstChar && ch <= font->lastChar) {
            width += font->glyphs[ch - font->firstChar].fgl_width + font->charXAdjust;
        }
    }
    return FIXED(width);
}
