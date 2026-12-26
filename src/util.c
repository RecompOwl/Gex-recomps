#include "gex.h"

/* 0x428C60
   Next value of the 32-bit random generator (its own start value)
   [OFFICIAL_ALPHA] name verified against alpha 0x58c4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x058C4
   3DO retail (LaunchMe) address: 0x06B0C */
int UTL_ReallyRandom32(void)
{
    uRandomSeed32 = UTL_NextRandom(uRandomSeed32);
    return uRandomSeed32;
}

/* 0x428C80
   Random number 0 .. range-1
   [OFFICIAL_ALPHA] name verified against alpha 0x5900 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x05900
   3DO retail (LaunchMe) address: 0x06B94 */
int UTL_ReallyRandom(int range)
{
    ushort bits;

    if (range == 0) {
        /* For example the width of an empty picture. The original divides by 0 */
        return 0;
    }
    /* One step of the generator per bit of the range. Same start value = same numbers */
    for (bits = (ushort)range; bits != 0; bits >>= 1) {
        uRandomSeed = UTL_NextRandom(uRandomSeed);
    }
    return (int)(uRandomSeed & 0x7fffffff) % range;
}

/* 0x428CC0
   X, y, w and h in 16.16 pixels
   [OFFICIAL_ALPHA] name verified against alpha 0x5a74 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x05A74
   3DO retail (LaunchMe) address: 0x06D78 */
void DrawRect(int x, int y, int w, int h, uint rgb555, uint pixc)
{
    DrawARect(x, y, w, h, rgb555, pixc);
}

static int UTL_ClampColour(int value)
{
    return max(min(value, 255), 0);
}

/* 0x428CF0
   color[COL_R..COL_B] (0-255) to color[COL_HUE] (0-359), color[COL_SATURATION], color[COL_VALUE] (0-255).
   A grey keeps the old hue */
void PAL_RgbToHsv(int *color)
{
    int r;
    int g;
    int b;
    int lowest;
    int highest;
    int range;
    int saturation;
    int rPart;
    int gPart;
    int bPart;
    int hue;

    r = UTL_ClampColour(color[COL_R]);
    g = UTL_ClampColour(color[COL_G]);
    b = UTL_ClampColour(color[COL_B]);
    highest = max(max(r, g), b);
    lowest = min(min(r, g), b);
    range = highest - lowest;
    saturation = highest == 0 ? 0 : range * 255 / highest;
    if (saturation != 0) {
        /* Distance of each colour from the strongest one */
        rPart = (highest - r) * 256 / range;
        gPart = (highest - g) * 256 / range;
        bPart = (highest - b) * 256 / range;
        /* The circle has 6 parts of 256: red 0, yellow 1, green 2, cyan 3, blue 4, magenta 5 */
        if (r == highest) {
            hue = g == lowest ? 5 * 256 + bPart : 1 * 256 - gPart;
        }
        else if (g == highest) {
            hue = b == lowest ? 1 * 256 + rPart : 3 * 256 - bPart;
        }
        else {
            hue = r == lowest ? 3 * 256 + gPart : 5 * 256 - rPart;
        }
        color[COL_HUE] = hue * 360 / (6 * 256);
    }
    color[COL_SATURATION] = saturation;
    color[COL_VALUE] = highest;
}

/* 0x428E50
   The opposite of PAL_RgbToHsv */
void PAL_HsvToRgb(int *color)
{
    int hue;
    int saturation;
    int value;
    int part;
    int low;
    int falling;
    int rising;
    int r;
    int g;
    int b;

    hue = color[COL_HUE];
    if (hue < 0) {
        hue += 360;
    }
    else if (hue >= 360) {
        hue -= 360;
    }
    saturation = UTL_ClampColour(color[COL_SATURATION]);
    value = UTL_ClampColour(color[COL_VALUE]);
    /* In each sixth of the circle one colour is at the top, one at the bottom and one on its way (0-254) */
    part = hue * 255 % (60 * 255) / 60;
    low = (255 - saturation) * value / 255;
    falling = (255 - saturation * part / 255) * value / 255;
    rising = (255 - (255 - part) * saturation / 255) * value / 255;
    switch (hue / 60) {
    case 0:
        r = value;
        g = rising;
        b = low;
        break;
    case 1:
        r = falling;
        g = value;
        b = low;
        break;
    case 2:
        r = low;
        g = value;
        b = rising;
        break;
    case 3:
        r = low;
        g = falling;
        b = value;
        break;
    case 4:
        r = rising;
        g = low;
        b = value;
        break;
    case 5:
        r = value;
        g = low;
        b = falling;
        break;
    default:
        r = falling;
        g = falling;
        b = falling;
    }
    color[COL_R] = r;
    color[COL_G] = g;
    color[COL_B] = b;
}

/* Moves value (0-255) by change / 255 of the way to 255, or to 0 for a negative change */
static int UTL_MoveColourValue(int value, int change)
{
    value += change * (change < 0 ? value : 255 - value) / 255;
    return UTL_ClampColour(value);
}

/* 0x428FA0
   Copies a palette with changed hue (degrees), saturation and value (percent)
   [OFFICIAL_ALPHA] name verified against alpha 0x638c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0638C
   3DO retail (LaunchMe) address: 0x07550 */
void UTL_AdjustPLUT(ushort *src, ushort *dst, int hue, int saturation, int value)
{
    int color[6];
    int satChange;
    int valueChange;
    int i;

    satChange = saturation * 255 / 100;
    valueChange = value * 255 / 100;
    if (hue == 0 && satChange == 0 && valueChange == 0) {
        return;
    }
    /* For greys at the start of the palette. Never set in the original */
    color[COL_HUE] = 0;
    for (i = 0; i < NUM_PLUT_COLOURS; i++) {
        if (src[i] == 0) {
            /* Stays transparent */
            dst[i] = 0;
            continue;
        }
        color[COL_R] = RGB555_RED(src[i]) * 255 / 31;
        color[COL_G] = RGB555_GREEN(src[i]) * 255 / 31;
        color[COL_B] = RGB555_BLUE(src[i]) * 255 / 31;
        PAL_RgbToHsv(color);
        color[COL_HUE] = (color[COL_HUE] + 360 + hue) % 360;
        color[COL_SATURATION] = UTL_MoveColourValue(color[COL_SATURATION], satChange);
        color[COL_VALUE] = UTL_MoveColourValue(color[COL_VALUE], valueChange);
        PAL_HsvToRgb(color);
        dst[i] = RGB555_COLOUR(color[COL_R] >> 3, color[COL_G] >> 3, color[COL_B] >> 3);
        if (dst[i] == 0) {
            /* Not transparent: the darkest blue */
            dst[i] = 4;
        }
    }
}

/* 0x429190
   Direction from point 1 to point 2 in steps of 45 degrees (16.16) */
int UTL_CoarseAngle(int x1, int y1, int x2, int y2)
{
    int dx;
    int dy;
    int index;

    dx = x2 - x1;
    dy = y2 - y1;
    index = 0;
    if (dx > 0) {
        index |= COA_RIGHT;
    }
    if (dy > 0) {
        index |= COA_DOWN;
    }
    dx = abs(dx);
    dy = abs(dy);
    if (dx > dy) {
        index |= COA_SIDEWAYS;
        if (dy < dx >> 1) {
            index |= COA_STRAIGHT;
        }
    }
    else if (dx < dy >> 1) {
        index |= COA_STRAIGHT;
    }
    return aiCoarseAngles[index];
}

/* 0x437E50
   Product of two 16.16 numbers. The product of the two fractions is read with a sign: when it is 0.5 or more, the result
   is 1 too small */
int UTL_FixMul(int a, int b)
{
    return (int)((uint)b * (uint)FIXED_INT(a) + (uint)FIXED_INT(b) * FIXED_FRACTION(a) +
                 (uint)FIXED_INT((int)((uint)FIXED_FRACTION(b) * FIXED_FRACTION(a))));
}

/* Numbers in files, highest byte first, at any address */
ushort UTL_ReadU16(const byte *data)
{
    return (ushort)(data[0] << 8 | data[1]);
}

uint UTL_ReadU32(const byte *data)
{
    return (uint)data[0] << 24 | (uint)data[1] << 16 | (uint)data[2] << 8 | data[3];
}

void UTL_WriteU32(byte *data, uint value)
{
    data[0] = (byte)(value >> 24);
    data[1] = (byte)(value >> 16);
    data[2] = (byte)(value >> 8);
    data[3] = (byte)value;
}

/* The function rand() of the 3DO, so that the scripts get the same numbers as there. Every number is the sum of two older
   ones: aRandom is a ring with the last 54 */
#define RANDOM_RING 54
#define RANDOM_LAG 23

static uint aRandom[RANDOM_RING];
static int iRandomOld;
static int iRandomNew;

/* 0x714DC */
static void UTL_SeedRand(uint seed)
{
    int i;

    for (i = 0; i < RANDOM_RING; i++) {
        seed = seed * 69069u + 0x66d619e1;
        aRandom[i] = seed + (seed >> 16);
    }
    iRandomOld = RANDOM_LAG;
    iRandomNew = 0;
}

/* 0x714BC */
int UTL_Rand(void)
{
    if (iRandomOld == iRandomNew) {
        /* First call. The game never sets another start value */
        UTL_SeedRand(1);
    }
    iRandomOld = iRandomOld > 0 ? iRandomOld - 1 : RANDOM_RING - 1;
    iRandomNew = iRandomNew > 0 ? iRandomNew - 1 : RANDOM_RING - 1;
    aRandom[iRandomNew] += aRandom[iRandomOld];
    return (int)(aRandom[iRandomNew] & INT_MAX);
}

/* Start values of all random generators, for tests */
void UTL_SeedAllRandom(uint seed)
{
    uRandomSeed = seed;
    uRandomSeed32 = seed;
    UTL_SeedRand(seed);
}
