#include "gex.h"

/* 0x43B3C0
   Morphina, boss of "Spin-N-Puke" (type 258). The placed object (mor_part = 0x40) only controls; it adds the
   visible one, pMorphina.
   mor_screenX = x on the screen, mor_remoteKind = kind of the remote at the end */
void MorphinaInit(Morphina *obj, int bRemoved)
{
    /* The controller makes Morphina and resets the skulls */
    if (obj->mor_part == 0x40) {
        if (bRemoved == 0) {
            obj->gob_removeDist = 0x30000000;
            obj->gob_currentFrameGroup = 0;
            obj->gob_currentFrameIndex = 0;
            pMorphina = (Morphina *) GOB_AddObject(OBT_MORPHINA,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
            if ((GXObject *)pMorphina != NULL) {
                ((GXObject *)pMorphina)->gob_currentFrameGroup = 0;
                pMorphina->gob_currentFrameIndex = 0;
                pMorphina->gob_doitFunc = NULL;
                obj->gob_drawFunc = NULL;
                obj->gob_clidFunc = NULL;
                pMorphina->gob_removeDist = 0x30000000;
            }
            if ((pSkullWheel != NULL) && (pMorphina != NULL)) {
                GOB_PutObjectInfrontOfObject(pSkullWheel,(GXObject *)pMorphina);
            }
            bSkullsRise = 0;
            bSkullsTilt = 0;
            bSkullsOrbit = 0;
            iMorphinaUnused = 0;
            bSkullsFall = 0;
            bSkullsShoot = 0;
            bSkullsWaitForAim = 0;
            iSkullOffsetY = 0;
            iSkullFallVel = 0;
            iSkullFallAccl = 0;
            iSkullRadiusVel = 0;
            iSkullRadiusAccl = 0;
            bSkullTiltGrows = 0;
            iSkullTilt = 0;
            iWheelSpin = 0;
            iWheelSpinMax = 0;
            bWheelSpins = 0;
            bWheelStopping = 0;
            iSkullRadius = 0x180000;
            nMorphinaEndTicks = 0;
            GOB_SetObjectDisplayPriority((GXObject *)obj,0);
            pMorphinaRemote = NULL;
        }
        else {
            pMorphina = NULL;
        }
    }
    if (bRemoved == 0) {
        ScriptObjInit((GXObject *)obj,0);
    }
}

/* 0x43B510
   Smoke when Morphina burns: 10 frames, then gone */
void MorphinaSmokeDoit(Morphina *smoke)
{
    int value;

    value = smoke->mor_smokeTicks + -1;
    smoke->mor_smokeTicks = value;
    if (value < 1) {
        smoke->mor_smokeTicks = 3;
        value = smoke->gob_currentFrameIndex + 1;
        smoke->gob_currentFrameIndex = value;
        if (9 < value) {
            GOB_RemoveMapObject((GXObject *)smoke);
        }
    }
}

/* 0x43B550
   Burning Morphina */
void MorphinaBurnDraw(Morphina *obj)
{
    obj->gob_xpos = obj->mor_screenX + iCameraX;
    BurningObjDraw((BurningObj *)obj);
}

/* 0x43B570
   Smoke, the remote, and the item that shows the password on the map */
void MorphinaDefeated(Morphina *obj)
{
    Morphina *added;
    GXObject *remote;

    added = (Morphina *)GOB_AddObject(OBT_MORPHINA,pMorphina->gob_xpos,pMorphina->gob_ypos, pMorphina->gob_objectLoadData);
    if (added != NULL) {
        added->gob_currentFrameGroup = 8;
        added->gob_currentFrameIndex = 0;
        added->gob_doitFunc = (ObjectFunc *)MorphinaSmokeDoit;
        added->gob_clidFunc = NULL;
        added->mor_screenX = pMorphina->mor_screenX;
        /* BUG (seen in the game): meant the new smoke object. Its first frame lasts 1 tick and it stays behind
           Gex */
        obj->mor_smokeTicks = 3;
        GOB_PutObjectInfrontOfObject((GXObject *)obj,(GXObject *)pPlayer);
    }
    remote = (GXObject *) GOB_AddObjectByIndex (OBT_REMOTE,pMorphina->gob_xpos,pMorphina->gob_ypos, (ushort)obj->mor_remoteKind);
    if (remote != NULL) {
        pMorphinaRemote = remote;
        remote->gob_work5 = 3;
        GOB_PutObjectInfrontOfObject(remote,(GXObject *)pMorphina);
    }
    /* Kind 3: the password box on the map */
    PlayerAddHeldRemote(3);
}

/* 0x43B630
   Runs the script of Morphina and her orders (mor_order): 1 start the wheel, 2 raise the skulls, 3 drop the
   skulls, 4 defeated,
   5 top speed of the wheel = mor_orderArg. The answer comes in mor_answer: 201 = done, 200 = the skulls fly
   outwards */
void MorphinaDoit(Morphina *obj)
{
    CyanSkull **ppSkull;
    int angle;
    GXObject *skullObj;
    CyanSkull *skull;

    if (pMorphinaRemote != NULL) {
        pMorphinaRemote->gob_xpos = iCameraX + 0xa00000;
    }
    /* 30 ticks after her defeat nothing more happens */
    nMorphinaEndTicks--;
    if (nMorphinaEndTicks == 0) {
        obj->gob_drawFunc = NULL;
        obj->gob_clidFunc = NULL;
        nMorphinaEndTicks = 1;
        return;
    }
    if (obj->mor_part == 0x40) {
        ScriptObjDoit((GXObject *)pMorphina);
        if (pMorphina->gob_drawFunc != (ObjectFunc *)MorphinaBurnDraw) {
            switch(pMorphina->mor_order) {
            case 1:
                /* The wheel starts to turn */
                bWheelSpins = 1;
                pMorphina->mor_answer = 0xc9;
                break;
            case 2:
                /* Skulls come up from below the screen, 43 angle steps apart */
                angle = 0;
                ppSkull = apCyanSkulls;
                do {
                    (*ppSkull)->skl_angle = angle;
                    (*ppSkull)->skl_oldAngle = angle;
                    (*ppSkull)->gob_currentFrameIndex = 1;
                    skullObj = (GXObject *)*ppSkull;
                    if (ppSkull < apCyanSkulls + 4) {
                        if ((skullObj != NULL) && (pSkullWheel != NULL)) {
                            GOB_PutObjectInfrontOfObject(skullObj,pSkullWheel);
                        }
                    }
                    else if ((skullObj != NULL) && (pMorphina != NULL)) {
                        GOB_PutObjectBehindObject(skullObj,(GXObject *)pMorphina);
                    }
                    skull = *ppSkull;
                    angle += 0x2b;
                    ppSkull++;
                    skull->gob_flashTime = 100;
                } while (ppSkull < apCyanSkulls + 6);
                iSkullOffsetY = 0xdc0000;
                bSkullsRise = 1;
                iSkullTilt = 0x10;
                iSkullRadius = 0x180000;
                bSkullsTilt = 0;
                bSkullsOrbit = 0;
                bSkullTiltGrows = 0;
                break;
            case 3:
                /* Skulls fall down */
                ppSkull = apCyanSkulls;
                do {
                    skull = *ppSkull;
                    ppSkull++;
                    skull->gob_flashTime = 100;
                } while (ppSkull < apCyanSkulls + 6);
                iSkullFallAccl = 0xa000;
                bSkullsFall = 1;
                iSkullFallVel = 0;
                bSkullsOrbit = 0;
                bSkullsTilt = 0;
                break;
            case 4:
                /* Defeated: she burns, the wheel stops */
                pMorphina->gob_flags2 |= OB2_KEEP_BURNED;
                pMorphina->gob_drawFunc = (ObjectFunc *)MorphinaBurnDraw;
                pMorphina->mor_order = 0;
                pMorphina->mor_orderArg = 0;
                bWheelStopping = 1;
                MorphinaDefeated(obj);
                nMorphinaEndTicks = 0x1e;
                break;
            case 5:
                iWheelSpinMax = pMorphina->mor_orderArg;
            }
            if (pMorphina->mor_order != 0) {
                pMorphina->mor_order = 0;
                return;
            }
        }
    }
    else {
        ScriptObjDoit((GXObject *)obj);
    }
}

/* 0x43B890
   Stays at the same place on the screen; flashes when hit */
void MorphinaDraw(Morphina *obj)
{
    uint value;
    uint sign;

    obj->gob_xpos = obj->mor_screenX + iCameraX;
    value = obj->gob_flashTime - 1;
    obj->gob_flashTime = value;
    if ((int)value < 0) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        return;
    }
    sign = (int)value >> 0x1f;
    if (((value ^ sign) - sign & 1 ^ sign) == sign) {
        value = obj->gob_pixc;
        obj->gob_pixc = 0x1d001d00;
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_pixc = value;
        return;
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x43B900
   Like any script object */
void MorphinaClid(Morphina *obj, CollideInfo *clid)
{
    ScriptObjClid((GXObject *)obj,clid);
}
