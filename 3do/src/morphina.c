#include "gex.h"

#define MORPHINA_SMOKE_GROUP 8
#define SMOKE_FRAMES 10
#define SMOKE_TICKS_PER_FRAME 3

/* 0x52120
   Morphina, boss of "Spin-N-Puke" (type 258). The placed object (MORPHINA_CONTROLLER) only controls; it adds the
   visible one, pMorphina.
   mor_screenX = x on the screen, mor_remoteKind = kind of the remote at the end */
void MorphinaInit(Morphina *obj, int bRemoved)
{
    if (obj->mor_part == MORPHINA_CONTROLLER) {
        if (bRemoved == 0) {
            obj->gob_removeDist = REMOVE_DIST_NEVER;
            obj->gob_currentFrameGroup = 0;
            obj->gob_currentFrameIndex = 0;
            pMorphina = (Morphina *)GOB_AddObject(OBT_MORPHINA, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
            if (pMorphina != NULL) {
                pMorphina->gob_currentFrameGroup = 0;
                pMorphina->gob_currentFrameIndex = 0;
                pMorphina->gob_doitFunc = NULL;
                obj->gob_drawFunc = NULL;
                obj->gob_clidFunc = NULL;
                pMorphina->gob_removeDist = REMOVE_DIST_NEVER;
            }
            if (pSkullWheel != NULL && pMorphina != NULL) {
                GOB_PutObjectInfrontOfObject(pSkullWheel, (GXObject *)pMorphina);
            }
            bSkullsRise = 0;
            bSkullsTilt = 0;
            bSkullsOrbit = 0;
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
            iSkullRadius = SKULL_START_RADIUS;
            nMorphinaEndTicks = 0;
            GOB_SetObjectDisplayPriority((GXObject *)obj, 0);
            pMorphinaRemote = NULL;
        }
        else {
            pMorphina = NULL;
        }
    }
    if (bRemoved == 0) {
        ScriptObjInit((GXObject *)obj, 0);
    }
}

/* 0x52344
   Smoke when Morphina burns: 10 frames, then gone */
void MorphinaSmokeDoit(Morphina *smoke)
{
    smoke->mor_smokeTicks--;
    if (smoke->mor_smokeTicks <= 0) {
        smoke->mor_smokeTicks = SMOKE_TICKS_PER_FRAME;
        smoke->gob_currentFrameIndex++;
        if (smoke->gob_currentFrameIndex >= SMOKE_FRAMES) {
            GOB_RemoveMapObject((GXObject *)smoke);
        }
    }
}

/* 0x523A0
   Burning Morphina */
void MorphinaBurnDraw(Morphina *obj)
{
    obj->gob_xpos = obj->mor_screenX + iCameraX;
    BurningObjDraw((BurningObj *)obj);
}

/* 0x523DC
   Smoke, the remote, and the item that shows the password on the map */
void MorphinaDefeated(Morphina *obj)
{
    Morphina *smoke;
    Remote *remote;

    smoke = (Morphina *)GOB_AddObject(OBT_MORPHINA, pMorphina->gob_xpos, pMorphina->gob_ypos,
                                      pMorphina->gob_objectLoadData);
    if (smoke != NULL) {
        smoke->gob_currentFrameGroup = MORPHINA_SMOKE_GROUP;
        smoke->gob_currentFrameIndex = 0;
        smoke->gob_doitFunc = (ObjectFunc *)MorphinaSmokeDoit;
        smoke->gob_clidFunc = NULL;
        smoke->mor_screenX = pMorphina->mor_screenX;
        /* BUG (seen in the game): meant the new smoke object. Its first frame lasts 1 tick and it stays behind
           Gex */
        obj->mor_smokeTicks = SMOKE_TICKS_PER_FRAME;
        GOB_PutObjectInfrontOfObject((GXObject *)obj, (GXObject *)pPlayer);
    }
    remote = (Remote *)GOB_AddObjectByIndex(OBT_REMOTE, pMorphina->gob_xpos, pMorphina->gob_ypos,
                                            (ushort)obj->mor_remoteKind);
    if (remote != NULL) {
        pMorphinaRemote = (GXObject *)remote;
        remote->rem_dropState = RDS_REZZES_IN;
        GOB_PutObjectInfrontOfObject((GXObject *)remote, (GXObject *)pMorphina);
    }
    PlayerAddHeldRemote(RK_VIDEO_TAPE);
}

/* Skulls come up from below the screen */
static void MorphinaRaiseSkulls(void)
{
    int i;

    for (i = 0; i < NUM_SKULLS; i++) {
        apCyanSkulls[i]->skl_angle = i * SKULL_ANGLE_STEP;
        apCyanSkulls[i]->skl_oldAngle = i * SKULL_ANGLE_STEP;
        apCyanSkulls[i]->gob_currentFrameIndex = SKULL_FRAME_WHOLE;
        SKULL_PutInCircle(i);
        apCyanSkulls[i]->gob_flashTime = 100;
    }
    iSkullOffsetY = SKULLS_BELOW_SCREEN;
    bSkullsRise = 1;
    iSkullTilt = 16;
    iSkullRadius = SKULL_START_RADIUS;
    bSkullsTilt = 0;
    bSkullsOrbit = 0;
    bSkullTiltGrows = 0;
}

/* 0x524D4
   Runs the script of Morphina and her orders (E_MORORDER). The answer comes in mor_answer */
void MorphinaDoit(Morphina *obj)
{
    int i;

    if (pMorphinaRemote != NULL) {
        pMorphinaRemote->gob_xpos = iCameraX + SCREEN_MIDDLE_X;
    }
    /* 1 second after her defeat nothing more happens */
    nMorphinaEndTicks--;
    if (nMorphinaEndTicks == 0) {
        obj->gob_drawFunc = NULL;
        obj->gob_clidFunc = NULL;
        nMorphinaEndTicks = 1;
        return;
    }
    if (obj->mor_part != MORPHINA_CONTROLLER) {
        ScriptObjDoit((GXObject *)obj);
        return;
    }
    ScriptObjDoit((GXObject *)pMorphina);
    if (pMorphina->gob_drawFunc == (ObjectFunc *)MorphinaBurnDraw) {
        return;
    }
    switch (pMorphina->mor_order) {
    case MOO_START_WHEEL:
        bWheelSpins = 1;
        pMorphina->mor_answer = MOA_DONE;
        break;
    case MOO_RAISE_SKULLS:
        MorphinaRaiseSkulls();
        break;
    case MOO_DROP_SKULLS:
        for (i = 0; i < NUM_SKULLS; i++) {
            apCyanSkulls[i]->gob_flashTime = 100;
        }
        iSkullFallAccl = GEX_POS(0.625);
        bSkullsFall = 1;
        iSkullFallVel = 0;
        bSkullsOrbit = 0;
        bSkullsTilt = 0;
        break;
    case MOO_DEFEATED:
        /* She burns, the wheel stops */
        pMorphina->gob_flags2 |= OB2_KEEP_BURNED;
        pMorphina->gob_drawFunc = (ObjectFunc *)MorphinaBurnDraw;
        pMorphina->mor_order = 0;
        pMorphina->mor_orderArg = 0;
        bWheelStopping = 1;
        MorphinaDefeated(obj);
        nMorphinaEndTicks = TICKS_PER_SECOND;
        break;
    case MOO_WHEEL_SPEED:
        iWheelSpinMax = pMorphina->mor_orderArg;
    }
    if (pMorphina->mor_order != 0) {
        pMorphina->mor_order = 0;
    }
}

/* 0x52858
   Stays at the same place on the screen; flashes when hit */
void MorphinaDraw(Morphina *obj)
{
    int savedPixc;

    obj->gob_xpos = obj->mor_screenX + iCameraX;
    obj->gob_flashTime--;
    if (obj->gob_flashTime >= 0 && obj->gob_flashTime % 2 == 0) {
        savedPixc = obj->gob_pixc;
        obj->gob_pixc = PIXC_DOUBLE_BRIGHT;
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_pixc = savedPixc;
    }
    else {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
}

/* 0x528F4
   Like any script object */
void MorphinaClid(Morphina *obj, CollideInfo *clid)
{
    ScriptObjClid((GXObject *)obj, clid);
}
