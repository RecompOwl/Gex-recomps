#include "gex.h"

/* 0x440850
   Transition between levels: TV static, closing bars and a spinning Gex, loading the next level meanwhile.
   Game over when no lives are left */
void M1_LevelTransition(void)
{
    int bReady;

    /* No lives left: game over (0x42) */
    if (nLives == 0) {
        iCurrentLevel = LV_GAME_OVER;
        M1_EndOfLevel();
        M1_BeginLoadingLevel();
        if (M1_LevelLoadStep(pLevData) == 0) {
            do {
                WIN_GetVblankCount();
                GFX_InitStaticNoise();
                GFX_DrawBackground(0);
                GFX_PresentFrame(1);
                GFX_RenderFrame(1);
                bReady = M1_LevelLoadStep(pLevData);
            } while (bReady == 0);
        }
    }
    else {
        /* Load the next level behind the effect; the load steps run between its parts */
        M1_EndOfLevel();
        M1_BeginLoadingLevel();
        M1_LevelLoadStep(pLevData);
        M1_TransitionWipe();
        M1_LevelLoadStep(pLevData);
        M1_TransitionGexAnim();
        M1_LevelLoadStep(pLevData);
        PAL_StartFade(6, 0, 0, 0, 0, 0, 0);
        PAL_WaitForFade();
        GFX_DrawBackground(1);
    }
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
        DrawARect(cWipeCel0, 0, 0, GEX_POS(160), y, uWipeColour, PIXC_NORMAL);
        DrawARect(cWipeCel1, GEX_POS(160), 0, GEX_POS(160), y, uWipeColour, PIXC_NORMAL);
        DrawARect(cWipeCel2, 0, GEX_POS(SCREEN_HEIGHT) - y, GEX_POS(160), y + GEX_POS(1), uWipeColour, PIXC_NORMAL);
        DrawARect(cWipeCel3, GEX_POS(160), GEX_POS(SCREEN_HEIGHT) - y, GEX_POS(160), y + GEX_POS(1), uWipeColour,
                  PIXC_NORMAL);
        /* Bars close in on the middle, easing out */
        y += (GEX_POS(120) - y) / iWipeEase;
        if (y >= GEX_POS(119)) {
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
    int barW;
    int zoom;
    GXObject gex;
    bool done;
    bool zoomPhase;

    zoom = iGexZoomStart;
    barW = GEX_POS(1);
    frames = 0;
    /* Gex is only a local object here, cleared first */
    zoomPhase = false;
    memset(&gex, 0, sizeof(gex));
    gex.gob_xScale = 1;
    gex.gob_yScale = 1;
    gex.gob_xpos = GEX_POS(160);
    gex.gob_objectLoadData = pPlayerObjectLoadData;
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    i16CamHalfDX = 0;
    iCameraYFloored = 0;
    i16CamHalfDY = 0;
    gex.gob_ypos = GEX_POS(120);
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
        DrawARect(cShrinkCel0, 0, 0, GEX_POS(160), GEX_POS(119), uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel1, GEX_POS(160), 0, GEX_POS(160), GEX_POS(119), uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel2, 0, GEX_POS(120), GEX_POS(160), GEX_POS(120), uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel3, GEX_POS(160), GEX_POS(120), GEX_POS(160), GEX_POS(120), uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel4, 0, GEX_POS(119), barW, GEX_POS(1), uShrinkColour, PIXC_NORMAL);
        DrawARect(cShrinkCel5, GEX_POS(321) - barW, GEX_POS(119), barW, GEX_POS(1), uShrinkColour, PIXC_NORMAL);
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
            barW += (GEX_POS(160) - barW) / iShrinkEase;
            if (barW >= GEX_POS(159) || frames > 70) {
                zoomPhase = true;
                frames = 0;
            }
        }
        GFX_PresentFrame(1);
        GFX_RenderFrame(1);
    } while (!done && abPadHeld.jump == 0);
}
