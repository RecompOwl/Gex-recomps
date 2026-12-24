#include "gex.h"

/* 0x40F260
   Speeds the object up and moves it, not faster than gob_maxxVel */
void GOB_MoveX(GXObject *obj)
{
    obj->gob_xVel += obj->gob_xAccl;
    if (obj->gob_xVel > obj->gob_maxxVel) {
        obj->gob_xVel = obj->gob_maxxVel;
    }
    else if (obj->gob_xVel < -obj->gob_maxxVel) {
        obj->gob_xVel = -obj->gob_maxxVel;
    }
    obj->gob_xpos += obj->gob_xVel;
}

/* 0x40F2A0
   Speeds the object up and moves it, not faster than gob_maxyVel */
void GOB_MoveY(GXObject *obj)
{
    obj->gob_yVel += obj->gob_yAccl;
    if (obj->gob_yVel > obj->gob_maxyVel) {
        obj->gob_yVel = obj->gob_maxyVel;
    }
    else if (obj->gob_yVel < -obj->gob_maxyVel) {
        obj->gob_yVel = -obj->gob_maxyVel;
    }
    obj->gob_ypos += obj->gob_yVel;
}

/* 0x40F2E0
   Calls the init function of the object type: isRemoving 0 = object was made, 1 = object goes away */
void GOB_ExecInitFunc(GXObject *obj, int isRemoving)
{
    if (obj->gob_initFunc != NULL) {
        obj->gob_initFunc(obj, isRemoving);
    }
}
