#include "gex.h"

/* 0x1E450
   Makes the pool of collision nodes and empties all lists. Once per level */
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

/* 0x1E580
   Box of a frame in the world from fi_frame, fi_angle, flips and position; the angle is rounded to 90 degrees */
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

/* 0x1E774
   Fills a FrameInfo for the current frame of obj; 0 = no frame or an empty box */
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

/* 0x1E8C0
   Rotated/scaled test: makes both sets of 4 corners from the corners in ap_rect */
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
        x = FIXED8(WRAP_MUL(FIXED8(pts->ap_rect[i].x), xScale));
        y = FIXED8(WRAP_MUL(FIXED8(pts->ap_rect[i].y), yScale));
        pts->ap_rotated[i].x = FIXED8(WRAP_MUL(x, FIXED8(cosine))) - FIXED8(WRAP_MUL(y, FIXED8(sine))) + xRotated;
        pts->ap_rotated[i].y = FIXED8(WRAP_MUL(y, FIXED8(cosine))) + FIXED8(WRAP_MUL(x, FIXED8(sine))) + yRotated;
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

/* 0x1F1B0
   Corners of one hit area for the rotated/scaled test */
void CLD_ComputeAnglePointsWithHitArea(GXObject *obj, GXHitArea *area, int xRotated, int yRotated, int angle,
                                       AnglePoints *pts)
{
    CLD_SetCorners(pts->ap_rect, obj->gob_flags, area->gxha_left, area->gxha_top, area->gxha_right, area->gxha_bottom);
    /* BUG (tested): position without the parents (CLD_ComputeAnglePointsWithFrame adds them) */
    CLD_ApplyAngleToPoints(pts, obj->gob_xpos, obj->gob_ypos, xRotated, yRotated, angle, obj->gob_xScale,
                           obj->gob_yScale);
}

/* 0x1F644
   Corners of the frame box for the rotated/scaled test; 0 = no box */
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

/* 0x1FB74
   1 = a corner of one box is inside the other box. BUG (tested): boxes that cross like a plus sign have no corner
   inside each other, result 0 */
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

/* Position (dx,dy) from a centre, turned back by the angle of the object there */
static void CLD_RotateBack(int centreX, int centreY, int angle, int dx, int dy, int *x, int *y)
{
    int sine;
    int cosine;

    sine = FIXED8(UTL_Sin(GEX_ANGLE_STEP(GEX_ANGLE_WRAP(-angle))));
    cosine = FIXED8(UTL_Cos(GEX_ANGLE_STEP(GEX_ANGLE_WRAP(-angle))));
    *x = centreX + cosine * dx - sine * dy;
    *y = centreY + sine * dx + cosine * dy;
}

/* 0x1FC7C
   Pair test for scaled objects and odd angles. cld_type is 1 and the boxes in CollideInfo are 0 */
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

    CLD_GetWorldPos(obj, &objX, &objY);
    CLD_GetWorldPos(other, &otherX, &otherY);
    dx = FIXED8(objX - otherX);
    dy = FIXED8(objY - otherY);
    /* Each one seen from the other as if that was not rotated */
    CLD_RotateBack(otherX, otherY, other->gob_angle, dx, dy, &objXRotated, &objYRotated);
    CLD_RotateBack(objX, objY, obj->gob_angle, -dx, -dy, &otherXRotated, &otherYRotated);
    angle = GEX_ANGLE_WRAP(obj->gob_angle - other->gob_angle);
    otherAngle = GEX_ANGLE_WRAP(other->gob_angle - obj->gob_angle);
    /* Frame boxes first */
    if (CLD_ComputeAnglePointsWithFrame(obj, objXRotated, objYRotated, angle, &pts) == 0 ||
        CLD_ComputeAnglePointsWithFrame(other, otherXRotated, otherYRotated, otherAngle, &otherPts) == 0) {
        return 0;
    }
    if (CLD_CheckRotatedRects(&pts, &otherPts) == 0) {
        return 0;
    }
    /* No FrameInfo for rotated objects: the callback must compute it */
    memset(&info, 0, sizeof(info));
    /* Every hit area against every hit area */
    area = pts.ap_frame->gxfrm_hitAreas;
    if (area != NULL && otherPts.ap_frame->gxfrm_hitAreas != NULL) {
        for (; area->gxha_left != HIT_AREA_END; area++) {
            CLD_ComputeAnglePointsWithHitArea(obj, area, objXRotated, objYRotated, angle, &pts);
            for (otherArea = otherPts.ap_frame->gxfrm_hitAreas; otherArea->gxha_left != HIT_AREA_END; otherArea++) {
                CLD_ComputeAnglePointsWithHitArea(other, otherArea, otherXRotated, otherYRotated, otherAngle,
                                                  &otherPts);
                if (CLD_CheckRotatedRects(&pts, &otherPts) != 0) {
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

/* 0x21114
   Pair test for objects turned by 90, 180 or 270 degrees */
int CLD_CheckCollisionAngle(GXObject *obj, GXObject *other)
{
    return CLD_CheckFrames(obj, other);
}

/* 0x21774
   Normal pair test. Calls gob_clidFunc of both objects when they touch; 1 = touched */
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
    return CLD_CheckFrames(obj, other);
}

/* A node whose object is removed returns to the pool */
static void CLD_FreeNode(CollideObject *clo)
{
    LST_DetachNode(&clo->clo_node);
    LST_AddNode(&lstInactiveCollisionObjs, &clo->clo_node);
}

/* 0x21EB4
   Once per frame: tests all objects with a collision class against each other and frees nodes of removed
   objects */
void CLD_ProcessCollisions(void)
{
    CollideObject *clo;
    CollideObject *next;
    GXObject *obj;
    int cldType;

    /* Added since the last frame: into the list of their class */
    while ((clo = (CollideObject *)LST_PopNode(&lstPendingClo)) != NULL) {
        obj = clo->clo_pgobThis;
        if (obj == NULL) {
            CLD_FreeNode(clo);
            continue;
        }
        if ((obj->gob_flags & OB_REMOVED) != 0) {
            DEBUG_Printf("Error: Object on MOVE list of Typ %d with collide is marked for removal!!!\n", obj->gob_type);
        }
        cldType = CLD_TYPE(obj->gob_flags);
        if (cldType >= NUM_CLD_TYPES) {
            /* There are only 12 classes, but room for 16 in the flags. The original writes behind the table */
            obj->gob_pclo = NULL;
            CLD_FreeNode(clo);
            continue;
        }
        LST_AddNode(&alstCloByClass[cldType], &clo->clo_node);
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
                DEBUG_Printf("Error: Object Typ %d with collide is marked for removal!!!\n", obj->gob_type);
            }
            CLD_CollideWithRest(cldType, clo);
        }
        if ((CollideObject *)lstInactiveCollisionObjs.lst_tailPred->nd_next == clo) {
            DEBUG_Printf("Error: Processing collisions on free list #%d\n", cldType);
        }
    }
}

/* 0x21D08
   One object against the rest of its class and all higher classes that aCldClassMask allows */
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

/* 0x22110
   Takes the object out of the collision system. Its node is freed later (CLD_ProcessCollisions) */
void CLD_RemoveObjectCollision(GXObject *obj)
{
    if (obj->gob_pclo != NULL) {
        obj->gob_pclo->clo_pgobThis = NULL;
        obj->gob_pclo = NULL;
    }
}

/* 0x22164
   Registers an object for collisions. It joins its class list at the next CLD_ProcessCollisions */
void CLD_AddObjectCollision(GXObject *obj, int cldPrio, int cldType, ObjectPairFunc *checkFunc)
{
    CollideObject *clo;

    if ((obj->gob_flags & OB_REMOVED) != 0) {
        DEBUG_Printf("Error: Trying to add collision to removed object type #%d\n", obj->gob_type);
        return;
    }
    if (cldType != 0) {
        clo = (CollideObject *)LST_PopNode(&lstInactiveCollisionObjs);
        if (clo == NULL) {
            DEBUG_Printf("%s", szErrOutOfCollisionObjects);
            return;
        }
        clo->clo_pgobThis = obj;
        obj->gob_ClidPriority = cldPrio;
        obj->gob_pCheckClidFunc = checkFunc;
        obj->gob_pclo = clo;
        obj->gob_flags = (obj->gob_flags & ~OB_CLDTYPE_MASK) | OB_CLDTYPE(cldType);
        LST_AddNode(&lstPendingClo, &clo->clo_node);
    }
}

/* 0x22290
   Changes the collision class (OB_CLD_*) */
void CLD_SetObjectCollisionType(GXObject *obj, int cldType)
{
    CLD_RemoveObjectCollision(obj);
    CLD_AddObjectCollision(obj, obj->gob_ClidPriority, cldType, obj->gob_pCheckClidFunc);
}

/* 0x222F4
   Frees the nodes of removed objects in one list */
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
            DEBUG_Printf("Error: Object Typ %d with collide is marked for removal!!!\n", obj->gob_type);
        }
    }
    if ((CollideObject *)lstInactiveCollisionObjs.lst_tailPred->nd_next == clo) {
        DEBUG_Printf("Error: Processing collisions on free list #%d\n", cldType);
    }
}

/* 0x223DC
   Frees the nodes of all removed objects */
void CLD_FreeAllRemovedCollisionObjects(void)
{
    int cldType;

    for (cldType = 0; cldType < NUM_CLD_TYPES; cldType++) {
        CLD_FreeAllRemovedCldObjectsFromList(&alstCloByClass[cldType], cldType);
    }
    CLD_FreeAllRemovedCldObjectsFromList(&lstPendingClo, -1);
}

/* 0x22520
   Empties all lists (end of the level) */
void CLD_RemoveAllCollisionObjects(void)
{
    int i;

    for (i = 0; i < NUM_CLD_TYPES; i++) {
        CLD_RemoveAllCldObjsFromList(&alstCloByClass[i]);
    }
    CLD_RemoveAllCldObjsFromList(&lstPendingClo);
}

/* 0x22460
   All nodes of a list back to the pool */
void CLD_RemoveAllCldObjsFromList(ListType *list)
{
    NodeType *node;

    while ((node = LST_PopNode(list)) != NULL) {
        LST_AddNode(&lstInactiveCollisionObjs, node);
    }
}

/* Are feet at this height above the surface in a column of the contour? */
static bool CLD_IsAboveColumn(const GXContour *contour, int column, int feetY)
{
    return feetY < GEX_POS(contour->gxcon_data[column]);
}

/* 0x22598
   1 = obj is still above the contour of the object it touched, so the hit does not count */
int CLD_CheckAboveContour(GXObject *obj, CollideInfo *clid)
{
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

    if (clid->cld_type == 1) {
        /* Rotated: clid has no boxes, compute them */
        if (CLD_ComputeAngleEdges(obj, &fi) == 0 || CLD_ComputeAngleEdges(obj->gob_pgobClidWith, &fiOther) == 0) {
            /* No picture or an empty box. The original goes on with values that were never set */
            return 0;
        }
    }
    else {
        fi = clid->cld_g;
        fiOther = clid->cld_o;
    }
    if ((fiOther.fi_frame->gxfrm_left & FRM_HAS_CONTOUR) == 0) {
        return 0;
    }
    contour = fiOther.fi_frame->gxfrm_contour;
    frontX = (obj->gob_flags & OB_FLIPX) == 0 ? fi.fi_left : fi.fi_right;
    backX = (obj->gob_flags & OB_FLIPX) == 0 ? fi.fi_right : fi.fi_left;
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
        CLD_IsAboveColumn(contour, GEX_POS_PIXEL(frontX - xColumn0), feetY)) {
        return 1;
    }
    if (backX > contourLeft && backX < contourRight &&
        CLD_IsAboveColumn(contour, GEX_POS_PIXEL(backX - xColumn0), feetY)) {
        return 1;
    }
    /* Beside the contour but still in the frame: use the column at this end (reads 1 byte too far for the last one). On
       the right side only the front corner counts */
    if ((frontX >= frameLeft && frontX < contourLeft) || (backX >= frameLeft && backX < contourLeft)) {
        return CLD_IsAboveColumn(contour, firstColumn, feetY);
    }
    if (frontX >= contourRight && frontX < frameRight) {
        return CLD_IsAboveColumn(contour, lastColumn, feetY);
    }
    return 0;
}
