#include "gex.h"

/* 0x41CA10
   Makes the pool of collision nodes and empties all lists. Once per level
   [OFFICIAL_ALPHA] name verified against alpha 0x188f0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x188F0
   3DO retail (LaunchMe) address: 0x1E450 */
void CLD_InitCollides(void)
{
    CollideObject *clo;
    int i;

    LST_Init(&lstInactiveCollisionObjs);
    LST_Init(&lstPendingClo);
    clo = RIMP_Malloc(MAX_COLLIDE_OBJECTS * sizeof(CollideObject));
    for (i = 0; i < MAX_COLLIDE_OBJECTS; i++) {
        LST_AddNode(&lstInactiveCollisionObjs, &clo[i].clo_node);
    }
    for (i = 0; i < NUM_CLD_TYPES; i++) {
        LST_Init(&alstCloByClass[i]);
    }
}

/* Position in the world: the position of a child is relative to its parent */
static void CLD_GetWorldPos(GXObject *obj, int *x, int *y)
{
    GXObject *parent;

    *x = obj->gob_xpos;
    *y = obj->gob_ypos;
    for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
        *x += parent->gob_xpos;
        *y += parent->gob_ypos;
    }
}

/* A box in object coordinates as fi shows it: flipped, then turned by 90, 180 or 270 degrees */
static void CLD_TurnBox(FrameInfo *fi, int x1, int y1, int x2, int y2, int *left, int *top, int *right, int *bottom)
{
    int swap;

    if (fi->fi_xflip != 0) {
        swap = x1;
        x1 = -x2;
        x2 = -swap;
    }
    if (fi->fi_yflip != 0) {
        swap = y1;
        y1 = -y2;
        y2 = -swap;
    }
    switch (fi->fi_angle) {
    case GEX_ANGLE(90):
        *left = -y2;
        *top = x1;
        *right = -y1;
        *bottom = x2;
        break;
    case GEX_ANGLE(180):
        *left = -x2;
        *top = -y2;
        *right = -x1;
        *bottom = -y1;
        break;
    case GEX_ANGLE(270):
        *left = y1;
        *top = -x2;
        *right = y2;
        *bottom = -x1;
        break;
    default:
        *left = x1;
        *top = y1;
        *right = x2;
        *bottom = y2;
    }
}

/* 0x41CA70
   Box of a frame in the world from fi_frame, fi_angle, flips and position; the angle is rounded to 90 degrees
   [OFFICIAL_ALPHA] name verified against alpha 0x18a14 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x18A14
   3DO retail (LaunchMe) address: 0x1E580 */
int CLD_ComputeAngleEdgesWithFrame(FrameInfo *fi)
{
    GXObFrame *frame;

    frame = fi->fi_frame;
    if (frame == NULL) {
        return 0;
    }
    fi->fi_angle = GEX_ANGLE_ROUND_90(fi->fi_angle);
    CLD_TurnBox(fi, frame->gxfrm_left, frame->gxfrm_top, frame->gxfrm_right, frame->gxfrm_bottom, &fi->fi_left,
                &fi->fi_top, &fi->fi_right, &fi->fi_bottom);
    fi->fi_left += fi->fi_xpos;
    fi->fi_top += fi->fi_ypos;
    fi->fi_right += fi->fi_xpos;
    fi->fi_bottom += fi->fi_ypos;
    return 1;
}

/* 0x41CB80
   Fills a FrameInfo for the current frame of obj; 0 = no frame or an empty box
   [OFFICIAL_ALPHA] name verified against alpha 0x18bf8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x18BF8
   3DO retail (LaunchMe) address: 0x1E774 */
int CLD_ComputeAngleEdges(GXObject *obj, FrameInfo *fi)
{
    GXObFrame *frame;

    frame = GOB_GetFrame(obj);
    fi->fi_frame = frame;
    if (frame == NULL) {
        return 0;
    }
    /* Empty box: no collision */
    if (frame->gxfrm_right < frame->gxfrm_left) {
        return 0;
    }
    CLD_GetWorldPos(obj, &fi->fi_xpos, &fi->fi_ypos);
    fi->fi_xflip = (obj->gob_flags & OB_FLIPX) != 0;
    fi->fi_yflip = (obj->gob_flags & OB_FLIPY) != 0;
    fi->fi_angle = GEX_ANGLE_ROUND_90(obj->gob_angle);
    return CLD_ComputeAngleEdgesWithFrame(fi);
}

/* 0x41CC70
   Rotated/scaled test: makes both sets of 4 corners from the corners in ap_rect
   [OFFICIAL_ALPHA] name verified against alpha 0x18d84 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x18D84
   3DO retail (LaunchMe) address: 0x1E8C0 */
void CLD_ApplyAngleToPoints(AnglePoints *pts, int xpos, int ypos, int xRotated, int yRotated, int angle, int xScale,
                            int yScale)
{
    int sine;
    int cosine;
    int x;
    int y;
    int i;

    sine = UTL_Sin(GEX_ANGLE_STEP(angle));
    cosine = UTL_Cos(GEX_ANGLE_STEP(angle));
    for (i = 0; i < 4; i++) {
        /* Scaled and rotated, around (xRotated, yRotated) */
        x = FIXED8(FIXED8(pts->ap_rect[i].x) * xScale);
        y = FIXED8(FIXED8(pts->ap_rect[i].y) * yScale);
        pts->ap_rotated[i].x = FIXED8(x * FIXED8(cosine)) - FIXED8(y * FIXED8(sine)) + xRotated;
        pts->ap_rotated[i].y = FIXED8(y * FIXED8(cosine)) + FIXED8(x * FIXED8(sine)) + yRotated;
        /* The other set is only moved. Its size ignores the scale */
        pts->ap_rect[i].x += xpos;
        pts->ap_rect[i].y += ypos;
    }
}

/* Corners of a box as the object flips it: upper left, upper right, lower right, lower left */
static void CLD_SetCorners(IntPoint *corners, E_OB flags, int left, int top, int right, int bottom)
{
    if ((flags & OB_FLIPX) == 0) {
        corners[0].x = corners[3].x = left;
        corners[1].x = corners[2].x = right;
    }
    else {
        corners[0].x = corners[3].x = -right;
        corners[1].x = corners[2].x = -left;
    }
    if ((flags & OB_FLIPY) == 0) {
        corners[0].y = corners[1].y = top;
        corners[2].y = corners[3].y = bottom;
    }
    else {
        corners[0].y = corners[1].y = -bottom;
        corners[2].y = corners[3].y = -top;
    }
}

/* 0x41D010
   Corners of one hit area for the rotated/scaled test
   [OFFICIAL_ALPHA] name verified against alpha 0x19674 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x19674
   3DO retail (LaunchMe) address: 0x1F1B0 */
void CLD_ComputeAnglePointsWithHitArea(GXObject *obj, GXHitArea *area, int xRotated, int yRotated, int angle,
                                       AnglePoints *pts)
{
    CLD_SetCorners(pts->ap_rect, obj->gob_flags, area->gxha_left, area->gxha_top, area->gxha_right, area->gxha_bottom);
    /* BUG (tested): position without the parents (CLD_ComputeAnglePointsWithFrame adds them) */
    CLD_ApplyAngleToPoints(pts, obj->gob_xpos, obj->gob_ypos, xRotated, yRotated, angle, obj->gob_xScale,
                           obj->gob_yScale);
}

/* 0x41D0E0
   Corners of the frame box for the rotated/scaled test; 0 = no box
   [OFFICIAL_ALPHA] name verified against alpha 0x19b08 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x19B08
   3DO retail (LaunchMe) address: 0x1F644 */
int CLD_ComputeAnglePointsWithFrame(GXObject *obj, int xRotated, int yRotated, int angle, AnglePoints *pts)
{
    GXObFrame *frame;
    int x;
    int y;

    if (obj->gob_currentFrameGroup < 0 || obj->gob_currentFrameIndex < 0) {
        return 0;
    }
    frame = GOB_GetFrame(obj);
    if (frame == NULL || frame->gxfrm_right < frame->gxfrm_left) {
        return 0;
    }
    pts->ap_frame = frame;
    CLD_SetCorners(pts->ap_rect, obj->gob_flags, frame->gxfrm_left, frame->gxfrm_top, frame->gxfrm_right,
                   frame->gxfrm_bottom);
    CLD_GetWorldPos(obj, &x, &y);
    CLD_ApplyAngleToPoints(pts, x, y, xRotated, yRotated, angle, obj->gob_xScale, obj->gob_yScale);
    return 1;
}

/* Whether a corner of the turned box of a is inside the upright box of b */
static bool CLD_IsCornerInside(AnglePoints *a, AnglePoints *b)
{
    IntPoint *corner;
    int i;

    for (i = 0; i < 4; i++) {
        corner = &a->ap_rotated[i];
        if (corner->x >= b->ap_rect[0].x && corner->x <= b->ap_rect[2].x && corner->y >= b->ap_rect[0].y &&
            corner->y <= b->ap_rect[2].y) {
            return true;
        }
    }
    return false;
}

/* 0x41D250
   1 = a corner of one box is inside the other box. BUG (tested): boxes that cross like a plus sign have no corner
   inside each other, result 0
   [OFFICIAL_ALPHA] name verified against alpha 0x1a058 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1A058
   3DO retail (LaunchMe) address: 0x1FB74 */
int CLD_CheckRotatedRects(AnglePoints *a, AnglePoints *b)
{
    return CLD_IsCornerInside(a, b) || CLD_IsCornerInside(b, a);
}

/* Two objects touch: stores it in both and calls their collision functions. Without areas only the frame boxes touch */
static void CLD_ReportHit(GXObject *obj, GXObject *other, GXHitArea *area, GXHitArea *otherArea, CollideInfo *info,
                          int bNoBoxes)
{
    CollideInfo otherInfo;

    obj->gob_pgobClidWith = other;
    obj->gob_phaClid = area;
    obj->gob_phaClidWith = otherArea;
    other->gob_pgobClidWith = obj;
    other->gob_phaClid = otherArea;
    other->gob_phaClidWith = area;
    if (obj->gob_clidFunc != NULL) {
        info->cld_small = area != NULL;
        info->cld_type = bNoBoxes;
        obj->gob_clidFunc(obj, info);
    }
    if (other->gob_clidFunc != NULL) {
        /* The other object gets the same data with the sides swapped */
        otherInfo.cld_g = info->cld_o;
        otherInfo.cld_o = info->cld_g;
        otherInfo.cld_small = area != NULL;
        otherInfo.cld_type = bNoBoxes;
        other->gob_clidFunc(other, &otherInfo);
    }
}

/* 0x41D310
   Pair test for scaled objects and odd angles. cld_type is 1 and the boxes in CollideInfo are 0
   [OFFICIAL_ALPHA] collision-check table PC 0x458cc0[2] == alpha 0x5811c[2]
   3DO alpha (gex_alpha) address: 0x1A160
   3DO retail (LaunchMe) address: 0x1FC7C */
int CLD_CheckCollisionFunkyAngle(GXObject *obj, GXObject *other)
{
    GXHitArea *area;
    GXHitArea *otherArea;
    CollideInfo info;
    AnglePoints pts;
    AnglePoints otherPts;
    int objX;
    int objY;
    int otherX;
    int otherY;
    int objXRotated;
    int objYRotated;
    int otherXRotated;
    int otherYRotated;
    int angle;
    int otherAngle;
    int dx;
    int dy;
    int sine;
    int cosine;

    nCldFunkyAngleChecks++;
    CLD_GetWorldPos(obj, &objX, &objY);
    CLD_GetWorldPos(other, &otherX, &otherY);
    dx = FIXED8(objX - otherX);
    dy = FIXED8(objY - otherY);
    /* obj seen from the other object as if that was not rotated */
    sine = FIXED8(UTL_Sin(GEX_ANGLE_STEP(GEX_ANGLE_WRAP(-other->gob_angle))));
    cosine = FIXED8(UTL_Cos(GEX_ANGLE_STEP(GEX_ANGLE_WRAP(-other->gob_angle))));
    objXRotated = otherX + cosine * dx - sine * dy;
    objYRotated = otherY + sine * dx + cosine * dy;
    angle = GEX_ANGLE_WRAP(obj->gob_angle - other->gob_angle);
    /* And the other way round */
    sine = FIXED8(UTL_Sin(GEX_ANGLE_STEP(GEX_ANGLE_WRAP(-obj->gob_angle))));
    cosine = FIXED8(UTL_Cos(GEX_ANGLE_STEP(GEX_ANGLE_WRAP(-obj->gob_angle))));
    otherXRotated = objX - cosine * dx + sine * dy;
    otherYRotated = objY - sine * dx - cosine * dy;
    otherAngle = GEX_ANGLE_WRAP(other->gob_angle - obj->gob_angle);
    /* Frame boxes first */
    if (CLD_ComputeAnglePointsWithFrame(obj, objXRotated, objYRotated, angle, &pts) == 0 ||
        CLD_ComputeAnglePointsWithFrame(other, otherXRotated, otherYRotated, otherAngle, &otherPts) == 0) {
        return 0;
    }
    if (CLD_CheckRotatedRects(&pts, &otherPts) == 0) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Every hit area against every hit area */
    area = pts.ap_frame->gxfrm_hitAreas;
    if (area != NULL && otherPts.ap_frame->gxfrm_hitAreas != NULL) {
        for (; area->gxha_left != HIT_AREA_END; area++) {
            CLD_ComputeAnglePointsWithHitArea(obj, area, objXRotated, objYRotated, angle, &pts);
            for (otherArea = otherPts.ap_frame->gxfrm_hitAreas; otherArea->gxha_left != HIT_AREA_END; otherArea++) {
                CLD_ComputeAnglePointsWithHitArea(other, otherArea, otherXRotated, otherYRotated, otherAngle,
                                                  &otherPts);
                if (CLD_CheckRotatedRects(&pts, &otherPts) != 0) {
                    /* No FrameInfo for rotated objects: the callback must compute it. (Not even zeros below) */
                    memset(&info.cld_g, 0, sizeof(info.cld_g));
                    memset(&info.cld_o, 0, sizeof(info.cld_o));
                    CLD_ReportHit(obj, other, area, otherArea, &info, 1);
                    return 1;
                }
            }
        }
    }
    CLD_ReportHit(obj, other, NULL, NULL, &info, 1);
    return 1;
}

/* Test of the frame boxes and hit areas for CLD_CheckCollisionNormal and CLD_CheckCollisionAngle */
static int CLD_CheckFrames(GXObject *obj, GXObject *other)
{
    CollideInfo info;
    FrameInfo *fi;
    FrameInfo *otherFi;
    GXHitArea *area;
    GXHitArea *otherArea;
    int left;
    int top;
    int right;
    int bottom;
    int otherLeft;
    int otherTop;
    int otherRight;
    int otherBottom;

    fi = &info.cld_g;
    otherFi = &info.cld_o;
    /* Frame boxes in the world */
    if (CLD_ComputeAngleEdges(obj, fi) == 0 || CLD_ComputeAngleEdges(other, otherFi) == 0) {
        return 0;
    }
    if (fi->fi_right < otherFi->fi_left || fi->fi_bottom < otherFi->fi_top || otherFi->fi_right < fi->fi_left ||
        otherFi->fi_bottom < fi->fi_top) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Hit areas: the first pair that touches counts */
    if (fi->fi_frame->gxfrm_hitAreas != NULL && otherFi->fi_frame->gxfrm_hitAreas != NULL) {
        for (area = fi->fi_frame->gxfrm_hitAreas; area->gxha_left != HIT_AREA_END; area++) {
            CLD_TurnBox(fi, area->gxha_left, area->gxha_top, area->gxha_right, area->gxha_bottom, &left, &top, &right,
                        &bottom);
            for (otherArea = otherFi->fi_frame->gxfrm_hitAreas; otherArea->gxha_left != HIT_AREA_END; otherArea++) {
                CLD_TurnBox(otherFi, otherArea->gxha_left, otherArea->gxha_top, otherArea->gxha_right,
                            otherArea->gxha_bottom, &otherLeft, &otherTop, &otherRight, &otherBottom);
                if (otherFi->fi_xpos + otherLeft <= fi->fi_xpos + right &&
                    otherFi->fi_ypos + otherTop <= fi->fi_ypos + bottom &&
                    fi->fi_xpos + left <= otherFi->fi_xpos + otherRight &&
                    fi->fi_ypos + top <= otherFi->fi_ypos + otherBottom) {
                    CLD_ReportHit(obj, other, area, otherArea, &info, 0);
                    return 1;
                }
            }
        }
    }
    CLD_ReportHit(obj, other, NULL, NULL, &info, 0);
    return 1;
}

/* 0x41DD50
   Pair test for objects turned by 90, 180 or 270 degrees
   [OFFICIAL_ALPHA] name verified against alpha 0x1b5f8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1B5F8
   3DO retail (LaunchMe) address: 0x21114 */
int CLD_CheckCollisionAngle(GXObject *obj, GXObject *other)
{
    nCldAngleChecks++;
    return CLD_CheckFrames(obj, other);
}

/* 0x41E190
   Normal pair test. Calls gob_clidFunc of both objects when they touch; 1 = touched
   [OFFICIAL_ALPHA] name verified against alpha 0x1bc58 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1BC58
   3DO retail (LaunchMe) address: 0x21774 */
int CLD_CheckCollisionNormal(GXObject *obj, GXObject *other)
{
    /* Other angles than 0, 90, 180 and 270 degrees, or scaled */
    if (GEX_ANGLE_IN_QUARTER(obj->gob_angle) != 0 || GEX_ANGLE_IN_QUARTER(other->gob_angle) != 0 ||
        obj->gob_xScale != FIXED(1) || obj->gob_yScale != FIXED(1) || other->gob_xScale != FIXED(1) ||
        other->gob_yScale != FIXED(1)) {
        return CLD_CheckCollisionFunkyAngle(obj, other);
    }
    /* Turned by 90, 180 or 270 degrees */
    if (GEX_ANGLE_ROUND_90(obj->gob_angle) != 0 || GEX_ANGLE_ROUND_90(other->gob_angle) != 0) {
        return CLD_CheckCollisionAngle(obj, other);
    }
    nCldNormalChecks++;
    return CLD_CheckFrames(obj, other);
}

/* A node whose object is removed returns to the pool */
static void CLD_FreeNode(CollideObject *clo)
{
    LST_DetachNode(&clo->clo_node);
    LST_AddNode(&lstInactiveCollisionObjs, &clo->clo_node);
    nCollideObjs--;
}

/* 0x41E5C0
   Once per frame: tests all objects with a collision class against each other and frees nodes of removed
   objects
   [OFFICIAL_ALPHA] name verified against alpha 0x1c398 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1C398
   3DO retail (LaunchMe) address: 0x21EB4 */
void CLD_ProcessCollisions(void)
{
    CollideObject *clo;
    CollideObject *next;
    GXObject *obj;
    int cldType;

    CLD_ResetCollides();
    nCldNormalChecks = 0;
    nCldBoxOverlaps = 0;
    nCldAngleChecks = 0;
    nCldFunkyAngleChecks = 0;
    /* Added since the last frame: into the list of their class */
    while ((clo = (CollideObject *)LST_PopNode(&lstPendingClo)) != NULL) {
        obj = clo->clo_pgobThis;
        if (obj == NULL) {
            CLD_FreeNode(clo);
            continue;
        }
        if ((obj->gob_flags & OB_REMOVED) != 0) {
            DEBUG_PrintToDebugger("Error: Object on MOVE list of Typ %ld with collide is marked for removal!!!\n",
                                  obj->gob_type);
        }
        /* BUG: classes 12 to 15 are behind the table. Objects with garbage flags in level 42 crash the game here */
        LST_AddNode(&alstCloByClass[CLD_TYPE(clo->clo_pgobThis->gob_flags)], &clo->clo_node);
    }
    /* Class by class, every object against the rest */
    for (cldType = 0; cldType < NUM_CLD_TYPES; cldType++) {
        for (clo = (CollideObject *)alstCloByClass[cldType].lst_head; clo->clo_node.nd_next != NULL; clo = next) {
            next = (CollideObject *)clo->clo_node.nd_next;
            obj = clo->clo_pgobThis;
            if (obj == NULL) {
                CLD_FreeNode(clo);
                continue;
            }
            if ((obj->gob_flags & OB_REMOVED) != 0) {
                DEBUG_PrintToDebugger("Error: Object Typ %ld with collide is marked for removal!!!\n", obj->gob_type);
            }
            CLD_CollideWithRest(cldType, clo);
        }
        if ((CollideObject *)lstInactiveCollisionObjs.lst_tailPred->nd_next == clo) {
            DEBUG_PrintToDebugger("Error: Processing collisions on free list #%ld\n", cldType);
        }
    }
    CLD_CallAllCollisions();
}

/* 0x41E700
   Empty on PC
   [OFFICIAL_ALPHA] name verified against alpha 0x189b0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x189B0
   3DO retail (LaunchMe) address: 0x1E51C */
void CLD_ResetCollides(void)
{
}

/* 0x41E710
   Empty on PC (CLD_CollideWithRest calls the functions at once)
   [OFFICIAL_ALPHA] name verified against alpha 0x189e0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x189E0
   3DO retail (LaunchMe) address: 0x1E54C */
void CLD_CallAllCollisions(void)
{
}

/* 0x41E720
   One object against the rest of its class and all higher classes that aCldClassMask allows
   [OFFICIAL_ALPHA] name verified against alpha 0x1c1ec (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1C1EC
   3DO retail (LaunchMe) address: 0x21D08 */
void CLD_CollideWithRest(int cldType, CollideObject *clo)
{
    CollideObject *otherClo;
    CollideObject *next;
    GXObject *obj;
    GXObject *other;
    ObjectPairFunc *func;
    ObjectPairFunc *otherFunc;
    int otherType;

    obj = clo->clo_pgobThis;
    otherClo = (CollideObject *)clo->clo_node.nd_next;
    /* Own class first (from the next node on), then the higher ones */
    for (otherType = cldType; otherType < NUM_CLD_TYPES; otherType++) {
        if (otherType != cldType) {
            otherClo = (CollideObject *)alstCloByClass[otherType].lst_head;
        }
        if ((aCldClassMask[otherType] & (1 << cldType)) == 0) {
            continue;
        }
        for (; otherClo->clo_node.nd_next != NULL; otherClo = next) {
            next = (CollideObject *)otherClo->clo_node.nd_next;
            other = otherClo->clo_pgobThis;
            if (other == NULL || other == obj) {
                continue;
            }
            /* A special check function wins over the normal one */
            otherFunc = other->gob_pCheckClidFunc;
            if (otherFunc == CLD_CheckCollisionNormal) {
                func = obj->gob_pCheckClidFunc;
                if (func != NULL) {
                    func(obj, other);
                }
            }
            else if (otherFunc != NULL) {
                otherFunc(other, obj);
            }
        }
    }
}

/* 0x41E7C0
   Takes the object out of the collision system. Its node is freed later (CLD_ProcessCollisions)
   [OFFICIAL_ALPHA] name verified against alpha 0x1c4e0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1C4E0
   3DO retail (LaunchMe) address: 0x22110 */
void CLD_RemoveObjectCollision(GXObject *obj)
{
    if (obj->gob_pclo != NULL) {
        obj->gob_pclo->clo_pgobThis = NULL;
        obj->gob_pclo = NULL;
    }
}

/* 0x41E7E0
   Registers an object for collisions. It joins its class list at the next CLD_ProcessCollisions
   [OFFICIAL_ALPHA] name verified against alpha 0x1c534 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1C534
   3DO retail (LaunchMe) address: 0x22164 */
void CLD_AddObjectCollision(GXObject *obj, int cldPrio, int cldType, checkClidFunc *checkClidFunc)
{
    CollideObject *clo;

    if ((obj->gob_flags & OB_REMOVED) != 0) {
        DEBUG_PrintToDebugger("Error: Trying to add collision to removed object type #%ld\n", obj->gob_type);
        return;
    }
    if (cldType != 0) {
        clo = (CollideObject *)LST_PopNode(&lstInactiveCollisionObjs);
        if (clo == NULL) {
            DEBUG_Printf(szErrOutOfCollisionObjects);
            return;
        }
        nCollideObjs++;
        clo->clo_pgobThis = obj;
        obj->gob_ClidPriority = cldPrio;
        obj->gob_pCheckClidFunc = (ObjectPairFunc *)checkClidFunc;
        obj->gob_pclo = clo;
        obj->gob_flags = (obj->gob_flags & ~OB_CLDTYPE_MASK) | OB_CLDTYPE(cldType);
        LST_AddNode(&lstPendingClo, &clo->clo_node);
    }
}

/* 0x41E880
   Changes the collision class (OB_CLD_*)
   [OFFICIAL_ALPHA] name verified against alpha 0x1c5e8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1C5E8
   3DO retail (LaunchMe) address: 0x22290 */
void CLD_SetObjectCollisionType(GXObject *obj, int cldType)
{
    CLD_RemoveObjectCollision(obj);
    CLD_AddObjectCollision(obj, obj->gob_ClidPriority, cldType, (checkClidFunc *)obj->gob_pCheckClidFunc);
}

/* 0x41E8B0
   Frees the nodes of removed objects in one list
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x222F4 */
void CLD_FreeAllRemovedCldObjectsFromList(ListType *list, int cldType)
{
    CollideObject *clo;
    CollideObject *next;
    GXObject *obj;

    for (clo = (CollideObject *)list->lst_head; clo->clo_node.nd_next != NULL; clo = next) {
        next = (CollideObject *)clo->clo_node.nd_next;
        obj = clo->clo_pgobThis;
        if (obj == NULL) {
            CLD_FreeNode(clo);
        }
        else if ((obj->gob_flags & OB_REMOVED) != 0) {
            DEBUG_PrintToDebugger("Error: Object Typ %ld with collide is marked for removal!!!\n", obj->gob_type);
        }
    }
    if ((CollideObject *)lstInactiveCollisionObjs.lst_tailPred->nd_next == clo) {
        DEBUG_PrintToDebugger("Error: Processing collisions on free list #%ld\n", cldType);
    }
}

/* 0x41E930
   Frees the nodes of all removed objects
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x223DC */
void CLD_FreeAllRemovedCollisionObjects(void)
{
    int cldType;

    for (cldType = 0; cldType < NUM_CLD_TYPES; cldType++) {
        CLD_FreeAllRemovedCldObjectsFromList(&alstCloByClass[cldType], cldType);
    }
    CLD_FreeAllRemovedCldObjectsFromList(&lstPendingClo, -1);
}

/* 0x41E970
   Empties all lists (end of the level)
   [OFFICIAL_ALPHA] name verified against alpha 0x1c64c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1C64C
   3DO retail (LaunchMe) address: 0x22520 */
void CLD_RemoveAllCollisionObjects(void)
{
    int i;

    for (i = 0; i < NUM_CLD_TYPES; i++) {
        CLD_RemoveAllCldObjsFromList(&alstCloByClass[i]);
    }
    CLD_RemoveAllCldObjsFromList(&lstPendingClo);
}

/* 0x41E9A0
   All nodes of a list back to the pool
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x22460 */
void CLD_RemoveAllCldObjsFromList(ListType *list)
{
    NodeType *node;

    while ((node = LST_PopNode(list)) != NULL) {
        LST_AddNode(&lstInactiveCollisionObjs, node);
        nCollideObjs--;
    }
}

/* 0x41E9D0
   1 = obj is still above the contour of the object it touched, so the hit does not count
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x22598 */
int CLD_CheckAboveContour(GXObject *obj, CollideInfo *clid)
{
    GXObject *other;
    GXContour *contour;
    FrameInfo fi;
    FrameInfo fiOther;
    int frontX;
    int backX;
    int feetY;
    int contourLeft;
    int contourRight;
    int frameLeft;
    int frameRight;
    int xColumn0;
    int firstColumn;
    int lastColumn;

    other = obj->gob_pgobClidWith;
    if (clid->cld_type == 1) {
        /* Rotated: clid has no boxes, compute them */
        CLD_ComputeAngleEdges(obj, &fi);
        CLD_ComputeAngleEdges(other, &fiOther);
    }
    else {
        fi = clid->cld_g;
        fiOther = clid->cld_o;
    }
    /* gxfrm_left bit 1: the frame has a contour */
    if ((fiOther.fi_frame->gxfrm_left & FRM_HAS_CONTOUR) == 0) {
        return 0;
    }
    contour = fiOther.fi_frame->gxfrm_contour;
    if ((obj->gob_flags & OB_FLIPX) == 0) {
        frontX = fi.fi_left;
        backX = fi.fi_right;
    }
    else {
        frontX = fi.fi_right;
        backX = fi.fi_left;
    }
    /* Contour in world x; column 0 is on the right when mirrored */
    if (fiOther.fi_xflip == 0) {
        frameLeft = fiOther.fi_left;
        frameRight = fiOther.fi_right;
        contourLeft = fiOther.fi_xpos + contour->gxcon_xoffset;
        contourRight = contourLeft + GEX_POS(contour->gxcon_width);
        xColumn0 = contourLeft;
        firstColumn = 0;
        lastColumn = contour->gxcon_width;
    }
    else {
        frameLeft = fiOther.fi_right;
        frameRight = fiOther.fi_left;
        contourRight = fiOther.fi_xpos - contour->gxcon_xoffset;
        contourLeft = contourRight - GEX_POS(contour->gxcon_width);
        xColumn0 = contourRight;
        firstColumn = contour->gxcon_width;
        lastColumn = 0;
    }
    feetY = fi.fi_bottom - contour->gxcon_yoffset - fiOther.fi_ypos;
    /* One of the lower corners above the surface */
    if (frontX > contourLeft && frontX < contourRight &&
        feetY < GEX_POS(contour->gxcon_data[GEX_POS_PIXEL(frontX - xColumn0)])) {
        return 1;
    }
    if (backX > contourLeft && backX < contourRight &&
        feetY < GEX_POS(contour->gxcon_data[GEX_POS_PIXEL(backX - xColumn0)])) {
        return 1;
    }
    /* Beside the contour but still in the frame: use the column at this end (reads 1 byte too far for the last one). On
       the right side only the front corner counts */
    if ((frontX >= frameLeft && frontX < contourLeft) || (backX >= frameLeft && backX < contourLeft)) {
        return feetY < GEX_POS(contour->gxcon_data[firstColumn]);
    }
    if (frontX >= contourRight && frontX < frameRight) {
        return feetY < GEX_POS(contour->gxcon_data[lastColumn]);
    }
    return 0;
}
