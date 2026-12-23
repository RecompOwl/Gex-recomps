#include "gex.h"

/* 0x433590
   Runs a script (SCRIPT_Interpret), with a debug trace for one object type. event: number of the event, 0 =
   first script, -1 = second script */
byte *SCRIPT_RunForObject(GXObject *obj, GXAniScript *ctx, byte *script, int event)
{
    if (bScriptTraceEnabled != 0 && obj->gob_type == iScriptTraceType) {
        /* Debug trace of one object type; never switched on */
        DEBUG_Printf("Script for '%s' at %p\n", apszScriptEventNames[event], script);
    }
    return SCRIPT_Interpret(obj, ctx, script);
}

/* 0x4335F0
   Script object init, used by most object types; with bRemoved it runs event 26 REMOVED */
void ScriptObjInit(GXObject *obj, int bRemoved)
{
    int n;
    GXLoadObject *loadData;
    byte **pFirst;
    byte *script;
    byte ***scripts;

    if (bRemoved != 0) {
        for (n = 0; n < 12; n++) {
            if (obj->gob_events[n].goe_eventType == SEV_REMOVED) {
                SCRIPT_RunForObject(obj, &RemovedScriptCtx, obj->gob_events[n].goe_eventScript, 26);
            }
        }
        return;
    }
    loadData = obj->gob_objectLoadData;
    scripts = loadData->gxlob_scripts;
    if (scripts != NULL && (pFirst = *scripts) != NULL && (script = *pFirst) != NULL) {
        obj->gob_scripts[0].gas_scriptPtr = script;
        script = (*loadData->gxlob_scripts)[1];
        if (script != NULL) {
            obj->gob_scripts[1].gas_scriptPtr = script;
        }
    }
    obj->gob_oldContourDist = 0x100;
}

/* 0x433670
   ScriptObjInit for objects that follow a path */
void ScriptPathObjInit(GXObject *obj, int bRemoved)
{
    ScriptObjInit(obj, bRemoved);
    GOB_InitPath((Platform *)obj);
}

/* 0x433690
   Script object collision: hurts Gex and runs events 1 GXHIT, 13 HITGX, 16 HITPLAT, 18 WHACKED, 19 HITMONSTER */
void ScriptObjClid(GXObject *obj, CollideInfo *clid)
{
    E_SEVENT event;
    E_OB ownClidType;
    uint ownArea;
    uint otherArea;
    byte **pScript;
    uint otherClidType;
    int n;
    int nLeft;

    if (clid->cld_small == 0) {
        return;
    }
    if (obj->gob_flashTime > 0) {
        return;
    }
    ownArea = obj->gob_phaClid->gxha_left & 0xffff;
    otherArea = obj->gob_phaClidWith->gxha_left & 0xffff;
    otherClidType = (obj->gob_pgobClidWith->gob_flags & OB_CLDTYPE_MASK) >> 8;
    if (ownArea == 5) {
        return;
    }
    if (obj->gob_pgobClidWith->gob_type == OBT_PLAYER && (obj->gob_flags2 & OB2_HARMLESS) == 0 && otherClidType == 2) {
        if (bInvincibilityPowerUp == 0) {
            if (otherArea == ownArea || ownArea == 1 || ownArea == 7 || otherArea == 2 || otherArea == 6 ||
                (otherArea == 0 && ownArea == 8) || (otherArea == 8 && ownArea == 0)) {
                /* Event 13 HITGX: Gex is hurt by this object */
                if (iDebugLevel > 1) {
                    DEBUG_Printf("Damage To GEX\n");
                }
                PlayerTakeHit();
                for (n = 0; n < 12; n++) {
                    if (obj->gob_events[n].goe_eventType == SEV_HITGX) {
                        SCRIPT_RunForObject(obj, &ClidScriptCtx, obj->gob_events[n].goe_eventScript, 13);
                    }
                }
                return;
            }
            goto LAB_0043379c;
        }
    LAB_004337a5:
        if (otherClidType != 2) {
            goto LAB_004337aa;
        }
        if (otherArea != 3) {
            goto LAB_0043385a;
        }
    }
    else {
    LAB_0043379c:
        if (bInvincibilityPowerUp != 0) {
            goto LAB_004337a5;
        }
    LAB_004337aa:
        if ((ownArea == 2 || ownArea == 6 || otherArea == 1 || otherArea == 7) && otherClidType == 2) {
            if (otherArea != 3) {
                goto LAB_0043385a;
            }
        }
    }
    if (otherClidType != 5) {
        ownClidType = obj->gob_flags & OB_CLDTYPE_MASK;
        if (ownClidType == OB_CLD_OBJECT_PLAT && otherClidType == 3) {
            for (n = 0; n < 12; n++) {
                /* Event 16 HITPLAT: a platform touches an object of class 3 */
                if (obj->gob_events[n].goe_eventType == SEV_HITPLAT) {
                    SCRIPT_RunForObject(obj, &ClidScriptCtx, obj->gob_events[n].goe_eventScript, 16);
                }
            }
            return;
        }
        if (ownClidType != OB_CLD_BREATH) {
            return;
        }
        for (n = 0; n < 12; n++) {
            /* Event 19 HITMONSTER: own breath or shot hits something */
            if (obj->gob_events[n].goe_eventType == SEV_HITMONSTER) {
                SCRIPT_RunForObject(obj, &ClidScriptCtx, obj->gob_events[n].goe_eventScript, 19);
            }
        }
        return;
    }
LAB_0043385a:
    pScript = &obj->gob_events[0].goe_eventScript;
    /* Hit by the tail, a stomp or something Gex spat (class 5): event 1 GXHIT, and 18 WHACKED for the tail or
   an invincible Gex */
    pScriptClidArg = clid;
    for (nLeft = 0; nLeft < 12; nLeft++) {
        event = ((GXObjectEvent *)(pScript - 1))->goe_eventType;
        if (event == SEV_GXHIT ||
            (((otherClidType == 2 && otherArea == 1) || bInvincibilityPowerUp != 0) && event == SEV_WHACKED)) {
            SCRIPT_RunForObject(obj, &ClidScriptCtx, *pScript, event);
        }
        pScript += 2;
    }
    pScriptClidArg = NULL;
}

/* 0x4338D0
   Platform with script events */
void ScriptPlatformClid(GXObject *obj, CollideInfo *clid)
{
    ScriptObjClid(obj, clid);
    PlatformClid((Platform *)obj, clid);
}

/* 0x433900
   Runs both scripts of an object, then tests its 12 events with apfnScriptEvents */
void SCRIPT_RunObjectScripts(GXObject *obj)
{
    int n;
    byte *script;
    int happened;
    E_SEVENT eventId;
    E_OB oldFlags;

    if (obj->gob_parent == NULL && OBI_CheckRemoveObject(obj) != 0) {
        return;
    }
    oldFlags = obj->gob_flags;
    obj->gob_flags = oldFlags & ~OB_EVENTMASK;
    if ((oldFlags & OB_ALLOWXCHANGE) != 0) {
        ScriptObjMoveX(obj);
    }
    if ((obj->gob_flags & OB_ALLOWYCHANGE) != 0) {
        ScriptObjMoveY(obj);
    }
    script = obj->gob_scripts[0].gas_scriptPtr;
    if (script != NULL) {
        obj->gob_scripts[0].gas_scriptPtr = SCRIPT_RunForObject(obj, obj->gob_scripts, script, 0);
    }
    script = obj->gob_scripts[1].gas_scriptPtr;
    if (script != NULL) {
        obj->gob_scripts[1].gas_scriptPtr = SCRIPT_RunForObject(obj, obj->gob_scripts + 1, script, -1);
    }
    for (n = 0; n < 12; n++) {
        eventId = obj->gob_events[n].goe_eventType;
        if (eventId != SEV_NONE && (happened = (*apfnScriptEvents[eventId])(obj)) != 0) {
            SCRIPT_RunForObject(obj, &EventScriptCtx, obj->gob_events[n].goe_eventScript, eventId);
        }
    }
}

/* 0x4339C0
   Script object doit: runs both scripts and the events */
void ScriptObjDoit(GXObject *obj)
{
    E_OB2 flags2;

    flags2 = obj->gob_flags2;
    if ((flags2 & OB2_SCRIPT_IN_DRAW) == 0) {
        obj->gob_xold = obj->gob_xpos;
        obj->gob_yold = obj->gob_ypos;
        obj->gob_oldFlags = obj->gob_flags;
        obj->gob_oldGroup = obj->gob_currentFrameGroup;
        obj->gob_oldIndex = obj->gob_currentFrameIndex;
        obj->gob_leftEdge = 0;
        obj->gob_rightEdge = 0;
        obj->gob_topEdge = 0;
        flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
        obj->gob_bottomEdge = 0;
        obj->gob_flags2 = flags2;
        obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
        SCRIPT_RunObjectScripts(obj);
        if (obj->gob_platHitType == -1) {
            obj->gob_platform = NULL;
        }
        obj->gob_platHitType = -1;
    }
}

/* 0x433A70
   Script object that also moves along a path */
void ScriptPathObjDoit(GXObject *obj)
{
    E_OB2 flags2;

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
    PlatformPathMove((Platform *)obj);
    SCRIPT_RunObjectScripts(obj);
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x433B20
   Script object draw: parent offset, flashing, scaling */
void ScriptObjDraw(GXObject *obj)
{
    E_OB2 flags2;
    int posY;
    int posX;
    uint sign;
    uint flash;
    int origX;
    int origXScale;
    int origY;
    int origYScale;
    GXObject *parent;
    E_OB2 value;

    value = obj->gob_flags2;
    parent = obj->gob_parent;
    flags2 = value & ~OB2_LAST_POS_SET;
    obj->gob_flags2 = flags2;
    if ((value & OB2_SCRIPT_IN_DRAW) != 0) {
        obj->gob_xold = obj->gob_xpos;
        obj->gob_yold = obj->gob_ypos;
        obj->gob_oldFlags = obj->gob_flags;
        obj->gob_oldGroup = obj->gob_currentFrameGroup;
        obj->gob_oldIndex = obj->gob_currentFrameIndex;
        obj->gob_leftEdge = 0;
        obj->gob_rightEdge = 0;
        obj->gob_topEdge = 0;
        flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
        obj->gob_bottomEdge = 0;
        obj->gob_flags2 = flags2;
        obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
        SCRIPT_RunObjectScripts(obj);
        if (obj->gob_platHitType == -1) {
            obj->gob_platform = NULL;
        }
        obj->gob_platHitType = -1;
    }
    if ((obj->gob_flags2 & OB2_NO_DRAW) == 0) {
        if (obj->gob_flashTime > 0) {
            obj->gob_flashTime--;
        }
        if ((obj->gob_flags2 & OB2_REZZIFY) != 0) {
            GOB_RezzifyObject(obj);
        }
        posX = 0;
        if (parent != NULL) {
            origX = obj->gob_xpos;
            origY = obj->gob_ypos;
            posY = 0;
            for (; parent->gob_parent != NULL; parent = parent->gob_parent) {
                posX += parent->gob_xpos;
                posY += parent->gob_ypos;
            }
            posX = parent->gob_xpos + posX + origX;
            obj->gob_xpos = posX;
            posY += origY + parent->gob_ypos;
            obj->gob_ypos = posY;
            if ((obj->gob_flags2 & OB2_SCALED_DRAW) == 0) {
                flash = obj->gob_flashTime;
                if (flash == 0 || (sign = (int)flash >> 31, ((((flash ^ sign) - sign) & 1) ^ sign) != sign)) {
                    GOB_DisplayObject(obj);
                }
                else {
                    flash = obj->gob_pixc;
                    /* Flashing: every second tick with this bright pixel mode */
                    obj->gob_pixc = 0x1d001d00;
                    GOB_DisplayObject(obj);
                    obj->gob_pixc = flash;
                }
            }
            else {
                origXScale = obj->gob_xScale;
                origYScale = obj->gob_yScale;
                obj->gob_last_x = posX;
                obj->gob_last_y = posY;
                ZOOM_ApplyToObjectShifted(obj);
                flash = obj->gob_flashTime;
                if (flash == 0 || (sign = (int)flash >> 31, ((((flash ^ sign) - sign) & 1) ^ sign) != sign)) {
                    GOB_DisplayObjectScaleAndRotate(obj);
                }
                else {
                    flash = obj->gob_pixc;
                    obj->gob_pixc = 0x1d001d00;
                    GOB_DisplayObjectScaleAndRotate(obj);
                    obj->gob_pixc = flash;
                }
                obj->gob_xpos = posX;
                obj->gob_ypos = posY;
                obj->gob_xScale = origXScale;
                obj->gob_yScale = origYScale;
            }
            obj->gob_last_x = obj->gob_xpos;
            obj->gob_last_y = obj->gob_ypos;
            obj->gob_flags2 |= OB2_LAST_POS_SET;
            obj->gob_xpos = origX;
            obj->gob_ypos = origY;
            return;
        }
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            posX = obj->gob_xpos;
            origX = obj->gob_ypos;
            origY = obj->gob_xScale;
            posY = obj->gob_yScale;
            ZOOM_ApplyToObjectShifted(obj);
            flash = obj->gob_flashTime;
            if (flash == 0 || (sign = (int)flash >> 31, ((((flash ^ sign) - sign) & 1) ^ sign) != sign)) {
                GOB_DisplayObjectScaleAndRotate(obj);
            }
            else {
                flash = obj->gob_pixc;
                obj->gob_pixc = 0x1d001d00;
                GOB_DisplayObjectScaleAndRotate(obj);
                obj->gob_pixc = flash;
            }
            obj->gob_xpos = posX;
            obj->gob_ypos = origX;
            obj->gob_xScale = origY;
            obj->gob_yScale = posY;
            return;
        }
        flash = obj->gob_flashTime;
        if (flash != 0) {
            sign = (int)flash >> 31;
            if (((((flash ^ sign) - sign) & 1) ^ sign) == sign) {
                flash = obj->gob_pixc;
                obj->gob_pixc = 0x1d001d00;
                GOB_DisplayObject(obj);
                obj->gob_pixc = flash;
                return;
            }
        }
        GOB_DisplayObject(obj);
    }
}
