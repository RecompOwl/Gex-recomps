#include "gex.h"

/* Index in aiPlatformSide: where the object was in the last tick, and the shape of the overlap */
#define PSH_WAS_LEFT 0x1
#define PSH_WAS_RIGHT 0x2
#define PSH_WAS_ABOVE 0x4
#define PSH_WAS_BELOW 0x8
#define PSH_WIDE 0x10

/* 0x49A44
   Draw function: adds the positions of the parents, OB2_REZZIFY and OB2_PULSE_RED, always with scale and
   angle. Used by the Turtle and other script objects */
void GOB_DrawWithParentOffset(GXObject *obj)
{
    int origX;
    int origY;

    if ((obj->gob_flags2 & OB2_REZZIFY) != 0) {
        GOB_RezzifyObject(obj);
    }
    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    GOB_MakePosAbsolute(obj);
    if ((obj->gob_flags2 & OB2_PULSE_RED) == 0) {
        GOB_DisplayObjectScaleAndRotate(obj);
    }
    else {
        DrawPulsingRed(obj);
    }
    /* Relative position again */
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
}

/* 1 = forwards, -1 = backwards */
static int PlatformPathDirection(Platform *plat)
{
    return (plat->plt_flags & PLAT_BACKWARDS) != 0 ? -1 : 1;
}

/* First point of the path in the direction of the platform */
static PathPoint *PlatformPathStart(Platform *plat)
{
    if ((plat->plt_flags & PLAT_BACKWARDS) == 0) {
        return plat->plt_path->pth_points;
    }
    return plat->plt_path->pth_lastPoint;
}

/* 0x414E8
   Jumps nPoints along the path without changing the speed */
void PlatformPathSkip(Platform *plat, int nPoints)
{
    PathPoint *pos;
    PathPoint *first;
    int direction;
    int dx;
    int dy;

    pos = plat->plt_pos;
    direction = PlatformPathDirection(plat);
    for (; nPoints != 0; nPoints--) {
        dx = pos->pp_dx;
        dy = pos->pp_dy;
        pos += direction;
        if (dx == PATH_END) {
            /* Start over */
            plat->gob_flags2 |= OB2_EVENT_ENDPATH;
            first = PlatformPathStart(plat);
            pos = first + direction;
            dx = first->pp_dx;
            dy = first->pp_dy;
            if ((plat->plt_flags & PLAT_STOP_AT_END) != 0) {
                plat->plt_pos = first;
                plat->gob_newState = plat->gob_state + 1;
                return;
            }
        }
        plat->gob_xpos += PATH_STEP(direction * dx);
        plat->gob_ypos += PATH_STEP(direction * dy);
    }
    plat->plt_pos = pos;
}

/* Moves always, or only while Gex stands, hangs or clings on it */
static bool PlatformMayMove(Platform *plat)
{
    bool bRidden;

    if ((plat->plt_flags & PLAT_MOVE_WHEN_RIDDEN) == 0) {
        return true;
    }
    bRidden = pPlayer != NULL && (pPlayer->gob_platform == (GXObject *)plat || pClimbObject == (GXObject *)plat ||
                                  pSolidContact1 == (GXObject *)plat || pSolidContact0 == (GXObject *)plat);
    if (!bRidden && (plat->plt_flags & PLAT_STARTED) == 0) {
        return false;
    }
    if ((plat->plt_flags & PLAT_KEEP_MOVING) != 0) {
        plat->plt_flags |= PLAT_STARTED;
    }
    return true;
}

static void PlatformLimitSpeed(Platform *plat)
{
    if (plat->plt_maxSpeed != 0 && plat->plt_speed > plat->plt_maxSpeed) {
        plat->plt_speed = plat->plt_maxSpeed;
    }
}

/* Swing: gains speed downwards and loses it upwards. true = it turns round because the speed is used up */
static bool PlatformSwing(Platform *plat, int dy)
{
    if (dy > 0) {
        plat->plt_speed += plat->plt_accl;
    }
    if (dy < 0) {
        plat->plt_speed -= plat->plt_accl;
    }
    PlatformLimitSpeed(plat);
    if (plat->plt_speed > 0) {
        return false;
    }
    plat->plt_speed = -plat->plt_speed;
    plat->plt_flags ^= PLAT_BACKWARDS;
    return true;
}

/* 0x415EC
   Moves a platform along its path (ObjPath: list of small steps). plt_speed = steps per tick in 16.16 */
void PlatformPathMove(Platform *plat)
{
    PathPoint *pos;
    PathPoint *first;
    int nPoints;
    int dx;
    int dy;

    if (plat->plt_path == NULL || !PlatformMayMove(plat)) {
        return;
    }
    if ((plat->plt_flags & PLAT_SWING) == 0) {
        plat->plt_speed += plat->plt_accl;
        PlatformLimitSpeed(plat);
        plat->plt_speed = max(plat->plt_speed, 0);
    }
    /* Whole path points for this tick; plt_fraction keeps the rest */
    plat->plt_fraction += plat->plt_speed;
    nPoints = FIXED_INT(plat->plt_fraction);
    plat->plt_fraction = FIXED_FRACTION(plat->plt_fraction);
    pos = plat->plt_pos;
    for (; nPoints != 0; nPoints--) {
        dx = pos->pp_dx;
        dy = pos->pp_dy;
        pos += PlatformPathDirection(plat);
        if (dx == PATH_END) {
            /* Turn round or start over */
            plat->gob_flags2 |= OB2_EVENT_ENDPATH;
            if ((plat->plt_flags & PLAT_PINGPONG) != 0) {
                plat->plt_flags ^= PLAT_BACKWARDS;
            }
            first = PlatformPathStart(plat);
            pos = first + PlatformPathDirection(plat);
            dx = first->pp_dx;
            dy = first->pp_dy;
            if ((plat->plt_flags & PLAT_STOP_AT_END) != 0) {
                /* Next state */
                plat->plt_pos = first;
                plat->gob_newState = plat->gob_state + 1;
                return;
            }
        }
        dx = PATH_STEP(PlatformPathDirection(plat) * dx);
        dy = PATH_STEP(PlatformPathDirection(plat) * dy);
        /* Leftover of the original: gob_yAccl gets the x step */
        plat->gob_yAccl = dx * 512;
        if ((plat->plt_flags & PLAT_SWING) != 0 && PlatformSwing(plat, dy)) {
            /* The turn costs no point */
            nPoints++;
            pos += PlatformPathDirection(plat);
        }
        plat->gob_xpos += dx;
        plat->gob_ypos += dy;
    }
    plat->plt_pos = pos;
}

/* 0x418DC
   Platform state PST_ON_PATH: follow the path (nothing to do here, PlatformDoit moves it) */
void PlatformInitPathState(Platform *plat)
{
}

/* 0x418EC
   Platform state PST_FALLS */
void PlatformFallState(Platform *plat)
{
    GOB_MoveX((GXObject *)plat);
    GOB_MoveY((GXObject *)plat);
}

/* 0x41918
   Start of platform state PST_FALLS: with PLAT_FALL_AT_END it falls off the path, otherwise it stops */
void PlatformInitFallState(Platform *plat)
{
    if ((plat->plt_flags & PLAT_FALL_AT_END) == 0) {
        PlatformInitStopState(plat);
        return;
    }
    plat->gob_state = PST_FALLS;
    plat->gob_maxyVel = GEX_POS(14);
    plat->gob_yAccl = GEX_POS(1.125);
    plat->gob_yVel = 0;
    plat->gob_xAccl = 0;
    plat->gob_maxxVel = GEX_POS(5);
    plat->gob_xVel = plat->plt_speed;
    PlatformFallState(plat);
}

/* 0x419CC
   Platform state PST_STOPPED: nothing */
void PlatformStopState(Platform *plat)
{
}

/* 0x419DC
   Start of platform state PST_STOPPED */
void PlatformInitStopState(Platform *plat)
{
    plat->gob_state = PST_STOPPED;
    PlatformStopState(plat);
}

/* 0x41A08
   Platform (type 3 and others): state machine (E_PLATSTATE) and animation. gob_yVel is also the frame clock:
   plt_frameSpeed is added every tick */
void PlatformDoit(Platform *plat)
{
    GOB_SaveOldState((GXObject *)plat);
    if (OBI_CheckRemoveObject((GXObject *)plat) == 0) {
        if (plat->gob_newState < 0) {
            apfnPlatformState[plat->gob_state]((GXObject *)plat);
        }
        else {
            apfnPlatformStateInit[plat->gob_newState]((GXObject *)plat);
            plat->gob_newState = -1;
        }
        plat->gob_yVel += plat->plt_frameSpeed;
        if (plat->gob_yVel > FIXED(1)) {
            plat->gob_yVel -= FIXED(1);
            plat->gob_currentFrameIndex++;
        }
    }
    GOB_ResetPlatformHit((GXObject *)plat);
}

/* 0x41B58
   Draws a platform. All of them spin and change their size while the tongue button of pad 2 is held */
void PlatformDraw(Platform *obj)
{
    iPlatformSpinAngle += FIXED(1);
    if (iPlatformSpinAngle >= GEX_ANGLE(360)) {
        iPlatformSpinAngle -= GEX_ANGLE(360);
    }
    if (abPad2Held.tongue == 0) {
        obj->gob_yScale = FIXED(1);
        obj->gob_xScale = FIXED(1);
        obj->gob_angle = 0;
        GOB_DisplayObject((GXObject *)obj);
        return;
    }
    obj->gob_xScale = abs(UTL_Sin(GEX_ANGLE_STEP(iPlatformSpinAngle)) * 5);
    obj->gob_yScale = abs(UTL_Cos(GEX_ANGLE_STEP(iPlatformSpinAngle)) * 5);
    obj->gob_angle = iPlatformSpinAngle;
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x4262C
   Puts an object to the start of its path, direction forwards */
void GOB_InitPath(Platform *obj)
{
    if (obj->plt_path != NULL) {
        obj->plt_pos = obj->plt_path->pth_points;
        obj->plt_flags &= ~PLAT_BACKWARDS;
    }
}

/* 0x42660
   Sets the platform to the start of its path */
void PlatformInit(Platform *plat, int bRemoved)
{
    GOB_InitPath(plat);
}

/* 0x42684
   PLAT_PUSH_ASIDE: moves the object next to the platform, to the side where it already is */
void PlatformPushAside(Platform *plat, GXObject *obj)
{
    FrameInfo fiPlat;
    FrameInfo fi;

    if (CLD_ComputeAngleEdges((GXObject *)plat, &fiPlat) == 0 || CLD_ComputeAngleEdges(obj, &fi) == 0) {
        return;
    }
    if (obj->gob_xpos < plat->gob_xpos) {
        obj->gob_xpos += fiPlat.fi_left - fi.fi_right;
    }
    else {
        obj->gob_xpos += fiPlat.fi_right - fi.fi_left;
    }
}

/* 0x42718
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
        return GEX_POS_PIXEL(x - platX - contour->gxcon_xoffset);
    }
    return GEX_POS_PIXEL(platX - x - contour->gxcon_xoffset);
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
    if (height == 0 || feet - GEX_POS(3) <= (int)(GEX_POS(height - 1) + contour->gxcon_yoffset + plat->gob_ypos)) {
        return;
    }
    obj->gob_xpos += platSide - objSide + (objIsRight ? GEX_POS(1) : GEX_POS(-1));
}

/* Box of an object in the last tick */
static void PlatformGetOldBox(GXObject *obj, FrameInfo *fi)
{
    /* The first picture of an idle animation is in another file than the one before. The original uses a box that
       was never set then, and it was chance which side of the platform he had hit */
    fi->fi_frame = GOB_GetOldFrame(obj);
    if (fi->fi_frame == NULL) {
        fi->fi_frame = GOB_GetFrame(obj);
    }
    fi->fi_xpos = obj->gob_xold;
    fi->fi_ypos = obj->gob_yold;
    fi->fi_xflip = (obj->gob_oldFlags & OB_FLIPX) != 0;
    fi->fi_yflip = (obj->gob_oldFlags & OB_FLIPY) != 0;
    fi->fi_angle = GEX_ANGLE_ROUND_90(obj->gob_angle);
    CLD_ComputeAngleEdgesWithFrame(fi);
}

/* Side of the platform that obj has hit (PLS_*). Depends on where both were in the last tick and on whether the
   overlap is wider than high */
static E_PLATSIDE PlatformFindSide(Platform *plat, GXObject *obj, CollideInfo *info)
{
    FrameInfo oldPlat;
    FrameInfo oldObj;
    int width;
    int height;
    int hit;

    PlatformGetOldBox(obj, &oldObj);
    PlatformGetOldBox((GXObject *)plat, &oldPlat);
    width = min(info->cld_g.fi_right, info->cld_o.fi_right) - max(info->cld_g.fi_left, info->cld_o.fi_left);
    height = min(info->cld_g.fi_bottom, info->cld_o.fi_bottom) - max(info->cld_g.fi_top, info->cld_o.fi_top);
    hit = 0;
    if (oldObj.fi_right <= oldPlat.fi_left) {
        hit |= PSH_WAS_LEFT;
    }
    if (oldObj.fi_left >= oldPlat.fi_right) {
        hit |= PSH_WAS_RIGHT;
    }
    if (oldObj.fi_bottom <= oldPlat.fi_top) {
        hit |= PSH_WAS_ABOVE;
    }
    if (oldObj.fi_top >= oldPlat.fi_bottom) {
        hit |= PSH_WAS_BELOW;
    }
    if (abs(width) > abs(height)) {
        hit |= PSH_WIDE;
    }
    return aiPlatformSide[hit];
}

/* A contour platform is lower at its ends: takes the height of the first or last column as its top */
static void PlatformUseContourEnd(FrameInfo *fi, bool last)
{
    GXContour *contour;
    int height;

    if ((fi->fi_frame->gxfrm_left & FRM_HAS_CONTOUR) != 0) {
        contour = fi->fi_frame->gxfrm_contour;
        height = contour->gxcon_data[last ? contour->gxcon_width - 1 : 0];
        if (height != 0) {
            fi->fi_top = GEX_POS(height - 1) + contour->gxcon_yoffset + fi->fi_ypos;
        }
    }
}

/* An object hits the left or right side of a solid platform and is pushed out. False: its feet are above the end of the
   contour, so it is on top */
static bool PlatformHitSide(Platform *plat, GXObject *obj, CollideInfo *info, E_PLATSIDE side)
{
    FrameInfo *box;
    FrameInfo *objBox;
    bool isPlayer;
    bool inside;

    box = &info->cld_g;
    objBox = &info->cld_o;
    PlatformUseContourEnd(box, (side == PLS_LEFT) == (box->fi_xflip != 0));
    if (objBox->fi_bottom < box->fi_top) {
        if (side == PLS_LEFT) {
            obj->gob_platform = (GXObject *)plat;
            obj->gob_platHitType = PHT_END_OF_CONTOUR;
        }
        return false;
    }
    isPlayer = obj == (GXObject *)pPlayer;
    if (isPlayer) {
        if (objBox->fi_top < box->fi_top) {
            PlayerTouchSolidTop();
        }
        /* Already pushed the other way this frame: crushed */
        if ((side == PLS_LEFT ? obj->gob_rightEdge : obj->gob_leftEdge) != 0) {
            PlatformCrushPlayer(plat, obj);
        }
    }
    inside = objBox->fi_top >= box->fi_top && objBox->fi_bottom <= box->fi_bottom;
    if (side == PLS_LEFT) {
        obj->gob_leftEdge = box->fi_left;
        obj->gob_xpos += box->fi_left - objBox->fi_right;
    }
    else {
        obj->gob_rightEdge = box->fi_right;
        obj->gob_xpos += box->fi_right - objBox->fi_left;
    }
    if (isPlayer) {
        if (inside && (plat->plt_flags & PLAT_CLIMB) != 0) {
            PlayerGrabClimbObject((GXObject *)plat, info, side);
        }
        iTouchedSolidSide = side;
        pTouchedSolid = (GXObject *)plat;
    }
    return true;
}

/* An object hits the lower side of a solid platform with its head */
static void PlatformHitBottom(Platform *plat, GXObject *obj, CollideInfo *info)
{
    bool isPlayer;

    isPlayer = obj == (GXObject *)pPlayer;
    if ((plat->plt_flags & PLAT_PUSH_ASIDE) != 0) {
        if (isPlayer) {
            PlatformCrushPlayer(plat, obj);
            return;
        }
        PlatformPushAside(plat, obj);
    }
    obj->gob_ypos += info->cld_g.fi_bottom - info->cld_o.fi_top;
    obj->gob_bottomEdge = info->cld_g.fi_bottom;
    if (isPlayer) {
        obj->gob_yVel = 0;
        if ((plat->plt_flags & PLAT_CLIMB) != 0) {
            PlayerGrabClimbObject((GXObject *)plat, info, PLS_BOTTOM);
        }
        iTouchedSolidSide = PLS_BOTTOM;
        pTouchedSolid = (GXObject *)plat;
    }
}

/* Is this platform solid from all sides for the object? */
static bool PlatformIsSolid(Platform *plat, GXObject *obj)
{
    if ((plat->plt_flags & PLAT_SOLID) != 0) {
        return true;
    }
    return (plat->plt_flags & PLAT_SOLID_ON_FACE) != 0 && obj == (GXObject *)pPlayer && bPlayerOnFaceWall != 0;
}

/* Gex hangs on it, or it lets him pass while he does not walk */
static bool PlatformIgnoresPlayer(Platform *plat, GXObject *obj)
{
    if (pClimbObject == (GXObject *)plat) {
        return true;
    }
    return obj == (GXObject *)pPlayer && (plat->plt_flags & PLAT_SOLID_IF_WALKING) != 0 && abPadHeld.left == 0 &&
           abPadHeld.right == 0;
}

/* Height of the platform under the object. False = the object is not over its contour */
static bool PlatformGetSurface(Platform *plat, GXObject *obj, CollideInfo *clid, GXObFrame *frame, int *surfaceY)
{
    GXContour *contour;
    int column;

    if ((frame->gxfrm_left & FRM_HAS_CONTOUR) == 0) {
        *surfaceY = clid->cld_g.fi_top;
        return true;
    }
    contour = frame->gxfrm_contour;
    column = PlatformContourColumn(obj->gob_xpos, plat->gob_xpos, plat->gob_flags, contour);
    if (column < 0 || (uint)column >= contour->gxcon_width) {
        if ((plat->plt_flags & PLAT_SOLID) != 0) {
            PlatformPushFromContour(plat, obj, frame, column);
        }
        return false;
    }
    if (contour->gxcon_data[column] == 0) {
        DEBUG_Printf("Bad Contour in Object Type #%d: Non Perfect Green pixel at offset %d\n", plat->gob_type, column);
        return false;
    }
    *surfaceY = contour->gxcon_yoffset + GEX_POS(contour->gxcon_data[column]) + plat->gob_ypos;
    return true;
}

/* Height of the platform under the object in the last tick */
static int PlatformGetOldSurface(Platform *plat, GXObject *obj, CollideInfo *clid, int surfaceY)
{
    GXObFrame *frame;
    GXContour *contour;
    int column;

    frame = GOB_GetOldFrame((GXObject *)plat);
    if (frame == NULL) {
        return surfaceY - GEX_POS(16);
    }
    if ((frame->gxfrm_left & FRM_HAS_CONTOUR) == 0) {
        return clid->cld_g.fi_top;
    }
    contour = frame->gxfrm_contour;
    column = PlatformContourColumn(obj->gob_xold, plat->gob_xold, plat->gob_oldFlags, contour);
    if (column < 0) {
        column = 0;
    }
    else if ((uint)column >= contour->gxcon_width) {
        column = contour->gxcon_width - 1;
    }
    if (contour->gxcon_data[column] == 0) {
        return surfaceY - GEX_POS(24);
    }
    return GEX_POS(contour->gxcon_data[column] - 1) + contour->gxcon_yoffset + plat->gob_yold;
}

static void PlatformPrintCollision(Platform *plat, GXObject *obj, int surfaceY)
{
    char *msg;

    msg = "---\nNew collision";
    if (obj->gob_platform == (GXObject *)plat) {
        msg = "---\nplatforms are already colliding";
    }
    printf(szFmtLoadStatus, msg);
    DEBUG_Printf("otherOb->gob_ypos = %d\n", GEX_POS_PIXEL(obj->gob_ypos));
    DEBUG_Printf("              top = %d\n", GEX_POS_PIXEL(surfaceY));
    DEBUG_Printf("           topold = %d\n", GEX_POS_PIXEL(surfaceY));
    DEBUG_Printf("otherOb->gob_yVel = %d\n", GEX_POS_PIXEL(obj->gob_yVel));
}

/* An object is on top of the platform: it moves along, or lands */
static void PlatformHitTop(Platform *plat, GXObject *obj, CollideInfo *clid, GXObFrame *frame)
{
    int surfaceY;
    int oldSurfaceY;
    bool bFromAbove;

    if (obj->gob_platform == (GXObject *)plat) {
        /* Standing on it: moves along, but not into walls */
        obj->gob_xpos += plat->gob_xpos - plat->gob_xold;
        TILES_CheckXTileClid(pLevData, obj, NULL);
        obj->gob_ypos += plat->gob_ypos - plat->gob_yold;
        TILES_CheckYTileClid(pLevData, obj, NULL);
    }
    if (!PlatformGetSurface(plat, obj, clid, frame, &surfaceY)) {
        return;
    }
    if ((frame->gxfrm_left & FRM_HAS_CONTOUR) != 0) {
        /* Within 8 pixels of the contour he stands on it */
        if ((obj->gob_ypos >= surfaceY && obj->gob_ypos < surfaceY + GEX_POS(8)) ||
            (obj->gob_ypos <= surfaceY && obj->gob_ypos > surfaceY - GEX_POS(8) && obj->gob_oldContourDist == 0)) {
            obj->gob_platform = (GXObject *)plat;
        }
    }
    oldSurfaceY = PlatformGetOldSurface(plat, obj, clid, surfaceY);
    if (iDebugLevel > 2) {
        PlatformPrintCollision(plat, obj, surfaceY);
    }
    if (obj->gob_yVel < 0 || (obj != (GXObject *)pPlayer && (obj->gob_flags & OB_CLDTYPE_MASK) == OB_CLD_PLAYER)) {
        return;
    }
    /* Lands when he came from above, with 2 pixels tolerance */
    bFromAbove = obj->gob_ypos >= surfaceY && obj->gob_yold <= oldSurfaceY + GEX_POS(2);
    if (bFromAbove || obj->gob_platform == (GXObject *)plat) {
        obj->gob_platform = (GXObject *)plat;
        plat->gob_flags2 |= OB2_EVENT_HITCONTOUR;
        obj->gob_platHitType = PHT_ON_TOP;
        obj->gob_topEdge = surfaceY;
        obj->gob_ypos = surfaceY;
    }
}

/* 0x42764
   Moves Gex or an object out of or along with a platform; flags in plt_flags (E_PLAT) */
void PlatformCollide(Platform *plat, CollideInfo *clid)
{
    GXObject *obj;
    GXObFrame *frame;
    CollideInfo info;
    E_PLATSIDE side;
    bool isPlayer;

    obj = plat->gob_pgobClidWith;
    isPlayer = obj == (GXObject *)pPlayer;
    if (clid->cld_small != 0 && HIT_AREA_TYPE(plat->gob_phaClid) == HA_ATTACK && isPlayer) {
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
    frame = GOB_GetFrame((GXObject *)plat);
    if (frame == NULL) {
        return;
    }
    if (PlatformIsSolid(plat, obj)) {
        if (PlatformIgnoresPlayer(plat, obj)) {
            return;
        }
        info = *clid;
        side = PlatformFindSide(plat, obj, &info);
        if (side == PLS_BOTTOM) {
            PlatformHitBottom(plat, obj, &info);
            return;
        }
        if ((side == PLS_LEFT || side == PLS_RIGHT) && PlatformHitSide(plat, obj, &info, side)) {
            return;
        }
    }
    PlatformHitTop(plat, obj, clid, frame);
}

/* 0x436E4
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
