#include "gex.h"

/* 0x437F40
   Moves a script object by dx: ground, conveyors, walls (TIL_OBJ_SOLID). Sets the hit events in gob_flags */
void ScriptObjStepX(GXObject *obj, int dx)
{
    int dist;
    E_OB flags;
    GXObFrame *frame;
    uint xEdge;
    M1Block *block;
    uint xInTile;
    int attr;
    E_TILE slope;
    E_TILE tileFeet;
    E_TILE tileTop;
    GXContour *contour;
    ushort contourFeet;
    ushort contourTop;

    obj->gob_xpos += dx;
    if (obj->gob_oldContourDist == 0 && dx != 0) {
        /* Walking: follow the ground, event contourGone if it ends */
        dist = GOB_GetNearestContourDist(pLevData, obj);
        if (dist < -0xfffff || dist >= 0x100000) {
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
    flags = obj->gob_flags;
    if ((flags & OB_TILECLD_X) == 0) {
        return;
    }
    if ((flags & OB_EVENTMASK) != 0) {
        return;
    }
    if (dx == 0) {
        return;
    }
    flags &= OB_FLIPX;
    /* Front edge: one probe at the top of the frame, one at the feet */
    frame = GOB_GetFrame(obj);
    xEdge = frame->gxfrm_left;
    if ((xEdge & 2) == 0) {
        if ((obj->gob_flags & OB_FLIPY) == 0) {
            dist = frame->gxfrm_top;
        }
        else {
            dist = -frame->gxfrm_bottom;
        }
    }
    else {
        contour = frame->gxfrm_contour;
        dist = 0;
        if (flags != 0) {
            dist = contour->gxcon_width - 1;
        }
        attr = 0;
        if (flags == 0) {
            attr = contour->gxcon_width - 1;
        }
        if (dx < 0) {
            attr = dist;
        }
        dist = (contour->gxcon_data[attr] - 1) * 0x10000 + contour->gxcon_yoffset;
    }
    if (dx < 0) {
        if (flags == 0) {
            goto LAB_00438064;
        }
        xEdge = frame->gxfrm_right;
    }
    else if (flags == 0) {
        xEdge = frame->gxfrm_right;
        goto LAB_00438064;
    }
    xEdge = -xEdge;
LAB_00438064:
    if ((obj->gob_flags2 & OB2_SCALED_PROBES) != 0) {
        dist = (obj->gob_yScale >> 8) * (dist >> 8);
        xEdge = (obj->gob_xScale >> 8) * ((int)xEdge >> 8);
    }
    attr = M1_GetAttributeAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos + dist);
    tileTop = aTileAttributes[attr].til_flags;
    attr = M1_GetAttributeAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos - 0x10000);
    tileFeet = aTileAttributes[attr].til_flags;
    block = M1_GetBlockAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos + dist);
    contourTop = block->blk_contourID;
    block = M1_GetBlockAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos - 0x10000);
    contourFeet = block->blk_contourID;
    xInTile = (obj->gob_xpos + xEdge) & 0x1fffff;
    if ((contourTop & 0xfff) != 0) {
        if ((int)((obj->gob_ypos + dist) & 0x1fffffU) < M1_GetContourHeight(pLevData, (uint)contourTop, xInTile)) {
            tileTop = 0;
        }
    }
    if ((contourFeet & 0xfff) != 0) {
        dist = M1_GetContourHeight(pLevData, (uint)contourFeet, xInTile);
        if ((int)((obj->gob_ypos - 0x10000U) & 0x1fffff) < dist) {
            tileFeet &= ~TIL_OBJ_SOLID;
        }
    }
    /* No wall ahead: what about the ground 16 px lower? */
    if (((tileFeet | tileTop) & TIL_OBJ_SOLID) == 0) {
        dist = M1_GetAttributeAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos + 0x100000);
        slope =
            aTileAttributes[dist].til_flags & (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR);
        /* A slope ahead */
        if (slope == TIL_SLOPE_UP_R) {
            obj->gob_flags = (obj->gob_flags & 0xedffffff) | OB_EVENT_45LEFT;
            return;
        }
        if (slope == TIL_SLOPE_UP_L) {
            obj->gob_flags = (obj->gob_flags & 0xeeffffff) | OB_EVENT_45RIGHT;
            return;
        }
        block = M1_GetBlockAt(pLevData, obj->gob_xpos + xEdge, obj->gob_ypos);
        if ((block->blk_contourID & 0xfff) == 0) {
            dist = M1_GetAttributeAt(pLevData, obj->gob_xpos, obj->gob_ypos);
            slope = aTileAttributes[dist].til_flags &
                    (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR);
            if (slope != TIL_SLOPE_UP_R && slope != TIL_SLOPE_UP_L) {
                flags = OB_EVENT_HITRIGHT;
                if (dx < 0) {
                    flags = OB_EVENT_HITLEFT;
                }
                /* No ground ahead */
                obj->gob_flags = flags | (obj->gob_flags & 0xe4ffffff) | OB_EVENT_HITGROUND;
            }
        }
        else if (M1_GetContourHeight(pLevData, (uint)block->blk_contourID, (obj->gob_xpos + xEdge) & 0x1fffff) == 0) {
            dist = M1_GetAttributeAt(pLevData, obj->gob_xpos, obj->gob_ypos);
            slope = aTileAttributes[dist].til_flags &
                    (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR);
            if (slope != TIL_SLOPE_UP_R && slope != TIL_SLOPE_UP_L) {
                flags = OB_EVENT_HITRIGHT;
                if (dx < 0) {
                    flags = OB_EVENT_HITLEFT;
                }
                obj->gob_flags = flags | (obj->gob_flags & 0xe4ffffff) | OB_EVENT_HITGROUND;
            }
        }
    }
    else {
        dist = M1_GetAttributeAt(pLevData, obj->gob_xpos, obj->gob_ypos);
        slope =
            aTileAttributes[dist].til_flags & (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR);
        dist = GOB_GetNearestContourDist(pLevData, obj);
        if (slope == TIL_SLOPE_UP_R) {
            if (dist <= 0) {
                if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
                    obj->gob_ypos += dist;
                }
                obj->gob_flags = (obj->gob_flags & 0xeaffffff) | OB_EVENT_HIT45UP;
            }
        }
        else if (slope == TIL_SLOPE_UP_L) {
            if (dist <= 0) {
                if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
                    obj->gob_ypos += dist;
                }
                obj->gob_flags = (obj->gob_flags & 0xe9ffffff) | OB_EVENT_HIT45DOWN;
            }
        }
        else if (((tileFeet & (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR)) !=
                      TIL_SLOPE_UP_L &&
                  dx < 0) ||
                 ((tileFeet & (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR)) !=
                      TIL_SLOPE_UP_R &&
                  dx >= 0)) {
            flags = OB_EVENT_HITRIGHT;
            if (dx < 0) {
                flags = OB_EVENT_HITLEFT;
            }
            /* Wall: out of the tile again */
            obj->gob_flags = flags | (obj->gob_flags & ~OB_EVENTMASK);
            if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
                obj->gob_xpos += (dx >= 0 ? 0 : 0x200000) - ((obj->gob_xpos + xEdge) & 0x1fffff);
            }
        }
    }
}

/* 0x438470
   Moves a script object by dy: landing, ceilings, ends of walls. Sets the hit events in gob_flags */
void ScriptObjStepY(GXObject *obj, int dy)
{
    int spotObj;
    E_TILE tileRight;
    E_OB flags;
    GXObFrame *frame;
    int attr;
    M1Block *block;
    uint xInTile;
    int attrRight;
    E_TILE tileTopRight;
    E_TILE tileTopLeft;
    int spotX;
    int spotY;
    E_TILE tileFeetLeft;
    ushort contourLeft;
    ushort contourRight;
    E_OB2 flags2;
    E_TILE tileLeft;
    E_TILE tileTopR;

    obj->gob_ypos += dy;
    flags2 = obj->gob_flags2;
    obj->gob_flags2 = flags2 & ~OB2_EVENT_WALLBREAK;
    /* Test at the foot hotspot instead of the position */
    if ((flags2 & OB2_FOOT_HOTSPOT) != 0 && GOB_GetHotSpot(obj, 0, 0, &spotX, &spotY) != 0) {
        obj->gob_xpos += spotX;
        obj->gob_ypos += spotY;
    }
    if ((obj->gob_flags & OB_TILECLD_Y) == 0 || (obj->gob_flags2 & OB2_NO_GROUND_TEST) != 0) {
        /* nothing */
    }
    else {
        GOB_GetFrame(obj);
        spotObj = M1_GetAttributeAt(pLevData, obj->gob_xpos + 0x100000, obj->gob_ypos);
        tileRight = aTileAttributes[spotObj].til_flags;
        spotObj = M1_GetAttributeAt(pLevData, obj->gob_xpos - 0x100000, obj->gob_ypos);
        if ((tileRight & TIL_OBJ_SOLID) == 0 && (aTileAttributes[spotObj].til_flags & TIL_OBJ_SOLID) == 0) {
            /* No wall 16 px left and right */
            obj->gob_flags2 |= OB2_EVENT_WALLBREAK;
        }
        /* Landing on contours and platforms */
        if (GOB_CheckLandingHere(obj) == 0) {
            /* Rising: ceiling, or the top end of a wall */
            if (dy < 0) {
                frame = GOB_GetFrame(obj);
                if ((obj->gob_flags & OB_FLIPY) == 0) {
                    spotObj = frame->gxfrm_top;
                }
                else {
                    spotObj = -frame->gxfrm_bottom;
                }
                if ((obj->gob_flags2 & OB2_SCALED_PROBES) != 0) {
                    spotObj = (obj->gob_yScale >> 8) * (spotObj >> 8);
                }
                attr = M1_GetAttributeAt(pLevData, obj->gob_xpos + 0x100000, obj->gob_ypos + spotObj);
                tileTopRight = aTileAttributes[attr].til_flags;
                attr = M1_GetAttributeAt(pLevData, obj->gob_xpos - 0x100000, obj->gob_ypos + spotObj);
                tileTopLeft = aTileAttributes[attr].til_flags;
                attr = M1_GetAttributeAt(pLevData, obj->gob_xpos + 0x100000, obj->gob_ypos);
                tileRight = aTileAttributes[attr].til_flags;
                attr = M1_GetAttributeAt(pLevData, obj->gob_xpos - 0x100000, obj->gob_ypos);
                tileFeetLeft = aTileAttributes[attr].til_flags;
                block = M1_GetBlockAt(pLevData, obj->gob_xpos + 0x100000, obj->gob_ypos + spotObj);
                contourRight = block->blk_contourID;
                block = M1_GetBlockAt(pLevData, obj->gob_xpos - 0x100000, obj->gob_ypos + spotObj);
                contourLeft = block->blk_contourID;
                xInTile = (obj->gob_xpos + 0x100000U) & 0x1fffff;
                if ((contourRight & 0xfff) != 0) {
                    attr = M1_GetContourHeight(pLevData, (uint)contourRight, xInTile);
                    if ((int)((obj->gob_ypos + spotObj) & 0x1fffffU) < attr) {
                        tileTopRight = 0;
                    }
                }
                if ((contourLeft & 0xfff) != 0) {
                    attr = M1_GetContourHeight(pLevData, (uint)contourLeft, xInTile);
                    if ((int)((obj->gob_ypos + spotObj) & 0x1fffffU) < attr) {
                        tileTopLeft = 0;
                    }
                }
                if ((tileTopRight & TIL_OBJ_SOLID) == 0 && (tileTopLeft & TIL_OBJ_SOLID) == 0 &&
                    ((tileRight & TIL_OBJ_SOLID) != 0 || (tileFeetLeft & TIL_OBJ_SOLID) != 0)) {
                    obj->gob_flags = (obj->gob_flags & 0xe3ffffff) | OB_EVENT_TOPWALL;
                }
                attr = M1_GetAttributeAt(pLevData, obj->gob_xpos, obj->gob_ypos + spotObj);
                if ((aTileAttributes[attr].til_flags & TIL_OBJ_SOLID) != 0 &&
                    (tileRight = aTileAttributes[attr].til_flags &
                                 (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR)) !=
                        TIL_SLOPE_UP_L &&
                    tileRight != TIL_SLOPE_UP_R) {
                    obj->gob_flags |= OB_EVENTMASK;
                    if ((obj->gob_flags2 & OB2_NO_SNAP) == 0) {
                        obj->gob_ypos = obj->gob_ypos - ((obj->gob_ypos + spotObj) & 0x1fffffU) + 0x220000;
                    }
                }
                goto LAB_00438952;
            }
            if (dy <= 0) {
                goto LAB_00438952;
            }
            frame = GOB_GetFrame(obj);
            if ((obj->gob_flags & OB_FLIPY) == 0) {
                spotObj = frame->gxfrm_top;
                attr = frame->gxfrm_bottom;
            }
            else {
                spotObj = -frame->gxfrm_bottom;
                attr = -frame->gxfrm_top;
            }
            attrRight = M1_GetAttributeAt(pLevData, obj->gob_xpos + 0x100000, obj->gob_ypos + attr + 0x40000);
            tileRight = aTileAttributes[attrRight].til_flags;
            attr = M1_GetAttributeAt(pLevData, obj->gob_xpos - 0x100000, obj->gob_ypos + attr + 0x40000);
            tileLeft = aTileAttributes[attr].til_flags;
            attr = M1_GetAttributeAt(pLevData, obj->gob_xpos + 0x100000, obj->gob_ypos + spotObj);
            tileTopR = aTileAttributes[attr].til_flags;
            spotObj = M1_GetAttributeAt(pLevData, obj->gob_xpos - 0x100000, obj->gob_ypos + spotObj);
            if ((tileRight & TIL_OBJ_SOLID) != 0 || (tileLeft & TIL_OBJ_SOLID) != 0 ||
                ((tileTopR & TIL_OBJ_SOLID) == 0 && (aTileAttributes[spotObj].til_flags & TIL_OBJ_SOLID) == 0)) {
                goto LAB_00438952;
            }
            flags = (obj->gob_flags & 0xe3ffffff) | OB_EVENT_TOPWALL;
        }
        else {
            if ((obj->gob_flags & OB_TILECLD_Y) == 0 || (obj->gob_flags & OB_EVENTMASK) != 0) {
                goto LAB_00438952;
            }
            spotObj = M1_GetAttributeAt(pLevData, obj->gob_xpos, obj->gob_ypos);
            tileRight = aTileAttributes[spotObj].til_flags &
                        (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR);
            if (tileRight == TIL_SLOPE_UP_R) {
                flags = (obj->gob_flags & 0xeaffffff) | OB_EVENT_HIT45UP;
            }
            else if (tileRight == TIL_SLOPE_UP_L) {
                flags = (obj->gob_flags & 0xe9ffffff) | OB_EVENT_HIT45DOWN;
            }
            else {
                flags = (obj->gob_flags & 0xe4ffffff) | OB_EVENT_HITGROUND;
            }
        }
        obj->gob_flags = flags;
    }
LAB_00438952:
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
