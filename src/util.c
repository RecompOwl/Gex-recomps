#include "gex.h"

/* 0x428C60
   Next value of the 32-bit random generator (its own start value)
   [OFFICIAL_ALPHA] name verified against alpha 0x58c4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x058C4
   3DO retail (LaunchMe) address: 0x06B0C */
int UTL_ReallyRandom32(void)
{
    if ((int)uRandomSeed32 <= 0) {
        uRandomSeed32 = (uRandomSeed32 * 2) ^ 0x1d872b41;
        return uRandomSeed32;
    }
    uRandomSeed32 *= 2;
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

    /* One step of the generator per bit of the range. Same start value = same numbers */
    for (bits = (ushort)range; bits != 0; bits >>= 1) {
        if ((int)uRandomSeed <= 0) {
            uRandomSeed = (uRandomSeed * 2) ^ 0x1d872b41;
        }
        else {
            uRandomSeed *= 2;
        }
    }
    return (int)((__int64)(unsigned __int64)(uRandomSeed & 0x7fffffff) % (__int64)range);
}

/* 0x428CC0
   X, y, w and h in 16.16 pixels
   [OFFICIAL_ALPHA] name verified against alpha 0x5a74 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x05A74
   3DO retail (LaunchMe) address: 0x06D78 */
void DrawRect(int x, int y, int w, int h, uint rgb555, uint pixc)
{
    DrawARect(&cUnusedCel, x, y, w, h, rgb555, pixc);
}

/* 0x428CF0
   Color[0..2] = r, g, b (0-255) to color[3..5] = hue 0-359, saturation, value. A grey keeps the old hue */
void PAL_RgbToHsv(int *color)
{
    int min;
    int range;
    int rPart;
    int gPart;
    int bPart;
    int sector;
    int g;
    int b;
    int max;
    int r;
    int saturation;
    int hue6;
    int hue;

    r = *color;
    if (r < 0) {
        r = 0;
    }
    else if (r > 254) {
        r = 255;
    }
    g = color[1];
    if (g < 0) {
        g = 0;
    }
    else if (g > 254) {
        g = 255;
    }
    b = color[2];
    if (b < 0) {
        b = 0;
    }
    else if (b > 254) {
        b = 255;
    }
    max = b;
    if (b <= g) {
        max = g;
    }
    if (max <= r) {
        max = r;
    }
    min = b;
    if (g <= b) {
        min = g;
    }
    if (r <= min) {
        min = r;
    }
    range = max - min;
    if (max == 0) {
        saturation = 0;
    }
    else {
        saturation = range * 255 / max;
    }
    if (saturation == 0) {
        hue = color[3];
    }
    else {
        /* Distance of each colour from the strongest one */
        rPart = (max - r) * 256 / range;
        gPart = (max - g) * 256 / range;
        bPart = (max - b) * 256 / range;
        if (r == max) {
            if (g != min) {
                sector = 0x100;
                goto LAB_00428e1d;
            }
            hue6 = bPart + 0x500;
        }
        else if (g == max) {
            if (b == min) {
                hue6 = rPart + 0x100;
            }
            else {
                sector = 0x300;
                gPart = bPart;
            LAB_00428e1d:
                sector -= gPart;
                hue6 = sector;
            }
        }
        else {
            if (r != min) {
                sector = 0x500;
                gPart = rPart;
                goto LAB_00428e1d;
            }
            hue6 = gPart + 0x300;
        }
        /* Circle of 6 x 256 to 360 degrees */
        hue = hue6 * 360 / 0x600;
    }
    color[3] = hue;
    color[5] = max;
    color[4] = saturation;
}

/* 0x428E50
   Color[3..5] = hue, saturation, value to color[0..2] = r, g, b */
void PAL_HsvToRgb(int *color)
{
    int hue;
    int b;
    int low;
    int falling;
    int g;
    int r;
    int high;

    hue = color[3];
    if (hue < 0) {
        hue += 360;
    }
    else if (hue > 359) {
        hue -= 360;
    }
    r = color[4];
    if (r < 0) {
        r = 0;
    }
    else if (r > 254) {
        r = 255;
    }
    high = color[5];
    if (high < 0) {
        high = 0;
    }
    else if (high > 254) {
        high = 255;
    }
    /* Which colour is strongest */
    b = hue * 255 % 15300 / 60;
    low = (255 - r) * high / 255;
    falling = (r * b / -255 + 0xff) * high / 255;
    g = ((b - 255) * r / 255 + 0xff) * high / 255;
    r = low;
    b = low;
    switch (hue * 255 / 15300) {
    case 0:
        r = high;
        break;
    case 1:
        r = falling;
        g = high;
        break;
    case 2:
        b = g;
        g = high;
        break;
    case 3:
        b = high;
        g = falling;
        break;
    case 4:
        r = g;
        b = high;
        g = low;
        break;
    case 5:
        r = high;
        b = falling;
        g = low;
        break;
    default:
        r = falling;
        b = falling;
        g = falling;
    }
    *color = r;
    color[1] = g;
    color[2] = b;
}

/* 0x428FA0
   Copies a palette with changed hue (degrees), saturation and value (percent)
   [OFFICIAL_ALPHA] name verified against alpha 0x638c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0638C
   3DO retail (LaunchMe) address: 0x07550 */
void UTL_AdjustPLUT(ushort *src, ushort *dst, int hue, int saturation, int value)
{
    int satChange;
    int valueChange;
    int valueRoom;
    int nColours;
    int color[6];
    ushort colour;
    int satRoom;

    satChange = saturation * 255 / 100;
    valueChange = value * 255 / 100;
    *(uint *)(dst - 2) = *(uint *)(src - 2) | 0xffffff00;
    /* 16 or 256 colours, given by the palette header */
    if ((hue != 0 || satChange != 0 || valueChange != 0) && (nColours = (char)dst[-2] == 0 ? 0x10 : 0x100) > 0) {
        do {
            colour = *src;
            src++;
            if (colour == 0) {
                *dst = 0;
            }
            else {
                color[0] = (colour & 0x1f) * 255 / 31;
                color[1] = (uint)((colour & 0x3e0) >> 5) * 255 / 31;
                color[2] = (uint)((colour & 0x7c00) >> 10) * 255 / 31;
                PAL_RgbToHsv(color);
                /* Turn the hue, then move saturation and value towards 0 or the maximum */
                color[3] = (color[3] + 0x168 + hue) % 360;
                if (satChange < 0) {
                    satRoom = color[4];
                }
                else {
                    satRoom = 0xff - color[4];
                }
                color[4] += satChange * satRoom / 255;
                if (color[4] > 0xfe) {
                    color[4] = 0xff;
                }
                if (color[4] <= 0) {
                    color[4] = 0;
                }
                if (valueChange < 0) {
                    valueRoom = color[5];
                }
                else {
                    valueRoom = 0xff - color[5];
                }
                color[5] += valueChange * valueRoom / 255;
                if (color[5] > 0xfe) {
                    color[5] = 0xff;
                }
                if (color[5] <= 0) {
                    color[5] = 0;
                }
                PAL_HsvToRgb(color);
                *dst = (((((ushort)color[2] & 0xfff8) << 5) | ((ushort)color[1] & 0xfff8) | 0xe000) << 2) |
                       (ushort)(color[0] >> 3);
            }
            dst++;
            nColours--;
        } while (nColours != 0);
    }
}

/* 0x429190
   Direction from point 1 to point 2, one of 16 values from aiCoarseAngles */
int UTL_CoarseAngle(int x1, int y1, int x2, int y2)
{
    int adx;
    int ady;
    uint sector;
    uint signs;

    signs = x2 - x1;
    sector = y2 - y1;
    adx = (signs ^ ((int)signs >> 31)) - ((int)signs >> 31);
    ady = (sector ^ ((int)sector >> 31)) - ((int)sector >> 31);
    /* Bit 0: target is to the right */
    signs = (int)signs > 0;
    if ((int)sector > 0) {
        /* Bit 1: target is below */
        signs |= 2;
    }
    if (ady < adx) {
        /* Bit 2: more sideways than up or down */
        sector = signs | 4;
        if (ady < adx >> 1) {
            return aiCoarseAngles[signs | 0xc];
        }
    }
    else {
        sector = signs;
        if (adx < ady >> 1) {
            sector = signs | 8;
        }
    }
    return aiCoarseAngles[sector];
}
