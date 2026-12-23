#include "gex.h"

/* 0x439110
   Length of a vector in 16.16 pixels from aiTableDistances. dx, dy are tiles between -8 and 8 */
int UTL_TableDistance(int dx, int dy)
{
    return FIXED(aiTableDistances[dy * 17 + dx + 0x90]);
}

/* 0x439130
   Angle of a vector from aiTableAngles, plus 64. dx, dy are 16.16 and must be between -8 and 8 */
int UTL_TableAngle(int dx, int dy)
{
    int angle;

    angle = aiTableAngles[GEX_POS_PIXEL(dy) * 17 + GEX_POS_PIXEL(dx) + 0x90] + 0x40;
    if (angle < 0x100) {
        return FIXED(angle);
    }
    return FIXED(aiTableAngles[GEX_POS_PIXEL(dy) * 17 + GEX_POS_PIXEL(dx) + 0x90] - 0xc0);
}

/* 0x439170
   A quarter turn back, 0-255 in 16.16 */
int UTL_AngleMinus64(int angle)
{
    int turned;

    turned = angle - 0x400000;
    if (turned < 0) {
        turned = angle + 0xc00000;
    }
    return turned;
}

/* 0x439190
   The opposite angle, 0-255 in 16.16 */
int UTL_AngleMinus128(int angle)
{
    int turned;

    turned = angle - 0x800000;
    if (turned < 0) {
        turned = angle + 0x800000;
    }
    return turned;
}

/* 0x4391B0
   A quarter turn further, 0-255 in 16.16 */
int UTL_AnglePlus64(int angle)
{
    int turned;

    turned = angle - 0xc00000;
    if (turned < 0) {
        turned = angle + 0x400000;
    }
    return turned;
}
