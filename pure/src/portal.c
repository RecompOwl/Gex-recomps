#include "gex.h"

/* Red from full to almost black and back */
#define PULSE_RED(red) (RGB555_TRANSPARENT | (red))
static const ushort auPulseReds[] = {
    PULSE_RED(31), PULSE_RED(29), PULSE_RED(27),  PULSE_RED(25), PULSE_RED(23), PULSE_RED(21), PULSE_RED(19),
    PULSE_RED(17), PULSE_RED(15), PULSE_RED(13),  PULSE_RED(11), PULSE_RED(9),  PULSE_RED(7),  PULSE_RED(5),
    PULSE_RED(3),  PULSE_RED(1),  PULSE_RED(3),   PULSE_RED(5),  PULSE_RED(7),  PULSE_RED(9),  PULSE_RED(11),
    PULSE_RED(13), PULSE_RED(15), PULSE_RED(17),  PULSE_RED(19), PULSE_RED(21), PULSE_RED(23), PULSE_RED(25),
    PULSE_RED(27), PULSE_RED(29), COLOUR_LIST_END};

/* 0x433E60
   Draw of the rez portal: spun and scaled by iPortalXScale/YScale while pdo_spinFlag is PORTAL_SPINS */
void PortalDraw(PortalDoor *obj)
{
    if (obj->pdo_spinFlag == PORTAL_SPINS) {
        obj->gob_xScale = iPortalXScale;
        obj->gob_yScale = iPortalYScale;
        /* So little that nobody sees it */
        obj->gob_angle += FIXED(1) / 256;
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        return;
    }
    ScriptObjDraw((GXObject *)obj);
}

/* 0x433EC0
   Draws the object, then a half transparent red copy that gets darker and brighter again (30 steps of 3
   ticks). For OB2_PULSE_RED */
void DrawPulsingRed(GXObject *obj)
{
    void *savedPlut;
    uint savedPixc;
    int savedX;
    int savedY;
    ushort red;
    int i;

    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedPlut = obj->gob_plut;
    savedPixc = obj->gob_pixc;
    /* First the normal picture */
    GOB_DisplayObjectScaleAndRotate(obj);
    red = auPulseReds[iPulseStep];
    if (red == COLOUR_LIST_END) {
        iPulseStep = 0;
        red = auPulseReds[0];
    }
    /* Palette with one red for all colours */
    oPulsePlut.header = PLUT_NOT_CACHED | PLUT_IS_16;
    for (i = 0; i < _countof(oPulsePlut.colours); i++) {
        oPulsePlut.colours[i] = red;
    }
    oPulsePlut.colours[0] = 0;
    obj->gob_plut = oPulsePlut.colours;
    nPulseTicks--;
    if (nPulseTicks <= 0) {
        nPulseTicks = 3;
        iPulseStep++;
    }
    /* Then the same picture in red over it */
    obj->gob_pixc = PIXC_GLOW;
    GOB_DisplayObjectScaleAndRotate(obj);
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    obj->gob_plut = savedPlut;
    obj->gob_pixc = savedPixc;
}
