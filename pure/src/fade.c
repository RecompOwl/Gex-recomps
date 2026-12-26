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
    *colour8 = (uchar)FIXED_INT(*colour);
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
    uFadeRgb = MAKE_RGB24(u8FadeR, u8FadeG, u8FadeB);
}

/* 0x43F450
   Screen colour back to normal (no fade) */
void PAL_ResetFade(void)
{
    uFadeRgb = RGB24_NORMAL;
    u8FadeB = PRIM_COLOUR_NORMAL;
    u8FadeG = PRIM_COLOUR_NORMAL;
    u8FadeR = PRIM_COLOUR_NORMAL;
    iFadeB = FIXED(PRIM_COLOUR_NORMAL);
    iFadeG = FIXED(PRIM_COLOUR_NORMAL);
    iFadeR = FIXED(PRIM_COLOUR_NORMAL);
}

/* 0x43F490
   Fades to a colour in fadeInTime ticks (0 = at once). Each target is the middle of min and max */
int PAL_StartFade(int fadeInTime, int minR, int maxR, int minG, int maxG, int minB, int maxB)
{
    bFading = 1;
    maxR = max(maxR, minR);
    maxG = max(maxG, minG);
    maxB = max(maxB, minB);
    iFadeTargetR = (minR + maxR + 1) * FIXED(0.5);
    iFadeTargetG = (minG + maxG + 1) * FIXED(0.5);
    iFadeTargetB = (minB + maxB + 1) * FIXED(0.5);
    if (fadeInTime == 0) {
        u8FadeR = (uchar)FIXED_INT(iFadeTargetR);
        u8FadeG = (uchar)FIXED_INT(iFadeTargetG);
        u8FadeB = (uchar)FIXED_INT(iFadeTargetB);
        uFadeRgb = MAKE_RGB24(u8FadeR, u8FadeG, u8FadeB);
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
        for (prim = pDrawnCelList; (prim->tag & PRIM_LIST_END) != PRIM_LIST_END;) {
            prim = UIntToPtr(prim->tag);
            /* A DR_MODE has no colour */
            if (prim->code != 0 && prim->code != PRIM_DR_MODE) {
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
