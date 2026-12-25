#include "gex.h"

#define HALF_WIDTH GEX_POS(SCREEN_WIDTH / 2)
#define HALF_HEIGHT GEX_POS(SCREEN_HEIGHT / 2)
/* Each picture brings the cels closer to the middle: about 0.9 */
#define PULL_FACTOR 59000
/* 1/65 of the normal size, 16.16 */
#define CEL_TOO_SMALL 1000

/* Start of a picture of the transition: TV static. Returns the time */
static uint M1_BeginTransitionFrame(void)
{
    uint startVblank;

    startVblank = WIN_GetVblanks();
    PAL_UpdateFade();
    GFX_InitStaticNoise();
    GFX_DrawBackground(0);
    GXINP_ReadPads();
    return startVblank;
}

static void M1_EndTransitionFrame(uint startVblank)
{
    CEL_DrawCels();
    GFX_PresentFrame();
    WIN_WaitUntilVblank(startVblank + VBLANKS_PER_TICK);
}

/* Makes a part of the size of a cel smaller by a step. At 0 it moves up and down by one step */
static int GFX_ShrinkSide(int side, int step)
{
    return side > 0 ? side - step : side + step;
}

/* Turns a cel around the middle of the screen, pulls it there and makes it smaller. Returns how big it still is */
static int GFX_PullCelToMiddle(GexCel *cel)
{
    int dx;
    int dy;
    int angle;
    int sine;
    int cosine;

    dx = GEX_POS_PIXEL(cel->x - SCREEN_MIDDLE_X);
    dy = GEX_POS_PIXEL(cel->y - SCREEN_MIDDLE_Y);
    /* Cels in the middle turn faster than those at the edges */
    angle = abs(SCREEN_HEIGHT / 2 - dy) * abs(SCREEN_WIDTH / 2 - dx) / 1024;
    sine = UTL_Sin(angle);
    cosine = UTL_Cos(angle);
    cel->x = FIXED_INT(cosine * dx - sine * dy) * PULL_FACTOR + SCREEN_MIDDLE_X;
    cel->y = FIXED_INT(sine * dx + cosine * dy) * PULL_FACTOR + SCREEN_MIDDLE_Y;
    cel->hdx = GFX_ShrinkSide(cel->hdx, CEL_ONE / 16);
    cel->hdy = GFX_ShrinkSide(cel->hdy, CEL_ONE / 16);
    cel->vdx = GFX_ShrinkSide(cel->vdx, FIXED(1) / 16);
    cel->vdy = GFX_ShrinkSide(cel->vdy, FIXED(1) / 16);
    return max(max(cel->hdx, cel->hdy) / 16, max(cel->vdx, cel->vdy));
}

/* 0x12C44
   The last picture of the level swirls into the middle of the screen. Tongue skips it. With run held at the start the tiles
   go one after the other, with jump held first those in the middle */
void GFX_TilesFlyApart(void)
{
    GexCel *cel;
    uint startVblank;
    int nFrames;
    int nMovingCels;
    int nQuarters;
    int radius;
    int size;
    int dx;
    int dy;
    bool bMoving;

    /* The first picture stands still, unless tail is held */
    bMoving = abPadHeld.tail != 0;
    nFrames = 0;
    nQuarters = 0;
    nMovingCels = abPadHeld.run == 0 ? 10000 : 1;
    radius = abPadHeld.jump == 0 ? GEX_POS(1000) : 1;
    do {
        startVblank = M1_BeginTransitionFrame();
        /* One more every 4 frames */
        nQuarters++;
        if (nQuarters > 4) {
            nQuarters = 1;
            nMovingCels++;
        }
        size = 0;
        pNextCel = pCelsForPause;
        for (cel = aCels; bMoving && cel < pNextCel && cel - aCels <= nMovingCels; cel++) {
            dx = abs(GEX_POS_PIXEL(cel->x - SCREEN_MIDDLE_X));
            dy = abs(GEX_POS_PIXEL(cel->y - SCREEN_MIDDLE_Y));
            if ((cel->flags & CEL_SKIP) == 0 && dx < GEX_POS_PIXEL(radius) && dy < GEX_POS_PIXEL(radius)) {
                size = max(size, GFX_PullCelToMiddle(cel));
            }
        }
        radius += GEX_POS(1) / 8;
        if (bMoving) {
            nFrames++;
            if (size < CEL_TOO_SMALL || nFrames == 70) {
                break;
            }
        }
        bMoving = true;
        M1_EndTransitionFrame(startVblank);
    } while (abPadHeld.tongue == 0);
    pNextCel = aCels;
}

/* 0x440850
   Transition between levels: TV static, closing bars and a spinning Gex, loading the next level meanwhile.
   Game over when no lives are left */
void M1_LevelTransition(void)
{
    uint startVblank;

    if (nLives == 0) {
        iCurrentLevel = LV_GAME_OVER;
        M1_EndOfLevel();
        M1_BeginLoadingLevel();
        while (M1_LevelLoadStep(pLevData) == 0) {
            startVblank = M1_BeginTransitionFrame();
            M1_EndTransitionFrame(startVblank);
        }
        return;
    }
    M1_EndOfLevel();
    M1_BeginLoadingLevel();
    M1_TransitionWipe();
    M1_TransitionGexAnim();
    GFX_FadeToBlack(6);
    GFX_DrawBackground(1);
}

/* 0x440930
   Dark bars close in from top and bottom over TV static; tongue skips it */
void M1_TransitionWipe(void)
{
    uint startVblank;
    int height;

    height = GEX_POS(1);
    do {
        startVblank = M1_BeginTransitionFrame();
        DrawARect(0, 0, HALF_WIDTH, height, uWipeColour, PIXC_NORMAL);
        DrawARect(HALF_WIDTH, 0, HALF_WIDTH, height, uWipeColour, PIXC_NORMAL);
        DrawARect(0, GEX_POS(SCREEN_HEIGHT) - height, HALF_WIDTH, height, uWipeColour, PIXC_NORMAL);
        DrawARect(HALF_WIDTH, GEX_POS(SCREEN_HEIGHT) - height, HALF_WIDTH, height, uWipeColour, PIXC_NORMAL);
        /* Bars close in on the middle, easing out */
        height += (HALF_HEIGHT - height) / iWipeEase;
        if (height >= HALF_HEIGHT - GEX_POS(1)) {
            pNextCel = aCels;
            return;
        }
        M1_EndTransitionFrame(startVblank);
    } while (abPadHeld.tongue == 0);
}

/* 0x440A30
   The picture shrinks to a line, then Gex spins towards the screen; tongue skips it */
void M1_TransitionGexAnim(void)
{
    GXObject gex;
    uint startVblank;
    int nFrames;
    int lineY;
    int barW;
    int zoom;
    bool bDone;
    bool bZoomPhase;

    lineY = HALF_HEIGHT - GEX_POS(1);
    zoom = iGexZoomStart;
    barW = GEX_POS(1);
    nFrames = 0;
    bDone = false;
    bZoomPhase = false;
    /* Gex is only a local object here, in the middle of the screen */
    memset(&gex, 0, sizeof(gex));
    gex.gob_xpos = SCREEN_MIDDLE_X;
    gex.gob_ypos = SCREEN_MIDDLE_Y;
    gex.gob_angle = GEX_ANGLE(315);
    gex.gob_xScale = 1;
    gex.gob_yScale = 1;
    gex.gob_objectLoadData = pPlayerObjectLoadData;
    gex.gob_currentFrameGroup = GXA_FLIES_AT_SCREEN;
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    iCameraYFloored = 0;
    do {
        nFrames++;
        startVblank = M1_BeginTransitionFrame();
        /* Everything black, except a line in the middle */
        DrawARect(0, 0, HALF_WIDTH, lineY, uShrinkColour, PIXC_NORMAL);
        DrawARect(HALF_WIDTH, 0, HALF_WIDTH, lineY, uShrinkColour, PIXC_NORMAL);
        DrawARect(0, HALF_HEIGHT, HALF_WIDTH, HALF_HEIGHT, uShrinkColour, PIXC_NORMAL);
        DrawARect(HALF_WIDTH, HALF_HEIGHT, HALF_WIDTH, HALF_HEIGHT, uShrinkColour, PIXC_NORMAL);
        DrawARect(0, lineY, barW, GEX_POS(1), uShrinkColour, PIXC_NORMAL);
        DrawARect(GEX_POS(SCREEN_WIDTH) - barW, lineY, barW, GEX_POS(1), uShrinkColour, PIXC_NORMAL);
        if (bZoomPhase) {
            GOB_DisplayObjectScaleAndRotate(&gex);
            /* Phase 2: Gex spins and gets bigger */
            gex.gob_angle = GEX_ANGLE_WRAP(gex.gob_angle + iGexSpinSpeed);
            gex.gob_xScale = iGexZoomScale / zoom;
            gex.gob_yScale = gex.gob_xScale;
            bDone = zoom <= iGexZoomEnd || nFrames > 72;
            zoom -= iGexZoomStep;
        }
        else {
            /* Phase 1: the line gets shorter from both sides, like an old TV */
            barW += (HALF_WIDTH - barW) / iShrinkEase;
            if (barW >= HALF_WIDTH - GEX_POS(1) || nFrames > 70) {
                bZoomPhase = true;
                nFrames = 0;
            }
        }
        M1_EndTransitionFrame(startVblank);
    } while (!bDone && abPadHeld.tongue == 0);
}
