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
    E_OB2 flags2;
    int value;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0 && obj->scn_frameSpeed != 0) {
        value = obj->scn_frameSpeed + obj->scn_frameClock;
        obj->scn_frameClock = value;
        if (value >= 0x10000) {
            obj->scn_frameClock = value - 0x10000;
            obj->gob_currentFrameIndex++;
        }
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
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
        obj->plt_frameSpeed = 0x4000;
    }
    GOB_InitPath(obj);
}

/* 0x43CE90
   Platform (type 89): moves along the path if plt_path is set, runs both scripts, no events */
void PlatformScriptedDoit(Platform *obj)
{
    E_OB2 flags2;
    int value;
    byte *script;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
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
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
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
        obj->plt_frameSpeed = 0x4000;
    }
    GOB_InitPath(obj);
}

/* 0x43D050
   Hazard (type 90): runs both scripts, then moves along the path; no events */
void HazardScriptedDoit(Platform *obj)
{
    E_OB2 flags2;
    int value;
    byte *script;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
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
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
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
        ownArea = obj->gob_phaClid->gxha_left & 0xffff;
        otherArea = obj->gob_phaClidWith->gxha_left & 0xffff;
        if (obj->gob_pgobClidWith == (GXObject *)pPlayer &&
            (ownArea == 1 || ownArea == 7 || ((ownArea == 0 || ownArea == 8) && (otherArea == 0 || otherArea == 8)))) {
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
    if (frame != NULL && (frame->gxfrm_left & 1) != 0) {
        obj->plt_path = (ObjPath *)frame->gxfrm_path;
    }
    if (obj->plt_frameSpeed == 0) {
        obj->plt_frameSpeed = 0x4000;
    }
    GOB_InitPath(obj);
}

/* 0x43D230
   Platform (type 120): moves along the path, animates */
void PlatformPathDoit(Platform *obj)
{
    E_OB2 flags2;
    int value;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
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
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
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
    if (frame != NULL && (frame->gxfrm_left & 1) != 0) {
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
        obj->plt_frameSpeed = 0x4000;
    }
    GOB_InitPath(obj);
}

/* 0x43D3E0
   Hazard (type 121): moves along the path, animates */
void HazardPathDoit(Platform *obj)
{
    E_OB2 flags2;
    int value;
    byte *script;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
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
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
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
        ownArea = obj->gob_phaClid->gxha_left & 0xffff;
        otherArea = obj->gob_phaClidWith->gxha_left & 0xffff;
        if (obj->gob_pgobClidWith == (GXObject *)pPlayer &&
            (ownArea == 1 || ownArea == 7 || ((ownArea == 0 || ownArea == 8) && (otherArea == 0 || otherArea == 8)))) {
            PlayerTakeHit();
        }
    }
}

/* 0x43D570
   Object init of a rez-in portal door: when the level is set up, the one matching iDoorIdx becomes the start
   (iStartDoorType 0) */
void PortalDoorInit(PortalDoor *obj)
{
    uint dist;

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
        obj->gob_ypos += 0x200000;
        iDoorPosY = obj->gob_ypos;
        iStartDoorType = 0;
        dist = GOB_GetNearestContourDist(pLevData, (GXObject *)obj);
        if ((int)((dist ^ ((int)dist >> 31)) - ((int)dist >> 31)) < 0x5a0000) {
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
    int offset;
    uint phase;
    E_OB2 flags2;
    int negSine;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) != 0) {
        /* nothing */
    }
    else {
        if (obj->smv_frameSpeed != 0) {
            offset = obj->smv_frameSpeed + obj->smv_frameClock;
            obj->smv_frameClock = offset;
            if (offset >= 0x10000) {
                obj->smv_frameClock = offset - 0x10000;
                obj->gob_currentFrameIndex++;
            }
        }
        /* x: straight there and back, or a sine wave */
        offset = obj->smv_rangeX;
        if (offset != 0) {
            if ((obj->smv_sineFlags & 1) == 0) {
                phase = (((((obj->smv_phases >> 16) + uTimer) & 0xffff) * obj->smv_speedX) & 0x1ff0000) >> 16;
                /* Second half: back again */
                if (phase >= 256) {
                    phase = 0x200 - phase;
                }
                offset = offset * phase * 256 + offset * -0x8000;
            }
            else {
                phase = (((((obj->smv_phases >> 16) + uTimer) & 0xffff) * obj->smv_speedX) & 0xff0000) >> 16;
                if (phase <= 256) {
                    if (phase > 128) {
                        if ((int)(phase - 128) > 0x40) {
                            negSine = aiSinQuarter[0x100 - phase];
                            goto LAB_0043d86e;
                        }
                        negSine = aiSinQuarter[phase - 128];
                        goto LAB_0043d86e;
                    }
                    if (phase <= 64) {
                        phase = aiSinQuarter[phase];
                    }
                    else {
                        phase = aiSinQuarter[128 - phase];
                    }
                }
                else if (phase <= 128) {
                    if (phase <= 64) {
                        phase = aiSinQuarter[phase];
                    }
                    else {
                        phase = aiSinQuarter[128 - phase];
                    }
                }
                else {
                    if ((int)(phase - 128) <= 0x40) {
                        negSine = aiSinQuarter[phase - 128];
                    }
                    else {
                        negSine = aiSinQuarter[0x100 - phase];
                    }
                LAB_0043d86e:
                    phase = -negSine;
                }
                /* phase is now the sine (-1.0 to 1.0) */
                offset = (offset >> 1) * phase;
            }
            obj->gob_xpos = obj->smv_centreX + offset;
        }
        /* The same for y */
        offset = obj->smv_rangeY;
        if (offset == 0) {
            if (obj->gob_platHitType == -1) {
                obj->gob_platform = NULL;
            }
            obj->gob_platHitType = -1;
            return;
        }
        if ((obj->smv_sineFlags & 2) == 0) {
            phase = ((((obj->smv_phases + uTimer) & 0xffff) * obj->smv_speedY) & 0x1ff0000) >> 16;
            if (phase >= 256) {
                phase = 0x200 - phase;
            }
            offset = phase * offset * 256 + offset * -0x8000;
        }
        else {
            phase = ((((obj->smv_phases + uTimer) & 0xffff) * obj->smv_speedY) & 0xff0000) >> 16;
            if (phase <= 256) {
                if (phase > 128) {
                    if ((int)(phase - 128) > 0x40) {
                        negSine = aiSinQuarter[0x100 - phase];
                        goto LAB_0043da4d;
                    }
                    negSine = aiSinQuarter[phase - 128];
                    goto LAB_0043da4d;
                }
                if (phase <= 64) {
                    phase = aiSinQuarter[phase];
                }
                else {
                    phase = aiSinQuarter[128 - phase];
                }
            }
            else if (phase <= 128) {
                if (phase <= 64) {
                    phase = aiSinQuarter[phase];
                }
                else {
                    phase = aiSinQuarter[128 - phase];
                }
            }
            else {
                if ((int)(phase - 128) <= 0x40) {
                    negSine = aiSinQuarter[phase - 128];
                }
                else {
                    negSine = aiSinQuarter[0x100 - phase];
                }
            LAB_0043da4d:
                phase = -negSine;
            }
            offset = (offset >> 1) * phase;
        }
        obj->gob_ypos = obj->smv_centreY + offset;
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x43DAD0
   Types 218 and 219: remembers the centre of the swing */
void SineMoveInit(SineMover *obj, int bRemoved)
{
    obj->smv_centreX = obj->gob_xpos;
    obj->smv_centreY = obj->gob_ypos;
}
