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
    E_OB otherClidType;
    uint ownArea;
    uint otherArea;
    int n;

    if (clid->cld_small == 0) {
        return;
    }
    if (obj->gob_flashTime > 0) {
        return;
    }
    ownArea = obj->gob_phaClid->gxha_left & 0xffff;
    otherArea = obj->gob_phaClidWith->gxha_left & 0xffff;
    ownClidType = obj->gob_flags & OB_CLDTYPE_MASK;
    otherClidType = obj->gob_pgobClidWith->gob_flags & OB_CLDTYPE_MASK;
    if (ownArea == 5) {
        return;
    }
    if (obj->gob_pgobClidWith->gob_type == OBT_PLAYER && (obj->gob_flags2 & OB2_HARMLESS) == 0 &&
        otherClidType == OB_CLD_PLAYER && bInvincibilityPowerUp == 0 &&
        (otherArea == ownArea || ownArea == 1 || ownArea == 7 || otherArea == 2 || otherArea == 6 ||
         (otherArea == 0 && ownArea == 8) || (otherArea == 8 && ownArea == 0))) {
        /* Event 13 HITGX: Gex is hurt by this object */
        if (iDebugLevel > 1) {
            DEBUG_Printf("Damage To GEX\n");
        }
        PlayerTakeHit();
        for (n = 0; n < 12; n++) {
            if (obj->gob_events[n].goe_eventType == SEV_HITGX) {
                SCRIPT_RunForObject(obj, &ClidScriptCtx, obj->gob_events[n].goe_eventScript, SEV_HITGX);
            }
        }
        return;
    }
    if (otherClidType == OB_CLD_BREATH ||
        (otherClidType == OB_CLD_PLAYER && otherArea != 3 &&
         (bInvincibilityPowerUp != 0 || ownArea == 2 || ownArea == 6 || otherArea == 1 || otherArea == 7))) {
        /* Hit by the tail, a stomp or something Gex spat: event 1 GXHIT, and 18 WHACKED for the tail or an
           invincible Gex */
        pScriptClidArg = clid;
        for (n = 0; n < 12; n++) {
            event = obj->gob_events[n].goe_eventType;
            if (event == SEV_GXHIT || (event == SEV_WHACKED && ((otherClidType == OB_CLD_PLAYER && otherArea == 1) ||
                                                                bInvincibilityPowerUp != 0))) {
                SCRIPT_RunForObject(obj, &ClidScriptCtx, obj->gob_events[n].goe_eventScript, event);
            }
        }
        pScriptClidArg = NULL;
        return;
    }
    if (ownClidType == OB_CLD_OBJECT_PLAT && otherClidType == OB_CLD_PLATFORM) {
        /* Event 16 HITPLAT: two platforms touch */
        for (n = 0; n < 12; n++) {
            if (obj->gob_events[n].goe_eventType == SEV_HITPLAT) {
                SCRIPT_RunForObject(obj, &ClidScriptCtx, obj->gob_events[n].goe_eventScript, SEV_HITPLAT);
            }
        }
    }
    else if (ownClidType == OB_CLD_BREATH) {
        /* Event 19 HITMONSTER: own breath or shot hits something */
        for (n = 0; n < 12; n++) {
            if (obj->gob_events[n].goe_eventType == SEV_HITMONSTER) {
                SCRIPT_RunForObject(obj, &ClidScriptCtx, obj->gob_events[n].goe_eventScript, SEV_HITMONSTER);
            }
        }
    }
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
    if ((obj->gob_flags2 & OB2_SCRIPT_IN_DRAW) == 0) {
        GOB_SaveOldState(obj);
        SCRIPT_RunObjectScripts(obj);
        GOB_ResetPlatformHit(obj);
    }
}

/* 0x433A70
   Script object that also moves along a path */
void ScriptPathObjDoit(GXObject *obj)
{
    GOB_SaveOldState(obj);
    PlatformPathMove((Platform *)obj);
    SCRIPT_RunObjectScripts(obj);
    GOB_ResetPlatformHit(obj);
}

/* 0x433B20
   Script object draw: parent offset, flashing, scaling */
void ScriptObjDraw(GXObject *obj)
{
    GXObject *parent;
    int origX;
    int origY;
    int drawX;
    int drawY;
    int origXScale;
    int origYScale;
    uint origPixc;

    if ((obj->gob_flags2 & OB2_SCRIPT_IN_DRAW) != 0) {
        obj->gob_flags2 &= ~OB2_LAST_POS_SET;
        GOB_SaveOldState(obj);
        SCRIPT_RunObjectScripts(obj);
        GOB_ResetPlatformHit(obj);
    }
    else {
        obj->gob_flags2 &= ~OB2_LAST_POS_SET;
    }
    if ((obj->gob_flags2 & OB2_NO_DRAW) != 0) {
        return;
    }
    if (obj->gob_flashTime > 0) {
        obj->gob_flashTime--;
    }
    if ((obj->gob_flags2 & OB2_REZZIFY) != 0) {
        GOB_RezzifyObject(obj);
    }
    /* Position relative to the parents -> position in the level */
    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
        obj->gob_xpos += parent->gob_xpos;
        obj->gob_ypos += parent->gob_ypos;
    }
    parent = obj->gob_parent;
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) == 0) {
        if (obj->gob_flashTime == 0 || obj->gob_flashTime % 2 != 0) {
            GOB_DisplayObject(obj);
        }
        else {
            /* Flashing: every second tick with this bright pixel mode */
            origPixc = obj->gob_pixc;
            obj->gob_pixc = 0x1d001d00;
            GOB_DisplayObject(obj);
            obj->gob_pixc = origPixc;
        }
    }
    else {
        drawX = obj->gob_xpos;
        drawY = obj->gob_ypos;
        origXScale = obj->gob_xScale;
        origYScale = obj->gob_yScale;
        if (parent != NULL) {
            obj->gob_last_x = drawX;
            obj->gob_last_y = drawY;
        }
        ZOOM_ApplyToObjectShifted(obj);
        if (obj->gob_flashTime == 0 || obj->gob_flashTime % 2 != 0) {
            GOB_DisplayObjectScaleAndRotate(obj);
        }
        else {
            origPixc = obj->gob_pixc;
            obj->gob_pixc = 0x1d001d00;
            GOB_DisplayObjectScaleAndRotate(obj);
            obj->gob_pixc = origPixc;
        }
        obj->gob_xpos = drawX;
        obj->gob_ypos = drawY;
        obj->gob_xScale = origXScale;
        obj->gob_yScale = origYScale;
    }
    if (parent != NULL) {
        obj->gob_last_x = obj->gob_xpos;
        obj->gob_last_y = obj->gob_ypos;
        obj->gob_flags2 |= OB2_LAST_POS_SET;
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
    }
}
