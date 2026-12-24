#include "gex.h"

#define HALF_WIDTH GEX_POS(SCREEN_WIDTH / 2)
#define HALF_HEIGHT GEX_POS(SCREEN_HEIGHT / 2)

/* 0x440850
   Transition between levels: TV static, closing bars and a spinning Gex, loading the next level meanwhile.
   Game over when no lives are left */
void M1_LevelTransition(void)
{
    if (nLives == 0) {
        iCurrentLevel = LV_GAME_OVER;
        M1_EndOfLevel();
        M1_BeginLoadingLevel();
        while (M1_LevelLoadStep(pLevData) == 0) {
            WIN_GetVblankCount();
            GFX_InitStaticNoise();
            GFX_DrawBackground(0);
            GFX_PresentFrame(1);
            GFX_RenderFrame(1);
        }
        return;
    }
    /* Load the next level behind the effect; the load steps run between its parts */
    M1_EndOfLevel();
    M1_BeginLoadingLevel();
    M1_LevelLoadStep(pLevData);
    M1_TransitionWipe();
    M1_LevelLoadStep(pLevData);
    M1_TransitionGexAnim();
    M1_LevelLoadStep(pLevData);
    PAL_StartFade(6, FADE_TO_BLACK);
    PAL_WaitForFade();
    GFX_DrawBackground(1);
}

/* 0x440930
   Dark bars close in from top and bottom over TV static; tongue skips it */
void M1_TransitionWipe(void)
{
    int y;

    y = GEX_POS(1);
    do {
        WIN_GetVblankCount();
        GFX_InitStaticNoise();
        GFX_DrawBackground(0);
        GXINP_ReadPads();
        DrawARect(cWipeCel0, 0, 0, HALF_WIDTH, y, uWipeColour, PIXC_NORMAL);
        DrawARect(cWipeCel1, HALF_WIDTH, 0, HALF_WIDTH, y, uWipeColour, PIXC_NORMAL);
        DrawARect(cWipeCel2, 0, GEX_POS(SCREEN_HEIGHT) - y, HALF_WIDTH, y + GEX_POS(1), uWipeColour, PIXC_NORMAL);
        DrawARect(cWipeCel3, HALF_WIDTH, GEX_POS(SCREEN_HEIGHT) - y, HALF_WIDTH, y + GEX_POS(1), uWipeColour,
                  PIXC_NORMAL);
        /* Bars close in on the middle, easing out */
        y += (HALF_HEIGHT - y) / iWipeEase;
        if (y >= HALF_HEIGHT - GEX_POS(1)) {
            return;
        }
        GFX_PresentFrame(1);
        GFX_RenderFrame(1);
    } while (abPadHeld.tongue == 0);
}

/* 0x440A30
   The picture shrinks to a line, then Gex spins towards the screen; jump skips it */
void M1_TransitionGexAnim(void)
{
    int frames;
    int lineY;
    int barW;
    int zoom;
    GXObject gex;
    bool done;
    bool zoomPhase;

    lineY = HALF_HEIGHT - GEX_POS(1);
    zoom = iGexZoomStart;
    barW = GEX_POS(1);
    frames = 0;
    /* Gex is only a local object here, cleared first */
    zoomPhase = false;
    memset(&gex, 0, sizeof(gex));
    gex.gob_xScale = 1;
    gex.gob_yScale = 1;
    gex.gob_xpos = SCREEN_MIDDLE_X;
    gex.gob_objectLoadData = pPlayerObjectLoadData;
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    i16CamHalfDX = 0;
    iCameraYFloored = 0;
    i16CamHalfDY = 0;
    gex.gob_ypos = SCREEN_MIDDLE_Y;
    gex.gob_angle = GEX_ANGLE(315);
    /* Start in the middle of the screen */
    gex.gob_currentFrameGroup = GXA_FLIES_AT_SCREEN;
    do {
        done = false;
        frames++;
        WIN_GetVblankCount();
        GXINP_ReadPads();
        if (!zoomPhase) {
            GFX_InitStaticNoise();
        }
        GFX_DrawBackground(0);
        /* Everything black, except a line in the middle */
        DrawARect(cShrinkCel0, 0, 0, HALF_WIDTH, lineY, uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel1, HALF_WIDTH, 0, HALF_WIDTH, lineY, uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel2, 0, HALF_HEIGHT, HALF_WIDTH, HALF_HEIGHT, uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel3, HALF_WIDTH, HALF_HEIGHT, HALF_WIDTH, HALF_HEIGHT, uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel4, 0, lineY, barW, GEX_POS(1), uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel5, GEX_POS(SCREEN_WIDTH + 1) - barW, lineY, barW, GEX_POS(1), uShrinkColour, PIXC_NORMAL);
        if (zoomPhase) {
            GOB_DisplayObjectScaleAndRotate(&gex);
            /* Phase 2: Gex spins and gets bigger */
            gex.gob_xScale = iGexZoomScale / zoom;
            gex.gob_angle = GEX_ANGLE_WRAP(gex.gob_angle + iGexSpinSpeed);
            if (zoom <= iGexZoomEnd || frames > 72) {
                frames = 0;
                done = true;
            }
            zoom -= iGexZoomStep;
            gex.gob_yScale = gex.gob_xScale;
        }
        else {
            /* Phase 1: the line gets shorter from both sides, like an old TV */
            barW += (HALF_WIDTH - barW) / iShrinkEase;
            if (barW >= HALF_WIDTH - GEX_POS(1) || frames > 70) {
                zoomPhase = true;
                frames = 0;
            }
        }
        GFX_PresentFrame(1);
        GFX_RenderFrame(1);
    } while (!done && abPadHeld.jump == 0);
}
