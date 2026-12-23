#include "gex.h"

/* 0x433E60
   Draw of the rez portal: spun and scaled by iPortalXScale/YScale while pdo_spinFlag is 0x80000000 */
void PortalDraw(PortalDoor *obj)
{
    if (obj->pdo_spinFlag == -0x80000000) {
        obj->gob_xScale = iPortalXScale;
        obj->gob_yScale = iPortalYScale;
        obj->gob_angle += 0x100;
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
    static const ushort reds[31] = {0x801f, 0x801d, 0x801b, 0x8019, 0x8017, 0x8015, 0x8013, 0x8011,
                                    0x800f, 0x800d, 0x800b, 0x8009, 0x8007, 0x8005, 0x8003, 0x8001,
                                    0x8003, 0x8005, 0x8007, 0x8009, 0x800b, 0x800d, 0x800f, 0x8011,
                                    0x8013, 0x8015, 0x8017, 0x8019, 0x801b, 0x801d, 0xffff};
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
    red = reds[iPulseStep];
    if (red == 0xffff) {
        /* End of the list: start again */
        iPulseStep = 0;
        red = reds[0];
    }
    /* Palette with one red for all colours (0 stays transparent) */
    oPulsePlut.header = 0xffffff00;
    for (i = 0; i < 32; i++) {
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
    obj->gob_pixc = 0x1f801f80;
    GOB_DisplayObjectScaleAndRotate(obj);
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    obj->gob_plut = savedPlut;
    obj->gob_pixc = savedPixc;
}
