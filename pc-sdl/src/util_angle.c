#include "gex.h"

/* 0x439110
   Length of a vector in 16.16 pixels from aiTableDistances. dx, dy are tiles between -8 and 8 */
int UTL_TableDistance(int dx, int dy)
{
    return FIXED(aiTableDistances[VECTOR_TABLE_INDEX(dx, dy)]);
}

/* 0x439130
   Direction of a vector plus a quarter turn, from aiTableAngles. dx, dy are 16.16 and must be between -8 and 8 */
int UTL_TableAngle(int dx, int dy)
{
    int angle;

    angle = aiTableAngles[VECTOR_TABLE_INDEX(GEX_POS_PIXEL(dx), GEX_POS_PIXEL(dy))] + DEGREES(90);
    if (angle >= DEGREES(360)) {
        angle -= DEGREES(360);
    }
    return FIXED(angle);
}

/* 0x439170
   A quarter turn back */
int UTL_AngleMinus64(int angle)
{
    angle -= GEX_ANGLE(90);
    if (angle < 0) {
        angle += GEX_ANGLE(360);
    }
    return angle;
}

/* 0x439190
   The opposite angle */
int UTL_AngleMinus128(int angle)
{
    angle -= GEX_ANGLE(180);
    if (angle < 0) {
        angle += GEX_ANGLE(360);
    }
    return angle;
}

/* 0x4391B0
   A quarter turn further */
int UTL_AnglePlus64(int angle)
{
    angle -= GEX_ANGLE(270);
    if (angle < 0) {
        angle += GEX_ANGLE(360);
    }
    return angle;
}
