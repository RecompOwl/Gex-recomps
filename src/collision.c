#include "gex.h"

/* 0x41CA10
   Makes the pool of 100 collision nodes and empties all lists. Once per level
   [OFFICIAL_ALPHA] name verified against alpha 0x188f0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x188F0
   3DO retail (LaunchMe) address: 0x1E450 */
void CLD_InitCollides(void)
{
    CollideObject *clo;
    int n;
    int i;

    LST_Init(&lstInactiveCollisionObjs);
    LST_Init(&lstPendingClo);
    /* 100 nodes for the whole level */
    clo = RIMP_Malloc(1200);
    for (n = 0; n < 100; n++) {
        LST_AddNode(&lstInactiveCollisionObjs, &clo[n].clo_node);
    }
    for (i = 0; i < 12; i++) {
        LST_Init(&alstCloByClass[i]);
    }
}

/* 0x41CA70
   Box of a frame in the world from fi_frame, fi_angle, flips and position; the angle is rounded to 90 degrees
   [OFFICIAL_ALPHA] name verified against alpha 0x18a14 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x18A14
   3DO retail (LaunchMe) address: 0x1E580 */
int CLD_ComputeAngleEdgesWithFrame(FrameInfo *fi)
{
    int *pRight;
    int edge;
    int *pBottom;
    uint angle;
    GXObFrame *frame;
    int *pLeft;
    int *pTop;

    frame = fi->fi_frame;
    if (frame == NULL) {
        return 0;
    }
    /* Round to a quarter turn */
    /* Frame box, mirrored when flipped */
    pLeft = &fi->fi_left;
    angle = (fi->fi_angle + 0x200000U) & 0xc00000;
    fi->fi_angle = angle;
    if (fi->fi_xflip == 0) {
        *pLeft = frame->gxfrm_left;
        edge = frame->gxfrm_right;
    }
    else {
        *pLeft = -frame->gxfrm_right;
        edge = -frame->gxfrm_left;
    }
    pRight = &fi->fi_right;
    pTop = &fi->fi_top;
    *pRight = edge;
    if (fi->fi_yflip == 0) {
        *pTop = frame->gxfrm_top;
        edge = frame->gxfrm_bottom;
    }
    else {
        *pTop = -frame->gxfrm_bottom;
        edge = -frame->gxfrm_top;
    }
    pBottom = &fi->fi_bottom;
    *pBottom = edge;
    /* Turn the box */
    if (angle != 0) {
        if (angle == 0x400000) {
            edge = *pTop;
            *pTop = *pLeft;
            *pLeft = -*pBottom;
            *pBottom = *pRight;
            *pRight = -edge;
        }
        else if (angle == 0x800000) {
            edge = *pTop;
            *pTop = -*pBottom;
            *pBottom = -edge;
            edge = *pLeft;
            *pLeft = -*pRight;
            *pRight = -edge;
        }
        else if (angle == 0xc00000) {
            edge = *pTop;
            *pTop = -*pRight;
            *pRight = *pBottom;
            *pBottom = -*pLeft;
            *pLeft = edge;
        }
    }
    /* To the world position */
    *pRight += fi->fi_xpos;
    *pLeft += fi->fi_xpos;
    *pTop += fi->fi_ypos;
    *pBottom += fi->fi_ypos;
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
    GXObject *parent;

    frame = GOB_GetFrame(obj);
    fi->fi_frame = frame;
    if (frame == NULL) {
        return 0;
    }
    /* Empty box: no collision */
    if (frame->gxfrm_right < frame->gxfrm_left) {
        return 0;
    }
    /* A child position is relative: add all parents */
    fi->fi_xpos = obj->gob_xpos;
    fi->fi_ypos = obj->gob_ypos;
    for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
        fi->fi_xpos += parent->gob_xpos;
        fi->fi_ypos += parent->gob_ypos;
    }
    fi->fi_xflip = obj->gob_flags >> 31;
    fi->fi_yflip = (obj->gob_flags & OB_FLIPY) >> 30;
    fi->fi_angle = (obj->gob_angle + 0x200000U) & 0xc00000;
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

    sine = UTL_Sin(angle >> 16);
    cosine = UTL_Cos(angle >> 16);
    for (i = 0; i < 4; i++) {
        /* Scaled and rotated, around (xRotated, yRotated) */
        x = ((pts->ap_rect[i].x >> 8) * xScale) >> 8;
        y = ((pts->ap_rect[i].y >> 8) * yScale) >> 8;
        pts->ap_rotated[i].x = ((x * (cosine >> 8)) >> 8) - ((y * (sine >> 8)) >> 8) + xRotated;
        pts->ap_rotated[i].y = ((y * (cosine >> 8)) >> 8) + ((x * (sine >> 8)) >> 8) + yRotated;
        /* The other set is only moved. Its size ignores the scale */
        pts->ap_rect[i].x += xpos;
        pts->ap_rect[i].y += ypos;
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
    int left;

    if ((obj->gob_flags & OB_FLIPX) == 0) {
        pts->ap_rect[0].x = area->gxha_left;
        pts->ap_rect[1].x = area->gxha_right;
        pts->ap_rect[2].x = area->gxha_right;
        left = area->gxha_left;
    }
    else {
        pts->ap_rect[0].x = -area->gxha_right;
        pts->ap_rect[1].x = -area->gxha_left;
        pts->ap_rect[2].x = -area->gxha_left;
        left = -area->gxha_right;
    }
    pts->ap_rect[3].x = left;
    if ((obj->gob_flags & OB_FLIPY) == 0) {
        pts->ap_rect[0].y = area->gxha_top;
        pts->ap_rect[1].y = area->gxha_top;
        pts->ap_rect[2].y = area->gxha_bottom;
        pts->ap_rect[3].y = area->gxha_bottom;
    }
    else {
        pts->ap_rect[0].y = -area->gxha_bottom;
        pts->ap_rect[1].y = -area->gxha_bottom;
        pts->ap_rect[2].y = -area->gxha_top;
        pts->ap_rect[3].y = -area->gxha_top;
    }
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
    GXObject *parent;

    parent = obj->gob_parent;
    if (obj->gob_currentFrameGroup < 0 || obj->gob_currentFrameIndex < 0) {
        return 0;
    }
    frame = GOB_GetFrame(obj);
    if (frame == NULL || frame->gxfrm_right < frame->gxfrm_left) {
        return 0;
    }
    pts->ap_frame = frame;
    if ((obj->gob_flags & OB_FLIPX) == 0) {
        pts->ap_rect[0].x = frame->gxfrm_left;
        pts->ap_rect[1].x = frame->gxfrm_right;
        pts->ap_rect[2].x = frame->gxfrm_right;
        x = frame->gxfrm_left;
    }
    else {
        pts->ap_rect[0].x = -frame->gxfrm_right;
        pts->ap_rect[1].x = -frame->gxfrm_left;
        pts->ap_rect[2].x = -frame->gxfrm_left;
        x = -frame->gxfrm_right;
    }
    pts->ap_rect[3].x = x;
    if ((obj->gob_flags & OB_FLIPY) == 0) {
        pts->ap_rect[0].y = frame->gxfrm_top;
        pts->ap_rect[1].y = frame->gxfrm_top;
        pts->ap_rect[2].y = frame->gxfrm_bottom;
        pts->ap_rect[3].y = frame->gxfrm_bottom;
    }
    else {
        pts->ap_rect[0].y = -frame->gxfrm_bottom;
        pts->ap_rect[1].y = -frame->gxfrm_bottom;
        pts->ap_rect[2].y = -frame->gxfrm_top;
        pts->ap_rect[3].y = -frame->gxfrm_top;
    }
    if (parent == NULL) {
        x = obj->gob_xpos;
        y = obj->gob_ypos;
    }
    else {
        x = 0;
        y = 0;
        /* A child position is relative: add all parents */
        for (; parent->gob_parent != NULL; parent = parent->gob_parent) {
            x += parent->gob_xpos;
            y += parent->gob_ypos;
        }
        x = parent->gob_xpos + x + obj->gob_xpos;
        y += obj->gob_ypos + parent->gob_ypos;
    }
    CLD_ApplyAngleToPoints(pts, x, y, xRotated, yRotated, angle, obj->gob_xScale, obj->gob_yScale);
    return 1;
}

/* 0x41D250
   1 = a corner of one box is inside the other box
   [OFFICIAL_ALPHA] name verified against alpha 0x1a058 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1A058
   3DO retail (LaunchMe) address: 0x1FB74 */
int CLD_CheckRotatedRects(AnglePoints *a, AnglePoints *b)
{
    IntPoint *corner;
    int n;

    /* Is a corner of a inside b? */
    corner = a->ap_rotated;
    n = 0;
    while (b->ap_rect[0].x > corner->x || corner->x > b->ap_rect[2].x || b->ap_rect[0].y > corner->y ||
           corner->y > b->ap_rect[2].y) {
        corner++;
        n++;
        if (n > 3) {
            /* Is a corner of b inside a? */
            corner = b->ap_rotated;
            n = 0;
            while (a->ap_rect[0].x > corner->x || corner->x > a->ap_rect[2].x || a->ap_rect[0].y > corner->y ||
                   corner->y > a->ap_rect[2].y) {
                corner++;
                n++;
                if (n > 3) {
                    /* BUG (tested): boxes that cross like a plus sign have no corner inside each other, result
   0 */
                    return 0;
                }
            }
            return 1;
        }
    }
    return 1;
}

/* 0x41D310
   Pair test for scaled objects and odd angles. cld_type is 1 and the boxes in CollideInfo are 0
   [OFFICIAL_ALPHA] collision-check table PC 0x458cc0[2] == alpha 0x5811c[2]
   3DO alpha (gex_alpha) address: 0x1A160
   3DO retail (LaunchMe) address: 0x1FC7C */
int CLD_CheckCollisionFunkyAngle(GXObject *obj, GXObject *other)
{
    GXObject *parent;
    GXHitArea *area;
    GXHitArea *otherArea;
    CollideInfo info;
    CollideInfo otherInfo;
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
    int dx;
    int dy;
    int sine;
    int cosine;

    nCldFunkyAngleChecks++;
    /* World position of both objects */
    objX = obj->gob_xpos;
    objY = obj->gob_ypos;
    for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
        objX += parent->gob_xpos;
        objY += parent->gob_ypos;
    }
    otherX = other->gob_xpos;
    otherY = other->gob_ypos;
    for (parent = other->gob_parent; parent != NULL; parent = parent->gob_parent) {
        otherX += parent->gob_xpos;
        otherY += parent->gob_ypos;
    }
    dx = (objX - otherX) >> 8;
    dy = (objY - otherY) >> 8;
    /* obj seen from the unrotated other object */
    sine = UTL_Sin((-other->gob_angle & 0xff0000) >> 16) >> 8;
    cosine = UTL_Cos((-other->gob_angle & 0xff0000) >> 16) >> 8;
    objXRotated = otherX + cosine * dx - sine * dy;
    objYRotated = otherY + sine * dx + cosine * dy;
    /* The other object seen from the unrotated obj */
    sine = UTL_Sin((-obj->gob_angle & 0xff0000) >> 16) >> 8;
    cosine = UTL_Cos((-obj->gob_angle & 0xff0000) >> 16) >> 8;
    otherXRotated = objX - cosine * dx + sine * dy;
    otherYRotated = objY - sine * dx - cosine * dy;
    if (CLD_ComputeAnglePointsWithFrame(obj, objXRotated, objYRotated, (obj->gob_angle - other->gob_angle) & 0xff0000,
                                        &pts) == 0) {
        return 0;
    }
    if (CLD_ComputeAnglePointsWithFrame(other, otherXRotated, otherYRotated,
                                        (other->gob_angle - obj->gob_angle) & 0xff0000, &otherPts) == 0) {
        return 0;
    }
    /* Frame boxes first */
    if (CLD_CheckRotatedRects(&pts, &otherPts) == 0) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Every hit area against every hit area */
    area = pts.ap_frame->gxfrm_hitAreas;
    if (area != NULL && otherPts.ap_frame->gxfrm_hitAreas != NULL) {
        for (; area->gxha_left != -0x80000000; area++) {
            CLD_ComputeAnglePointsWithHitArea(obj, area, objXRotated, objYRotated,
                                              (obj->gob_angle - other->gob_angle) & 0xff0000, &pts);
            for (otherArea = otherPts.ap_frame->gxfrm_hitAreas; otherArea->gxha_left != -0x80000000; otherArea++) {
                CLD_ComputeAnglePointsWithHitArea(other, otherArea, otherXRotated, otherYRotated,
                                                  (other->gob_angle - obj->gob_angle) & 0xff0000, &otherPts);
                if (CLD_CheckRotatedRects(&pts, &otherPts) != 0) {
                    obj->gob_pgobClidWith = other;
                    obj->gob_phaClid = area;
                    obj->gob_phaClidWith = otherArea;
                    other->gob_pgobClidWith = obj;
                    other->gob_phaClid = otherArea;
                    other->gob_phaClidWith = area;
                    /* No FrameInfo for rotated objects: zeros, the callback must compute it */
                    memset(&info.cld_g, 0, sizeof(info.cld_g));
                    memset(&info.cld_o, 0, sizeof(info.cld_o));
                    if (obj->gob_clidFunc != NULL) {
                        /* cld_small 1: hit areas touch */
                        info.cld_small = 1;
                        info.cld_type = 1;
                        (*obj->gob_clidFunc)(obj, &info);
                    }
                    if (other->gob_clidFunc != NULL) {
                        otherInfo.cld_g = info.cld_o;
                        otherInfo.cld_o = info.cld_g;
                        otherInfo.cld_small = 1;
                        otherInfo.cld_type = 1;
                        (*other->gob_clidFunc)(other, &otherInfo);
                    }
                    return 1;
                }
            }
        }
    }
    obj->gob_pgobClidWith = other;
    obj->gob_phaClid = NULL;
    obj->gob_phaClidWith = NULL;
    other->gob_pgobClidWith = obj;
    other->gob_phaClid = NULL;
    other->gob_phaClidWith = NULL;
    if (obj->gob_clidFunc != NULL) {
        /* cld_small 0: only the frame boxes touch */
        info.cld_small = 0;
        info.cld_type = 1;
        (*obj->gob_clidFunc)(obj, &info);
    }
    if (other->gob_clidFunc != NULL) {
        otherInfo.cld_g = info.cld_o;
        otherInfo.cld_o = info.cld_g;
        otherInfo.cld_small = 0;
        otherInfo.cld_type = 1;
        (*other->gob_clidFunc)(other, &otherInfo);
    }
    return 1;
}

/* 0x41DD50
   Pair test for objects turned by 90, 180 or 270 degrees
   [OFFICIAL_ALPHA] name verified against alpha 0x1b5f8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1B5F8
   3DO retail (LaunchMe) address: 0x21114 */
int CLD_CheckCollisionAngle(GXObject *obj, GXObject *other)
{
    int edge1;
    int otherLeft;
    GXHitArea *area;
    GXHitArea *otherArea;
    int edge2;
    int bottom;
    int otherRight;
    int right;
    int edge4;
    int otherBottom;
    int edge3;
    int otherTop;
    int left;
    int top;
    CollideInfo info;
    CollideInfo otherInfo;
    ObjectClidFunc *clidFunc;
    GXHitArea *otherAreas;

    nCldAngleChecks++;
    /* Frame boxes in the world */
    if (CLD_ComputeAngleEdges(obj, &info.cld_g) == 0) {
        return 0;
    }
    if (CLD_ComputeAngleEdges(other, &info.cld_o) == 0) {
        return 0;
    }
    if (info.cld_g.fi_right < info.cld_o.fi_left || info.cld_g.fi_bottom < info.cld_o.fi_top ||
        info.cld_o.fi_right < info.cld_g.fi_left || info.cld_o.fi_bottom < info.cld_g.fi_top) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Hit areas: the first pair that touches counts */
    area = info.cld_g.fi_frame->gxfrm_hitAreas;
    if (area != NULL && (otherAreas = info.cld_o.fi_frame->gxfrm_hitAreas) != NULL) {
        for (; area->gxha_left != -0x80000000; area++) {
            if (info.cld_g.fi_xflip == 0) {
                left = area->gxha_left;
                edge1 = area->gxha_right;
            }
            else {
                left = -area->gxha_right;
                edge1 = -area->gxha_left;
            }
            if (info.cld_g.fi_yflip == 0) {
                top = area->gxha_top;
                edge2 = area->gxha_bottom;
            }
            else {
                top = -area->gxha_bottom;
                edge2 = -area->gxha_top;
            }
            edge3 = top;
            bottom = edge2;
            right = edge1;
            if (info.cld_g.fi_angle != 0) {
                if (info.cld_g.fi_angle == 0x400000) {
                    top = left;
                    bottom = edge1;
                    right = -edge3;
                    left = -edge2;
                }
                else if (info.cld_g.fi_angle == 0x800000) {
                    bottom = -top;
                    right = -left;
                    left = -edge1;
                    top = -edge2;
                }
                else if (info.cld_g.fi_angle == 0xc00000) {
                    bottom = -left;
                    left = top;
                    right = edge2;
                    top = -edge1;
                }
            }
            if (otherAreas->gxha_left != -0x80000000) {
                otherInfo.cld_small = info.cld_g.fi_xpos + right;
                otherArea = otherAreas;
                do {
                    if (info.cld_o.fi_xflip == 0) {
                        edge1 = otherArea->gxha_left;
                        edge2 = otherArea->gxha_right;
                    }
                    else {
                        edge1 = -otherArea->gxha_right;
                        edge2 = -otherArea->gxha_left;
                    }
                    if (info.cld_o.fi_yflip == 0) {
                        edge3 = otherArea->gxha_top;
                        edge4 = otherArea->gxha_bottom;
                    }
                    else {
                        edge3 = -otherArea->gxha_bottom;
                        edge4 = -otherArea->gxha_top;
                    }
                    otherLeft = edge1;
                    otherRight = edge2;
                    otherBottom = edge4;
                    otherTop = edge3;
                    if (info.cld_o.fi_angle != 0) {
                        if (info.cld_o.fi_angle == 0x400000) {
                            otherLeft = -edge4;
                            otherRight = -edge3;
                            otherBottom = edge2;
                            otherTop = edge1;
                        }
                        else if (info.cld_o.fi_angle == 0x800000) {
                            otherLeft = -edge2;
                            otherRight = -edge1;
                            otherBottom = -edge3;
                            otherTop = -edge4;
                        }
                        else if (info.cld_o.fi_angle == 0xc00000) {
                            otherTop = -edge2;
                            otherBottom = -edge1;
                            otherLeft = edge3;
                            otherRight = edge4;
                        }
                    }
                    if (info.cld_o.fi_xpos + otherLeft <= info.cld_g.fi_xpos + right &&
                        info.cld_o.fi_ypos + otherTop <= info.cld_g.fi_ypos + bottom &&
                        info.cld_g.fi_xpos + left <= info.cld_o.fi_xpos + otherRight &&
                        info.cld_g.fi_ypos + top <= info.cld_o.fi_ypos + otherBottom) {
                        obj->gob_phaClid = area;
                        obj->gob_pgobClidWith = other;
                        obj->gob_phaClidWith = otherArea;
                        other->gob_pgobClidWith = obj;
                        other->gob_phaClid = otherArea;
                        other->gob_phaClidWith = area;
                        if (obj->gob_clidFunc != NULL) {
                            /* cld_small 1: hit areas touch */
                            info.cld_small = 1;
                            info.cld_type = 0;
                            (*obj->gob_clidFunc)(obj, &info);
                        }
                        clidFunc = other->gob_clidFunc;
                        if (clidFunc != NULL) {
                            /* The other object gets the same data with the sides swapped */
                            otherInfo.cld_g = info.cld_o;
                            otherInfo.cld_o = info.cld_g;
                            otherInfo.cld_small = 1;
                            otherInfo.cld_type = 0;
                            (*clidFunc)(other, &otherInfo);
                        }
                        return 1;
                    }
                    otherArea++;
                } while (otherArea->gxha_left != -0x80000000);
            }
        }
    }
    obj->gob_phaClid = NULL;
    obj->gob_pgobClidWith = other;
    obj->gob_phaClidWith = NULL;
    other->gob_pgobClidWith = obj;
    other->gob_phaClid = NULL;
    other->gob_phaClidWith = NULL;
    if (obj->gob_clidFunc != NULL) {
        /* cld_small 0: only the frame boxes touch */
        info.cld_small = 0;
        info.cld_type = 0;
        (*obj->gob_clidFunc)(obj, &info);
    }
    clidFunc = other->gob_clidFunc;
    if (clidFunc != NULL) {
        otherInfo.cld_g = info.cld_o;
        otherInfo.cld_o = info.cld_g;
        otherInfo.cld_small = 0;
        otherInfo.cld_type = 0;
        (*clidFunc)(other, &otherInfo);
    }
    return 1;
}

/* 0x41E190
   Normal pair test. Calls gob_clidFunc of both objects when they touch; 1 = touched
   [OFFICIAL_ALPHA] name verified against alpha 0x1bc58 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1BC58
   3DO retail (LaunchMe) address: 0x21774 */
int CLD_CheckCollisionNormal(GXObject *obj, GXObject *other)
{
    int right;
    int otherLeft;
    GXHitArea *area;
    GXHitArea *otherArea;
    int otherTop;
    int otherBottom;
    int otherRight;
    int bottom;
    int left;
    int top;
    CollideInfo info;
    CollideInfo otherInfo;
    ObjectClidFunc *clidFunc;
    GXHitArea *otherAreas;

    /* Turned by 90, 180 or 270 degrees */
    if ((obj->gob_angle & 0x3f0000) != 0 || (other->gob_angle & 0x3f0000) != 0 || obj->gob_xScale != 0x10000 ||
        obj->gob_yScale != 0x10000 || other->gob_xScale != 0x10000 || other->gob_yScale != 0x10000) {
        return CLD_CheckCollisionFunkyAngle(obj, other);
    }
    if (((obj->gob_angle + 0x200000U) & 0xc00000) != 0 || ((other->gob_angle + 0x200000U) & 0xc00000) != 0) {
        return CLD_CheckCollisionAngle(obj, other);
    }
    /* Frame boxes in the world */
    nCldNormalChecks++;
    if (CLD_ComputeAngleEdges(obj, &info.cld_g) == 0) {
        return 0;
    }
    if (CLD_ComputeAngleEdges(other, &info.cld_o) == 0) {
        return 0;
    }
    if (info.cld_g.fi_right < info.cld_o.fi_left || info.cld_g.fi_bottom < info.cld_o.fi_top ||
        info.cld_o.fi_right < info.cld_g.fi_left || info.cld_o.fi_bottom < info.cld_g.fi_top) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Hit areas: the first pair that touches counts */
    area = info.cld_g.fi_frame->gxfrm_hitAreas;
    if (area != NULL && (otherAreas = info.cld_o.fi_frame->gxfrm_hitAreas) != NULL) {
        for (; area->gxha_left != -0x80000000; area++) {
            if (info.cld_g.fi_xflip == 0) {
                left = area->gxha_left;
                right = area->gxha_right;
            }
            else {
                left = -area->gxha_right;
                right = -area->gxha_left;
            }
            if (info.cld_g.fi_yflip == 0) {
                top = area->gxha_top;
                bottom = area->gxha_bottom;
            }
            else {
                top = -area->gxha_bottom;
                bottom = -area->gxha_top;
            }
            if (otherAreas->gxha_left != -0x80000000) {
                otherInfo.cld_small = info.cld_g.fi_xpos + right;
                otherArea = otherAreas;
                do {
                    if (info.cld_o.fi_xflip == 0) {
                        otherLeft = otherArea->gxha_left;
                        otherRight = otherArea->gxha_right;
                    }
                    else {
                        otherLeft = -otherArea->gxha_right;
                        otherRight = -otherArea->gxha_left;
                    }
                    if (info.cld_o.fi_yflip == 0) {
                        otherTop = otherArea->gxha_top;
                        otherBottom = otherArea->gxha_bottom;
                    }
                    else {
                        otherTop = -otherArea->gxha_bottom;
                        otherBottom = -otherArea->gxha_top;
                    }
                    if (info.cld_o.fi_xpos + otherLeft <= info.cld_g.fi_xpos + right &&
                        info.cld_o.fi_ypos + otherTop <= info.cld_g.fi_ypos + bottom &&
                        info.cld_g.fi_xpos + left <= info.cld_o.fi_xpos + otherRight &&
                        info.cld_g.fi_ypos + top <= info.cld_o.fi_ypos + otherBottom) {
                        obj->gob_pgobClidWith = other;
                        obj->gob_phaClid = area;
                        obj->gob_phaClidWith = otherArea;
                        other->gob_pgobClidWith = obj;
                        other->gob_phaClid = otherArea;
                        other->gob_phaClidWith = area;
                        if (obj->gob_clidFunc != NULL) {
                            /* cld_small 1: hit areas touch */
                            info.cld_small = 1;
                            info.cld_type = 0;
                            (*obj->gob_clidFunc)(obj, &info);
                        }
                        clidFunc = other->gob_clidFunc;
                        if (clidFunc != NULL) {
                            /* The other object gets the same data with the sides swapped */
                            otherInfo.cld_small = 1;
                            otherInfo.cld_g = info.cld_o;
                            otherInfo.cld_o = info.cld_g;
                            otherInfo.cld_type = 0;
                            (*clidFunc)(other, &otherInfo);
                        }
                        return 1;
                    }
                    otherArea++;
                } while (otherArea->gxha_left != -0x80000000);
            }
        }
    }
    obj->gob_phaClid = NULL;
    obj->gob_pgobClidWith = other;
    obj->gob_phaClidWith = NULL;
    other->gob_pgobClidWith = obj;
    other->gob_phaClid = NULL;
    other->gob_phaClidWith = NULL;
    if (obj->gob_clidFunc != NULL) {
        /* cld_small 0: only the frame boxes touch */
        info.cld_small = 0;
        info.cld_type = 0;
        (*obj->gob_clidFunc)(obj, &info);
    }
    clidFunc = other->gob_clidFunc;
    if (clidFunc != NULL) {
        otherInfo.cld_g = info.cld_o;
        otherInfo.cld_o = info.cld_g;
        otherInfo.cld_small = 0;
        otherInfo.cld_type = 0;
        (*clidFunc)(other, &otherInfo);
    }
    return 1;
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
    CollideObject *cloNew;
    int cldType;
    GXObject *owner;
    CollideObject *next;
    NodeType *nextNode;
    GXObject *obj;

    CLD_ResetCollides();
    nCldNormalChecks = 0;
    nCldBoxOverlaps = 0;
    nCldAngleChecks = 0;
    nCldFunkyAngleChecks = 0;
    /* Added since the last frame: into the list of their class */
    while ((cloNew = (CollideObject *)LST_PopNode(&lstPendingClo)) != NULL) {
        owner = cloNew->clo_pgobThis;
        /* Owner is already gone: back to the pool */
        if (owner == NULL) {
            LST_DetachNode((NodeType *)cloNew);
            LST_AddNode(&lstInactiveCollisionObjs, (NodeType *)cloNew);
            nCollideObjs--;
        }
        else {
            if ((owner->gob_flags & OB_REMOVED) != 0) {
                DEBUG_PrintToDebugger("Error: Object on MOVE list of Typ %ld with collide is marked for removal!!!\n",
                                      owner->gob_type);
            }
            LST_AddNode(alstCloByClass + ((cloNew->clo_pgobThis->gob_flags & OB_CLDTYPE_MASK) >> 8),
                        (NodeType *)cloNew);
        }
    }
    /* Class by class, every object against the rest */
    for (cldType = 0; cldType < 12; cldType++) {
        nextNode = ((CollideObject *)alstCloByClass[cldType].lst_head)->clo_node.nd_next;
        clo = (CollideObject *)alstCloByClass[cldType].lst_head;
        while (nextNode != NULL) {
            next = (CollideObject *)clo->clo_node.nd_next;
            obj = clo->clo_pgobThis;
            /* Removed object: this is where its node returns to the pool */
            if (obj == NULL) {
                LST_DetachNode(&clo->clo_node);
                LST_AddNode(&lstInactiveCollisionObjs, &clo->clo_node);
                nCollideObjs--;
            }
            else {
                if ((obj->gob_flags & OB_REMOVED) != 0) {
                    DEBUG_PrintToDebugger("Error: Object Typ %ld with collide is marked for removal!!!\n",
                                          obj->gob_type);
                }
                CLD_CollideWithRest(cldType, clo);
            }
            clo = next;
            nextNode = next->clo_node.nd_next;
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
    ObjectPairFunc *checkFunc;
    CollideObject *otherClo;
    ListType *list;
    uint *mask;
    GXObject *first;
    GXObject *obj;
    GXObject *other;

    otherClo = (CollideObject *)clo->clo_node.nd_next;
    obj = clo->clo_pgobThis;
    if (cldType < 0xc) {
        /* Own class first (from the next node on), then the higher ones */
        mask = aCldClassMask + cldType;
        list = alstCloByClass + cldType;
        do {
            if (((1 << ((byte)cldType & 0x1f)) & *mask) != 0) {
                while (otherClo->clo_node.nd_next != NULL) {
                    other = otherClo->clo_pgobThis;
                    otherClo = (CollideObject *)otherClo->clo_node.nd_next;
                    if (other != NULL && obj != other) {
                        /* A special check function wins over the normal one */
                        checkFunc = other->gob_pCheckClidFunc;
                        if (checkFunc == CLD_CheckCollisionNormal) {
                            checkFunc = obj->gob_pCheckClidFunc;
                            if (checkFunc != NULL) {
                                (*checkFunc)(obj, other);
                            }
                        }
                        else if (checkFunc != NULL) {
                            first = other;
                            (*checkFunc)(first, obj);
                        }
                    }
                }
            }
            /* Up to class 11, the last one */
            list++;
            mask++;
        } while (mask < aCldClassMask + 0xc &&
                 (otherClo = (CollideObject *)list->lst_head, mask < aCldClassMask + 0xc));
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
    CollideObject *collisionObj;

    if ((obj->gob_flags & OB_REMOVED) != 0) {
        DEBUG_PrintToDebugger("Error: Trying to add collision to removed object type #%ld\n", obj->gob_type);
        return;
    }
    if (cldType != 0) {
        collisionObj = (CollideObject *)LST_PopNode(&lstInactiveCollisionObjs);
        if (collisionObj == NULL) {
            DEBUG_Printf(szErrOutOfCollisionObjects);
            return;
        }
        nCollideObjs++;
        collisionObj->clo_pgobThis = obj;
        obj->gob_ClidPriority = cldPrio;
        obj->gob_pCheckClidFunc = (ObjectPairFunc *)checkClidFunc;
        obj->gob_pclo = collisionObj;
        obj->gob_flags = (obj->gob_flags & ~OB_CLDTYPE_MASK) | (cldType << 8);
        LST_AddNode(&lstPendingClo, (NodeType *)collisionObj);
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
    NodeType *nextNode;
    CollideObject *nextClo;
    GXObject *obj;

    clo = (CollideObject *)list->lst_head;
    for (nextNode = ((CollideObject *)list->lst_head)->clo_node.nd_next; nextNode != NULL;
         nextNode = nextClo->clo_node.nd_next) {
        nextClo = (CollideObject *)clo->clo_node.nd_next;
        obj = clo->clo_pgobThis;
        /* Removed object: node back to the pool */
        if (obj == NULL) {
            LST_DetachNode(&clo->clo_node);
            LST_AddNode(&lstInactiveCollisionObjs, &clo->clo_node);
            nCollideObjs--;
        }
        else if ((obj->gob_flags & OB_REMOVED) != 0) {
            DEBUG_PrintToDebugger("Error: Object Typ %ld with collide is marked for removal!!!\n", obj->gob_type);
        }
        clo = nextClo;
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

    for (cldType = 0; cldType < 12; cldType++) {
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

    for (i = 0; i < 12; i++) {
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
    int backX;
    int contourLeft;
    int feetY;
    int contourRight;
    uint height;
    int frameLeft;
    int frameRight;
    uint firstColumn;
    uint lastColumn;
    FrameInfo fiOther;
    FrameInfo fi;
    GXContour *contour;
    GXObject *other;
    int xColumn0;

    /* Rotated: clid has no boxes, compute them */
    other = obj->gob_pgobClidWith;
    if (clid->cld_type == 1) {
        CLD_ComputeAngleEdges(obj, &fi);
        CLD_ComputeAngleEdges(other, &fiOther);
    }
    else {
        fi = clid->cld_g;
        fiOther = clid->cld_o;
    }
    /* gxfrm_left bit 1: the frame has a contour */
    if ((fiOther.fi_frame->gxfrm_left & 2) != 0) {
        contour = fiOther.fi_frame->gxfrm_contour;
        if ((obj->gob_flags & OB_FLIPX) == 0) {
            backX = fi.fi_right;
            fi.fi_right = fi.fi_left;
        }
        else {
            backX = fi.fi_left;
        }
        /* Contour in world x; column 0 is on the right when mirrored */
        if (fiOther.fi_xflip == 0) {
            frameLeft = fiOther.fi_left;
            frameRight = fiOther.fi_right;
            contourLeft = fiOther.fi_xpos + contour->gxcon_xoffset;
            lastColumn = contour->gxcon_width;
            contourRight = lastColumn * 0x10000 + contour->gxcon_xoffset + fiOther.fi_xpos;
            firstColumn = 0;
            xColumn0 = contourLeft;
        }
        else {
            firstColumn = contour->gxcon_width;
            frameLeft = fiOther.fi_right;
            frameRight = fiOther.fi_left;
            contourRight = fiOther.fi_xpos - contour->gxcon_xoffset;
            contourLeft = fiOther.fi_xpos + firstColumn * -0x10000 - contour->gxcon_xoffset;
            lastColumn = 0;
            xColumn0 = contourRight;
        }
        feetY = fi.fi_bottom - contour->gxcon_yoffset - fiOther.fi_ypos;
        /* One lower corner above the surface */
        if (contourLeft < fi.fi_right && fi.fi_right < contourRight) {
            height = (uint)contour->gxcon_data[(fi.fi_right - xColumn0) >> 16];
            if (feetY < (int)(height * 0x10000)) {
                return 1;
            }
        }
        /* The other lower corner */
        if (contourLeft < backX && backX < contourRight &&
            feetY < (int)((uint)contour->gxcon_data[(backX - xColumn0) >> 16] * 0x10000)) {
            return 1;
        }
        if ((fi.fi_right < frameLeft || contourLeft <= fi.fi_right) && (backX < frameLeft || contourLeft <= backX)) {
            /* Beside the contour but still in the frame: use the last column (reads 1 byte too far) */
            if (contourRight <= fi.fi_right &&
                (fi.fi_right < frameRight || (contourRight <= fi.fi_right && fi.fi_right < frameRight)) &&
                feetY < (int)((uint)contour->gxcon_data[lastColumn] * 0x10000)) {
                return 1;
            }
        }
        else if (feetY < (int)((uint)contour->gxcon_data[firstColumn] * 0x10000)) {
            return 1;
        }
    }
    return 0;
}
