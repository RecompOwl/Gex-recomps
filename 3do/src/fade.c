/* Fades: the 3DO has a table with 32 entries for the way from the picture to the TV. Each entry says how bright this
   level of red, green and blue is */
#include "gex.h"

#define PAL_STEP_ROUND FIXED(NUM_PAL_ENTRIES - 1)

/* 0x6204C
   Normal colours */
void PAL_SetIdentity(void)
{
    int level;
    int i;

    for (i = 0; i < NUM_PAL_ENTRIES; i++) {
        level = FIXED(i << 3 | i >> 2);
        aPalCurrent[i].r = level;
        aPalCurrent[i].g = level;
        aPalCurrent[i].b = level;
    }
}

static int PAL_StepTo(int current, int target, int step)
{
    return current < target ? min(current + step, target) : max(current - step, target);
}

/* How far an entry goes per step to be there in this number of ticks */
static void PAL_SetSteps(int entry, int fadeInTime)
{
    PalEntry *current;
    PalEntry *target;

    current = &aPalCurrent[entry];
    target = &aPalTarget[entry];
    if (fadeInTime == 0) {
        *current = *target;
        return;
    }
    aPalStep[entry].r = abs(target->r - current->r) / fadeInTime + 1;
    aPalStep[entry].g = abs(target->g - current->g) / fadeInTime + 1;
    aPalStep[entry].b = abs(target->b - current->b) / fadeInTime + 1;
}

/* 0x623E4
   Fades in fadeInTime ticks (0 = at once) to a table that goes from min (black) to max (white) */
void PAL_StartFade(int fadeInTime, int minR, int maxR, int minG, int maxG, int minB, int maxB)
{
    int r;
    int g;
    int b;
    int i;

    bFading = 2;
    r = FIXED(minR);
    g = FIXED(minG);
    b = FIXED(minB);
    for (i = 0; i < NUM_PAL_ENTRIES; i++) {
        r = PAL_StepTo(r, FIXED(maxR), (abs(FIXED(maxR - minR)) + PAL_STEP_ROUND) / NUM_PAL_ENTRIES);
        g = PAL_StepTo(g, FIXED(maxG), (abs(FIXED(maxG - minG)) + PAL_STEP_ROUND) / NUM_PAL_ENTRIES);
        b = PAL_StepTo(b, FIXED(maxB), (abs(FIXED(maxB - minB)) + PAL_STEP_ROUND) / NUM_PAL_ENTRIES);
        aPalTarget[i].r = r;
        aPalTarget[i].g = g;
        aPalTarget[i].b = b;
        PAL_SetSteps(i, fadeInTime);
    }
}

/* 0x0C630 in gxextra, 0x093B4 in gxsupprt
   The hidden games have an older PAL_StartFade that does not round up: their normal colours are a little darker than
   those of Gex */
void PAL_StartHiddenGameFade(int fadeInTime)
{
    int level;
    int i;

    bFading = 2;
    for (i = 0; i < NUM_PAL_ENTRIES; i++) {
        level = FIXED(0xff) / NUM_PAL_ENTRIES * (i + 1);
        aPalTarget[i].r = level;
        aPalTarget[i].g = level;
        aPalTarget[i].b = level;
        PAL_SetSteps(i, fadeInTime);
    }
}

/* change: percent of the way to 0 or to the maximum */
static int PAL_ChangePart(int value, int change)
{
    value += change * (change < 0 ? value : 0xff - value) / 0xff;
    return min(max(value, 0), 0xff);
}

/* 0x620A8
   Fades to other colours: hue in degrees, saturation and value in percent, 0 = as they are */
void PAL_StartHsvFade(int fadeInTime, int hue, int saturation, int value)
{
    int color[6];
    int i;

    saturation = saturation * 0xff / 100;
    value = value * 0xff / 100;
    bFading = 2;
    for (i = 0; i < NUM_PAL_ENTRIES; i++) {
        color[COL_R] = color[COL_G] = color[COL_B] = i << 3 | i >> 2;
        if (hue != 0 || saturation != 0 || value != 0) {
            PAL_RgbToHsv(color);
            color[COL_HUE] = (color[COL_HUE] + hue + 360) % 360;
            color[COL_SATURATION] = PAL_ChangePart(color[COL_SATURATION], saturation);
            color[COL_VALUE] = PAL_ChangePart(color[COL_VALUE], value);
            PAL_HsvToRgb(color);
        }
        aPalTarget[i].r = FIXED(color[COL_R]);
        aPalTarget[i].g = FIXED(color[COL_G]);
        aPalTarget[i].b = FIXED(color[COL_B]);
        PAL_SetSteps(i, fadeInTime);
    }
}

/* 0x61E68
   One step of the fade. The table goes to the screen that is shown now: with two screens the fade needs two more
   ticks at the end */
void PAL_UpdateFade(void)
{
    uint auColours[NUM_PAL_ENTRIES];
    PalEntry old;
    PalEntry *current;
    bool bChanged;
    int i;

    if (bFading == 0) {
        return;
    }
    bChanged = false;
    for (i = 0; i < NUM_PAL_ENTRIES; i++) {
        current = &aPalCurrent[i];
        old = *current;
        auColours[i] = (uint)(FIXED_INT(old.r) << 16 | FIXED_INT(old.g) << 8 | FIXED_INT(old.b));
        current->r = PAL_StepTo(old.r, aPalTarget[i].r, aPalStep[i].r);
        current->g = PAL_StepTo(old.g, aPalTarget[i].g, aPalStep[i].g);
        current->b = PAL_StepTo(old.b, aPalTarget[i].b, aPalStep[i].b);
        bChanged |= current->r != old.r || current->g != old.g || current->b != old.b;
    }
    GFX_SetScreenColours(auColours, bPalFadeInWait != 0);
    if (!bChanged) {
        bFading--;
    }
}

/* 0x62734
   Runs a fade to its end while the game stands still */
void PAL_WaitForFade(void)
{
    bPalFadeInWait = 1;
    while (bFading != 0) {
        WIN_WaitVblanks(2);
        PAL_UpdateFade();
        GFX_UpdateWindow();
    }
    bPalFadeInWait = 0;
}
