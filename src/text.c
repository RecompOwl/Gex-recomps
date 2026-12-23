#include "gex.h"

/* 0x43F700
   Loads a font (part fileNo) and copies its picture to VRAM (1008, 384)
   [OFFICIAL_ALPHA] name verified against alpha 0x50224 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x50224
   3DO retail (LaunchMe) address: 0x6E78C */
void TXT_LoadFont(FONTType *font, CDIO_Directory *dir, int fileNo)
{
    FontData *fontData;
    RectT rect;

    font->firstChar = 32;
    font->lastChar = 127;
    font->charXAdjust = -1;
    fontData = CDIO_LoadLevToMem(dir, fileNo);
    font->data = fontData;
    font->plut = fontData->fnt_plut.plt_colors;
    if (pLoadedFontType == NULL) {
        pLoadedFontType = font;
    }
    rect.x = 0x3f0;
    rect.y = 0x180;
    /* Upload the font image to VRAM */
    rect.width = fontData->fnt_width >> 2;
    rect.height = fontData->fnt_height;
    GFX_CopyBlockToVram(&rect, fontData->fnt_pixels);
    u8FontU = (char)rect.x << 2;
    u8FontV = (uchar)rect.y;
    u16FontTPage = (short)(((rect.x & 0x3c0U) >> 2) | (rect.y & 0x100U)) >> 4;
    DRAW_ClearOverlappingSlots(&rect, 1);
}

/* 0x43F7D0
   Frees the font data
   [OFFICIAL_ALPHA] name verified against alpha 0x502d0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x502D0
   3DO retail (LaunchMe) address: 0x6E838 */
void TXT_UnloadFont(FONTType *font)
{
    RIMP_Free(font->data);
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
    int halfDx;
    int halfDy;

    /* Select the font palette and texture page */
    mode = DRAW_AllocPrim(6);
    clut = DRAW_CacheClut(pLoadedFontType->plut);
    SetDrawMode(mode, 0, 1, u16FontTPage);
    u16LastTPage = u16FontTPage;
    mode[1] = mode[0];
    DRAW_LinkPrims(&mode[0].tag, &mode[1].tag);
    /* List B is the in-between frame: shift the text by half of the object and camera movement */
    halfDx = 0;
    halfDy = 0;
    if (pGobToDrawPrint != NULL && pGobToDrawPrint->gob_lastShown == uTimer - 1) {
        halfDx = (short)((short)(((pGobToDrawPrint->gob_xpos - pGobToDrawPrint->gob_last_x) >> 16) / 2) - i16CamHalfDX);
        halfDy = (short)((short)(((pGobToDrawPrint->gob_ypos - pGobToDrawPrint->gob_last_y) >> 16) / 2) - i16CamHalfDY);
        /* Moved more than 100 px in total: a jump, do not interpolate */
        if (abs(halfDx) + abs(halfDy) > 100) {
            halfDx = 0;
            halfDy = 0;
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
        glyph = &pLoadedFontType->data->fnt_glyphs[ch - pLoadedFontType->firstChar];
        sprt = DRAW_AllocPrim(10);
        sprt->code = 0x64;
        sprt->x0 = (short)iTxtDrawX;
        sprt->y0 = (short)iTxtDrawY;
        sprt->w = glyph->fgl_width;
        sprt->h = glyph->fgl_height;
        sprt->r0 = u8FadeR;
        sprt->g0 = u8FadeG;
        sprt->b0 = u8FadeB;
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
    iTxtDrawX = x >> 16;
    iTxtDrawY = y >> 16;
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
    TXT_FormatString(buf, txt, (uint *)args);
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
    int textWidth;
    uint ch;

    textWidth = 0;
    for (; *text != '\0'; text++) {
        ch = (uint)*text;
        if (pLoadedFontType->firstChar <= ch) {
            if (ch <= pLoadedFontType->lastChar) {
                /* +0x28 = fnt_glyphs[0] width (glyph table at 0x24, 8 bytes per character) */
                textWidth = textWidth +
                            (int)*(short *)((int)pLoadedFontType->data + (ch - pLoadedFontType->firstChar) * 8 + 40) +
                            pLoadedFontType->charXAdjust;
            }
        }
    }
    return textWidth << 16;
}
