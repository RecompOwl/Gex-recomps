#include "gex.h"

/* 0x434080
   Draw function: adds the positions of the parents, OB2_REZZIFY and OB2_PULSE_RED, always with scale and
   angle. Used by the Turtle and other script objects */
void GOB_DrawWithParentOffset(GXObject *obj)
{
    GXObject *parent;
    int origX;
    int origY;
    int origLastX;
    int origLastY;

    if ((obj->gob_flags2 & OB2_REZZIFY) != 0) {
        GOB_RezzifyObject(obj);
    }
    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    origLastX = obj->gob_last_x;
    origLastY = obj->gob_last_y;
    if (obj->gob_parent != NULL) {
        /* Add up the positions of all parents */
        for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
            obj->gob_xpos += parent->gob_xpos;
            obj->gob_ypos += parent->gob_ypos;
        }
        /* last = now, so parts are drawn without interpolation */
        obj->gob_last_x = obj->gob_xpos;
        obj->gob_last_y = obj->gob_ypos;
    }
    if ((obj->gob_flags2 & OB2_PULSE_RED) == 0) {
        GOB_DisplayObjectScaleAndRotate(obj);
    }
    else {
        DrawPulsingRed(obj);
    }
    if (obj->gob_parent != NULL) {
        /* Relative position again */
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
        obj->gob_last_x = origLastX;
        obj->gob_last_y = origLastY;
    }
}

/* 0x434190
   Jumps nPoints along the path without changing the speed */
void PlatformPathSkip(Platform *plat, int nPoints)
{
    PathPoint *first;
    PathPoint *pos;
    int dxFixed;
    E_PLAT backwards;
    int dyFixed;
    ObjPath *path;
    char dxByte;
    char dy;

    pos = plat->plt_pos;
    if (nPoints != 0) {
        backwards = plat->plt_flags & PLAT_BACKWARDS;
        for (; nPoints != 0; nPoints--) {
            dxByte = pos->pp_dx;
            if (backwards == 0) {
                /* One point = 2 signed bytes (dx, dy) in pixels, 0x81 = end of the path */
                dy = pos->pp_dy;
                pos++;
            }
            else {
                dy = pos->pp_dy;
                pos--;
            }
            if (dxByte == -127) {
                plat->gob_flags2 |= OB2_EVENT_ENDPATH;
                path = plat->plt_path;
                if (backwards == 0) {
                    dxByte = path->pth_points[0].pp_dx;
                    dy = path->pth_points[0].pp_dy;
                    first = path->pth_points;
                    pos = (PathPoint *)(path + 1);
                }
                else {
                    first = (PathPoint *)((int)&((ObjPath *)(path->pth_points - 2))->pth_lastPointOffset +
                                          (uint)path->pth_lastPointOffset);
                    dxByte = first->pp_dx;
                    dy = first->pp_dy;
                    pos = first - 1;
                }
                if ((plat->plt_flags & PLAT_STOP_AT_END) != 0) {
                    plat->plt_pos = first;
                    plat->gob_newState = plat->gob_state + 1;
                    return;
                }
            }
            dxFixed = dxByte * 0x2000000;
            dyFixed = dy * 0x2000000;
            if (backwards != 0) {
                dxFixed = dxByte * -0x2000000;
                dyFixed = dy * -0x2000000;
            }
            plat->gob_xpos += dxFixed >> 9;
            plat->gob_ypos += dyFixed >> 9;
        }
    }
    plat->plt_pos = pos;
}

/* 0x434260
   Moves a platform along its path (ObjPath: list of small steps). plt_speed = steps per tick in 16.16 */
void PlatformPathMove(Platform *plat)
{
    E_PLAT onlyRidden;
    int way;
    int newSpeed;
    int dxFixed;
    int dyFixed;
    int nPoints;
    PathPoint *pos;
    PathPoint *first;
    ObjPath *pathBack;
    E_PLAT flags;
    char dxStep;
    int speedLimit;
    E_PLAT endFlags;
    E_PLAT moveFlags;
    ObjPath *pathStart;
    char dy;
    int maxSpeed;

    if (plat->plt_path != NULL) {
        /* Moves always, or only while Gex stands, hangs or clings on it */
        flags = plat->plt_flags;
        onlyRidden = flags & PLAT_MOVE_WHEN_RIDDEN;
        if (onlyRidden == 0 || (flags & PLAT_STARTED) != 0 ||
            (onlyRidden != 0 && pPlayer != NULL &&
             (pPlayer->gob_platform == (GXObject *)plat || pClimbObject == (GXObject *)plat ||
              pSolidContact1 == (GXObject *)plat || pSolidContact0 == (GXObject *)plat))) {
            if (onlyRidden != 0 && (flags & PLAT_KEEP_MOVING) != 0) {
                plat->plt_flags = flags | PLAT_STARTED;
            }
            if ((plat->plt_flags & PLAT_SWING) == 0) {
                /* Speed (plt_speed) += acceleration (plt_accl), at most plt_maxSpeed */
                newSpeed = plat->plt_accl + plat->plt_speed;
                speedLimit = plat->plt_maxSpeed;
                plat->plt_speed = newSpeed;
                if (speedLimit != 0 && speedLimit < newSpeed) {
                    plat->plt_speed = speedLimit;
                }
                if (plat->plt_speed < 0) {
                    plat->plt_speed = 0;
                }
            }
            way = plat->plt_fraction + plat->plt_speed;
            plat->plt_fraction = way;
            /* Whole path points for this frame; plt_fraction keeps the fraction */
            nPoints = way >> 16;
            pos = plat->plt_pos;
            plat->plt_fraction = way + nPoints * -0x10000;
            for (; nPoints != 0; nPoints--) {
                dxStep = (char)((ObjPath *)pos)->pth_lastPointOffset;
                endFlags = plat->plt_flags;
                if ((endFlags & PLAT_BACKWARDS) == 0) {
                    dy = ((char *)&((ObjPath *)pos)->pth_lastPointOffset)[1];
                    pos = (PathPoint *)&((ObjPath *)pos)->pth_unused2;
                }
                else {
                    dy = ((char *)&((ObjPath *)pos)->pth_lastPointOffset)[1];
                    pos = ((ObjPath *)((int)pos - 6))->pth_points;
                }
                /* End of the path: event, turn round or start over */
                if (dxStep == -127) {
                    plat->gob_flags2 |= OB2_EVENT_ENDPATH;
                    if ((endFlags & PLAT_PINGPONG) != 0) {
                        plat->plt_flags = endFlags ^ PLAT_BACKWARDS;
                    }
                    if ((plat->plt_flags & PLAT_BACKWARDS) == 0) {
                        pathStart = plat->plt_path;
                        dxStep = pathStart->pth_points[0].pp_dx;
                        dy = pathStart->pth_points[0].pp_dy;
                        first = pathStart->pth_points;
                        pos = (PathPoint *)(pathStart + 1);
                    }
                    else {
                        pathBack = plat->plt_path;
                        dy = *(char *)((int)pathBack->pth_points + (pathBack->pth_lastPointOffset - 3));
                        first = (PathPoint *)((int)&((ObjPath *)(pathBack->pth_points - 2))->pth_lastPointOffset +
                                              (uint)pathBack->pth_lastPointOffset);
                        dxStep = first->pp_dx;
                        pos = first - 1;
                    }
                    if ((plat->plt_flags & PLAT_STOP_AT_END) != 0) {
                        plat->plt_pos = first;
                        /* Stop here: next state */
                        plat->gob_newState = plat->gob_state + 1;
                        return;
                    }
                }
                dxFixed = dxStep * 0x2000000;
                moveFlags = plat->plt_flags;
                dyFixed = dy * 0x2000000;
                if ((moveFlags & PLAT_BACKWARDS) != 0) {
                    dxFixed = dxStep * -0x2000000;
                    dyFixed = dy * -0x2000000;
                }
                /* Swing: gains speed downwards, loses it upwards, turns at 0 */
                plat->gob_yAccl = dxFixed;
                if ((moveFlags & PLAT_SWING) != 0) {
                    if (dyFixed > 0) {
                        plat->plt_speed += plat->plt_accl;
                    }
                    if (dyFixed < 0) {
                        plat->plt_speed -= plat->plt_accl;
                    }
                    maxSpeed = plat->plt_maxSpeed;
                    if (maxSpeed != 0 && maxSpeed < plat->plt_speed) {
                        plat->plt_speed = maxSpeed;
                    }
                    if (plat->plt_speed <= 0) {
                        plat->plt_speed = -plat->plt_speed;
                        plat->plt_flags = moveFlags ^ PLAT_BACKWARDS;
                        nPoints++;
                        pos = (PathPoint *)((int)(((ObjPath *)pos)->pth_points - 3) +
                                            (((moveFlags ^ PLAT_BACKWARDS) & PLAT_BACKWARDS) == 0 ? 4 : 0));
                    }
                }
                plat->gob_xpos += dxFixed >> 9;
                plat->gob_ypos += dyFixed >> 9;
            }
            plat->plt_pos = pos;
        }
    }
}

/* 0x4344A0
   Platform state 0: follow the path (nothing to do here, PlatformDoit moves it) */
void PlatformInitPathState(void)
{
}

/* 0x4344B0
   Platform state 1: falling */
void PlatformFallState(Platform *plat)
{
    GOB_MoveX((GXObject *)plat);
    GOB_MoveY((GXObject *)plat);
}

/* 0x4344D0
   Platform state 1: with flag 2 it falls off the path, otherwise it stops */
void PlatformInitFallState(Platform *plat)
{
    if ((plat->plt_flags & PLAT_FALL_AT_END) == 0) {
        PlatformInitStopState(plat);
        return;
    }
    plat->gob_state = 1;
    plat->gob_maxyVel = 0xe0000;
    plat->gob_yAccl = 0x12000;
    plat->gob_yVel = 0;
    plat->gob_xAccl = 0;
    plat->gob_maxxVel = 0x50000;
    plat->gob_xVel = plat->plt_speed;
    PlatformFallState(plat);
}

/* 0x434540
   Platform state 2: nothing */
void PlatformStopState(void)
{
}

/* 0x434550
   Platform state 2: stop */
void PlatformInitStopState(Platform *plat)
{
    plat->gob_state = 2;
    PlatformStopState();
}

/* 0x434570
   Platform (type 3 and others): state machine (0 path, 1 falling, 2 stopped) and animation. gob_yVel is also
   the frame clock: plt_frameSpeed is added every tick */
void PlatformDoit(Platform *plat)
{
    E_OB2 flags2;
    int value;

    GOB_SaveOldState((GXObject *)plat);
    if (OBI_CheckRemoveObject((GXObject *)plat) == 0) {
        if (plat->gob_newState < 0) {
            (*apfnPlatformState[plat->gob_state])((GXObject *)plat);
        }
        else {
            (*apfnPlatformStateInit[plat->gob_newState])((GXObject *)plat);
            plat->gob_newState = -1;
        }
        value = plat->plt_frameSpeed + plat->gob_yVel;
        plat->gob_yVel = value;
        if (value > 0x10000) {
            plat->gob_yVel = value - 0x10000;
            plat->gob_currentFrameIndex++;
        }
    }
    GOB_ResetPlatformHit((GXObject *)plat);
}

/* 0x434670
   Draws a platform. The spinning and scaling below is an unused effect (bSpinPlatforms) */
void PlatformDraw(Platform *obj)
{
    int angle;

    iPlatformSpinAngle += 0x10000;
    if (iPlatformSpinAngle >= 0x1000000) {
        iPlatformSpinAngle -= 0x1000000;
    }
    angle = iPlatformSpinAngle;
    if ((char)bSpinPlatforms == 0) {
        obj->gob_yScale = 0x10000;
        obj->gob_xScale = 0x10000;
        obj->gob_angle = 0;
        GOB_DisplayObject((GXObject *)obj);
        return;
    }
    /* Unused effect: every platform spins and scales */
    obj->gob_xScale = abs(UTL_Sin(angle >> 16) * 5);
    obj->gob_yScale = abs(UTL_Cos(angle >> 16) * 5);
    obj->gob_angle = angle;
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x434A20
   Puts an object to the start of its path, direction forwards */
void GOB_InitPath(Platform *obj)
{
    if (obj->plt_path != NULL) {
        obj->plt_pos = obj->plt_path->pth_points;
        obj->plt_flags &= ~PLAT_BACKWARDS;
    }
}

/* 0x434A50
   Sets the platform to the start of its path */
void PlatformInit(Platform *plat)
{
    GOB_InitPath(plat);
}

/* 0x434A60
   PLAT_PUSH_ASIDE: moves the object next to the platform */
void PlatformPushAside(Platform *plat, GXObject *obj)
{
    int x;
    FrameInfo fiPlat;
    FrameInfo fi;

    if (CLD_ComputeAngleEdges((GXObject *)plat, &fiPlat) != 0) {
        if (CLD_ComputeAngleEdges(obj, &fi) != 0) {
            x = obj->gob_xpos;
            /* To the side where it already is */
            if (x < plat->gob_xpos) {
                obj->gob_xpos = fiPlat.fi_left - fi.fi_right + x;
                return;
            }
            obj->gob_xpos = fiPlat.fi_right - fi.fi_left + x;
        }
    }
}

/* 0x434AD0
   Gex is between a platform and a wall */
void PlatformCrushPlayer(Platform *plat, GXObject *player)
{
    /* Push him aside instead of killing him? */
    if ((plat->plt_flags & PLAT_PUSH_ASIDE) == 0) {
        GOB_KeepOutOfTiles(player);
        PlayerKill();
        return;
    }
    PlatformPushAside(plat, player);
}

/* Column of a contour below position x (16.16) */
static int PlatformContourColumn(int x, int platX, E_OB platFlags, GXContour *contour)
{
    if ((platFlags & OB_FLIPX) == 0) {
        return (int)(x - platX - contour->gxcon_xoffset) >> 16;
    }
    return (int)(platX - x - contour->gxcon_xoffset) >> 16;
}

/* An object beside the contour of a solid platform: pushes it out sideways. column < 0 = before the first column of the
   contour */
static void PlatformPushFromContour(Platform *plat, GXObject *obj, GXObFrame *platFrame, int column)
{
    GXContour *contour;
    GXObFrame *frame;
    int platSide;
    int objSide;
    int feet;
    int height;
    bool objIsRight;

    contour = platFrame->gxfrm_contour;
    frame = GOB_GetFrame(obj);
    objIsRight = (column < 0) == ((plat->gob_flags & OB_FLIPX) != 0);
    /* The sides that touch each other */
    if (objIsRight == ((obj->gob_flags & OB_FLIPX) == 0)) {
        objSide = frame->gxfrm_left;
    }
    else {
        objSide = frame->gxfrm_right;
    }
    if ((obj->gob_flags & OB_FLIPX) != 0) {
        objSide = -objSide;
    }
    objSide += obj->gob_xpos;
    platSide = column < 0 ? platFrame->gxfrm_left : platFrame->gxfrm_right;
    if ((plat->gob_flags & OB_FLIPX) != 0) {
        platSide = -platSide;
    }
    platSide += plat->gob_xpos;
    feet = (obj->gob_flags & OB_FLIPY) == 0 ? frame->gxfrm_bottom : -frame->gxfrm_top;
    feet += obj->gob_ypos;
    /* Not if the feet are above the contour (3 pixels tolerance) */
    height = contour->gxcon_data[PlatformContourColumn(objSide, plat->gob_xpos, plat->gob_flags, contour)];
    if (height == 0 || feet - 0x30000 <= (int)((height - 1) * 0x10000 + contour->gxcon_yoffset + plat->gob_ypos)) {
        return;
    }
    obj->gob_xpos += platSide - objSide + (objIsRight ? 0x10000 : -0x10000);
}

/* Side of the platform that obj has hit: 0 top, 1 left, 2 right, 3 bottom. Depends on where both were in the last frame
   and on whether the overlap is wider than high */
static int PlatformFindSide(Platform *plat, GXObject *obj, CollideInfo *info)
{
    FrameInfo oldPlat;
    FrameInfo oldObj;
    int left;
    int right;
    int top;
    int bottom;
    int n;

    oldObj.fi_frame = GOB_GetOldFrame(obj);
    oldObj.fi_xpos = obj->gob_xold;
    oldObj.fi_ypos = obj->gob_yold;
    oldObj.fi_xflip = obj->gob_oldFlags >> 31;
    oldObj.fi_yflip = (obj->gob_oldFlags & OB_FLIPY) >> 30;
    oldObj.fi_angle = (obj->gob_angle + 0x200000) & 0xc00000;
    CLD_ComputeAngleEdgesWithFrame(&oldObj);
    oldPlat.fi_frame = GOB_GetOldFrame((GXObject *)plat);
    oldPlat.fi_xpos = plat->gob_xold;
    oldPlat.fi_ypos = plat->gob_yold;
    oldPlat.fi_xflip = plat->gob_oldFlags >> 31;
    oldPlat.fi_yflip = (plat->gob_oldFlags & OB_FLIPY) >> 30;
    oldPlat.fi_angle = (plat->gob_angle + 0x200000) & 0xc00000;
    CLD_ComputeAngleEdgesWithFrame(&oldPlat);
    left = max(info->cld_g.fi_left, info->cld_o.fi_left);
    right = min(info->cld_g.fi_right, info->cld_o.fi_right);
    top = max(info->cld_g.fi_top, info->cld_o.fi_top);
    bottom = min(info->cld_g.fi_bottom, info->cld_o.fi_bottom);
    n = 0;
    if (oldObj.fi_right <= oldPlat.fi_left) {
        n |= 1;
    }
    if (oldPlat.fi_right <= oldObj.fi_left) {
        n |= 2;
    }
    if (oldObj.fi_bottom <= oldPlat.fi_top) {
        n |= 4;
    }
    if (oldPlat.fi_bottom <= oldObj.fi_top) {
        n |= 8;
    }
    if (abs(left - right) > abs(top - bottom)) {
        n |= 0x10;
    }
    return aiPlatformSide[n];
}

/* A contour platform is lower at its ends: takes the height of the first or last column as its top */
static void PlatformUseContourEnd(FrameInfo *fi, bool last)
{
    GXContour *contour;
    int height;

    if ((fi->fi_frame->gxfrm_left & 2) != 0) {
        contour = fi->fi_frame->gxfrm_contour;
        height = contour->gxcon_data[last ? contour->gxcon_width - 1 : 0];
        if (height != 0) {
            fi->fi_top = (height - 1) * 0x10000 + contour->gxcon_yoffset + fi->fi_ypos;
        }
    }
}

/* 0x434B10
   Moves Gex or an object out of or along with a platform; flags in plt_flags (E_PLAT) */
void PlatformCollide(Platform *plat, CollideInfo *clid)
{
    GXObject *obj;
    GXObFrame *platFrame;
    GXObFrame *oldFrame;
    GXContour *contour;
    CollideInfo info;
    char *msg;
    int dxPlat;
    int dyPlat;
    int surfaceY;
    int oldTop;
    int column;
    int side;
    bool isPlayer;
    bool inside;

    dxPlat = plat->gob_xpos - plat->gob_xold;
    dyPlat = plat->gob_ypos - plat->gob_yold;
    obj = plat->gob_pgobClidWith;
    isPlayer = (GXObject *)pPlayer == obj;
    if (clid->cld_small != 0 && (plat->gob_phaClid->gxha_left & 0xffff) == 1 && isPlayer) {
        /* Hit area type 1 of a platform hurts Gex */
        PlayerTakeHit();
    }
    if ((plat->plt_flags & PLAT_FACE) != 0) {
        /* Front wall: only remember it, PlayerScanFaceObject does the rest */
        if (isPlayer) {
            if (pSolidContact0 == NULL) {
                pSolidContact0 = (GXObject *)plat;
            }
            else {
                pSolidContact1 = (GXObject *)plat;
            }
        }
        return;
    }
    if (clid->cld_type != 0) {
        return;
    }
    platFrame = GOB_GetFrame((GXObject *)plat);
    if (platFrame == NULL) {
        return;
    }
    if ((plat->plt_flags & PLAT_SOLID) != 0 ||
        ((plat->plt_flags & PLAT_SOLID_ON_FACE) != 0 && isPlayer && bPlayerOnFaceWall != 0)) {
        /* Solid from all sides */
        if (pClimbObject == (GXObject *)plat || (isPlayer && (plat->plt_flags & PLAT_SOLID_IF_WALKING) != 0 &&
                                                 abPadHeld.left == 0 && abPadHeld.right == 0)) {
            return;
        }
        info = *clid;
        side = PlatformFindSide(plat, obj, &info);
        if (side == 1 || side == 2) {
            /* Left or right side */
            PlatformUseContourEnd(&info.cld_g, (side == 1) == (info.cld_g.fi_xflip != 0));
            if (info.cld_o.fi_bottom < info.cld_g.fi_top) {
                /* Feet above the end of the contour: onto the top after all */
                if (side == 1) {
                    obj->gob_platform = (GXObject *)plat;
                    obj->gob_platHitType = 4;
                }
                side = 0;
            }
            else {
                inside = info.cld_o.fi_top >= info.cld_g.fi_top && info.cld_o.fi_bottom <= info.cld_g.fi_bottom;
                if (isPlayer) {
                    if (info.cld_o.fi_top < info.cld_g.fi_top) {
                        PlayerTouchSolidTop();
                    }
                    /* Already pushed the other way this frame: crushed */
                    if ((side == 1 ? obj->gob_rightEdge : obj->gob_leftEdge) != 0) {
                        PlatformCrushPlayer(plat, obj);
                    }
                }
                if (side == 1) {
                    /* Push the object out to the left */
                    obj->gob_leftEdge = info.cld_g.fi_left;
                    obj->gob_xpos += info.cld_g.fi_left - info.cld_o.fi_right;
                }
                else {
                    obj->gob_rightEdge = info.cld_g.fi_right;
                    obj->gob_xpos += info.cld_g.fi_right - info.cld_o.fi_left;
                }
                if (isPlayer) {
                    if (inside && (plat->plt_flags & PLAT_CLIMB) != 0) {
                        PlayerGrabClimbObject((GXObject *)plat, &info, side == 1);
                    }
                    iTouchedSolidSide = side;
                    pTouchedSolid = (GXObject *)plat;
                }
            }
        }
        else if (side == 3) {
            /* Bottom */
            if ((plat->plt_flags & PLAT_PUSH_ASIDE) != 0) {
                if (isPlayer) {
                    PlatformCrushPlayer(plat, obj);
                    return;
                }
                PlatformPushAside(plat, obj);
            }
            obj->gob_ypos += info.cld_g.fi_bottom - info.cld_o.fi_top;
            obj->gob_bottomEdge = info.cld_g.fi_bottom;
            if (isPlayer) {
                obj->gob_yVel = 0;
                if ((plat->plt_flags & PLAT_CLIMB) != 0) {
                    PlayerGrabClimbObject((GXObject *)plat, &info, 2);
                }
                iTouchedSolidSide = 3;
                pTouchedSolid = (GXObject *)plat;
            }
        }
        else {
            side = 0;
        }
        if (side != 0) {
            return;
        }
    }
    /* Top. Standing on it: move along, but not into walls */
    if (obj->gob_platform == (GXObject *)plat) {
        obj->gob_xpos += dxPlat;
        TILES_CheckXTileClid(pLevData, obj, NULL);
        obj->gob_ypos += dyPlat;
        TILES_CheckYTileClid(pLevData, obj, NULL);
    }
    if ((platFrame->gxfrm_left & 2) == 0) {
        surfaceY = clid->cld_g.fi_top;
    }
    else {
        /* Height of the contour under the object */
        contour = platFrame->gxfrm_contour;
        column = PlatformContourColumn(obj->gob_xpos, plat->gob_xpos, plat->gob_flags, contour);
        if (column < 0 || (uint)column >= contour->gxcon_width) {
            if ((plat->plt_flags & PLAT_SOLID) != 0) {
                PlatformPushFromContour(plat, obj, platFrame, column);
            }
            return;
        }
        if (contour->gxcon_data[column] == 0) {
            DEBUG_Printf("Bad Contour in Object Type #%ld: Non Perfect Green pixel at offset %ld\n", plat->gob_type,
                         column);
            return;
        }
        surfaceY = contour->gxcon_yoffset + contour->gxcon_data[column] * 0x10000 + plat->gob_ypos;
        /* Within 8 px of the surface */
        if ((obj->gob_ypos >= surfaceY && obj->gob_ypos < surfaceY + 0x80000) ||
            (obj->gob_ypos <= surfaceY && obj->gob_ypos > surfaceY - 0x80000 && obj->gob_oldContourDist == 0)) {
            obj->gob_platform = (GXObject *)plat;
        }
    }
    /* Height of the top in the last frame */
    oldFrame = GOB_GetOldFrame((GXObject *)plat);
    if (oldFrame == NULL) {
        oldTop = surfaceY - 0x100000;
    }
    else if ((oldFrame->gxfrm_left & 2) == 0) {
        oldTop = clid->cld_g.fi_top;
    }
    else {
        contour = oldFrame->gxfrm_contour;
        column = PlatformContourColumn(obj->gob_xold, plat->gob_xold, plat->gob_oldFlags, contour);
        if (column < 0) {
            column = 0;
        }
        else if ((uint)column >= contour->gxcon_width) {
            column = contour->gxcon_width - 1;
        }
        if (contour->gxcon_data[column] == 0) {
            oldTop = surfaceY - 0x180000;
        }
        else {
            oldTop = (contour->gxcon_data[column] - 1) * 0x10000 + contour->gxcon_yoffset + plat->gob_yold;
        }
    }
    if (iDebugLevel > 2) {
        msg = "---\nplatforms are already colliding";
        if (obj->gob_platform != (GXObject *)plat) {
            msg = "---\nNew collision";
        }
        printf(szFmtLoadStatus, msg);
        printf("otherOb->gob_ypos = %ld\n", obj->gob_ypos >> 16);
        printf("              top = %ld\n", surfaceY >> 16);
        printf("           topold = %ld\n", surfaceY >> 16);
        printf("otherOb->gob_yVel = %ld\n", obj->gob_yVel >> 16);
    }
    /* Land: already on it, or it came from above (2 px tolerance). Not while rising */
    if (obj->gob_yVel >= 0 &&
        (obj->gob_platform == (GXObject *)plat || (obj->gob_ypos >= surfaceY && obj->gob_yold <= oldTop + 0x20000)) &&
        (isPlayer || (obj->gob_flags & OB_CLDTYPE_MASK) != OB_CLD_PLAYER)) {
        obj->gob_platform = (GXObject *)plat;
        plat->gob_flags2 |= OB2_EVENT_HITCONTOUR;
        obj->gob_platHitType = 0;
        obj->gob_topEdge = surfaceY;
        obj->gob_ypos = surfaceY;
    }
}

/* 0x4355D0
   Collision of platforms (object type 3 and others) */
void PlatformClid(Platform *plat, CollideInfo *clid)
{
    GXObject *parent;
    int x;
    int y;
    int xOld;
    int yOld;

    x = plat->gob_xpos;
    y = plat->gob_ypos;
    xOld = plat->gob_xold;
    yOld = plat->gob_yold;
    /* Child platforms: use the world position while testing */
    for (parent = plat->gob_parent; parent != NULL; parent = parent->gob_parent) {
        plat->gob_xpos += parent->gob_xpos;
        plat->gob_ypos += parent->gob_ypos;
        plat->gob_xold += parent->gob_xold;
        plat->gob_yold += parent->gob_yold;
    }
    /* The real work */
    PlatformCollide(plat, clid);
    if (plat->gob_parent != NULL) {
        plat->gob_xpos = x;
        plat->gob_ypos = y;
        plat->gob_xold = xOld;
        plat->gob_yold = yOld;
    }
}
