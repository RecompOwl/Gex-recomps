#include "gex.h"

/* The hit event is a number in 5 bits of gob_flags */
static void ScriptObjSetEvent(GXObject *obj, E_OB event)
{
    obj->gob_flags = (obj->gob_flags & ~OB_EVENTMASK) | event;
}

/* 0x437F40
   Moves a script object by dx: ground, conveyors, walls (TIL_OBJ_SOLID). Sets the hit events in gob_flags */
void ScriptObjStepX(GXObject *obj, int dx)
{
    GXObFrame *frame;
    GXContour *contour;
    M1Block *block;
    E_TILE slope;
    E_TILE tileFeet;
    E_TILE tileTop;
    ushort contourFeet;
    ushort contourTop;
    int dist;
    int column;
    int top;
    int xEdge;
    int xInTile;
    bool bFlipped;

    obj->gob_xpos += dx;
    if (obj->gob_oldContourDist == 0 && dx != 0) {
        /* Walking: follow the ground, event contourGone if it ends */
        dist = GOB_GetNearestContourDist(pLevData, obj);
        if (dist < -0xfffff || dist >= GEX_POS(16)) {
            obj->gob_oldContourDist = dist;
            obj->gob_flags2 |= OB2_EVENT_CONTOURGONE;
        }
        else {
            obj->gob_oldContourDist = 0;
            obj->gob_ypos += dist;
        }
    }
    if ((obj->gob_flags2 & OB2_CONVEYOR) != 0) {
        /* Conveyor belts */
        PlayerApplyConveyors((GXPlayer *)obj);
    }
    if ((obj->gob_flags & OB_TILECLD_X) == 0 || (obj->gob_flags & OB_EVENTMASK) != 0 || dx == 0) {
        return;
    }
    /* Front edge: one probe at the top of the frame, one at the feet */
    bFlipped = (obj->gob_flags & OB_FLIPX) != 0;
    frame = GOB_GetFrame(obj);
    if ((frame->gxfrm_left & FRM_HAS_CONTOUR) == 0) {
        top = (obj->gob_flags & OB_FLIPY) == 0 ? frame->gxfrm_top : -frame->gxfrm_bottom;
    }
    else {
        /* With a contour: its height at the front end */
        contour = frame->gxfrm_contour;
        column = (dx < 0) == bFlipped ? contour->gxcon_width - 1 : 0;
        top = GEX_POS(contour->gxcon_data[column] - 1) + contour->gxcon_yoffset;
    }
    xEdge = (dx < 0) == bFlipped ? frame->gxfrm_right : frame->gxfrm_left;
    if (bFlipped) {
        xEdge = -xEdge;
    }
    if ((obj->gob_flags2 & OB2_SCALED_PROBES) != 0) {
        top = FIXED_MUL(obj->gob_yScale, top);
        xEdge = FIXED_MUL(obj->gob_xScale, xEdge);
    }
    tileTop = M1_GetAttributeFlagsAt(obj->gob_xpos + xEdge, obj->gob_ypos + top);
    tileFeet = M1_GetAttributeFlagsAt(obj->gob_xpos + xEdge, obj->gob_ypos - GEX_POS(1));
    block = M1_GetBlockAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos + top);
    contourTop = block->blk_contourID;
    block = M1_GetBlockAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos - GEX_POS(1));
    contourFeet = block->blk_contourID;
    /* Above the contour of a tile the tile is not solid */
    xInTile = GEX_POS_IN_TILE(obj->gob_xpos + xEdge);
    if ((contourTop & 0xfff) != 0 &&
        GEX_POS_IN_TILE(obj->gob_ypos + top) < M1_GetContourHeight(pLevData, contourTop, xInTile)) {
        tileTop = 0;
    }
    if ((contourFeet & 0xfff) != 0 &&
        GEX_POS_IN_TILE(obj->gob_ypos - GEX_POS(1)) < M1_GetContourHeight(pLevData, contourFeet, xInTile)) {
        tileFeet &= ~TIL_OBJ_SOLID;
    }
    if (((tileFeet | tileTop) & TIL_OBJ_SOLID) == 0) {
        /* No wall ahead: what about the ground 16 px lower? */
        slope = M1_GetAttributeFlagsAt(obj->gob_xpos + xEdge, obj->gob_ypos + GEX_POS(16)) & TIL_SLOPE_BITS;
        if (slope == TIL_SLOPE_UP_R) {
            ScriptObjSetEvent(obj, OB_EVENT_45LEFT);
            return;
        }
        if (slope == TIL_SLOPE_UP_L) {
            ScriptObjSetEvent(obj, OB_EVENT_45RIGHT);
            return;
        }
        block = M1_GetBlockAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos);
        if ((block->blk_contourID & 0xfff) == 0 ||
            M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_IN_TILE(obj->gob_xpos + xEdge)) == 0) {
            /* No ground ahead */
            slope = M1_GetAttributeFlagsAt(obj->gob_xpos, obj->gob_ypos) & TIL_SLOPE_BITS;
            if (slope != TIL_SLOPE_UP_R && slope != TIL_SLOPE_UP_L) {
                ScriptObjSetEvent(obj, dx < 0 ? OB_EVENT_LEDGELEFT : OB_EVENT_LEDGERIGHT);
            }
        }
        return;
    }
    slope = M1_GetAttributeFlagsAt(obj->gob_xpos, obj->gob_ypos) & TIL_SLOPE_BITS;
    dist = GOB_GetNearestContourDist(pLevData, obj);
    if (slope == TIL_SLOPE_UP_R || slope == TIL_SLOPE_UP_L) {
        /* Already on a slope */
        if (dist <= 0) {
            if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
                obj->gob_ypos += dist;
            }
            ScriptObjSetEvent(obj, slope == TIL_SLOPE_UP_R ? OB_EVENT_HIT45UP : OB_EVENT_HIT45DOWN);
        }
    }
    else if ((tileFeet & TIL_SLOPE_BITS) != (dx < 0 ? TIL_SLOPE_UP_L : TIL_SLOPE_UP_R)) {
        /* Wall: out of the tile again */
        ScriptObjSetEvent(obj, dx < 0 ? OB_EVENT_HITLEFT : OB_EVENT_HITRIGHT);
        if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
            obj->gob_xpos += (dx < 0 ? GEX_POS(32) : 0) - GEX_POS_IN_TILE(obj->gob_xpos + xEdge);
        }
    }
}

/* The tests of ScriptObjStepY: ground, ceiling, ends of walls */
static void ScriptObjTestY(GXObject *obj, int dy)
{
    GXObFrame *frame;
    M1Block *block;
    E_TILE slope;
    E_TILE tile;
    E_TILE tileTopRight;
    E_TILE tileTopLeft;
    E_TILE tileFeetRight;
    E_TILE tileFeetLeft;
    ushort contourLeft;
    ushort contourRight;
    int xInTile;
    int top;
    int bottom;

    GOB_GetFrame(obj);
    tileFeetRight = M1_GetAttributeFlagsAt(obj->gob_xpos + GEX_POS(16), obj->gob_ypos);
    tileFeetLeft = M1_GetAttributeFlagsAt(obj->gob_xpos - GEX_POS(16), obj->gob_ypos);
    if (((tileFeetRight | tileFeetLeft) & TIL_OBJ_SOLID) == 0) {
        /* No wall 16 px left and right */
        obj->gob_flags2 |= OB2_EVENT_WALLBREAK;
    }
    if (GOB_CheckLandingHere(obj) != 0) {
        /* Landed on a contour or platform */
        if ((obj->gob_flags & OB_TILECLD_Y) != 0 && (obj->gob_flags & OB_EVENTMASK) == 0) {
            slope = M1_GetAttributeFlagsAt(obj->gob_xpos, obj->gob_ypos) & TIL_SLOPE_BITS;
            if (slope == TIL_SLOPE_UP_R) {
                ScriptObjSetEvent(obj, OB_EVENT_HIT45UP);
            }
            else if (slope == TIL_SLOPE_UP_L) {
                ScriptObjSetEvent(obj, OB_EVENT_HIT45DOWN);
            }
            else {
                ScriptObjSetEvent(obj, OB_EVENT_HITGROUND);
            }
        }
        return;
    }
    if (dy == 0) {
        return;
    }
    frame = GOB_GetFrame(obj);
    if ((obj->gob_flags & OB_FLIPY) == 0) {
        top = frame->gxfrm_top;
        bottom = frame->gxfrm_bottom;
    }
    else {
        top = -frame->gxfrm_bottom;
        bottom = -frame->gxfrm_top;
    }
    if (dy > 0) {
        /* Falling: the top end of a wall */
        tileFeetRight = M1_GetAttributeFlagsAt(obj->gob_xpos + GEX_POS(16), obj->gob_ypos + bottom + GEX_POS(4));
        tileFeetLeft = M1_GetAttributeFlagsAt(obj->gob_xpos - GEX_POS(16), obj->gob_ypos + bottom + GEX_POS(4));
        tileTopRight = M1_GetAttributeFlagsAt(obj->gob_xpos + GEX_POS(16), obj->gob_ypos + top);
        tileTopLeft = M1_GetAttributeFlagsAt(obj->gob_xpos - GEX_POS(16), obj->gob_ypos + top);
        if (((tileFeetRight | tileFeetLeft) & TIL_OBJ_SOLID) == 0 &&
            ((tileTopRight | tileTopLeft) & TIL_OBJ_SOLID) != 0) {
            ScriptObjSetEvent(obj, OB_EVENT_TOPWALL);
        }
        return;
    }
    /* Rising: the top end of a wall */
    if ((obj->gob_flags2 & OB2_SCALED_PROBES) != 0) {
        top = FIXED_MUL(obj->gob_yScale, top);
    }
    tileTopRight = M1_GetAttributeFlagsAt(obj->gob_xpos + GEX_POS(16), obj->gob_ypos + top);
    tileTopLeft = M1_GetAttributeFlagsAt(obj->gob_xpos - GEX_POS(16), obj->gob_ypos + top);
    tileFeetRight = M1_GetAttributeFlagsAt(obj->gob_xpos + GEX_POS(16), obj->gob_ypos);
    tileFeetLeft = M1_GetAttributeFlagsAt(obj->gob_xpos - GEX_POS(16), obj->gob_ypos);
    block = M1_GetBlockAt(pLevData, obj->gob_xpos + GEX_POS(16), obj->gob_ypos + top);
    contourRight = block->blk_contourID;
    block = M1_GetBlockAt(pLevData, obj->gob_xpos - GEX_POS(16), obj->gob_ypos + top);
    contourLeft = block->blk_contourID;
    /* The column of the right probe; the game uses it for the left one too */
    xInTile = GEX_POS_IN_TILE(obj->gob_xpos + GEX_POS(16));
    if ((contourRight & 0xfff) != 0 &&
        GEX_POS_IN_TILE(obj->gob_ypos + top) < M1_GetContourHeight(pLevData, contourRight, xInTile)) {
        tileTopRight = 0;
    }
    if ((contourLeft & 0xfff) != 0 &&
        GEX_POS_IN_TILE(obj->gob_ypos + top) < M1_GetContourHeight(pLevData, contourLeft, xInTile)) {
        tileTopLeft = 0;
    }
    if (((tileTopRight | tileTopLeft) & TIL_OBJ_SOLID) == 0 && ((tileFeetRight | tileFeetLeft) & TIL_OBJ_SOLID) != 0) {
        ScriptObjSetEvent(obj, OB_EVENT_TOPWALL);
    }
    /* Ceiling */
    tile = M1_GetAttributeFlagsAt(obj->gob_xpos, obj->gob_ypos + top);
    slope = tile & TIL_SLOPE_BITS;
    if ((tile & TIL_OBJ_SOLID) != 0 && slope != TIL_SLOPE_UP_L && slope != TIL_SLOPE_UP_R) {
        ScriptObjSetEvent(obj, OB_EVENTMASK);
        if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
            obj->gob_ypos += GEX_POS(34) - GEX_POS_IN_TILE(obj->gob_ypos + top);
        }
    }
}

/* 0x438470
   Moves a script object by dy: landing, ceilings, ends of walls. Sets the hit events in gob_flags */
void ScriptObjStepY(GXObject *obj, int dy)
{
    int spotX;
    int spotY;

    obj->gob_ypos += dy;
    obj->gob_flags2 &= ~OB2_EVENT_WALLBREAK;
    /* Test at the foot hotspot instead of the position */
    if ((obj->gob_flags2 & OB2_FOOT_HOTSPOT) != 0 && GOB_GetHotSpot(obj, HS_ATTACK, 0, &spotX, &spotY) != 0) {
        obj->gob_xpos += spotX;
        obj->gob_ypos += spotY;
    }
    if ((obj->gob_flags & OB_TILECLD_Y) != 0 && (obj->gob_flags2 & OB2_NO_GROUND_TEST) == 0) {
        ScriptObjTestY(obj, dy);
    }
    if ((obj->gob_flags2 & OB2_FOOT_HOTSPOT) != 0) {
        obj->gob_xpos -= spotX;
        obj->gob_ypos -= spotY;
    }
}

/* 0x438980
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventGxHit(void)
{
    return 0;
}

/* 0x438990
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventHitGx(void)
{
    return 0;
}

/* 0x4389A0
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventHitPlat(void)
{
    return 0;
}

/* 0x4389B0
   Script event: 1 when the object touched a wall on its right */
int SCRIPT_EventHitRight(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_HITRIGHT) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_hitright\n");
    }
    return 1;
}

/* 0x438A00
   Script event: 1 when the object touched a wall on its left */
int SCRIPT_EventHitLeft(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_HITLEFT) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_hitleft\n");
    }
    return 1;
}

/* 0x438A50
   Script event: 1 when the object landed on the ground */
int SCRIPT_EventHitGround(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_HITGROUND) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_hitground\n");
    }
    return 1;
}

/* 0x438AA0
   Script event: 1 when the object came to a slope going up */
int SCRIPT_EventHit45Up(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_HIT45UP) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_hit45up\n");
    }
    return 1;
}

/* 0x438AF0
   Script event: 1 when the object came to a slope going down */
int SCRIPT_EventHit45Down(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_HIT45DOWN) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_hit45down\n");
    }
    return 1;
}

/* 0x438B40
   Script event: 1 when the object reached a ledge on the right */
int SCRIPT_EventLedgeRight(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_LEDGERIGHT) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_ledgeright\n");
    }
    return 1;
}

/* 0x438B90
   Script event: 1 when the object reached a ledge on the left */
int SCRIPT_EventLedgeLeft(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_LEDGELEFT) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_ledgeleft\n");
    }
    return 1;
}

/* 0x438BE0
   Script event: 1 for the tile event '45right' */
int SCRIPT_Event45Right(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_45RIGHT) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_45right\n");
    }
    return 1;
}

/* 0x438C30
   Script event: 1 for the tile event '45left' */
int SCRIPT_Event45Left(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_45LEFT) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_45left\n");
    }
    return 1;
}

/* 0x438C80
   Script event: 1 when the object was called by another script */
int SCRIPT_EventPCall(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENT_PCALL) == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_pCall\n");
    }
    return 1;
}

/* 0x438CD0
   Script event: 1 when the object touched the ceiling */
int SCRIPT_EventHitCeiling(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENTMASK) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_hitCeiling\n");
    }
    return 1;
}

/* 0x438D20
   Script event: 1 for the tile event 'topWall' (upper end of a wall) */
int SCRIPT_EventTopWall(GXObject *obj)
{
    if ((obj->gob_flags & OB_EVENTMASK) != OB_EVENT_TOPWALL) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_topWall\n");
    }
    return 1;
}

/* 0x438D70
   Script event: 1 when the object was hit by something Gex spat */
int SCRIPT_EventGotSpit(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_EVENT_SPIT) == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_gotSpit\n");
    }
    return 1;
}

/* 0x438DC0
   Script event: 1 when the object reached the end of its path (clears the event) */
int SCRIPT_EventEndPath(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_EVENT_ENDPATH) == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_endPath\n");
    }
    obj->gob_flags2 &= ~OB2_EVENT_ENDPATH;
    return 1;
}

/* 0x438E20
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventWhacked(void)
{
    return 0;
}

/* 0x438E30
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventHitMonster(void)
{
    return 0;
}

/* 0x438E40
   Script event: 1 when the object landed on the contour of an object (clears the event) */
int SCRIPT_EventHitContour(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_EVENT_HITCONTOUR) == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_hitContour\n");
    }
    obj->gob_flags2 &= ~OB2_EVENT_HITCONTOUR;
    return 1;
}

/* 0x438EA0
   Script event: 1 when the contour under it is gone (clears the event) */
int SCRIPT_EventContourGone(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_EVENT_CONTOURGONE) == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_contourGone\n");
    }
    obj->gob_flags2 &= ~OB2_EVENT_CONTOURGONE;
    return 1;
}

/* 0x438F00
   Script event: 1 when the object was hit by fire breath (clears the event) */
int SCRIPT_EventFlamed(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_EVENT_FLAMED) == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_flamed\n");
    }
    obj->gob_flags2 &= ~OB2_EVENT_FLAMED;
    return 1;
}

/* 0x438F60
   Script event: 1 when any direction, tail, jump or tongue is held */
int SCRIPT_EventButtonPressed(GXObject *obj)
{
    if (iCurrentLevel == LV_TALLY ||
        (abPadHeld.up == 0 && abPadHeld.down == 0 && abPadHeld.left == 0 && abPadHeld.right == 0 &&
         abPadHeld.tail == 0 && abPadHeld.jump == 0 && abPadHeld.tongue == 0)) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_buttonpressed\n");
    }
    return 1;
}

/* 0x438FE0
   Script event: 1 when no voice line is playing */
int SCRIPT_EventVoiceFinished(GXObject *obj)
{
    if (SND_VoiceIsIdle() == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_voicefinished\n");
    }
    return 1;
}

/* 0x439020
   Script event: 1 when a wall near it broke (clears the event) */
int SCRIPT_EventWallBreak(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_EVENT_WALLBREAK) == 0) {
        return 0;
    }
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("event_wallBreak\n");
    }
    obj->gob_flags2 &= ~OB2_EVENT_WALLBREAK;
    return 1;
}

/* 0x439080
   Event 26 REMOVED: always 0, ScriptObjInit runs this event itself */
int SCRIPT_EventRemoved(void)
{
    return 0;
}

/* 0x439090
   Velocity += acceleration, limited to gob_maxxVel, then ScriptObjStepX */
void ScriptObjMoveX(GXObject *obj)
{
    int limited;
    int vel;
    int maxVel;

    vel = obj->gob_xAccl + obj->gob_xVel;
    maxVel = obj->gob_maxxVel;
    obj->gob_xVel = vel;
    limited = maxVel;
    if (maxVel < vel || (limited = -maxVel, -vel != maxVel && vel <= limited)) {
        obj->gob_xVel = limited;
    }
    ScriptObjStepX(obj, obj->gob_xVel);
}

/* 0x4390D0
   Velocity += acceleration, limited to gob_maxyVel, then ScriptObjStepY */
void ScriptObjMoveY(GXObject *obj)
{
    int limited;
    int vel;
    int maxVel;

    vel = obj->gob_yAccl + obj->gob_yVel;
    maxVel = obj->gob_maxyVel;
    obj->gob_yVel = vel;
    limited = maxVel;
    if (maxVel < vel || (limited = -maxVel, -vel != maxVel && vel <= limited)) {
        obj->gob_yVel = limited;
    }
    ScriptObjStepY(obj, obj->gob_yVel);
}
