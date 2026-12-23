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
    uint red;
    int n;
    uint *dst;
    ushort reds [31];
    uint origPixc;
    void *origPlut;
    int origX;
    int origY;

    reds[1] = 0x801d;
    reds[2] = 0x801b;
    reds[0] = 0x801f;
    reds[3] = 0x8019;
    reds[4] = 0x8017;
    reds[6] = 0x8013;
    reds[5] = 0x8015;
    reds[8] = 0x800f;
    reds[9] = 0x800d;
    reds[10] = 0x800b;
    reds[0xb] = 0x8009;
    reds[0xc] = 0x8007;
    reds[0xd] = 0x8005;
    reds[0xe] = 0x8003;
    reds[0xf] = 0x8001;
    reds[0x10] = 0x8003;
    reds[0x11] = 0x8005;
    reds[0x12] = 0x8007;
    reds[0x13] = 0x8009;
    reds[0x14] = 0x800b;
    reds[0x15] = 0x800d;
    reds[0x16] = 0x800f;
    reds[0x19] = 0x8015;
    reds[7] = 0x8011;
    reds[0x17] = 0x8011;
    reds[0x18] = 0x8013;
    reds[0x1e] = 0xffff;
    reds[0x1a] = 0x8017;
    reds[0x1b] = 0x8019;
    origX = obj->gob_xpos;
    reds[0x1c] = 0x801b;
    origPlut = obj->gob_plut;
    reds[0x1d] = 0x801d;
    origPixc = obj->gob_pixc;
    origY = obj->gob_ypos;
    /* First the normal picture */
    GOB_DisplayObjectScaleAndRotate(obj);
    red = *(uint *)(reds + iPulseStep) & 0xffff;
    /* End of the list: start again */
    if (red == 0xffff) {
        iPulseStep = 0;
        red = 0x801f;
    }
    /* Palette with one red for all colours (0 stays transparent) */
    iPulsePlutHeader = -0x100;
    dst = (uint *)auPulsePlut;
    for (n = 0x10; n != 0; n--) {
        *dst = red | red << 0x10;
        dst++;
    }
    auPulsePlut[0] = 0;
    obj->gob_plut = auPulsePlut;
    nPulseTicks--;
    if (nPulseTicks < 1) {
        nPulseTicks = 3;
        iPulseStep++;
    }
    /* Then the same picture in red over it */
    obj->gob_pixc = 0x1f801f80;
    GOB_DisplayObjectScaleAndRotate(obj);
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
    obj->gob_plut = origPlut;
    obj->gob_pixc = origPixc;
}
