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

    font->firstChar = 0x20;
    font->lastChar = 0x7f;
    font->charXAdjust = -1;
    fontData = CDIO_LoadLevToMem(dir,fileNo);
    font->data = fontData;
    font->plut = (fontData->fnt_plut).plt_colors;
    if (pLoadedFontType == NULL) {
        pLoadedFontType = font;
    }
    rect.x = 0x3f0;
    rect.y = 0x180;
    /* Upload the font image to VRAM */
    rect.width = fontData->fnt_width >> 2;
    rect.height = fontData->fnt_height;
    GFX_CopyBlockToVram(&rect,fontData->fnt_pixels);
    u8FontU = (char)rect.x << 2;
    u8FontV = (uchar)rect.y;
    u16FontTPage = (short)((rect.x & 0x3c0U) >> 2 | rect.y & 0x100U) >> 4;
    DRAW_ClearOverlappingSlots(&rect,1);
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
    ushort clut;
    int nWords;
    int signDy;
    int signDx;
    uint ch;
    SPRT *sprt;
    SPRT *sprtB;
    int deltaY;
    int deltaX;
    DR_MODE *mode;
    DR_MODE *modeB;
    uint *src;
    uint *dst;
    FontGlyph *glyph;
    short halfDx;
    short halfDy;
    char nextCh;

    /* Room for two DR_MODEs (list A and B); wrap at the buffer end */
    if (pPrimBufEnd < pPrimBufCursor + 6) {
        mode = (DR_MODE *)pPrimBufStart;
        pPrimBufCursor = pPrimBufStart + 6;
    }
    else {
        mode = (DR_MODE *)pPrimBufCursor;
        pPrimBufCursor += 6;
    }
    /* Select the font palette and texture page */
    clut = DRAW_CacheClut(pLoadedFontType->plut);
    SetDrawMode(mode,0,1,(uint)u16FontTPage);
    u16LastTPage = u16FontTPage;
    /* Same DR_MODE goes into both cel lists */
    *pCelListTailA = (uint)mode;
    modeB = mode + 1;
    pCelListTailA = &mode->tag;
    modeB->tag = mode->tag;
    mode[1].code[0] = mode->code[0];
    mode[1].code[1] = mode->code[1];
    *pCelListTailB = (uint)modeB;
    /* List B is the in-between frame: shift the text by half of the object and camera movement */
    if ((pGobToDrawPrint == NULL) || (pGobToDrawPrint->gob_lastShown - uTimer != -1)) {
        halfDy = 0;
        halfDx = 0;
    }
    else {
        deltaX = pGobToDrawPrint->gob_xpos - pGobToDrawPrint->gob_last_x;
        if (deltaX < 0) {
            deltaX += 0x10000;
        }
        halfDx = (short)(deltaX >> 0x11) - i16CamHalfDX;
        deltaY = pGobToDrawPrint->gob_ypos - pGobToDrawPrint->gob_last_y;
        if (deltaY < 0) {
            deltaY += 0x10000;
        }
        halfDy = (short)(deltaY >> 0x11) - i16CamHalfDY;
        signDy = (int)halfDy >> 0x1f;
        signDx = (int)halfDx >> 0x1f;
        /* Moved more than 100 px in total: a jump, do not interpolate */
        if (100 < (((halfDy ^ signDy) - signDy) - signDx) + (halfDx ^ signDx)) {
            halfDx = 0;
            halfDy = 0;
        }
    }
    nextCh = *str;
    pCelListTailB = &modeB->tag;
    sprt = (SPRT *)pPrimBufCursor;
    while (nextCh != '\0') {
        ch = (uint)*str;
        str++;
        /* a-z -> A-Z: the a-z glyphs in the font are never drawn */
        if ((0x60 < (int)ch) && ((int)ch < 0x7b)) {
            ch -= 0x20;
        }
        pPrimBufCursor = &sprt->tag;
        if ((pLoadedFontType->firstChar <= ch) && (ch <= pLoadedFontType->lastChar)) {
            /* glyph = &data->fnt_glyphs[ch - firstChar] */
            glyph = (FontGlyph *) ((int)pLoadedFontType->data + (ch - pLoadedFontType->firstChar) * 8 + 0x24);
            /* Room for two SPRTs (list A and B); wrap at the buffer end */
            pPrimBufCursor = &sprt[2].tag;
            if (pPrimBufEnd < pPrimBufCursor) {
                pPrimBufCursor = (uint *)((int)pPrimBufStart + 0x28);
                sprt = (SPRT *)pPrimBufStart;
            }
            /* Code 0x64 ('d') = SPRT, textured rectangle */
            sprt->code = 'd';
            sprt->x0 = (short)iTxtDrawX;
            sprt->y0 = (short)iTxtDrawY;
            sprt->w = glyph->fgl_width;
            sprt->h = glyph->fgl_height;
            sprt->r0 = u8FadeR;
            sprt->g0 = u8FadeG;
            sprt->b0 = u8FadeB;
            sprt->u0 = (char)glyph->fgl_u + u8FontU;
            sprt->v0 = (char)glyph->fgl_v + u8FontV;
            sprt->clut = clut;
            *pCelListTailA = (uint)sprt;
            /* Copy the SPRT (5 words) for list B */
            sprtB = sprt + 1;
            nWords = 5;
            src = &sprt->tag;
            dst = &sprtB->tag;
            pCelListTailA = &sprt->tag;
            for (; nWords != 0; nWords--) {
                *dst = *src;
                src++;
                dst++;
            }
            sprt[1].x0 = sprt[1].x0 - halfDx;
            sprt[1].y0 = sprt[1].y0 - halfDy;
            *pCelListTailB = (uint)sprtB;
            /* Move the pen; charXAdjust is -1, so letters overlap by 1 px */
            iTxtDrawX = iTxtDrawX + pLoadedFontType->charXAdjust + (int)glyph->fgl_width;
            pCelListTailB = &sprtB->tag;
        }
        sprt = (SPRT *)pPrimBufCursor;
        nextCh = *str;
    }
    pPrimBufCursor = &sprt->tag;
}

/* 0x43FA70
   Draws a text at a position in 16.16 pixels
   [OFFICIAL_ALPHA] name verified against alpha 0x504c0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x504C0
   3DO retail (LaunchMe) address: 0x6EA28 */
void TXT_DrawPrintP(int x, int y, char *txt)
{
    iTxtDrawX = x >> 0x10;
    iTxtDrawY = y >> 0x10;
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
    char buf [100];
    va_start(args, txt);
        TXT_FormatString(buf,txt,(uint *)args);
        va_end(args);
    TXT_DrawPrintP(x,y,buf);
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
    if (*text != '\0') {
        do {
            ch = (uint)*text;
            text++;
            if (pLoadedFontType->firstChar <= ch) {
                if (ch <= pLoadedFontType->lastChar) {
                    /* +0x28 = fnt_glyphs[0] width (glyph table at 0x24, 8 bytes per character) */
                    textWidth = textWidth + (int)*(short *)((int)pLoadedFontType->data + (ch - pLoadedFontType->firstChar) * 8 + 0x28) + pLoadedFontType->charXAdjust;
                }
            }
        } while (*text != '\0');
    }
    return textWidth << 0x10;
}
