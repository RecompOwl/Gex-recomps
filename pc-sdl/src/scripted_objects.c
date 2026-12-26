#include "gex.h"

/* Animation speed from the map; the scripts do the animation themselves */
static int ScriptedFrameSpeed(GXObject *obj, int speed)
{
    if (GOB_LoadScripts(obj)) {
        return 0;
    }
    return speed != 0 ? speed : DEFAULT_FRAME_SPEED;
}

/* Animation with a speed in frames per tick */
static void ScriptedAnimate(GXObject *obj, int speed, int *clock)
{
    if (speed != 0) {
        *clock += speed;
        if (*clock >= FIXED(1)) {
            *clock -= FIXED(1);
            obj->gob_currentFrameIndex++;
        }
    }
}

/* Both scripts, without the events */
static void ScriptedRunScripts(GXObject *obj)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (obj->gob_scripts[i].gas_scriptPtr != NULL) {
            obj->gob_scripts[i].gas_scriptPtr =
                SCRIPT_Interpret(obj, &obj->gob_scripts[i], obj->gob_scripts[i].gas_scriptPtr);
        }
    }
}

static void HazardHurtsGex(Platform *obj, CollideInfo *clid)
{
    uint otherArea;
    uint ownArea;

    if (clid->cld_small != 0) {
        ownArea = HIT_AREA_TYPE(obj->gob_phaClid);
        otherArea = HIT_AREA_TYPE(obj->gob_phaClidWith);
        if (obj->gob_pgobClidWith == (GXObject *)pPlayer &&
            (ownArea == HA_ATTACK || ownArea == HA_ATTACK_NO_BOUNCE ||
             ((ownArea == HA_BODY || ownArea == HA_BODY_NO_BOUNCE) &&
              (otherArea == HA_BODY || otherArea == HA_BODY_NO_BOUNCE)))) {
            PlayerTakeHit();
        }
    }
}

/* 0x43CCA0
   Scenery (type 0): scn_frameSpeed = animation speed in frames per tick, 16.16 */
void SceneryInit(Scenery *obj, int bRemoved)
{
    obj->scn_frameSpeed = ScriptedFrameSpeed((GXObject *)obj, obj->scn_frameSpeed);
}

/* 0x43CD00
   Scenery (type 0): animates; scripts are loaded but never run */
void SceneryDoit(Scenery *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        ScriptedAnimate((GXObject *)obj, obj->scn_frameSpeed, &obj->scn_frameClock);
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43CDE0
   Normal draw, with TV static if OB2_REZZIFY is set */
void SceneryDraw(Scenery *obj)
{
    if ((obj->gob_flags2 & OB2_REZZIFY) != 0) {
        GOB_RezzifyObject((GXObject *)obj);
    }
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x43CE10
   Object type 0: empty */
void SceneryClid(Scenery *obj, CollideInfo *clid)
{
}

/* 0x43CE20
   Platform with script and path (type 89, never placed) */
void PlatformScriptedInit(Platform *obj, int bRemoved)
{
    obj->plt_frameSpeed = ScriptedFrameSpeed((GXObject *)obj, obj->plt_frameSpeed);
    GOB_InitPath(obj);
}

/* 0x43CE90
   Platform (type 89): moves along the path if plt_path is set, runs both scripts, no events */
void PlatformScriptedDoit(Platform *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        if (obj->plt_path != NULL) {
            PlatformPathMove(obj);
        }
        ScriptedRunScripts((GXObject *)obj);
        /* gob_yVel is only the frame timer here */
        ScriptedAnimate((GXObject *)obj, obj->plt_frameSpeed, &obj->gob_yVel);
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43CFB0
   Normal draw */
void PlatformScriptedDraw(Platform *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x43CFC0
   Object type 89: platform */
void PlatformScriptedClid(Platform *obj, CollideInfo *clid)
{
    PlatformClid(obj, clid);
}

/* 0x43CFE0
   Hazard (type 90): script and path */
void HazardScriptedInit(Platform *obj, int bRemoved)
{
    obj->plt_frameSpeed = ScriptedFrameSpeed((GXObject *)obj, obj->plt_frameSpeed);
    GOB_InitPath(obj);
}

/* 0x43D050
   Hazard (type 90): runs both scripts, then moves along the path; no events */
void HazardScriptedDoit(Platform *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        ScriptedRunScripts((GXObject *)obj);
        ScriptedAnimate((GXObject *)obj, obj->plt_frameSpeed, &obj->gob_yVel);
        PlatformPathMove(obj);
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43D160
   Normal draw */
void HazardScriptedDraw(Platform *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x43D170
   Object type 90: hurts Gex */
void HazardScriptedClid(Platform *obj, CollideInfo *clid)
{
    HazardHurtsGex(obj, clid);
}

/* 0x43D1E0
   Platform (type 120): the path can come from the first frame */
void PlatformPathInit(Platform *obj, int bRemoved)
{
    GXObFrame *frame;

    frame = GOB_GetAnimFrame(obj->gob_objectLoadData, 0, 0);
    if (frame != NULL && (frame->gxfrm_left & FRM_HAS_PATH) != 0) {
        obj->plt_path = frame->gxfrm_path;
    }
    if (obj->plt_frameSpeed == 0) {
        obj->plt_frameSpeed = DEFAULT_FRAME_SPEED;
    }
    GOB_InitPath(obj);
}

/* 0x43D230
   Platform (type 120): moves along the path, animates */
void PlatformPathDoit(Platform *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        if (obj->plt_path != NULL) {
            PlatformPathMove(obj);
        }
        ScriptedAnimate((GXObject *)obj, obj->plt_frameSpeed, &obj->gob_yVel);
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43D320
   Normal draw */
void PlatformPathDraw(Platform *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x43D330
   Object types 120 and 218: platform */
void PlatformPathClid(Platform *obj, CollideInfo *clid)
{
    PlatformClid(obj, clid);
}

/* 0x43D350
   Hazard (type 121): the path can come from the frame */
void HazardPathInit(Platform *obj, int bRemoved)
{
    GXObFrame *frame;

    frame = GOB_GetFrame((GXObject *)obj);
    if (frame != NULL && (frame->gxfrm_left & FRM_HAS_PATH) != 0) {
        obj->plt_path = frame->gxfrm_path;
    }
    obj->plt_frameSpeed = ScriptedFrameSpeed((GXObject *)obj, obj->plt_frameSpeed);
    GOB_InitPath(obj);
}

/* 0x43D3E0
   Hazard (type 121): moves along the path, animates */
void HazardPathDoit(Platform *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        ScriptedRunScripts((GXObject *)obj);
        ScriptedAnimate((GXObject *)obj, obj->plt_frameSpeed, &obj->gob_yVel);
        PlatformPathMove(obj);
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43D4F0
   Normal draw */
void HazardPathDraw(Platform *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x43D500
   Object types 121 and 219: hurts Gex */
void HazardPathClid(Platform *obj, CollideInfo *clid)
{
    HazardHurtsGex(obj, clid);
}

/* 0x43D570
   Object init of a rez-in portal door: when the level is set up, the one matching iDoorIdx becomes the start */
void PortalDoorInit(PortalDoor *obj, int bRemoved)
{
    int dist;

    if (bIntroduceAllImmediate == 0) {
        if (obj->pdo_doorId == iArrivalDoor) {
            iArrivalDoor = DOOR_ARRIVED;
            obj->pdo_bArrived = 1;
        }
        ScriptObjInit((GXObject *)obj, 0);
        return;
    }
    if (obj->pdo_doorId == iDoorIdx) {
        iStartDoorX = obj->gob_xpos;
        iStartDoorY = obj->gob_ypos;
        iDoorPosX = obj->gob_xpos;
        obj->gob_ypos += GEX_POS(32);
        iDoorPosY = obj->gob_ypos;
        iStartDoorType = DOOR_PORTAL;
        dist = GOB_GetNearestContourDist(pLevData, (GXObject *)obj);
        if (abs(dist) < GEX_POS(90)) {
            iDoorPosY += dist;
        }
    }
    GOB_RemoveMapObject((GXObject *)obj);
}

/* Distance to the centre of the swing at a time. range in pixels */
static int SineMoveGetOffset(int range, uint time, int speed, int bSine)
{
    uint phase;

    phase = FIXED_INT((time & 0xffff) * speed);
    if (bSine != 0) {
        return (range >> 1) * UTL_Sin(phase);
    }
    /* Straight there and back in 512 steps */
    phase %= 512;
    if (phase >= 256) {
        phase = 512 - phase;
    }
    return range * (phase * (FIXED(1) / 256) - FIXED(0.5));
}

/* 0x43D630
   Types 218 and 219: position from the clock. smv_rangeX/smv_rangeY = size in x/y, smv_speedX/smv_speedY =
   speed, smv_phases = start time (x in the upper, y in the lower half), smv_sineFlags = SMF_* */
void SineMoveDoit(SineMover *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        ScriptedAnimate((GXObject *)obj, obj->smv_frameSpeed, &obj->smv_frameClock);
        if (obj->smv_rangeX != 0) {
            obj->gob_xpos = obj->smv_centreX + SineMoveGetOffset(obj->smv_rangeX, (obj->smv_phases >> 16) + uTimer,
                                                                 obj->smv_speedX, obj->smv_sineFlags & SMF_SINE_X);
        }
        if (obj->smv_rangeY != 0) {
            obj->gob_ypos = obj->smv_centreY + SineMoveGetOffset(obj->smv_rangeY, obj->smv_phases + uTimer,
                                                                 obj->smv_speedY, obj->smv_sineFlags & SMF_SINE_Y);
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43DAD0
   Types 218 and 219: remembers the centre of the swing */
void SineMoveInit(SineMover *obj, int bRemoved)
{
    obj->smv_centreX = obj->gob_xpos;
    obj->smv_centreY = obj->gob_ypos;
}
