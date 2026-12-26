#include "gex.h"

/* The hit event is a number in 5 bits of gob_flags */
static void ScriptObjSetEvent(GXObject *obj, E_OB event)
{
    obj->gob_flags = (obj->gob_flags & ~OB_EVENTMASK) | event;
}

/* 0x1B844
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
        if (dist <= GEX_POS(-16) || dist >= GEX_POS(16)) {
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
    block = GOB_GetBlockAddress(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos + top);
    contourTop = block->blk_contourID;
    block = GOB_GetBlockAddress(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos - GEX_POS(1));
    contourFeet = block->blk_contourID;
    /* Above the contour of a tile the tile is not solid */
    xInTile = GEX_POS_IN_TILE(obj->gob_xpos + xEdge);
    if (HAS_SURFACE(contourTop) &&
        GEX_POS_IN_TILE(obj->gob_ypos + top) < M1_GetContourHeight(pLevData, contourTop, xInTile)) {
        tileTop = 0;
    }
    if (HAS_SURFACE(contourFeet) &&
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
        block = GOB_GetBlockAddress(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos);
        if (!HAS_SURFACE(block->blk_contourID) ||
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
    if (GOB_LandedOnContours(obj) != 0) {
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
    block = GOB_GetBlockAddress(pLevData, obj->gob_xpos + GEX_POS(16), obj->gob_ypos + top);
    contourRight = block->blk_contourID;
    block = GOB_GetBlockAddress(pLevData, obj->gob_xpos - GEX_POS(16), obj->gob_ypos + top);
    contourLeft = block->blk_contourID;
    /* The column of the right probe; the game uses it for the left one too */
    xInTile = GEX_POS_IN_TILE(obj->gob_xpos + GEX_POS(16));
    if (HAS_SURFACE(contourRight) &&
        GEX_POS_IN_TILE(obj->gob_ypos + top) < M1_GetContourHeight(pLevData, contourRight, xInTile)) {
        tileTopRight = 0;
    }
    if (HAS_SURFACE(contourLeft) &&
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

/* 0x1BF1C
   Moves a script object by dy: landing, ceilings, ends of walls. Sets the hit events in gob_flags */
void ScriptObjStepY(GXObject *obj, int dy)
{
    int spotX;
    int spotY;

    spotX = 0;
    spotY = 0;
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

/* 0x1C564
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventGxHit(GXObject *obj)
{
    return 0;
}

/* 0x1C580
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventHitGx(GXObject *obj)
{
    return 0;
}

/* 0x1C59C
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventHitPlat(GXObject *obj)
{
    return 0;
}

/* An event has happened. With iDebugLevel > 1 the game wrote its name */
static int ScriptObjReportEvent(GXObject *obj, char *name)
{
    if (iDebugLevel > 1) {
        DEBUG_Printf("Object Type #%d: ", obj->gob_type);
        DEBUG_Printf("%s", name);
    }
    return 1;
}

/* One of the hit events in gob_flags */
static int ScriptObjHasHitEvent(GXObject *obj, E_OB event, char *name)
{
    return (obj->gob_flags & OB_EVENTMASK) == event ? ScriptObjReportEvent(obj, name) : 0;
}

/* One of the events with an own flag in gob_flags2. It is over when a script has seen it */
static int ScriptObjTakeEvent(GXObject *obj, E_OB2 event, char *name)
{
    if ((obj->gob_flags2 & event) == 0) {
        return 0;
    }
    ScriptObjReportEvent(obj, name);
    obj->gob_flags2 &= ~event;
    return 1;
}

/* 0x1C5B8
   Script event: 1 when the object touched a wall on its right */
int SCRIPT_EventHitRight(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_HITRIGHT, "event_hitright\n");
}

/* 0x1C640
   Script event: 1 when the object touched a wall on its left */
int SCRIPT_EventHitLeft(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_HITLEFT, "event_hitleft\n");
}

/* 0x1C6B0
   Script event: 1 when the object landed on the ground */
int SCRIPT_EventHitGround(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_HITGROUND, "event_hitground\n");
}

/* 0x1C724
   Script event: 1 when the object came to a slope going up */
int SCRIPT_EventHit45Up(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_HIT45UP, "event_hit45up\n");
}

/* 0x1C794
   Script event: 1 when the object came to a slope going down */
int SCRIPT_EventHit45Down(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_HIT45DOWN, "event_hit45down\n");
}

/* 0x1C808
   Script event: 1 when the object reached a ledge on the right */
int SCRIPT_EventLedgeRight(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_LEDGERIGHT, "event_ledgeright\n");
}

/* 0x1C87C
   Script event: 1 when the object reached a ledge on the left */
int SCRIPT_EventLedgeLeft(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_LEDGELEFT, "event_ledgeleft\n");
}

/* 0x1C8F0
   Script event: 1 when the ground ahead goes down on the right (TIL_SLOPE_UP_L) */
int SCRIPT_Event45Right(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_45RIGHT, "event_45right\n");
}

/* 0x1C960
   Script event: 1 when the ground ahead goes down on the left (TIL_SLOPE_UP_R) */
int SCRIPT_Event45Left(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_45LEFT, "event_45left\n");
}

/* 0x1C9D0
   Script event: 1 when the object was called by another script */
int SCRIPT_EventPCall(GXObject *obj)
{
    return (obj->gob_flags & OB_EVENT_PCALL) != 0 ? ScriptObjReportEvent(obj, "event_pCall\n") : 0;
}

/* 0x1CA44
   Script event: 1 when the object touched the ceiling */
int SCRIPT_EventHitCeiling(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENTMASK, "event_hitCeiling\n");
}

/* 0x1CAB8
   Script event: 1 when the object is at the upper end of a wall */
int SCRIPT_EventTopWall(GXObject *obj)
{
    return ScriptObjHasHitEvent(obj, OB_EVENT_TOPWALL, "event_topWall\n");
}

/* 0x1CB28
   Script event: 1 when the object was hit by something Gex spat */
int SCRIPT_EventGotSpit(GXObject *obj)
{
    return (obj->gob_flags2 & OB2_EVENT_SPIT) != 0 ? ScriptObjReportEvent(obj, "event_gotSpit\n") : 0;
}

/* 0x1CB98
   Script event: 1 when the object reached the end of its path */
int SCRIPT_EventEndPath(GXObject *obj)
{
    return ScriptObjTakeEvent(obj, OB2_EVENT_ENDPATH, "event_endPath\n");
}

/* 0x1CC14
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventWhacked(GXObject *obj)
{
    return 0;
}

/* 0x1CC30
   Always 0: this event comes from ScriptObjClid */
int SCRIPT_EventHitMonster(GXObject *obj)
{
    return 0;
}

/* 0x1CC4C
   Script event: 1 when the object landed on the contour of an object */
int SCRIPT_EventHitContour(GXObject *obj)
{
    return ScriptObjTakeEvent(obj, OB2_EVENT_HITCONTOUR, "event_hitContour\n");
}

/* 0x1CCCC
   Script event: 1 when the contour under it is gone */
int SCRIPT_EventContourGone(GXObject *obj)
{
    return ScriptObjTakeEvent(obj, OB2_EVENT_CONTOURGONE, "event_contourGone\n");
}

/* 0x1CD4C
   Script event: 1 when the object was hit by fire breath */
int SCRIPT_EventFlamed(GXObject *obj)
{
    return ScriptObjTakeEvent(obj, OB2_EVENT_FLAMED, "event_flamed\n");
}

/* 0x1CDC8
   Script event: 1 when any direction, tail, jump or tongue is held */
int SCRIPT_EventButtonPressed(GXObject *obj)
{
    if (iCurrentLevel == LV_TALLY ||
        (abPadHeld.up == 0 && abPadHeld.down == 0 && abPadHeld.left == 0 && abPadHeld.right == 0 &&
         abPadHeld.tail == 0 && abPadHeld.jump == 0 && abPadHeld.tongue == 0)) {
        return 0;
    }
    return ScriptObjReportEvent(obj, "event_buttonpressed\n");
}

/* 0x1CEC8
   Script event: 1 when no voice line is playing */
int SCRIPT_EventVoiceFinished(GXObject *obj)
{
    return SND_VoiceIsIdle() != 0 ? ScriptObjReportEvent(obj, "event_voicefinished\n") : 0;
}

/* 0x1CF3C
   Script event: 1 when a wall near it broke */
int SCRIPT_EventWallBreak(GXObject *obj)
{
    return ScriptObjTakeEvent(obj, OB2_EVENT_WALLBREAK, "event_wallBreak\n");
}

/* 0x1CFBC
   Event 26 REMOVED: always 0, ScriptObjInit runs this event itself */
int SCRIPT_EventRemoved(GXObject *obj)
{
    return 0;
}

/* Speed after one tick, not more than the limit in both directions */
static int ScriptObjGetSpeed(int vel, int accl, int maxVel)
{
    vel += accl;
    if (vel > maxVel) {
        return maxVel;
    }
    if (vel < -maxVel) {
        return -maxVel;
    }
    return vel;
}

/* 0x57940
   Velocity += acceleration, limited to gob_maxxVel, then ScriptObjStepX */
void ScriptObjMoveX(GXObject *obj)
{
    obj->gob_xVel = ScriptObjGetSpeed(obj->gob_xVel, obj->gob_xAccl, obj->gob_maxxVel);
    ScriptObjStepX(obj, obj->gob_xVel);
}

/* 0x5797C
   Velocity += acceleration, limited to gob_maxyVel, then ScriptObjStepY */
void ScriptObjMoveY(GXObject *obj)
{
    obj->gob_yVel = ScriptObjGetSpeed(obj->gob_yVel, obj->gob_yAccl, obj->gob_maxyVel);
    ScriptObjStepY(obj, obj->gob_yVel);
}
