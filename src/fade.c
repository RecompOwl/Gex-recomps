#include "gex.h"

/* One colour one step towards its target. Returns whether it has changed */
static bool PAL_StepColour(int *colour, int step, int target, uchar *colour8)
{
    bool bBelow;

    if (*colour == target) {
        return false;
    }
    bBelow = *colour < target;
    *colour += step;
    if (bBelow ? *colour > target : *colour < target) {
        *colour = target;
    }
    *colour8 = (uchar)(*colour >> 16);
    return true;
}

/* 0x43F310
   One tick of the fade: moves the three colours one step and rebuilds uFadeRgb */
void PAL_StepFade(void)
{
    bool bChanged;

    if (bFading == 0) {
        return;
    }
    bChanged = PAL_StepColour(&iFadeR, iFadeStepR, iFadeTargetR, &u8FadeR);
    bChanged |= PAL_StepColour(&iFadeG, iFadeStepG, iFadeTargetG, &u8FadeG);
    bChanged |= PAL_StepColour(&iFadeB, iFadeStepB, iFadeTargetB, &u8FadeB);
    if (!bChanged) {
        /* Nothing left to do */
        bFading = 0;
    }
    uFadeRgb = (u8FadeB << 16) | (u8FadeG << 8) | u8FadeR;
}

/* 0x43F450
   Screen colour back to neutral 0x808080 (no fade) */
void PAL_ResetFade(void)
{
    uFadeRgb = 0x808080;
    u8FadeB = 128;
    u8FadeG = 128;
    u8FadeR = 128;
    iFadeB = 0x800000;
    iFadeG = 0x800000;
    iFadeR = 0x800000;
}

/* 0x43F490
   Fades to a colour in fadeInTime ticks (0 = at once). Each target is the middle of min and max */
int PAL_StartFade(int fadeInTime, int minR, int maxR, int minG, int maxG, int minB, int maxB)
{
    bFading = 1;
    if (maxR < minR) {
        maxR = minR;
    }
    if (maxG < minG) {
        maxG = minG;
    }
    if (maxB < minB) {
        maxB = minB;
    }
    iFadeTargetR = (minR + maxR + 1) * 0x8000;
    iFadeTargetG = (minG + maxG + 1) * 0x8000;
    iFadeTargetB = (minB + maxB + 1) * 0x8000;
    if (fadeInTime == 0) {
        u8FadeR = (uchar)((uint)iFadeTargetR >> 16);
        u8FadeG = (uchar)((uint)iFadeTargetG >> 16);
        u8FadeB = (uchar)((uint)iFadeTargetB >> 16);
        uFadeRgb = (u8FadeB << 16) | (u8FadeG << 8) | u8FadeR;
        return uFadeRgb;
    }
    iFadeStepR = (iFadeTargetR - iFadeR) / fadeInTime;
    iFadeStepG = (iFadeTargetG - iFadeG) / fadeInTime;
    iFadeStepB = (iFadeTargetB - iFadeB) / fadeInTime;
    return iFadeStepB;
}

/* Colour of a primitive after the fade went from one brightness to another */
static byte PAL_ScaleColour(byte colour, byte from, byte to)
{
    return colour == from ? to : to * colour / from;
}

/* 0x43F580
   Runs a fade to the end in its own loop: draws the last cel list again and again with changed colours
   [OFFICIAL_STRING] evidence: function prints its own name in the PC build */
void PAL_WaitForFade(void)
{
    P_TAG *prim;
    byte lastR;
    byte lastG;
    byte lastB;

    lastR = u8FadeR;
    lastG = u8FadeG;
    lastB = u8FadeB;
    DEBUG_Printf("PAL_WaitForFade\n");
    if (pDrawnCelList == NULL) {
        return;
    }
    /* The game stands still: the last frame is drawn again, darker or brighter */
    while (bFading != 0) {
        for (prim = pDrawnCelList; (prim->tag & 0xffffff) != 0xffffff;) {
            prim = (P_TAG *)prim->tag;
            /* 0xe1 = DR_MODE, it has no colour */
            if (prim->code != 0 && prim->code != 0xe1) {
                prim->r0 = PAL_ScaleColour(prim->r0, lastR, u8FadeR);
                prim->g0 = PAL_ScaleColour(prim->g0, lastG, u8FadeG);
                prim->b0 = PAL_ScaleColour(prim->b0, lastB, u8FadeB);
            }
        }
        GFX_DrawCelList(pDrawnCelList);
        /* Never 0, the next round divides by it */
        lastR = max(u8FadeR, 1);
        lastG = max(u8FadeG, 1);
        lastB = max(u8FadeB, 1);
        PAL_StepFade();
        GFX_PresentFrame(1);
    }
}
