#include "gex.h"

/* 0x43EED0
   Makes a new 64 x 32 noise picture (TV static) and sets it as background */
void GFX_InitStaticNoise(void)
{
    int n;

    for (n = 0; n < 512; n++) {
        oStaticNoise.pixels[n] = (ushort)uStaticNoiseSeed;
        uStaticNoiseSeed = (int)(uStaticNoiseSeed * 125) % 0x2aaaab;
    }
    bStaticNoise = 1;
    oStaticNoise.image.cdu_image.cdi_cacheSlot = -1;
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
    SetDefDispEnv(aDispEnv, 0, 0, 320, 240);
    SetDefDispEnv(aDispEnv + 1, 0, 240, 320, 240);
    SetDefDrawEnv(aDrawEnv, 0, 240, 320, 240);
    SetDefDrawEnv(aDrawEnv + 1, 0, 0, 320, 240);
    aDrawEnv[1].dfe = 1;
    aDrawEnv[0].dfe = 1;
    aDrawEnv[1].isbg = 1;
    aDrawEnv[0].isbg = 1;
    aDrawEnv[1].dtd = 0;
    aDrawEnv[0].dtd = 0;
    iDisplayBuffer = 0;
}

/* 0x43F000
   Clears both frame buffers and opens the graphics
   [OFFICIAL_STRING] evidence: function prints its own name in the PC build */
void GFX_OpenGraphics(void)
{
    ClearImage(&aDispEnv[0].disp, '\0', '\0', '\0');
    ClearImage(&aDispEnv[1].disp, '\0', '\0', '\0');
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
    bNoBackground = 1;
}

/* 0x43F080
   Background of the frame: a plain colour (clear colour) or, after GFX_InitStaticNoise, TV static */
void GFX_DrawBackground(uint rgb555)
{
    DrawCacheSlot *slot;
    SPRT *sprt;
    DR_MODE *mode;
    ushort clut;
    int x;
    int y;

    if (rgb555 != uBackgroundRgb) {
        /* Plain colour: only the clear colour of both draw environments */
        aDrawEnv[0].r0 = aDrawEnv[1].r0 = (rgb555 >> 7) & 0xf8;
        aDrawEnv[0].g0 = aDrawEnv[1].g0 = (rgb555 >> 2) & 0xf8;
        aDrawEnv[0].b0 = aDrawEnv[1].b0 = (uchar)(rgb555 << 3);
        uBackgroundRgb = rgb555;
        bStaticNoise = 0;
    }
    else if (bStaticNoise != 0) {
        /* TV static: one 64 x 32 noise picture repeated over 320 x 240 */
        slot = DRAW_CacheImage(&oStaticNoise.image);
        clut = DRAW_CacheClut(pStaticNoisePlut);
        mode = DRAW_AllocPrim(6);
        SetDrawMode(mode, 0, 1, ((slot->dcs_x >> 6) & 0xf) | ((slot->dcs_y >> 4) & 0x10) | 0x20);
        mode[1] = mode[0];
        DRAW_LinkPrims(&mode[0].tag, &mode[1].tag);
        for (x = 0; x < 320; x += 64) {
            for (y = 0; y < 240; y += 32) {
                sprt = DRAW_AllocPrim(10);
                sprt->code = PRIM_SPRT;
                sprt->x0 = x;
                sprt->y0 = y;
                sprt->w = 64;
                sprt->h = 32;
                sprt->u0 = (uchar)(slot->dcs_x * 4);
                sprt->v0 = (uchar)slot->dcs_y;
                sprt->clut = clut;
                sprt->r0 = u8FadeR;
                sprt->g0 = u8FadeG;
                sprt->b0 = u8FadeB;
                sprt[1] = sprt[0];
                DRAW_LinkPrims(&sprt[0].tag, &sprt[1].tag);
            }
        }
    }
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
    bFramePresented = 1;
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
