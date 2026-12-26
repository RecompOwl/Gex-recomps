#include "gex.h"

/* 0x49B60
   Length of a vector in 16.16 pixels from aiTableDistances. dx, dy are tiles between -8 and 8 */
int UTL_TableDistance(int dx, int dy)
{
    return FIXED(aiTableDistances[VECTOR_TABLE_INDEX(dx, dy)]);
}

/* 0x49B94
   Direction of a vector plus a quarter turn, from aiTableAngles. dx, dy are 16.16.
   BUG: the table only has vectors between -8 and 8 pixels, but the sun snake moves up to 15 pixels per tick. The
   original then reads what lies around the table: aiTableDistances behind it, mostly zeros before it. The parts of the
   snake mostly keep their old angle in these ticks (SunSnakeTurnPart) */
int UTL_TableAngle(int dx, int dy)
{
    int index;
    int angle;

    index = VECTOR_TABLE_INDEX(GEX_POS_PIXEL(dx), GEX_POS_PIXEL(dy));
    if (index >= 0 && index < COUNT_OF(aiTableAngles)) {
        angle = aiTableAngles[index];
    }
    else if (index >= COUNT_OF(aiTableAngles) && index < COUNT_OF(aiTableAngles) + COUNT_OF(aiTableDistances)) {
        angle = aiTableDistances[index - COUNT_OF(aiTableAngles)];
    }
    else {
        angle = 0;
    }
    angle += DEGREES(90);
    if (angle >= DEGREES(360)) {
        angle -= DEGREES(360);
    }
    return FIXED(angle);
}

/* 0x49BE8
   A quarter turn back */
int UTL_AngleMinus64(int angle)
{
    angle -= GEX_ANGLE(90);
    if (angle < 0) {
        angle += GEX_ANGLE(360);
    }
    return angle;
}

/* 0x49C14
   The opposite angle */
int UTL_AngleMinus128(int angle)
{
    angle -= GEX_ANGLE(180);
    if (angle < 0) {
        angle += GEX_ANGLE(360);
    }
    return angle;
}

/* 0x49C40
   A quarter turn further */
int UTL_AnglePlus64(int angle)
{
    angle -= GEX_ANGLE(270);
    if (angle < 0) {
        angle += GEX_ANGLE(360);
    }
    return angle;
}
