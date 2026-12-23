#include "gex.h"

/* 0x43CCA0
   Scenery (type 0): scn_frameSpeed = animation speed in frames per tick, 16.16; 0 = 1/4 */
void SceneryInit(Scenery *obj, int bRemoved)
{
    bool bHasScript;
    GXLoadObject *loadData;
    byte **pFirst;
    byte *script;
    byte ***scripts;

    bHasScript = false;
    loadData = obj->gob_objectLoadData;
    scripts = loadData->gxlob_scripts;
    if (scripts != NULL && (pFirst = *scripts) != NULL && (script = *pFirst) != NULL) {
        bHasScript = true;
        obj->gob_scripts[0].gas_scriptPtr = script;
        script = (*loadData->gxlob_scripts)[1];
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = script;
        }
    }
    if (bHasScript) {
        obj->scn_frameSpeed = 0;
        return;
    }
    if (obj->scn_frameSpeed == 0) {
        obj->scn_frameSpeed = 0x4000;
    }
}

/* 0x43CD00
   Scenery (type 0): animates; scripts are loaded but never run */
void SceneryDoit(Scenery *obj)
{
    int value;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0 && obj->scn_frameSpeed != 0) {
        value = obj->scn_frameSpeed + obj->scn_frameClock;
        obj->scn_frameClock = value;
        if (value >= 0x10000) {
            obj->scn_frameClock = value - 0x10000;
            obj->gob_currentFrameIndex++;
        }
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
    bool bHasScript;
    GXLoadObject *loadData;
    byte **pFirst;
    byte *script;
    byte ***scripts;

    bHasScript = false;
    loadData = obj->gob_objectLoadData;
    scripts = loadData->gxlob_scripts;
    if (scripts != NULL && (pFirst = *scripts) != NULL && (script = *pFirst) != NULL) {
        bHasScript = true;
        obj->gob_scripts[0].gas_scriptPtr = script;
        script = (*loadData->gxlob_scripts)[1];
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = script;
        }
    }
    if (bHasScript) {
        obj->plt_frameSpeed = 0;
    }
    else if (obj->plt_frameSpeed == 0) {
        obj->plt_frameSpeed = GEX_POS(0.25);
    }
    GOB_InitPath(obj);
}

/* 0x43CE90
   Platform (type 89): moves along the path if plt_path is set, runs both scripts, no events */
void PlatformScriptedDoit(Platform *obj)
{
    int value;
    byte *script;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        if (obj->plt_path != NULL) {
            PlatformPathMove(obj);
        }
        script = obj->gob_scripts[0].gas_scriptPtr;
        if (script != NULL) {
            obj->gob_scripts[0].gas_scriptPtr = SCRIPT_Interpret((GXObject *)obj, obj->gob_scripts, script);
        }
        script = obj->gob_scripts[1].gas_scriptPtr;
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = SCRIPT_Interpret((GXObject *)obj, obj->gob_scripts + 1, script);
        }
        /* gob_yVel is only the frame timer here */
        if (obj->plt_frameSpeed != 0) {
            value = obj->plt_frameSpeed + obj->gob_yVel;
            obj->gob_yVel = value;
            if (value >= 0x10000) {
                obj->gob_yVel = value - 0x10000;
                obj->gob_currentFrameIndex++;
            }
        }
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
    bool bHasScript;
    GXLoadObject *loadData;
    byte **pFirst;
    byte *script;
    byte ***scripts;

    bHasScript = false;
    loadData = obj->gob_objectLoadData;
    scripts = loadData->gxlob_scripts;
    if (scripts != NULL && (pFirst = *scripts) != NULL && (script = *pFirst) != NULL) {
        bHasScript = true;
        obj->gob_scripts[0].gas_scriptPtr = script;
        script = (*loadData->gxlob_scripts)[1];
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = script;
        }
    }
    if (bHasScript) {
        obj->plt_frameSpeed = 0;
    }
    else if (obj->plt_frameSpeed == 0) {
        obj->plt_frameSpeed = GEX_POS(0.25);
    }
    GOB_InitPath(obj);
}

/* 0x43D050
   Hazard (type 90): runs both scripts, then moves along the path; no events */
void HazardScriptedDoit(Platform *obj)
{
    int value;
    byte *script;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        script = obj->gob_scripts[0].gas_scriptPtr;
        if (script != NULL) {
            obj->gob_scripts[0].gas_scriptPtr = SCRIPT_Interpret((GXObject *)obj, obj->gob_scripts, script);
        }
        script = obj->gob_scripts[1].gas_scriptPtr;
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = SCRIPT_Interpret((GXObject *)obj, obj->gob_scripts + 1, script);
        }
        /* gob_yVel is only the frame timer here */
        if (obj->plt_frameSpeed != 0) {
            value = obj->plt_frameSpeed + obj->gob_yVel;
            obj->gob_yVel = value;
            if (value >= 0x10000) {
                obj->gob_yVel = value - 0x10000;
                obj->gob_currentFrameIndex++;
            }
        }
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

/* 0x43D1E0
   Platform (type 120): the path can come from the first frame */
void PlatformPathInit(Platform *obj, int bRemoved)
{
    GXObFrame *frame;

    frame = **obj->gob_objectLoadData->gxlob_anims;
    if (frame != NULL && (frame->gxfrm_left & FRM_HAS_PATH) != 0) {
        obj->plt_path = (ObjPath *)frame->gxfrm_path;
    }
    if (obj->plt_frameSpeed == 0) {
        obj->plt_frameSpeed = GEX_POS(0.25);
    }
    GOB_InitPath(obj);
}

/* 0x43D230
   Platform (type 120): moves along the path, animates */
void PlatformPathDoit(Platform *obj)
{
    int value;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        if (obj->plt_path != NULL) {
            PlatformPathMove(obj);
        }
        if (obj->plt_frameSpeed != 0) {
            value = obj->plt_frameSpeed + obj->gob_yVel;
            obj->gob_yVel = value;
            if (value >= 0x10000) {
                obj->gob_yVel = value - 0x10000;
                obj->gob_currentFrameIndex++;
            }
        }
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
    bool bHasScript;
    GXLoadObject *loadData;
    byte **pFirst;
    byte *script;
    byte ***scripts;

    bHasScript = false;
    loadData = obj->gob_objectLoadData;
    frame = GOB_GetFrame((GXObject *)obj);
    if (frame != NULL && (frame->gxfrm_left & FRM_HAS_PATH) != 0) {
        obj->plt_path = (ObjPath *)frame->gxfrm_path;
    }
    scripts = loadData->gxlob_scripts;
    if (scripts != NULL && (pFirst = *scripts) != NULL && (script = *pFirst) != NULL) {
        bHasScript = true;
        obj->gob_scripts[0].gas_scriptPtr = script;
        script = (*loadData->gxlob_scripts)[1];
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = script;
        }
    }
    if (bHasScript) {
        obj->plt_frameSpeed = 0;
    }
    else if (obj->plt_frameSpeed == 0) {
        obj->plt_frameSpeed = GEX_POS(0.25);
    }
    GOB_InitPath(obj);
}

/* 0x43D3E0
   Hazard (type 121): moves along the path, animates */
void HazardPathDoit(Platform *obj)
{
    int value;
    byte *script;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        script = obj->gob_scripts[0].gas_scriptPtr;
        if (script != NULL) {
            obj->gob_scripts[0].gas_scriptPtr = SCRIPT_Interpret((GXObject *)obj, obj->gob_scripts, script);
        }
        script = obj->gob_scripts[1].gas_scriptPtr;
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = SCRIPT_Interpret((GXObject *)obj, obj->gob_scripts + 1, script);
        }
        /* gob_yVel is only the frame timer here */
        if (obj->plt_frameSpeed != 0) {
            value = obj->plt_frameSpeed + obj->gob_yVel;
            obj->gob_yVel = value;
            if (value >= 0x10000) {
                obj->gob_yVel = value - 0x10000;
                obj->gob_currentFrameIndex++;
            }
        }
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

/* 0x43D570
   Object init of a rez-in portal door: when the level is set up, the one matching iDoorIdx becomes the start
   (iStartDoorType 0) */
void PortalDoorInit(PortalDoor *obj)
{
    int dist;

    if (bIntroduceAllImmediate == 0) {
        if (obj->pdo_doorId == iArrivalDoor) {
            iArrivalDoor = -2;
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
        iStartDoorType = 0;
        dist = GOB_GetNearestContourDist(pLevData, (GXObject *)obj);
        if (abs(dist) < GEX_POS(90)) {
            iDoorPosY += dist;
        }
    }
    GOB_RemoveMapObject((GXObject *)obj);
}

/* 0x43D630
   Types 218 and 219: position from the clock. smv_rangeX/smv_rangeY = size in x/y, smv_speedX/smv_speedY =
   speed, smv_sineFlags bit 1/2 = sine instead of a straight line */
void SineMoveDoit(SineMover *obj)
{
    uint phase;
    int offset;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        if (obj->smv_frameSpeed != 0) {
            obj->smv_frameClock += obj->smv_frameSpeed;
            if (obj->smv_frameClock >= FIXED(1)) {
                obj->smv_frameClock -= FIXED(1);
                obj->gob_currentFrameIndex++;
            }
        }
        /* x: straight there and back, or a sine wave */
        if (obj->smv_rangeX != 0) {
            phase = ((((obj->smv_phases >> 16) + uTimer) & 0xffff) * obj->smv_speedX) >> 16;
            if ((obj->smv_sineFlags & 1) == 0) {
                phase &= 0x1ff;
                /* Second half: back again */
                if (phase >= 256) {
                    phase = 512 - phase;
                }
                offset = obj->smv_rangeX * phase * 256 - obj->smv_rangeX * 0x8000;
            }
            else {
                offset = (obj->smv_rangeX >> 1) * UTL_Sin(phase);
            }
            obj->gob_xpos = obj->smv_centreX + offset;
        }
        /* The same for y */
        if (obj->smv_rangeY != 0) {
            phase = (((obj->smv_phases + uTimer) & 0xffff) * obj->smv_speedY) >> 16;
            if ((obj->smv_sineFlags & 2) == 0) {
                phase &= 0x1ff;
                if (phase >= 256) {
                    phase = 512 - phase;
                }
                offset = obj->smv_rangeY * phase * 256 - obj->smv_rangeY * 0x8000;
            }
            else {
                offset = (obj->smv_rangeY >> 1) * UTL_Sin(phase);
            }
            obj->gob_ypos = obj->smv_centreY + offset;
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
