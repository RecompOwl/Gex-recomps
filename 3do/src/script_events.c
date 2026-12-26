#include "gex.h"

/* The hit event is a number in 5 bits of gob_flags */
static void ScriptObjSetEvent(GXObject *obj, E_OB event)
{
    obj->gob_flags = (obj->gob_flags & ~OB_EVENTMASK) | event;
}

/* Is this point above the ground of its tile? Then the tile is not solid there. xInTile: column of the tile */
static bool ScriptObjIsAboveGround(int x, int y, int xInTile)
{
    M1Block *block;

    block = GOB_GetBlockAddress(pLevData, x, y);
    return HAS_SURFACE(block->blk_contourID) &&
           GEX_POS_IN_TILE(y) < M1_GetContourHeight(pLevData, block->blk_contourID, xInTile);
}

/* Walking: follows the ground. The event contourGone comes when it ends */
static void ScriptObjFollowGround(GXObject *obj)
{
    int dist;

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

/* Upper end of the front edge of the picture, from the position of the object. With a contour: its height there */
static void ScriptObjGetFrontEdge(GXObject *obj, int dx, int *frontX, int *frontTop)
{
    GXObFrame *frame;
    GXContour *contour;
    bool bFlipped;
    bool bRightEnd;
    int x;
    int top;
    int column;

    frame = GOB_GetFrame(obj);
    bFlipped = (obj->gob_flags & OB_FLIPX) != 0;
    bRightEnd = (dx < 0) == bFlipped;
    if ((frame->gxfrm_left & FRM_HAS_CONTOUR) == 0) {
        top = (obj->gob_flags & OB_FLIPY) == 0 ? frame->gxfrm_top : -frame->gxfrm_bottom;
    }
    else {
        contour = frame->gxfrm_contour;
        column = bRightEnd ? contour->gxcon_width - 1 : 0;
        top = GEX_POS(contour->gxcon_data[column] - 1) + contour->gxcon_yoffset;
    }
    x = bRightEnd ? frame->gxfrm_right : frame->gxfrm_left;
    if (bFlipped) {
        x = -x;
    }
    if ((obj->gob_flags2 & OB2_SCALED_PROBES) != 0) {
        top = FIXED_MUL(obj->gob_yScale, top);
        x = FIXED_MUL(obj->gob_xScale, x);
    }
    *frontX = x;
    *frontTop = top;
}

/* No wall in front of him: a slope down, or no ground? */
static void ScriptObjTestGroundAhead(GXObject *obj, int dx, int x)
{
    M1Block *block;
    E_TILE slope;

    slope = M1_GetAttributeFlagsAt(x, obj->gob_ypos + GEX_POS(16)) & TIL_SLOPE_BITS;
    if (slope == TIL_SLOPE_UP_R) {
        ScriptObjSetEvent(obj, OB_EVENT_45LEFT);
        return;
    }
    if (slope == TIL_SLOPE_UP_L) {
        ScriptObjSetEvent(obj, OB_EVENT_45RIGHT);
        return;
    }
    block = GOB_GetBlockAddress(pLevData, x, obj->gob_ypos);
    if (HAS_SURFACE(block->blk_contourID) &&
        M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_IN_TILE(x)) != 0) {
        return;
    }
    slope = M1_GetAttributeFlagsAt(obj->gob_xpos, obj->gob_ypos) & TIL_SLOPE_BITS;
    if (slope != TIL_SLOPE_UP_R && slope != TIL_SLOPE_UP_L) {
        ScriptObjSetEvent(obj, dx < 0 ? OB_EVENT_LEDGELEFT : OB_EVENT_LEDGERIGHT);
    }
}

/* Something solid at x: the slope he stands on, the start of a slope or a wall */
static void ScriptObjHitSolid(GXObject *obj, int dx, int x, E_TILE tileFeet)
{
    E_TILE slope;
    int dist;

    slope = M1_GetAttributeFlagsAt(obj->gob_xpos, obj->gob_ypos) & TIL_SLOPE_BITS;
    if (slope == TIL_SLOPE_UP_R || slope == TIL_SLOPE_UP_L) {
        dist = GOB_GetNearestContourDist(pLevData, obj);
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
            obj->gob_xpos += (dx < 0 ? TILE_SIZE : 0) - GEX_POS_IN_TILE(x);
        }
    }
}

/* 0x1B844
   Moves a script object by dx: ground, conveyors, walls (TIL_OBJ_SOLID). Sets the hit events in gob_flags */
void ScriptObjStepX(GXObject *obj, int dx)
{
    E_TILE tileFeet;
    E_TILE tileTop;
    int x;
    int yFeet;
    int yTop;

    obj->gob_xpos += dx;
    if (obj->gob_oldContourDist == 0 && dx != 0) {
        ScriptObjFollowGround(obj);
    }
    if ((obj->gob_flags2 & OB2_CONVEYOR) != 0) {
        PlayerApplyConveyors((GXPlayer *)obj);
    }
    if ((obj->gob_flags & OB_TILECLD_X) == 0 || (obj->gob_flags & OB_EVENTMASK) != 0 || dx == 0) {
        return;
    }
    /* Two points on the front edge: at the top and at the feet */
    ScriptObjGetFrontEdge(obj, dx, &x, &yTop);
    x += obj->gob_xpos;
    yTop += obj->gob_ypos;
    yFeet = obj->gob_ypos - GEX_POS(1);
    tileTop = M1_GetAttributeFlagsAt(x, yTop);
    if (ScriptObjIsAboveGround(x, yTop, GEX_POS_IN_TILE(x))) {
        tileTop &= ~TIL_OBJ_SOLID;
    }
    tileFeet = M1_GetAttributeFlagsAt(x, yFeet);
    if (ScriptObjIsAboveGround(x, yFeet, GEX_POS_IN_TILE(x))) {
        tileFeet &= ~TIL_OBJ_SOLID;
    }
    if (((tileFeet | tileTop) & TIL_OBJ_SOLID) == 0) {
        ScriptObjTestGroundAhead(obj, dx, x);
    }
    else {
        ScriptObjHitSolid(obj, dx, x, tileFeet);
    }
}

/* A solid tile 16 pixels to the left or right of the object, at height y? */
static bool ScriptObjHasWallBeside(GXObject *obj, int y)
{
    return ((M1_GetAttributeFlagsAt(obj->gob_xpos + GEX_POS(16), y) |
             M1_GetAttributeFlagsAt(obj->gob_xpos - GEX_POS(16), y)) &
            TIL_OBJ_SOLID) != 0;
}

/* The same, but a tile counts only from its ground down */
static bool ScriptObjHasWallBesideTop(GXObject *obj, int y)
{
    int xLeft;
    int xRight;
    int xInTile;

    xLeft = obj->gob_xpos - GEX_POS(16);
    xRight = obj->gob_xpos + GEX_POS(16);
    /* BUG: the column in the tile of the right point is used for the left one too */
    xInTile = GEX_POS_IN_TILE(xRight);
    return ((M1_GetAttributeFlagsAt(xRight, y) & TIL_OBJ_SOLID) != 0 && !ScriptObjIsAboveGround(xRight, y, xInTile)) ||
           ((M1_GetAttributeFlagsAt(xLeft, y) & TIL_OBJ_SOLID) != 0 && !ScriptObjIsAboveGround(xLeft, y, xInTile));
}

/* Landed on the ground of a tile or on a platform */
static void ScriptObjLand(GXObject *obj)
{
    E_TILE slope;

    if ((obj->gob_flags & OB_TILECLD_Y) == 0 || (obj->gob_flags & OB_EVENTMASK) != 0) {
        return;
    }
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

/* Solid tile over his head: out of it again */
static void ScriptObjTestCeiling(GXObject *obj, int yTop)
{
    E_TILE tile;
    E_TILE slope;

    tile = M1_GetAttributeFlagsAt(obj->gob_xpos, yTop);
    slope = tile & TIL_SLOPE_BITS;
    if ((tile & TIL_OBJ_SOLID) != 0 && slope != TIL_SLOPE_UP_L && slope != TIL_SLOPE_UP_R) {
        ScriptObjSetEvent(obj, OB_EVENT_HITCEILING);
        if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
            obj->gob_ypos += TILE_SIZE + GEX_POS(2) - GEX_POS_IN_TILE(yTop);
        }
    }
}

/* The tests of ScriptObjStepY: ground, ceiling, ends of walls */
static void ScriptObjTestY(GXObject *obj, int dy)
{
    GXObFrame *frame;
    int top;
    int bottom;

    if (!ScriptObjHasWallBeside(obj, obj->gob_ypos)) {
        obj->gob_flags2 |= OB2_EVENT_WALLBREAK;
    }
    if (GOB_LandedOnContours(obj) != 0) {
        ScriptObjLand(obj);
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
        /* Falling past the lower end of a wall */
        if (!ScriptObjHasWallBeside(obj, obj->gob_ypos + bottom + GEX_POS(4)) &&
            ScriptObjHasWallBeside(obj, obj->gob_ypos + top)) {
            ScriptObjSetEvent(obj, OB_EVENT_TOPWALL);
        }
        return;
    }
    /* Rising past the upper end of a wall */
    if ((obj->gob_flags2 & OB2_SCALED_PROBES) != 0) {
        top = FIXED_MUL(obj->gob_yScale, top);
    }
    if (!ScriptObjHasWallBesideTop(obj, obj->gob_ypos + top) && ScriptObjHasWallBeside(obj, obj->gob_ypos)) {
        ScriptObjSetEvent(obj, OB_EVENT_TOPWALL);
    }
    ScriptObjTestCeiling(obj, obj->gob_ypos + top);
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
    return ScriptObjHasHitEvent(obj, OB_EVENT_HITCEILING, "event_hitCeiling\n");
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
