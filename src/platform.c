#include "gex.h"

/* 0x434080
   Draw function: adds the positions of the parents, OB2_REZZIFY and OB2_PULSE_RED, always with scale and
   angle. Used by the Turtle and other script objects */
void GOB_DrawWithParentOffset(GXObject *obj)
{
    int x;
    int y;
    int origLastX;
    int origLastY;
    int origX;
    int origY;
    GXObject *parent;

    parent = obj->gob_parent;
    if ((obj->gob_flags2 & OB2_REZZIFY) != 0) {
        GOB_RezzifyObject(obj);
    }
    x = 0;
    if (parent == NULL) {
        if ((obj->gob_flags2 & OB2_PULSE_RED) == 0) {
            GOB_DisplayObjectScaleAndRotate(obj);
            return;
        }
        DrawPulsingRed(obj);
        return;
    }
    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    origLastX = obj->gob_last_x;
    origLastY = obj->gob_last_y;
    y = 0;
    /* Add up the positions of all parents */
    for (; parent->gob_parent != NULL; parent = parent->gob_parent) {
        x += parent->gob_xpos;
        y += parent->gob_ypos;
    }
    obj->gob_xpos = parent->gob_xpos + x + origX;
    /* last = now, so parts are drawn without interpolation */
    obj->gob_last_x = obj->gob_xpos;
    obj->gob_ypos = parent->gob_ypos + y + origY;
    obj->gob_last_y = obj->gob_ypos;
    if ((obj->gob_flags2 & OB2_PULSE_RED) == 0) {
        GOB_DisplayObjectScaleAndRotate(obj);
    }
    else {
        DrawPulsingRed(obj);
    }
    /* Relative position again */
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
    obj->gob_last_x = origLastX;
    obj->gob_last_y = origLastY;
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

    plat->gob_xold = plat->gob_xpos;
    plat->gob_yold = plat->gob_ypos;
    plat->gob_oldFlags = plat->gob_flags;
    plat->gob_oldGroup = plat->gob_currentFrameGroup;
    plat->gob_oldIndex = plat->gob_currentFrameIndex;
    plat->gob_leftEdge = 0;
    flags2 = plat->gob_flags2;
    plat->gob_rightEdge = 0;
    plat->gob_topEdge = 0;
    plat->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    plat->gob_flags2 = flags2;
    plat->gob_flags2 = flags2 & ~OB2_IN_WATER;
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
    if (plat->gob_platHitType == -1) {
        plat->gob_platform = NULL;
    }
    plat->gob_platHitType = -1;
}

/* 0x434670
   Draws a platform. The spinning and scaling below is an unused effect (bSpinPlatforms) */
void PlatformDraw(Platform *obj)
{
    uint a;
    int sine;
    int negCosine;
    int yScale;
    uint deg;
    uint *pCosine;
    int *cosTable;
    int angle;

    angle = iPlatformSpinAngle + 0x10000;
    if (iPlatformSpinAngle + 0x10000 >= 0x1000000) {
        angle = iPlatformSpinAngle - 0xff0000;
    }
    iPlatformSpinAngle = angle;
    angle = iPlatformSpinAngle;
    a = iPlatformSpinAngle & 0xffff0000;
    deg = iPlatformSpinAngle >> 16;
    if ((int)a < 0) {
        if ((int)a < -0x1000000) {
            a = (int)-deg >> 31;
            sine = ((((-deg ^ a) - a) & 0xff) ^ a) - a;
            if (sine <= 128) {
                if (sine <= 64) {
                    a = aiSinQuarter[sine];
                }
                else {
                    a = aiSinQuarter[128 - sine];
                }
            }
            else if (sine - 128 <= 0x40) {
                a = -aiSinQuarter[sine - 128];
            }
            else {
                a = -aiSinQuarter[0x100 - sine];
            }
        }
        else if ((int)a < -0x800000) {
            if ((int)(-0x80 - deg) <= 0x40) {
                a = -aiSinQuarter[-0x80 - deg];
            }
            else {
                a = -aiSinQuarter[deg + 0x100];
            }
        }
        else {
            if ((int)a > -0x400001) {
                cosTable = aiSinQuarter;
                goto LAB_0043483b;
            }
            a = aiSinQuarter[deg + 0x80];
        }
    LAB_00434846:
        a = -a;
    }
    else if ((int)a <= 0x1000000) {
        if ((int)a > 0x800000) {
            if ((int)(deg - 0x80) <= 0x40) {
                a = aiSinQuarter[deg - 0x80];
            }
            else {
                cosTable = aiSinQuarter + 0x100;
            LAB_0043483b:
                a = cosTable[-deg];
            }
            goto LAB_00434846;
        }
        if ((int)a <= 0x400000) {
            a = aiSinQuarter[deg];
        }
        else {
            a = aiSinQuarter[0x80 - deg];
        }
    }
    else {
        a = iPlatformSpinAngle >> 31;
        sine = ((((deg ^ a) - a) & 0xff) ^ a) - a;
        if (sine > 128) {
            if (sine - 128 <= 0x40) {
                a = aiSinQuarter[sine - 128];
            }
            else {
                a = aiSinQuarter[0x100 - sine];
            }
            goto LAB_00434846;
        }
        if (sine <= 64) {
            a = aiSinQuarter[sine];
        }
        else {
            a = aiSinQuarter[128 - sine];
        }
    }
    sine = a * 5;
    if (sine < 0) {
        sine = a * -5;
    }
    a = deg + 0x40;
    if ((int)a < 0) {
        if ((int)a < -256) {
            a = (int)(-deg - 64) >> 31;
            yScale = (((((-deg - 0x40) ^ a) - a) & 0xff) ^ a) - a;
            if (yScale <= 0x80) {
                if (yScale > 64) {
                    pCosine = aiSinQuarter + 128 - yScale;
                    goto LAB_004349a8;
                }
                negCosine = aiSinQuarter[yScale];
            }
            else if (yScale - 0x80 <= 0x40) {
                negCosine = -aiSinQuarter[yScale - 0x80];
            }
            else {
                negCosine = -aiSinQuarter[0x100 - yScale];
            }
        }
        else if ((int)a < -128) {
            if ((int)(-0xc0 - deg) <= 0x40) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negCosine = -aiSinQuarter[-0xc0 - deg];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negCosine = -aiSinQuarter[deg + 0x140];
            }
        }
        else {
            if ((int)a > -65) {
                pCosine = (uint *)((int)(aiSinQuarter - 64) + deg * -4);
                goto LAB_004349a8;
            }
            negCosine = aiSinQuarter[deg + 0xc0];
        }
    }
    else if ((int)a <= 256) {
        if ((int)a <= 128) {
            if ((int)a <= 64) {
                a = aiSinQuarter[deg + 0x40];
            }
            else {
                a = aiSinQuarter[0x40 - deg];
            }
            goto LAB_004349ac;
        }
        if ((int)(deg - 0x40) > 0x40) {
            pCosine = (uint *)((int)(aiSinQuarter + 192) + deg * -4);
            goto LAB_004349a8;
        }
        negCosine = aiSinQuarter[deg - 0x40];
    }
    else {
        deg = (int)a >> 31;
        yScale = ((((a ^ deg) - deg) & 0xff) ^ deg) - deg;
        if (yScale <= 0x80) {
            if (yScale <= 64) {
                a = aiSinQuarter[yScale];
            }
            else {
                a = aiSinQuarter[0x80 - yScale];
            }
            goto LAB_004349ac;
        }
        if (yScale - 0x80 <= 0x40) {
            negCosine = aiSinQuarter[yScale - 0x80];
        }
        else {
            pCosine = (uint *)(aiSinQuarter + 0x100 - yScale);
        LAB_004349a8:
            negCosine = *pCosine;
        }
    }
    a = -negCosine;
LAB_004349ac:
    yScale = a * 5;
    if (yScale < 0) {
        yScale = a * -5;
    }
    /* Unused effect: every platform spins and scales */
    if ((char)bSpinPlatforms == 0) {
        obj->gob_yScale = 0x10000;
        obj->gob_xScale = 0x10000;
        obj->gob_angle = 0;
        GOB_DisplayObject((GXObject *)obj);
        return;
    }
    obj->gob_xScale = sine;
    obj->gob_angle = angle;
    obj->gob_yScale = yScale;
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

/* 0x434B10
   Moves Gex or an object out of or along with a platform; flags in plt_flags (E_PLAT) */
void PlatformCollide(Platform *plat, CollideInfo *clid)
{
    GXObject *obj;
    int dxPlat;
    int dyPlat;
    E_OB platFlipX;
    int isPlayer;
    int overlapLeft;
    GXObFrame *objFrame;
    char *msg;
    uint hitKind;
    int overlapRight;
    E_OB flipX;
    int objSideX;
    uint signY;
    int negSideX;
    int platSideX;
    int side;
    int column;
    int endColumn2;
    int endColumn;
    GXObFrame *platFrame;
    CollideInfo info;
    GXObFrame *oldFrame;
    int oldTop;
    FrameInfo oldPlat;
    FrameInfo oldObj;
    int overlapTop;
    int surfaceY;
    int objSideRel;
    int overlapBottom;
    int objY;
    int objX;
    int objHeadRel;
    int contourX;
    GXContour *contour;
    E_OB objFlags;
    E_PLAT solidFlags;

    hitKind = 0;
    side = -1;
    if (clid->cld_small != 0) {
        /* Hit area type 1 of a platform hurts Gex */
        hitKind = plat->gob_phaClid->gxha_left & 0xffff;
    }
    dxPlat = plat->gob_xpos - plat->gob_xold;
    dyPlat = plat->gob_ypos - plat->gob_yold;
    obj = plat->gob_pgobClidWith;
    platFlipX = plat->gob_flags & OB_FLIPX;
    isPlayer = (GXObject *)pPlayer == obj;
    if (hitKind == 1 && isPlayer != 0) {
        PlayerTakeHit();
    }
    /* Front wall: only remember it, PlayerScanFaceObject does the rest */
    if ((plat->plt_flags & PLAT_FACE) == 0) {
        if (clid->cld_type != 0) {
            return;
        }
        platFrame = GOB_GetFrame((GXObject *)plat);
        if (platFrame == NULL) {
            return;
        }
        solidFlags = plat->plt_flags;
        /* Solid from all sides, or only a top to stand on? */
        if ((solidFlags & PLAT_SOLID) == 0 &&
            ((solidFlags & PLAT_SOLID_ON_FACE) == 0 || isPlayer == 0 || bPlayerOnFaceWall == 0)) {
            side = 0;
        }
        else if (pClimbObject != (GXObject *)plat && (isPlayer == 0 || (solidFlags & PLAT_SOLID_IF_WALKING) == 0 ||
                                                      abPadHeld.left != 0 || abPadHeld.right != 0)) {
            info = *clid;
            /* Boxes of both objects in the last frame */
            oldObj.fi_frame = GOB_GetOldFrame(obj);
            oldObj.fi_xpos = obj->gob_xold;
            oldObj.fi_ypos = obj->gob_yold;
            oldObj.fi_xflip = obj->gob_oldFlags >> 31;
            oldObj.fi_yflip = (obj->gob_oldFlags & OB_FLIPY) >> 30;
            oldObj.fi_angle = (obj->gob_angle + 0x200000U) & 0xc00000;
            CLD_ComputeAngleEdgesWithFrame(&oldObj);
            oldPlat.fi_frame = GOB_GetOldFrame((GXObject *)plat);
            oldPlat.fi_xpos = plat->gob_xold;
            oldPlat.fi_ypos = plat->gob_yold;
            oldPlat.fi_xflip = plat->gob_oldFlags >> 31;
            oldPlat.fi_yflip = (plat->gob_oldFlags & OB_FLIPY) >> 30;
            oldPlat.fi_angle = (plat->gob_angle + 0x200000U) & 0xc00000;
            CLD_ComputeAngleEdgesWithFrame(&oldPlat);
            /* Size of the overlap */
            overlapTop = info.cld_g.fi_top;
            if (info.cld_g.fi_top <= info.cld_o.fi_top) {
                overlapTop = info.cld_o.fi_top;
            }
            overlapBottom = info.cld_g.fi_bottom;
            if (info.cld_o.fi_bottom <= info.cld_g.fi_bottom) {
                overlapBottom = info.cld_o.fi_bottom;
            }
            signY = (overlapTop - overlapBottom) >> 31;
            overlapLeft = info.cld_o.fi_left;
            if (info.cld_o.fi_left <= info.cld_g.fi_left) {
                overlapLeft = info.cld_g.fi_left;
            }
            overlapRight = info.cld_g.fi_right;
            if (info.cld_o.fi_right <= info.cld_g.fi_right) {
                overlapRight = info.cld_o.fi_right;
            }
            /* Side: where the object was last frame + is the overlap wider than high */
            side = aiPlatformSide
                [(abs(overlapLeft - overlapRight) <= (int)(((overlapTop - overlapBottom) ^ signY) - signY) ? 0 : 0x10) |
                 (oldObj.fi_bottom - oldPlat.fi_top > 0 ? 0 : 4) | (oldPlat.fi_bottom - oldObj.fi_top > 0 ? 0 : 8) |
                 (uint)(oldObj.fi_right - oldPlat.fi_left <= 0) | (oldPlat.fi_right - oldObj.fi_left > 0 ? 0 : 2)];
            switch (side) {
            case 0:
                side = 0;
                break;
            case 1:
                if ((info.cld_g.fi_frame->gxfrm_left & 2) != 0) {
                    /* A contour platform is lower at its ends */
                    contour = info.cld_g.fi_frame->gxfrm_contour;
                    endColumn2 = 0;
                    if (info.cld_g.fi_xflip != 0) {
                        endColumn2 = contour->gxcon_width - 1;
                    }
                    if (contour->gxcon_data[endColumn2] != 0) {
                        info.cld_g.fi_top = (contour->gxcon_data[endColumn2] - 1) * 0x10000 + contour->gxcon_yoffset +
                                            info.cld_g.fi_ypos;
                    }
                }
                /* Feet above the end of the contour: onto the top after all */
                if (info.cld_o.fi_bottom < info.cld_g.fi_top) {
                    side = 0;
                    obj->gob_platform = (GXObject *)plat;
                    obj->gob_platHitType = 4;
                }
                else if (info.cld_o.fi_top < info.cld_g.fi_top || info.cld_g.fi_bottom < info.cld_o.fi_bottom) {
                    if (isPlayer != 0) {
                        if (info.cld_g.fi_top <= info.cld_o.fi_bottom && info.cld_o.fi_top < info.cld_g.fi_top) {
                            PlayerTouchSolidTop();
                        }
                        /* Already pushed the other way this frame: crushed */
                        if (obj->gob_rightEdge != 0) {
                            PlatformCrushPlayer(plat, obj);
                        }
                        iTouchedSolidSide = 1;
                        pTouchedSolid = (GXObject *)plat;
                    }
                    /* Push the object out to the left */
                    obj->gob_leftEdge = info.cld_g.fi_left;
                    obj->gob_xpos += info.cld_g.fi_left - info.cld_o.fi_right;
                }
                else {
                    if (isPlayer != 0 && obj->gob_rightEdge != 0) {
                        PlatformCrushPlayer(plat, obj);
                    }
                    obj->gob_leftEdge = info.cld_g.fi_left;
                    obj->gob_xpos += info.cld_g.fi_left - info.cld_o.fi_right;
                    if (isPlayer != 0) {
                        if ((plat->plt_flags & PLAT_CLIMB) != 0) {
                            PlayerGrabClimbObject((GXObject *)plat, &info, 1);
                        }
                        iTouchedSolidSide = 1;
                        goto LAB_00435150;
                    }
                }
                break;
            case 2:
                if ((info.cld_g.fi_frame->gxfrm_left & 2) != 0) {
                    contour = info.cld_g.fi_frame->gxfrm_contour;
                    endColumn = 0;
                    if (info.cld_g.fi_xflip == 0) {
                        endColumn = contour->gxcon_width - 1;
                    }
                    if (contour->gxcon_data[endColumn] != 0) {
                        info.cld_g.fi_top = (contour->gxcon_data[endColumn] - 1) * 0x10000 + contour->gxcon_yoffset +
                                            info.cld_g.fi_ypos;
                    }
                }
                if (info.cld_o.fi_bottom < info.cld_g.fi_top) {
                    side = 0;
                }
                else if (info.cld_o.fi_top < info.cld_g.fi_top || info.cld_g.fi_bottom < info.cld_o.fi_bottom) {
                    if (isPlayer != 0) {
                        if (info.cld_g.fi_top <= info.cld_o.fi_bottom && info.cld_o.fi_top < info.cld_g.fi_top) {
                            PlayerTouchSolidTop();
                        }
                        if (obj->gob_leftEdge != 0) {
                            PlatformCrushPlayer(plat, obj);
                        }
                        iTouchedSolidSide = 2;
                        pTouchedSolid = (GXObject *)plat;
                    }
                    obj->gob_xpos += info.cld_g.fi_right - info.cld_o.fi_left;
                    /* Push the object out to the right */
                    obj->gob_rightEdge = info.cld_g.fi_right;
                }
                else {
                    if (isPlayer != 0 && obj->gob_leftEdge != 0) {
                        PlatformCrushPlayer(plat, obj);
                    }
                    obj->gob_xpos += info.cld_g.fi_right - info.cld_o.fi_left;
                    obj->gob_rightEdge = info.cld_g.fi_right;
                    if (isPlayer != 0) {
                        if ((plat->plt_flags & PLAT_CLIMB) != 0) {
                            PlayerGrabClimbObject((GXObject *)plat, &info, 0);
                        }
                        iTouchedSolidSide = 2;
                        goto LAB_00435150;
                    }
                }
                break;
            case 3:
                if (isPlayer == 0) {
                    if ((plat->plt_flags & PLAT_PUSH_ASIDE) != 0) {
                        PlatformPushAside(plat, obj);
                    }
                }
                else if ((plat->plt_flags & PLAT_PUSH_ASIDE) != 0) {
                    PlatformCrushPlayer(plat, obj);
                    break;
                }
                /* Bottom: push it down */
                obj->gob_ypos += info.cld_g.fi_bottom - info.cld_o.fi_top;
                obj->gob_bottomEdge = info.cld_g.fi_bottom;
                if (isPlayer != 0) {
                    obj->gob_yVel = 0;
                    if ((plat->plt_flags & PLAT_CLIMB) != 0) {
                        PlayerGrabClimbObject((GXObject *)plat, &info, 2);
                    }
                    iTouchedSolidSide = 3;
                LAB_00435150:
                    pTouchedSolid = (GXObject *)plat;
                }
                break;
            default:
                side = 0;
            }
        }
    }
    else if (isPlayer != 0) {
        if (pSolidContact0 == NULL) {
            pSolidContact0 = (GXObject *)plat;
        }
        else {
            pSolidContact1 = (GXObject *)plat;
        }
    }
    if (side != 0) {
        return;
    }
    /* Standing on it: move along, but not into walls */
    if (obj->gob_platform == (GXObject *)plat) {
        obj->gob_xpos += dxPlat;
        TILES_CheckXTileClid(pLevData, obj, NULL);
        obj->gob_ypos += dyPlat;
        TILES_CheckYTileClid(pLevData, obj, NULL);
    }
    if ((platFrame->gxfrm_left & 2) == 0) {
        surfaceY = clid->cld_g.fi_top;
    LAB_00435420:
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
            if ((plat->gob_oldFlags & OB_FLIPX) == 0) {
                column = obj->gob_xold - plat->gob_xold - contour->gxcon_xoffset;
            }
            else {
                column = plat->gob_xold - obj->gob_xold - contour->gxcon_xoffset;
            }
            column >>= 16;
            if (column < 0) {
                column = 0;
            }
            else if (contour->gxcon_width <= (uint)column) {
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
        /* Land: already on it, or it came from above (2 px tolerance) and is not rising */
        if (((obj->gob_platform == (GXObject *)plat && obj->gob_yVel >= 0) ||
             (surfaceY <= obj->gob_ypos && obj->gob_yold <= oldTop + 0x20000 && obj->gob_yVel >= 0)) &&
            (isPlayer != 0 || ((byte)(obj->gob_flags >> 8) & 0xf) != 2)) {
            obj->gob_platform = (GXObject *)plat;
            plat->gob_flags2 |= OB2_EVENT_HITCONTOUR;
            obj->gob_platHitType = 0;
            obj->gob_topEdge = surfaceY;
            obj->gob_ypos = surfaceY;
        }
        return;
    }
    contour = platFrame->gxfrm_contour;
    if (platFlipX == 0) {
        column = obj->gob_xpos - plat->gob_xpos - contour->gxcon_xoffset;
    }
    else {
        column = plat->gob_xpos - obj->gob_xpos - contour->gxcon_xoffset;
    }
    /* Contour column under the object */
    column >>= 16;
    if (column >= 0 && (uint)column < contour->gxcon_width) {
        if (contour->gxcon_data[column] == 0) {
            DEBUG_Printf("Bad Contour in Object Type #%ld: Non Perfect Green pixel at offset %ld\n", plat->gob_type,
                         column);
            return;
        }
        objY = obj->gob_ypos;
        surfaceY = contour->gxcon_yoffset + (uint)contour->gxcon_data[column] * 0x10000 + plat->gob_ypos;
        /* Within 8 px of the surface */
        if ((surfaceY <= objY && objY < surfaceY + 0x80000) ||
            (objY <= surfaceY && surfaceY - 0x80000 < objY && obj->gob_oldContourDist == 0)) {
            obj->gob_platform = (GXObject *)plat;
        }
        goto LAB_00435420;
    }
    if ((plat->plt_flags & PLAT_SOLID) == 0) {
        return;
    }
    /* Beside the contour of a solid platform: push the object out sideways */
    objFrame = GOB_GetFrame(obj);
    flipX = plat->gob_flags & OB_FLIPX;
    if (flipX == 0) {
        objFlags = obj->gob_flags;
        if (column >= 0) {
            if ((objFlags & OB_FLIPX) == 0) {
                objSideRel = objFrame->gxfrm_left;
            }
            else {
                objSideRel = -objFrame->gxfrm_right;
            }
            goto LAB_004352d0;
        }
    }
    else {
        if (column < 0) {
            if ((obj->gob_flags & OB_FLIPX) == 0) {
                objSideRel = objFrame->gxfrm_left;
            }
            else {
                objSideRel = -objFrame->gxfrm_right;
            }
            goto LAB_004352d0;
        }
        objFlags = obj->gob_flags;
    }
    if ((objFlags & OB_FLIPX) == 0) {
        objSideRel = objFrame->gxfrm_right;
    }
    else {
        objSideRel = -objFrame->gxfrm_left;
    }
LAB_004352d0:
    objX = obj->gob_xpos;
    objSideX = objSideRel + objX;
    if ((obj->gob_flags & OB_FLIPY) == 0) {
        objHeadRel = objFrame->gxfrm_bottom;
    }
    else {
        objHeadRel = -objFrame->gxfrm_top;
    }
    if (column < 0) {
        platSideX = platFrame->gxfrm_left;
        if (flipX != 0) {
            platSideX = -platSideX;
        }
    }
    else {
        platSideX = platFrame->gxfrm_right;
        if (flipX != 0) {
            negSideX = -platSideX;
            platSideX = negSideX;
        }
    }
    platSideX += plat->gob_xpos;
    if (platFlipX == 0) {
        contourX = objSideX - contour->gxcon_xoffset - plat->gob_xpos;
    }
    else {
        contourX = plat->gob_xpos - contour->gxcon_xoffset - objSideX;
    }
    info.cld_small = (int)contour->gxcon_data[contourX >> 16];
    if (info.cld_small == 0) {
        return;
    }
    if (objHeadRel + obj->gob_ypos - 0x30000 <=
        (int)((info.cld_small - 1) * 0x10000 + contour->gxcon_yoffset + plat->gob_ypos)) {
        return;
    }
    if (column < 0) {
        if (flipX == 0) {
            obj->gob_xpos = platSideX - objSideX + objX - 0x10000;
            return;
        }
        obj->gob_xpos = platSideX - objSideX + objX + 0x10000;
        return;
    }
    if (flipX == 0) {
        obj->gob_xpos = platSideX - objSideX + objX + 0x10000;
        return;
    }
    obj->gob_xpos = platSideX - objSideX + objX - 0x10000;
}

/* 0x4355D0
   Collision of platforms (object type 3 and others) */
void PlatformClid(Platform *plat, CollideInfo *clid)
{
    int xSum;
    int yOldSum;
    int ySum;
    int xOldSum;
    GXObject *parent;
    int x;
    int xOld;
    int y;
    int yOld;

    x = plat->gob_xpos;
    parent = plat->gob_parent;
    y = plat->gob_ypos;
    xOld = plat->gob_xold;
    yOld = plat->gob_yold;
    xSum = 0;
    if (parent != NULL) {
        ySum = 0;
        xOldSum = 0;
        yOldSum = 0;
        /* Child platforms: use the world position while testing */
        for (; parent->gob_parent != NULL; parent = parent->gob_parent) {
            xSum += parent->gob_xpos;
            ySum += parent->gob_ypos;
            xOldSum += parent->gob_xold;
            yOldSum += parent->gob_yold;
        }
        plat->gob_xpos = parent->gob_xpos + xSum + x;
        plat->gob_ypos = parent->gob_ypos + ySum + y;
        plat->gob_xold = parent->gob_xold + xOldSum + xOld;
        plat->gob_yold = parent->gob_yold + yOldSum + yOld;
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
