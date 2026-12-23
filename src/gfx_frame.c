#include "gex.h"

/* 0x43EED0
   Makes a new 64 x 32 noise picture (TV static) and sets it as background */
void GFX_InitStaticNoise(void)
{
    ushort *p;
    int n;

    n = 0x200;
    p = auStaticNoisePixels;
    do {
        *p = (ushort)uStaticNoiseSeed;
        uStaticNoiseSeed = (int)(uStaticNoiseSeed * 0x7d) % 0x2aaaab;
        n--;
        p++;
    } while (n != 0);
    bStaticNoise = '\x01';
    uiStaticNoise.cdu_image.cdi_cacheSlot = -1;
    pStaticNoisePlut = apStaticPalettes[iStaticPalette] + 2;
}

/* 0x43EF30
   Sets up the two display and drawing environments (double buffer of the PS1)
   [OFFICIAL_STRING] evidence: function prints its own name in the PC build */
void GFX_Init(void)
{
    DEBUG_Printf("GFX_Init()\n");
    ResetGraph();
    SetGraphDebug();
    SetDefDispEnv(aDispEnv,0,0,0x140,0xf0);
    SetDefDispEnv(aDispEnv + 1,0,0xf0,0x140,0xf0);
    SetDefDrawEnv(aDrawEnv,0,0xf0,0x140,0xf0);
    SetDefDrawEnv(aDrawEnv + 1,0,0,0x140,0xf0);
    aDrawEnv[1].dfe = '\x01';
    aDrawEnv[0].dfe = '\x01';
    aDrawEnv[1].isbg = '\x01';
    aDrawEnv[0].isbg = '\x01';
    aDrawEnv[1].dtd = '\0';
    aDrawEnv[0].dtd = '\0';
    iDisplayBuffer = 0;
}

/* 0x43F000
   Clears both frame buffers and opens the graphics
   [OFFICIAL_STRING] evidence: function prints its own name in the PC build */
void GFX_OpenGraphics(void)
{
    ClearImage(&aDispEnv[0].disp,'\0','\0','\0');
    ClearImage(&aDispEnv[1].disp,'\0','\0','\0');
    DrawSync(0);
    GFX_SetGfxOpen(true);
    DEBUG_Printf("GFX_OpenGraphics\n");
}

/* 0x43F050
   Closes the graphics
   [OFFICIAL_STRING] evidence: function prints its own name in the PC build */
void GFX_CloseGraphics(void)
{
    GFX_SetGfxOpen(false);
    DEBUG_Printf("GFX_CloseGraphics\n");
}

/* 0x43F070
   Sets bNoBackground, which nothing reads */
void GFX_SetNoBackground(void)
{
    bNoBackground = '\x01';
}

/* 0x43F080
   Background of the frame: a plain colour (clear colour) or, after GFX_InitStaticNoise, TV static */
void GFX_DrawBackground(uint rgb555)
{
    ushort clut;
    DrawCacheSlot *slot;
    int x;
    int n;
    int y;
    SPRT *sprite;
    DR_MODE *mode;
    uint *src;
    uint *dst;
    DR_MODE *modeB;
    uint vramXY;

    if (rgb555 == uBackgroundRgb) {
        if (bStaticNoise != '\0') {
            /* TV static: one 64 x 32 noise picture repeated over 320 x 240 */
            slot = DRAW_CacheImage(&uiStaticNoise);
            clut = DRAW_CacheClut(pStaticNoisePlut);
            if (pPrimBufEnd < pPrimBufCursor + 6) {
                mode = (DR_MODE *)pPrimBufStart;
                pPrimBufCursor = pPrimBufStart + 6;
            }
            else {
                mode = (DR_MODE *)pPrimBufCursor;
                pPrimBufCursor += 6;
            }
            WORD_AT(vramXY, 0) = slot->dcs_x;
            WORD_AT(vramXY, 2) = slot->dcs_y;
            SetDrawMode(mode,0,1,(int)(vramXY & 0x3c0 | 0x800) >> 6 | (vramXY & 0x1000000) >> 0x14);
            *pCelListTailA = (uint)mode;
            modeB = mode + 1;
            pCelListTailA = &mode->tag;
            modeB->tag = mode->tag;
            mode[1].code[0] = mode->code[0];
            mode[1].code[1] = mode->code[1];
            *pCelListTailB = (uint)modeB;
            x = 0;
            pCelListTailB = &modeB->tag;
            do {
                y = 0;
                do {
                    if (pPrimBufEnd < pPrimBufCursor + 10) {
                        sprite = (SPRT *)pPrimBufStart;
                        pPrimBufCursor = pPrimBufStart + 10;
                    }
                    else {
                        sprite = (SPRT *)pPrimBufCursor;
                        pPrimBufCursor += 10;
                    }
                    sprite->code = 'd';
                    sprite->x0 = (short)x;
                    sprite->y0 = (short)y;
                    y += 0x20;
                    sprite->w = 0x40;
                    sprite->h = 0x20;
                    sprite->u0 = (char)slot->dcs_x << 2;
                    sprite->v0 = (uchar)slot->dcs_y;
                    sprite->clut = clut;
                    sprite->r0 = u8FadeR;
                    sprite->g0 = u8FadeG;
                    sprite->b0 = u8FadeB;
                    *pCelListTailA = (uint)sprite;
                    n = 5;
                    src = &sprite->tag;
                    dst = &sprite[1].tag;
                    pCelListTailA = &sprite->tag;
                    for (; n != 0; n--) {
                        *dst = *src;
                        src++;
                        dst++;
                    }
                    pBgCelTailB = &sprite[1].tag;
                    *pCelListTailB = (uint)(sprite + 1);
                    pCelListTailB = pBgCelTailB;
                } while (y < 0xf0);
                x += 0x40;
            } while (x < 0x140);
            pBgCelTailA = pCelListTailA;
            return;
        }
        if (rgb555 == uBackgroundRgb) {
            pBgCelTailA = pCelListTailA;
            pBgCelTailB = pCelListTailB;
            return;
        }
    }
    aDrawEnv[1].r0 = (byte)(rgb555 >> 7) & 0xf8;
    aDrawEnv[1].b0 = (char)rgb555 << 3;
    aDrawEnv[1].g0 = (byte)(rgb555 >> 2) & 0xf8;
    aDrawEnv[0].b0 = aDrawEnv[1].b0;
    aDrawEnv[0].g0 = aDrawEnv[1].g0;
    aDrawEnv[0].r0 = aDrawEnv[1].r0;
    uBackgroundRgb = rgb555;
    /* Plain colour: only the clear colour of both draw environments */
    bStaticNoise = '\0';
    pBgCelTailA = pCelListTailA;
    pBgCelTailB = pCelListTailB;
}

/* 0x43F290
   Shows one buffer and draws into the other. PutDispEnv puts the picture into the window */
void GFX_FlipBuffers(void)
{
    iDisplayBuffer ^= 1;
    PutDispEnv(aDispEnv + iDisplayBuffer);
    PutDrawEnv(aDrawEnv + iDisplayBuffer);
}

/* 0x43F2D0
   Shows the last frame (bFlip) and allows GFX_RenderFrame to draw the next one */
void GFX_PresentFrame(int bFlip)
{
    if (bFlip != 0) {
        GFX_FlipBuffers();
    }
    bFramePresented = '\x01';
}

/* 0x43F2F0
   Once until reset (GFX_ClearFrame): GFX_DrawBanner and present it */
void GFX_ShowBannerOnce(void)
{
    if (bBannerShown == 0) {
        GFX_DrawBanner();
        GFX_BlitToWindow();
        bBannerShown = 1;
    }
}
