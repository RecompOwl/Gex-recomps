#include "gex.h"

/* 0x40F260
   XVel += xAccl, clamped to +-maxxVel; xpos += xVel */
void GOB_MoveX(GXObject *obj)
{
    int limit;
    int newVel;
    int maxVel;

    newVel = obj->gob_xAccl + obj->gob_xVel;
    maxVel = obj->gob_maxxVel;
    obj->gob_xVel = newVel;
    limit = maxVel;
    if ((maxVel < newVel) || (limit = -maxVel, -newVel != maxVel && newVel <= limit)) {
        obj->gob_xVel = limit;
    }
    obj->gob_xpos += obj->gob_xVel;
}

/* 0x40F2A0
   YVel += yAccl, clamped to +-maxyVel; ypos += yVel */
void GOB_MoveY(GXObject *obj)
{
    int limit;
    int newVel;
    int maxVel;

    newVel = obj->gob_yAccl + obj->gob_yVel;
    maxVel = obj->gob_maxyVel;
    obj->gob_yVel = newVel;
    limit = maxVel;
    if ((maxVel < newVel) || (limit = -maxVel, -newVel != maxVel && newVel <= limit)) {
        obj->gob_yVel = limit;
    }
    obj->gob_ypos += obj->gob_yVel;
}

/* 0x40F2E0
   Calls the init function of the object type: isRemoving 0 = object was made, 1 = object goes away */
void GOB_ExecInitFunc(GXObject *obj, int isRemoving)
{
    if (obj->gob_initFunc != NULL) {
        (*obj->gob_initFunc)(obj,isRemoving);
    }
}
