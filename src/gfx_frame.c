#include "gex.h"

/* 0x43EED0
   Makes a new noise picture (TV static) and sets it as background */
void GFX_InitStaticNoise(void)
{
    int n;

    for (n = 0; n < (int)COUNT_OF(auStaticNoisePixels); n++) {
        auStaticNoisePixels[n] = (ushort)uStaticNoiseSeed;
        uStaticNoiseSeed = (int)(uStaticNoiseSeed * 125) % 0x2aaaab;
    }
    bStaticNoise = 1;
    oStaticNoise.cdu_image.cdi_cacheSlot = NOT_CACHED;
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
    /* The two pictures are one below the other in VRAM: one is shown while the other is drawn */
    SetDefDispEnv(&aDispEnv[0], 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    SetDefDispEnv(&aDispEnv[1], 0, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT);
    SetDefDrawEnv(&aDrawEnv[0], 0, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT);
    SetDefDrawEnv(&aDrawEnv[1], 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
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
    ClearImage(&aDispEnv[0].disp, 0, 0, 0);
    ClearImage(&aDispEnv[1].disp, 0, 0, 0);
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
        aDrawEnv[0].r0 = aDrawEnv[1].r0 = RECT_COLOUR_R(rgb555);
        aDrawEnv[0].g0 = aDrawEnv[1].g0 = RECT_COLOUR_G(rgb555);
        aDrawEnv[0].b0 = aDrawEnv[1].b0 = RECT_COLOUR_B(rgb555);
        uBackgroundRgb = rgb555;
        bStaticNoise = 0;
    }
    else if (bStaticNoise != 0) {
        /* TV static: one small noise picture repeated over the screen */
        slot = DRAW_CacheImage(&oStaticNoise);
        clut = DRAW_CacheClut(pStaticNoisePlut);
        mode = DRAW_AllocPrim(2 * sizeof(DR_MODE));
        SetDrawMode(mode, 0, 1, TPAGE(slot->dcs_x, slot->dcs_y, TEX_4BIT) | TPAGE_ADD);
        mode[1] = mode[0];
        DRAW_LinkPrims(&mode[0].tag, &mode[1].tag);
        for (x = 0; x < SCREEN_WIDTH; x += NOISE_WIDTH) {
            for (y = 0; y < SCREEN_HEIGHT; y += NOISE_HEIGHT) {
                sprt = DRAW_AllocPrim(2 * sizeof(SPRT));
                sprt->tag.code = PRIM_SPRT;
                sprt->x0 = x;
                sprt->y0 = y;
                sprt->w = NOISE_WIDTH;
                sprt->h = NOISE_HEIGHT;
                sprt->u0 = DRAW_TexelColumn(slot->dcs_x, TEX_4BIT);
                sprt->v0 = (uchar)slot->dcs_y;
                sprt->clut = clut;
                sprt->tag.r0 = u8FadeR;
                sprt->tag.g0 = u8FadeG;
                sprt->tag.b0 = u8FadeB;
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
    PutDispEnv(&aDispEnv[iDisplayBuffer]);
    PutDrawEnv(&aDrawEnv[iDisplayBuffer]);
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

/* Copies a picture to the frame. The colour of its first pixel is transparent */
static void GFX_CopyKeyedImage(ushort *dest, ushort *image, int width, int height)
{
    int x;
    int y;
    ushort pixel;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            pixel = image[y * width + x];
            if (pixel != image[0]) {
                dest[y * VRAM_WIDTH + x] = pixel;
            }
        }
    }
}

/* 0x4053A0
   Pause picture: saves the frame, darkens the copy and puts the big PAUSED picture in its middle */
void GFX_DrawPauseOverlay(void)
{
    int x;
    int y;
    ushort *line;

    for (y = 0; y < SCREEN_HEIGHT; y++) {
        memcpy(SAVED_FRAME_LINE(y), FRAME_LINE(y), SCREEN_WIDTH * sizeof(ushort));
    }
    for (y = 0; y < SCREEN_HEIGHT; y++) {
        line = SAVED_FRAME_LINE(y);
        for (x = 0; x < SCREEN_WIDTH; x++) {
            line[x] = RGB555_HALF(line[x]);
        }
    }
    GFX_CopyKeyedImage(SAVED_FRAME_LINE((SCREEN_HEIGHT - PAUSED_IMAGE_HEIGHT) / 2) +
                           (SCREEN_WIDTH - PAUSED_IMAGE_WIDTH) / 2,
                       aPausedImage, PAUSED_IMAGE_WIDTH, PAUSED_IMAGE_HEIGHT);
}

/* 0x405450
   Black screen with the "loading" picture in the middle */
void GFX_DrawBanner(void)
{
    GFX_FillFrameBlack();
    GFX_CopyKeyedImage(FRAME_LINE((SCREEN_HEIGHT - BANNER_IMAGE_HEIGHT) / 2) + (SCREEN_WIDTH - BANNER_IMAGE_WIDTH) / 2,
                       aBannerImage, BANNER_IMAGE_WIDTH, BANNER_IMAGE_HEIGHT);
}

/* 0x406C00
   Clears the frame, but not in the tick in which the game is paused */
void GFX_ClearFrameBuffer(void)
{
    if (iPaused != PAUSE_REQUESTED) {
        GFX_FillFrameBlack();
    }
}

/* 0x406C30
   Shows the frame and clears it. When paused the saved frame is copied first */
void GFX_BlitToWindow(void)
{
    int y;

    if (iPaused == PAUSE_ACTIVE) {
        /* Take the saved darkened picture again */
        for (y = 0; y < SCREEN_HEIGHT; y++) {
            memcpy(FRAME_LINE(y), SAVED_FRAME_LINE(y), SCREEN_WIDTH * sizeof(ushort));
        }
    }
    if (bTrace == 0) {
        VID_Show(FRAME_LINE(PICTURE_TOP), SCREEN_WIDTH, PICTURE_HEIGHT, VRAM_WIDTH);
    }
    GFX_ClearFrameBuffer();
}
