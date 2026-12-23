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
        bReady = M1_LevelLoadStep(pLevData);
        if (bReady == 0) {
            do {
                WIN_GetVblankCount();
                GFX_InitStaticNoise();
                GFX_DrawBackground(0);
                GFX_PresentFrame(1);
                GFX_RenderFrame(1);
                bReady = M1_LevelLoadStep(pLevData);
            } while (bReady == 0);
            return;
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
        PAL_StartFade(6,0,0,0,0,0,0);
        PAL_WaitForFade();
        GFX_DrawBackground(1);
    }
}

/* 0x440930
   Dark bars close in from top and bottom over TV static; tongue skips it */
void M1_TransitionWipe(void)
{
    int y;

    y = 0x10000;
    do {
        WIN_GetVblankCount();
        GFX_InitStaticNoise();
        GFX_DrawBackground(0);
        GXINP_ReadPads();
        DrawARect(cWipeCel0,0,0,0xa00000,y,uWipeColour,0x1f001f00);
        DrawARect(cWipeCel1,0xa00000,0,0xa00000,y,uWipeColour,0x1f001f00);
        DrawARect(cWipeCel2,0,0xf00000 - y,0xa00000,y + 0x10000,uWipeColour,0x1f001f00);
        DrawARect(cWipeCel3,0xa00000,0xf00000 - y,0xa00000,y + 0x10000,uWipeColour,0x1f001f00);
        /* Bars close in on the middle, easing out */
        y += (0x780000 - y) / iWipeEase;
        if (0x76ffff < y) {
            return;
        }
        GFX_PresentFrame(1);
        GFX_RenderFrame(1);
    } while (abPadHeld.tongue == '\0');
}

/* 0x440A30
   The picture shrinks to a line, then Gex spins towards the screen; jump skips it */
void M1_TransitionGexAnim(void)
{
    int n;
    int frames;
    int barW;
    GXObject *p;
    int zoom;
    GXObject gex;
    bool done;
    bool zoomPhase;

    zoom = iGexZoomStart;
    barW = 0x10000;
    frames = 0;
    /* Gex is only a local object here, cleared first */
    zoomPhase = false;
    p = &gex;
    for (n = 0x81; n != 0; n--) {
        (p->gob_node).nd_next = NULL;
        p = (GXObject *)&(p->gob_node).nd_prev;
    }
    gex.gob_xScale = 1;
    gex.gob_yScale = 1;
    gex.gob_xpos = 0xa00000;
    gex.gob_objectLoadData = pPlayerObjectLoadData;
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    i16CamHalfDX = 0;
    iCameraYFloored = 0;
    i16CamHalfDY = 0;
    gex.gob_ypos = 0x780000;
    gex.gob_angle = 0xe00000;
    /* Start in the middle of the screen */
    gex.gob_currentFrameGroup = 0x17;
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
        DrawARect(cShrinkCel0,0,0,0xa00000,0x770000,uShrinkColour,0x1f001f00);
        DrawARect(cShrinkCel1,0xa00000,0,0xa00000,0x770000,uShrinkColour,0x1f001f00);
        DrawARect(cShrinkCel2,0,0x780000,0xa00000,0x780000,uShrinkColour,0x1f001f00);
        DrawARect(cShrinkCel3,0xa00000,0x780000,0xa00000,0x780000,uShrinkColour,0x1f001f00);
        DrawARect(cShrinkCel4,0,0x770000,barW,0x10000,uShrinkColour,0x1f001f00);
        DrawARect(cShrinkCel5,0x1410000 - barW,0x770000,barW,0x10000,uShrinkColour,0x1f001f00);
        if (zoomPhase) {
            GOB_DisplayObjectScaleAndRotate(&gex);
            /* Phase 2: Gex spins and gets bigger */
            gex.gob_xScale = iGexZoomScale / zoom;
            gex.gob_angle = gex.gob_angle + iGexSpinSpeed & 0xff0000;
            if ((zoom <= iGexZoomEnd) || (0x48 < frames)) {
                frames = 0;
                done = true;
            }
            zoom -= iGexZoomStep;
            gex.gob_yScale = gex.gob_xScale;
        }
        else {
            /* Phase 1: the line gets shorter from both sides, like an old TV */
            barW += (0xa00000 - barW) / iShrinkEase;
            if ((0x9effff < barW) || (0x46 < frames)) {
                zoomPhase = true;
                frames = 0;
            }
        }
        GFX_PresentFrame(1);
        GFX_RenderFrame(1);
    } while ((!done) && (abPadHeld.jump == '\0'));
}
