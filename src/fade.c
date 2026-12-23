#include "gex.h"

/* 0x43F310
   One tick of the fade: moves the three colours one step and rebuilds uFadeRgb */
void PAL_StepFade(void)
{
    bool bChanged;

    if (bFading == 0) {
        return;
    }
    bChanged = false;
    /* Each colour goes to its target */
    if (iFadeR < iFadeTargetR) {
        iFadeR += iFadeStepR;
        if (iFadeTargetR < iFadeR) {
LAB_0043f35e:
            iFadeR = iFadeTargetR;
        }
LAB_0043f360:
        bChanged = true;
        u8FadeR = (uchar)((uint)iFadeR >> 0x10);
    }
    else if (iFadeTargetR < iFadeR) {
        iFadeR += iFadeStepR;
        if (iFadeR < iFadeTargetR) goto LAB_0043f35e;
        goto LAB_0043f360;
    }
    if (iFadeG < iFadeTargetG) {
        iFadeG += iFadeStepG;
        if (iFadeTargetG < iFadeG) {
LAB_0043f3ad:
            iFadeG = iFadeTargetG;
        }
LAB_0043f3af:
        bChanged = true;
        u8FadeG = (uchar)((uint)iFadeG >> 0x10);
    }
    else if (iFadeTargetG < iFadeG) {
        iFadeG += iFadeStepG;
        if (iFadeG < iFadeTargetG) goto LAB_0043f3ad;
        goto LAB_0043f3af;
    }
    if (iFadeB < iFadeTargetB) {
        iFadeB += iFadeStepB;
        if (iFadeTargetB < iFadeB) {
LAB_0043f3fc:
            iFadeB = iFadeTargetB;
        }
    }
    else {
        if (iFadeB <= iFadeTargetB) goto LAB_0043f40d;
        iFadeB += iFadeStepB;
        if (iFadeB < iFadeTargetB) goto LAB_0043f3fc;
    }
    bChanged = true;
    u8FadeB = (uchar)((uint)iFadeB >> 0x10);
LAB_0043f40d:
    if (!bChanged) {
        /* Nothing left to do */
        bFading = 0;
    }
    uFadeRgb = (uint)CONCAT21(CONCAT11(u8FadeB,u8FadeG),u8FadeR);
}

/* 0x43F450
   Screen colour back to neutral 0x808080 (no fade) */
void PAL_ResetFade(void)
{
    uFadeRgb = 0x808080;
    u8FadeB = 0x80;
    u8FadeG = 0x80;
    u8FadeR = 0x80;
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
        u8FadeR = (uchar)((uint)iFadeTargetR >> 0x10);
        u8FadeG = (uchar)((uint)iFadeTargetG >> 0x10);
        u8FadeB = (uchar)((uint)iFadeTargetB >> 0x10);
        uFadeRgb = (uint)u8FadeR + ((iFadeTargetB >> 0x10 & 0xffU) * 0x100 + (uint)u8FadeG) * 0x100;
        return uFadeRgb;
    }
    iFadeStepR = (iFadeTargetR - iFadeR) / fadeInTime;
    iFadeStepG = (iFadeTargetG - iFadeG) / fadeInTime;
    iFadeStepB = (iFadeTargetB - iFadeB) / fadeInTime;
    return iFadeStepB;
}

/* 0x43F580
   Runs a fade to the end in its own loop: draws the last cel list again and again with changed colours
   [OFFICIAL_STRING] evidence: function prints its own name in the PC build */
void PAL_WaitForFade(void)
{
    byte lastR;
    byte lastG;
    byte lastB;
    uchar newG;
    uchar newB;
    byte c;
    P_TAG *prim;
    uint tag;

    lastR = u8FadeR;
    lastG = u8FadeG;
    lastB = u8FadeB;
    DEBUG_Printf("PAL_WaitForFade\n");
    if (pDrawnCelList != NULL) {
        /* The game stands still: the last frame is drawn again, darker or brighter */
        while (bFading != 0) {
            tag = pDrawnCelList->tag;
            prim = pDrawnCelList;
            while ((tag & 0xffffff) != 0xffffff) {
                prim = (P_TAG *)prim->tag;
                /* 0xe1 = DR_MODE, it has no colour */
                if ((prim->code != '\0') && (prim->code != 0xe1)) {
                    if (lastR == prim->r0) {
                        c = u8FadeR;
                    }
                    else {
                        c = (byte)(((uint)u8FadeR * (uint)prim->r0) / (uint)lastR);
                    }
                    prim->r0 = c;
                    if (lastG == prim->g0) {
                        newG = u8FadeG;
                    }
                    else {
                        newG = (uchar)(((uint)u8FadeG * (uint)prim->g0) / (uint)lastG);
                    }
                    prim->g0 = newG;
                    if (lastB == prim->b0) {
                        newB = u8FadeB;
                    }
                    else {
                        newB = (uchar)(((uint)u8FadeB * (uint)prim->b0) / (uint)lastB);
                    }
                    prim->b0 = newB;
                }
                tag = prim->tag;
            }
            GFX_DrawCelList(pDrawnCelList);
            lastR = u8FadeR;
            lastG = u8FadeG;
            lastB = u8FadeB;
            /* Never 0, the next round divides by it */
            if (u8FadeR == '\0') {
                lastR = 1;
            }
            if (u8FadeG == '\0') {
                lastG = 1;
            }
            if (u8FadeB == '\0') {
                lastB = 1;
            }
            PAL_StepFade();
            GFX_PresentFrame(1);
        }
    }
}
