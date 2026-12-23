#include "gex.h"

/* 0x41CA10
   Makes the pool of 100 collision nodes and empties all lists. Once per level
   [OFFICIAL_ALPHA] name verified against alpha 0x188f0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x188F0
   3DO retail (LaunchMe) address: 0x1E450 */
void CLD_InitCollides(void)
{
    CollideObject *clo;
    ListType *list;
    int n;

    LST_Init(&lstInactiveCollisionObjs);
    LST_Init(&lstPendingClo);
    n = 100;
    /* 100 nodes for the whole level */
    clo = RIMP_Malloc(0x4b0);
    do {
        LST_AddNode(&lstInactiveCollisionObjs,&clo->clo_node);
        n--;
        clo++;
    } while (n != 0);
    list = alstCloByClass;
    do {
        LST_Init(list);
        list++;
    } while (list < (ListType *)((int)&alstCloByClass[0xb].lst_head + 1));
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
    angle = fi->fi_angle + 0x200000U & 0xc00000;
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
    *pRight = *pRight + fi->fi_xpos;
    *pLeft = *pLeft + fi->fi_xpos;
    *pTop = *pTop + fi->fi_ypos;
    *pBottom = *pBottom + fi->fi_ypos;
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
    int ySum;
    int xSum;
    GXObject *grandParent;
    GXObject *parent;
    int y;

    parent = obj->gob_parent;
    frame = GOB_GetFrame(obj);
    fi->fi_frame = frame;
    if (frame == NULL) {
        return 0;
    }
    /* Empty box: no collision */
    if (frame->gxfrm_right < frame->gxfrm_left) {
        return 0;
    }
    xSum = 0;
    if (parent == NULL) {
        fi->fi_xpos = obj->gob_xpos;
        fi->fi_ypos = obj->gob_ypos;
    }
    else {
        y = obj->gob_ypos;
        ySum = 0;
        grandParent = parent->gob_parent;
        /* A child position is relative: add all parents */
        while (grandParent != NULL) {
            xSum += parent->gob_xpos;
            ySum += parent->gob_ypos;
            parent = parent->gob_parent;
            grandParent = parent->gob_parent;
        }
        fi->fi_xpos = parent->gob_xpos + xSum + obj->gob_xpos;
        fi->fi_ypos = parent->gob_ypos + y + ySum;
    }
    fi->fi_xflip = obj->gob_flags >> 0x1f;
    fi->fi_yflip = (obj->gob_flags & OB_FLIPY) >> 0x1e;
    fi->fi_angle = obj->gob_angle + 0x200000U & 0xc00000;
    xSum = CLD_ComputeAngleEdgesWithFrame(fi);
    return xSum;
}

/* 0x41CC70
   Rotated/scaled test: makes both sets of 4 corners from the corners in ap_rect
   [OFFICIAL_ALPHA] name verified against alpha 0x18d84 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x18D84
   3DO retail (LaunchMe) address: 0x1E8C0 */
void CLD_ApplyAngleToPoints(AnglePoints *pts, int xpos, int ypos, int xRotated, int yRotated, int angle, int xScale, int yScale)
{
    uint a;
    int cosine;
    uint angle256;
    int *entry;
    int *base;
    uint signOrIdx;
    IntPoint *src;
    int value;
    int xScaled;
    IntPoint *dst;
    int nCorners;

    a = angle & 0xffff0000;
    angle256 = angle >> 0x10;
    if ((int)a < 0) {
        if ((int)a < -0x1000000) {
            a = (int)-angle256 >> 0x1f;
            cosine = ((-angle256 ^ a) - a & 0xff ^ a) - a;
            if (cosine < 0x81) {
                if (cosine < 0x41) {
                    a = aiSinQuarter[cosine];
                }
                else {
                    a = aiSinQuarter[128 - cosine];
                }
            }
            else if (cosine + -0x80 < 0x41) {
                a = -aiSinQuarter[cosine - 128];
            }
            else {
                a = -aiSinQuarter[256 - cosine];
            }
        }
        else if ((int)a < -0x800000) {
            if ((int)(-0x80 - angle256) < 0x41) {
                a = -aiSinQuarter[-128 - angle256];
            }
            else {
                a = -aiSinQuarter[angle256 + 256];
            }
        }
        else {
            if (-0x400001 < (int)a) {
                base = aiSinQuarter;
                goto LAB_0041cdfb;
            }
            a = aiSinQuarter[angle256 + 128];
        }
LAB_0041ce06:
        a = -a;
    }
    else if ((int)a < 0x1000001) {
        if (0x800000 < (int)a) {
            if ((int)(angle256 - 0x80) < 0x41) {
                a = aiSinQuarter[angle256 - 128];
            }
            else {
                base = (aiSinQuarter + 256);
LAB_0041cdfb:
                a = base[-angle256];
            }
            goto LAB_0041ce06;
        }
        if ((int)a < 0x400001) {
            a = aiSinQuarter[angle256];
        }
        else {
            a = aiSinQuarter[128 - angle256];
        }
    }
    else {
        a = angle >> 0x1f;
        cosine = ((angle256 ^ a) - a & 0xff ^ a) - a;
        if (0x80 < cosine) {
            if (cosine + -0x80 < 0x41) {
                a = aiSinQuarter[cosine - 128];
            }
            else {
                a = aiSinQuarter[256 - cosine];
            }
            goto LAB_0041ce06;
        }
        if (cosine < 0x41) {
            a = aiSinQuarter[cosine];
        }
        else {
            a = aiSinQuarter[128 - cosine];
        }
    }
    /* Scaled and rotated, around (xRotated, yRotated) */
    signOrIdx = angle256 + 0x40;
    if ((int)signOrIdx < 0) {
        if ((int)signOrIdx < -0x100) {
            signOrIdx = (int)(-angle256 - 0x40) >> 0x1f;
            cosine = ((-angle256 - 0x40 ^ signOrIdx) - signOrIdx & 0xff ^ signOrIdx) - signOrIdx;
            if (cosine < 0x81) {
                if (0x40 < cosine) {
                    entry = (int *)((aiSinQuarter + 128) + -cosine);
                    goto LAB_0041cf62;
                }
                value = aiSinQuarter[cosine];
            }
            else if (cosine + -0x80 < 0x41) {
                value = -aiSinQuarter[cosine - 128];
            }
            else {
                value = -aiSinQuarter[256 - cosine];
            }
        }
        else if ((int)signOrIdx < -0x80) {
            if ((int)(-0xc0 - angle256) < 0x41) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                value = -aiSinQuarter[-192 - angle256];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                value = -aiSinQuarter[angle256 + 320];
            }
        }
        else {
            if (-0x41 < (int)signOrIdx) {
                base = (int *)(aiSinQuarter - 64);
                goto LAB_0041cf5d;
            }
            value = aiSinQuarter[angle256 + 192];
        }
    }
    else if ((int)signOrIdx < 0x101) {
        if ((int)signOrIdx < 0x81) {
            if ((int)signOrIdx < 0x41) {
                angle256 = aiSinQuarter[angle256 + 0x40];
            }
            else {
                angle256 = aiSinQuarter[0x40 - angle256];
            }
            goto LAB_0041cf66;
        }
        if (0x40 < (int)(angle256 - 0x40)) {
            base = (aiSinQuarter + 192);
LAB_0041cf5d:
            entry = (int *)((int)base + angle256 * -4);
            goto LAB_0041cf62;
        }
        value = (int)aiSinQuarter[angle256 - 64];
    }
    else {
        angle256 = (int)signOrIdx >> 0x1f;
        cosine = ((signOrIdx ^ angle256) - angle256 & 0xff ^ angle256) - angle256;
        if (cosine < 0x81) {
            if (cosine < 0x41) {
                angle256 = aiSinQuarter[cosine];
            }
            else {
                angle256 = aiSinQuarter[128 - cosine];
            }
            goto LAB_0041cf66;
        }
        if (cosine + -0x80 < 0x41) {
            value = aiSinQuarter[cosine - 128];
        }
        else {
            entry = (aiSinQuarter + 256) + -cosine;
LAB_0041cf62:
            value = *entry;
        }
    }
    angle256 = -value;
LAB_0041cf66:
    /* Inlined UTL sine and cosine end here; now the 4 corners */
    nCorners = 4;
    src = pts->ap_rect;
    dst = pts->ap_rotated;
    do {
        xScaled = (src->x >> 8) * xScale >> 8;
        cosine = (src->y >> 8) * yScale >> 8;
        dst->x = ((xScaled * ((int)angle256 >> 8) >> 8) - (cosine * ((int)a >> 8) >> 8)) + xRotated;
        dst->y = (cosine * ((int)angle256 >> 8) >> 8) + (xScaled * ((int)a >> 8) >> 8) + yRotated;
        /* The other set is only moved. Its size ignores the scale */
        src->x += xpos;
        nCorners--;
        src->y += ypos;
        src++;
        dst++;
    } while (nCorners != 0);
}

/* 0x41D010
   Corners of one hit area for the rotated/scaled test
   [OFFICIAL_ALPHA] name verified against alpha 0x19674 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x19674
   3DO retail (LaunchMe) address: 0x1F1B0 */
void CLD_ComputeAnglePointsWithHitArea(GXObject *obj, GXHitArea *area, int xRotated, int yRotated, int angle, AnglePoints *pts)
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
    CLD_ApplyAngleToPoints (pts,obj->gob_xpos,obj->gob_ypos,xRotated,yRotated,angle,obj->gob_xScale,obj->gob_yScale );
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
    GXObject *grandParent;
    GXObject *parent;

    parent = obj->gob_parent;
    if ((obj->gob_currentFrameGroup < 0) || (obj->gob_currentFrameIndex < 0)) {
        return 0;
    }
    frame = GOB_GetFrame(obj);
    if ((frame == NULL) || (frame->gxfrm_right < frame->gxfrm_left)) {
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
        grandParent = parent->gob_parent;
        while (grandParent != NULL) {
            x += parent->gob_xpos;
            y += parent->gob_ypos;
            parent = parent->gob_parent;
            grandParent = parent->gob_parent;
        }
        x = parent->gob_xpos + x + obj->gob_xpos;
        y = obj->gob_ypos + parent->gob_ypos + y;
    }
    CLD_ApplyAngleToPoints(pts,x,y,xRotated,yRotated,angle,obj->gob_xScale,obj->gob_yScale);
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
    while (true) {
        if ((((b->ap_rect[0].x <= corner->x) && (corner->x <= b->ap_rect[2].x)) && (b->ap_rect[0].y <= corner->y)) && (corner->y <= b->ap_rect[2].y)) break;
        corner++;
        n++;
        if (3 < n) {
            /* Is a corner of b inside a? */
            corner = b->ap_rotated;
            n = 0;
            while (true) {
                if (((a->ap_rect[0].x <= corner->x) && (corner->x <= a->ap_rect[2].x)) && ((a->ap_rect[0].y <= corner->y && (corner->y <= a->ap_rect[2].y)))) break;
                corner++;
                n++;
                if (3 < n) {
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
    int dy;
    uint idx;
    int objXRotated;
    GXHitArea *area;
    int dx;
    uint angle256;
    GXHitArea *otherArea;
    FrameInfo *src;
    int objY;
    int otherYRotated;
    FrameInfo *dst;
    int ySum;
    int otherY;
    int objX;
    CollideInfo otherInfo;
    CollideInfo info;
    AnglePoints otherPts;
    AnglePoints pts;
    int value;
    ObjectClidFunc *clidFunc;
    int cosValue;
    GXObject *grandParent;
    GXHitArea *nextArea;
    GXObject *otherParent;
    GXObject *parent;

    /* World position of both objects */
    parent = obj->gob_parent;
    otherParent = other->gob_parent;
    nCldFunkyAngleChecks++;
    objY = 0;
    objX = obj->gob_xpos;
    if (parent == NULL) {
        objY = obj->gob_ypos;
    }
    else {
        grandParent = parent->gob_parent;
        ySum = 0;
        while (grandParent != NULL) {
            objY += parent->gob_xpos;
            ySum += parent->gob_ypos;
            parent = parent->gob_parent;
            grandParent = parent->gob_parent;
        }
        objX = objX + parent->gob_xpos + objY;
        objY = parent->gob_ypos + ySum + obj->gob_ypos;
    }
    dx = 0;
    otherInfo.cld_small = other->gob_xpos;
    if (otherParent == NULL) {
        otherY = other->gob_ypos;
    }
    else {
        otherY = 0;
        parent = otherParent->gob_parent;
        while (parent != NULL) {
            dx += otherParent->gob_xpos;
            otherY += otherParent->gob_ypos;
            otherParent = otherParent->gob_parent;
            parent = otherParent->gob_parent;
        }
        otherInfo.cld_small = otherParent->gob_xpos + otherInfo.cld_small + dx;
        otherY = otherParent->gob_ypos + other->gob_ypos + otherY;
    }
    /* obj seen from the unrotated other object */
    dx = objX - otherInfo.cld_small >> 8;
    angle256 = (-other->gob_angle & 0xff0000U) >> 0x10;
    dy = objY - otherY >> 8;
    idx = angle256 + 0x40;
    if (idx < 0x101) {
        if (0x80 < idx) {
            if ((int)(angle256 - 0x40) < 0x41) {
                value = (int)aiSinQuarter[angle256 - 64];
            }
            else {
                value = aiSinQuarter[192 - angle256];
            }
            goto LAB_0041d5bc;
        }
        if (idx < 0x41) {
            idx = aiSinQuarter[angle256 + 0x40];
        }
        else {
            idx = aiSinQuarter[0x40 - angle256];
        }
    }
    else {
        idx &= 0xff;
        if (idx < 0x81) {
            if (idx < 0x41) {
                idx = aiSinQuarter[idx];
            }
            else {
                idx = aiSinQuarter[128 - idx];
            }
        }
        else {
            if ((int)(idx - 0x80) < 0x41) {
                value = aiSinQuarter[idx - 128];
            }
            else {
                value = aiSinQuarter[256 - idx];
            }
LAB_0041d5bc:
            idx = -value;
        }
    }
    if (angle256 < 0x101) {
        if (0x80 < angle256) {
            if (0x40 < (int)(angle256 - 0x80)) goto LAB_0041d717;
            objXRotated = aiSinQuarter[angle256 - 128];
            goto LAB_0041d719;
        }
        if (angle256 < 0x41) {
            angle256 = aiSinQuarter[angle256];
        }
        else {
            angle256 = aiSinQuarter[128 - angle256];
        }
    }
    else if (angle256 < 0x81) {
        if (angle256 < 0x41) {
            angle256 = aiSinQuarter[angle256];
        }
        else {
            angle256 = aiSinQuarter[128 - angle256];
        }
    }
    else {
        if ((int)(angle256 - 0x80) < 0x41) {
            objXRotated = aiSinQuarter[angle256 - 128];
        }
        else {
LAB_0041d717:
            objXRotated = aiSinQuarter[256 - angle256];
        }
LAB_0041d719:
        angle256 = -objXRotated;
    }
    objXRotated = otherInfo.cld_small + (((int)idx >> 8) * dx - ((int)angle256 >> 8) * dy);
    otherInfo.cld_small = otherY + ((int)angle256 >> 8) * dx + ((int)idx >> 8) * dy;
    angle256 = (-obj->gob_angle & 0xff0000U) >> 0x10;
    idx = angle256 + 0x40;
    if (idx < 0x101) {
        if (0x80 < idx) {
            if ((int)(angle256 - 0x40) < 0x41) {
                cosValue = aiSinQuarter[angle256 - 64];
            }
            else {
                cosValue = aiSinQuarter[192 - angle256];
            }
            goto LAB_0041d8c8;
        }
        if (idx < 0x41) {
            idx = aiSinQuarter[angle256 + 0x40];
        }
        else {
            idx = aiSinQuarter[0x40 - angle256];
        }
    }
    else {
        idx &= 0xff;
        if (idx < 0x81) {
            if (idx < 0x41) {
                idx = aiSinQuarter[idx];
            }
            else {
                idx = aiSinQuarter[128 - idx];
            }
        }
        else {
            if ((int)(idx - 0x80) < 0x41) {
                cosValue = aiSinQuarter[idx - 128];
            }
            else {
                cosValue = aiSinQuarter[256 - idx];
            }
LAB_0041d8c8:
            idx = -(int)cosValue;
        }
    }
    if (angle256 < 0x101) {
        if (angle256 < 0x81) {
            if (angle256 < 0x41) {
                angle256 = aiSinQuarter[angle256];
            }
            else {
                angle256 = aiSinQuarter[128 - angle256];
            }
            goto LAB_0041da2b;
        }
        if ((int)(angle256 - 0x80) < 0x41) {
            otherYRotated = aiSinQuarter[angle256 - 128];
        }
        else {
            otherYRotated = aiSinQuarter[256 - angle256];
        }
    }
    else {
        if (angle256 < 0x81) {
            if (angle256 < 0x41) {
                angle256 = aiSinQuarter[angle256];
            }
            else {
                angle256 = aiSinQuarter[128 - angle256];
            }
            goto LAB_0041da2b;
        }
        if ((int)(angle256 - 0x80) < 0x41) {
            otherYRotated = aiSinQuarter[angle256 - 128];
        }
        else {
            otherYRotated = aiSinQuarter[256 - angle256];
        }
    }
    angle256 = -otherYRotated;
LAB_0041da2b:
    otherYRotated = (objY - ((int)angle256 >> 8) * dx) - ((int)idx >> 8) * dy;
    objX += (((int)angle256 >> 8) * dy - ((int)idx >> 8) * dx);
    objY = CLD_ComputeAnglePointsWithFrame (obj,objXRotated,otherInfo.cld_small,obj->gob_angle - other->gob_angle & 0xff0000 ,&pts);
    if (objY == 0) {
        return 0;
    }
    objY = CLD_ComputeAnglePointsWithFrame (other,objX,otherYRotated,other->gob_angle - obj->gob_angle & 0xff0000,&otherPts) ;
    if (objY == 0) {
        return 0;
    }
    /* Frame boxes first */
    objY = CLD_CheckRotatedRects(&pts,&otherPts);
    if (objY == 0) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Every hit area against every hit area */
    area = (pts.ap_frame)->gxfrm_hitAreas;
    if ((area != NULL) && ((otherPts.ap_frame)->gxfrm_hitAreas != NULL)) {
        objY = area->gxha_left;
        while (objY != -0x80000000) {
            otherArea = (otherPts.ap_frame)->gxfrm_hitAreas;
            CLD_ComputeAnglePointsWithHitArea (obj,area,objXRotated,otherInfo.cld_small, obj->gob_angle - other->gob_angle & 0xff0000,&pts);
            objY = otherArea->gxha_left;
            while (objY != -0x80000000) {
                CLD_ComputeAnglePointsWithHitArea (other,otherArea,objX,otherYRotated,other->gob_angle - obj->gob_angle & 0xff0000, &otherPts);
                objY = CLD_CheckRotatedRects(&pts,&otherPts);
                if (objY != 0) {
                    obj->gob_pgobClidWith = other;
                    /* No FrameInfo for rotated objects: zeros, the callback must compute it */
                    obj->gob_phaClid = area;
                    obj->gob_phaClidWith = otherArea;
                    other->gob_pgobClidWith = obj;
                    other->gob_phaClid = otherArea;
                    other->gob_phaClidWith = area;
                    src = &info.cld_g;
                    for (objY = 0x14; objY != 0; objY--) {
                        src->fi_frame = NULL;
                        src = (FrameInfo *)&src->fi_angle;
                    }
                    if (obj->gob_clidFunc != NULL) {
                        /* cld_small 1: hit areas touch */
                        info.cld_small = 1;
                        info.cld_type = 1;
                        (*obj->gob_clidFunc)(obj,&info);
                    }
                    clidFunc = other->gob_clidFunc;
                    if (clidFunc != NULL) {
                        src = &info.cld_o;
                        dst = &otherInfo.cld_g;
                        for (objY = 10; objY != 0; objY--) {
                            dst->fi_frame = src->fi_frame;
                            src = (FrameInfo *)&src->fi_angle;
                            dst = (FrameInfo *)&dst->fi_angle;
                        }
                        src = &info.cld_g;
                        dst = &otherInfo.cld_o;
                        for (objY = 10; objY != 0; objY--) {
                            dst->fi_frame = src->fi_frame;
                            src = (FrameInfo *)&src->fi_angle;
                            dst = (FrameInfo *)&dst->fi_angle;
                        }
                        otherInfo.cld_small = 1;
                        otherInfo.cld_type = 1;
                        (*clidFunc)(other,&otherInfo);
                    }
                    return 1;
                }
                nextArea = otherArea + 1;
                otherArea++;
                objY = nextArea->gxha_left;
            }
            area++;
            objY = area->gxha_left;
        }
    }
    obj->gob_pgobClidWith = other;
    obj->gob_phaClid = NULL;
    obj->gob_phaClidWith = NULL;
    other->gob_pgobClidWith = obj;
    other->gob_phaClid = NULL;
    other->gob_phaClidWith = NULL;
    if (obj->gob_clidFunc != NULL) {
        info.cld_type = 1;
        /* cld_small 0: only the frame boxes touch */
        info.cld_small = 0;
        (*obj->gob_clidFunc)(obj,&info);
    }
    clidFunc = other->gob_clidFunc;
    if (clidFunc != NULL) {
        src = &info.cld_o;
        dst = &otherInfo.cld_g;
        for (objY = 10; objY != 0; objY--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
        src = &info.cld_g;
        dst = &otherInfo.cld_o;
        for (objY = 10; objY != 0; objY--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
        otherInfo.cld_small = 0;
        otherInfo.cld_type = 1;
        (*clidFunc)(other,&otherInfo);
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
    FrameInfo *src;
    int edge3;
    int otherTop;
    FrameInfo *dst;
    int left;
    int top;
    CollideInfo info;
    CollideInfo otherInfo;
    ObjectClidFunc *clidFunc;
    GXHitArea *nextArea;
    GXHitArea *otherAreas;

    nCldAngleChecks++;
    /* Frame boxes in the world */
    edge1 = CLD_ComputeAngleEdges(obj,&info.cld_g);
    if (edge1 == 0) {
        return 0;
    }
    edge1 = CLD_ComputeAngleEdges(other,&info.cld_o);
    if (edge1 == 0) {
        return 0;
    }
    if ((((info.cld_g.fi_right < info.cld_o.fi_left) || (info.cld_g.fi_bottom < info.cld_o.fi_top)) || (info.cld_o.fi_right < info.cld_g.fi_left)) || (info.cld_o.fi_bottom < info.cld_g.fi_top)) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Hit areas: the first pair that touches counts */
    area = (info.cld_g.fi_frame)->gxfrm_hitAreas;
    if ((area != NULL) && (otherAreas = (info.cld_o.fi_frame)->gxfrm_hitAreas, otherAreas != NULL)) {
        edge1 = area->gxha_left;
        while (edge1 != -0x80000000) {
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
                    if (((info.cld_o.fi_xpos + otherLeft <= info.cld_g.fi_xpos + right) && (info.cld_o.fi_ypos + otherTop <= info.cld_g.fi_ypos + bottom)) && ((info.cld_g.fi_xpos + left <= info.cld_o.fi_xpos + otherRight && (info.cld_g.fi_ypos + top <= info.cld_o.fi_ypos + otherBottom)))) {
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
                            (*obj->gob_clidFunc)(obj,&info);
                        }
                        clidFunc = other->gob_clidFunc;
                        if (clidFunc != NULL) {
                            /* The other object gets the same data with the sides swapped */
                            src = &info.cld_o;
                            dst = &otherInfo.cld_g;
                            for (edge1 = 10; edge1 != 0; edge1--) {
                                dst->fi_frame = src->fi_frame;
                                src = (FrameInfo *)&src->fi_angle;
                                dst = (FrameInfo *)&dst->fi_angle;
                            }
                            src = &info.cld_g;
                            dst = &otherInfo.cld_o;
                            for (edge1 = 10; edge1 != 0; edge1--) {
                                dst->fi_frame = src->fi_frame;
                                src = (FrameInfo *)&src->fi_angle;
                                dst = (FrameInfo *)&dst->fi_angle;
                            }
                            otherInfo.cld_small = 1;
                            otherInfo.cld_type = 0;
                            (*clidFunc)(other,&otherInfo);
                        }
                        return 1;
                    }
                    nextArea = otherArea + 1;
                    otherArea++;
                } while (nextArea->gxha_left != -0x80000000);
            }
            area++;
            edge1 = area->gxha_left;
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
        (*obj->gob_clidFunc)(obj,&info);
    }
    clidFunc = other->gob_clidFunc;
    if (clidFunc != NULL) {
        src = &info.cld_o;
        dst = &otherInfo.cld_g;
        for (edge1 = 10; edge1 != 0; edge1--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
        src = &info.cld_g;
        dst = &otherInfo.cld_o;
        for (edge1 = 10; edge1 != 0; edge1--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
        otherInfo.cld_small = 0;
        otherInfo.cld_type = 0;
        (*clidFunc)(other,&otherInfo);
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
    FrameInfo *src;
    int otherRight;
    FrameInfo *dst;
    int bottom;
    int left;
    int top;
    CollideInfo info;
    CollideInfo otherInfo;
    ObjectClidFunc *clidFunc;
    GXHitArea *nextArea;
    GXHitArea *otherAreas;

    /* Turned by 90, 180 or 270 degrees */
    if ((((((obj->gob_angle & 0x3f0000U) != 0) || ((other->gob_angle & 0x3f0000U) != 0)) || (obj->gob_xScale != 0x10000)) || ((obj->gob_yScale != 0x10000 || (other->gob_xScale != 0x10000)))) || (other->gob_yScale != 0x10000)) {
        right = CLD_CheckCollisionFunkyAngle(obj,other);
        return right;
    }
    if (((obj->gob_angle + 0x200000U & 0xc00000) != 0) || ((other->gob_angle + 0x200000U & 0xc00000) != 0)) {
        right = CLD_CheckCollisionAngle(obj,other);
        return right;
    }
    /* Frame boxes in the world */
    nCldNormalChecks++;
    right = CLD_ComputeAngleEdges(obj,&info.cld_g);
    if (right == 0) {
        return 0;
    }
    right = CLD_ComputeAngleEdges(other,&info.cld_o);
    if (right == 0) {
        return 0;
    }
    if ((((info.cld_g.fi_right < info.cld_o.fi_left) || (info.cld_g.fi_bottom < info.cld_o.fi_top)) || (info.cld_o.fi_right < info.cld_g.fi_left)) || (info.cld_o.fi_bottom < info.cld_g.fi_top)) {
        return 0;
    }
    nCldBoxOverlaps++;
    /* Hit areas: the first pair that touches counts */
    area = (info.cld_g.fi_frame)->gxfrm_hitAreas;
    if ((area != NULL) && (otherAreas = (info.cld_o.fi_frame)->gxfrm_hitAreas, otherAreas != NULL)) {
        right = area->gxha_left;
        while (right != -0x80000000) {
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
                    if (((info.cld_o.fi_xpos + otherLeft <= info.cld_g.fi_xpos + right) && (info.cld_o.fi_ypos + otherTop <= info.cld_g.fi_ypos + bottom)) && ((info.cld_g.fi_xpos + left <= info.cld_o.fi_xpos + otherRight && (info.cld_g.fi_ypos + top <= info.cld_o.fi_ypos + otherBottom)))) {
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
                            (*obj->gob_clidFunc)(obj,&info);
                        }
                        clidFunc = other->gob_clidFunc;
                        if (clidFunc != NULL) {
                            /* The other object gets the same data with the sides swapped */
                            otherInfo.cld_small = 1;
                            src = &info.cld_o;
                            dst = &otherInfo.cld_g;
                            for (right = 10; right != 0; right--) {
                                dst->fi_frame = src->fi_frame;
                                src = (FrameInfo *)&src->fi_angle;
                                dst = (FrameInfo *)&dst->fi_angle;
                            }
                            src = &info.cld_g;
                            dst = &otherInfo.cld_o;
                            for (right = 10; right != 0; right--) {
                                dst->fi_frame = src->fi_frame;
                                src = (FrameInfo *)&src->fi_angle;
                                dst = (FrameInfo *)&dst->fi_angle;
                            }
                            otherInfo.cld_type = 0;
                            (*clidFunc)(other,&otherInfo);
                        }
                        return 1;
                    }
                    nextArea = otherArea + 1;
                    otherArea++;
                } while (nextArea->gxha_left != -0x80000000);
            }
            otherArea = area + 1;
            area++;
            right = otherArea->gxha_left;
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
        (*obj->gob_clidFunc)(obj,&info);
    }
    clidFunc = other->gob_clidFunc;
    if (clidFunc != NULL) {
        src = &info.cld_o;
        dst = &otherInfo.cld_g;
        for (right = 10; right != 0; right--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
        src = &info.cld_g;
        dst = &otherInfo.cld_o;
        for (right = 10; right != 0; right--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
        otherInfo.cld_small = 0;
        otherInfo.cld_type = 0;
        (*clidFunc)(other,&otherInfo);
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
    ListType *list;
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
    while (cloNew = (CollideObject *)LST_PopNode(&lstPendingClo), cloNew != NULL) {
        owner = cloNew->clo_pgobThis;
        /* Owner is already gone: back to the pool */
        if (owner == NULL) {
            LST_DetachNode((NodeType *)cloNew);
            LST_AddNode(&lstInactiveCollisionObjs,(NodeType *)cloNew);
            nCollideObjs--;
        }
        else {
            if ((owner->gob_flags & OB_REMOVED) != 0) {
                DEBUG_PrintToDebugger("Error: Object on MOVE list of Typ %ld with collide is marked for removal!!!\n",owner->gob_type);
            }
            LST_AddNode(alstCloByClass + ((cloNew->clo_pgobThis->gob_flags & OB_CLDTYPE_MASK) >> 8), (NodeType *)cloNew);
        }
    }
    /* Class by class, every object against the rest */
    cldType = 0;
    list = alstCloByClass;
    do {
        nextNode = (((CollideObject *)list->lst_head)->clo_node).nd_next;
        clo = (CollideObject *)list->lst_head;
        while (nextNode != NULL) {
            next = (CollideObject *)(clo->clo_node).nd_next;
            obj = clo->clo_pgobThis;
            /* Removed object: this is where its node returns to the pool */
            if (obj == NULL) {
                LST_DetachNode(&clo->clo_node);
                LST_AddNode(&lstInactiveCollisionObjs,&clo->clo_node);
                nCollideObjs--;
            }
            else {
                if ((obj->gob_flags & OB_REMOVED) != 0) {
                    DEBUG_PrintToDebugger("Error: Object Typ %ld with collide is marked for removal!!!\n",obj->gob_type);
                }
                CLD_CollideWithRest(cldType,clo);
            }
            clo = next;
            nextNode = (next->clo_node).nd_next;
        }
        if ((CollideObject *)(lstInactiveCollisionObjs.lst_tailPred)->nd_next == clo) {
            DEBUG_PrintToDebugger("Error: Processing collisions on free list #%ld\n",cldType);
        }
        list++;
        cldType++;
    } while (list < (ListType *)((int)&alstCloByClass[0xb].lst_head + 1));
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
    NodeType *next;
    GXObject *obj;
    GXObject *other;

    otherClo = (CollideObject *)(clo->clo_node).nd_next;
    obj = clo->clo_pgobThis;
    if (cldType < 0xc) {
        /* Own class first (from the next node on), then the higher ones */
        mask = aCldClassMask + cldType;
        list = alstCloByClass + cldType;
        do {
            if ((1 << ((byte)cldType & 0x1f) & *mask) != 0) {
                next = (otherClo->clo_node).nd_next;
                while (next != NULL) {
                    other = otherClo->clo_pgobThis;
                    otherClo = (CollideObject *)(otherClo->clo_node).nd_next;
                    if ((other != NULL) && (obj != other)) {
                        /* A special check function wins over the normal one */
                        checkFunc = other->gob_pCheckClidFunc;
                        if (checkFunc == CLD_CheckCollisionNormal) {
                            checkFunc = obj->gob_pCheckClidFunc;
                            if (checkFunc != NULL) {
                                first = obj;
                                goto LAB_0041e794;
                            }
                        }
                        else if (checkFunc != NULL) {
                            first = other;
                            other = obj;
LAB_0041e794:
                            (*checkFunc)(first,other);
                        }
                    }
                    next = (otherClo->clo_node).nd_next;
                }
            }
            /* Up to class 11, the last one */
            list++;
            mask++;
        } while ((mask < (uint *)((int)aCldClassMask + 0x2d)) && (otherClo = (CollideObject *)list->lst_head, mask < (uint *)((int)aCldClassMask + 0x2d)) );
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
        DEBUG_PrintToDebugger("Error: Trying to add collision to removed object type #%ld\n",obj->gob_type);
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
        obj->gob_flags = obj->gob_flags & ~OB_CLDTYPE_MASK | cldType << 8;
        LST_AddNode(&lstPendingClo,(NodeType *)collisionObj);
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
    CLD_AddObjectCollision(obj,obj->gob_ClidPriority,cldType,(checkClidFunc *)obj->gob_pCheckClidFunc) ;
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

    nextNode = (((CollideObject *)list->lst_head)->clo_node).nd_next;
    clo = (CollideObject *)list->lst_head;
    while (nextNode != NULL) {
        nextClo = (CollideObject *)(clo->clo_node).nd_next;
        obj = clo->clo_pgobThis;
        /* Removed object: node back to the pool */
        if (obj == NULL) {
            LST_DetachNode(&clo->clo_node);
            LST_AddNode(&lstInactiveCollisionObjs,&clo->clo_node);
            nCollideObjs--;
        }
        else if ((obj->gob_flags & OB_REMOVED) != 0) {
            DEBUG_PrintToDebugger("Error: Object Typ %ld with collide is marked for removal!!!\n",obj->gob_type);
        }
        clo = nextClo;
        nextNode = (nextClo->clo_node).nd_next;
    }
    if ((CollideObject *)(lstInactiveCollisionObjs.lst_tailPred)->nd_next == clo) {
        DEBUG_PrintToDebugger("Error: Processing collisions on free list #%ld\n",cldType);
    }
}

/* 0x41E930
   Frees the nodes of all removed objects
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x223DC */
void CLD_FreeAllRemovedCollisionObjects(void)
{
    int cldType;
    ListType *list;
    ListType *nextList;

    cldType = 0;
    list = alstCloByClass;
    do {
        nextList = list + 1;
        CLD_FreeAllRemovedCldObjectsFromList(list,cldType);
        cldType++;
        list = nextList;
    } while (nextList < (ListType *)((int)&alstCloByClass[0xb].lst_head + 1));
    CLD_FreeAllRemovedCldObjectsFromList(&lstPendingClo,-1);
}

/* 0x41E970
   Empties all lists (end of the level)
   [OFFICIAL_ALPHA] name verified against alpha 0x1c64c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1C64C
   3DO retail (LaunchMe) address: 0x22520 */
void CLD_RemoveAllCollisionObjects(void)
{
    ListType *list;

    list = alstCloByClass;
    do {
        CLD_RemoveAllCldObjsFromList(list);
        list++;
    } while (list < (ListType *)((int)&alstCloByClass[0xb].lst_head + 1));
    CLD_RemoveAllCldObjsFromList(&lstPendingClo);
}

/* 0x41E9A0
   All nodes of a list back to the pool
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x22460 */
void CLD_RemoveAllCldObjsFromList(ListType *list)
{
    NodeType *node;

    while (true) {
        node = LST_PopNode(list);
        if (node == NULL) break;
        LST_AddNode(&lstInactiveCollisionObjs,node);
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
    FrameInfo *src;
    FrameInfo *dst;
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
        CLD_ComputeAngleEdges(obj,&fi);
        CLD_ComputeAngleEdges(other,&fiOther);
    }
    else {
        src = &clid->cld_g;
        dst = &fi;
        for (backX = 10; backX != 0; backX--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
        src = &clid->cld_o;
        dst = &fiOther;
        for (backX = 10; backX != 0; backX--) {
            dst->fi_frame = src->fi_frame;
            src = (FrameInfo *)&src->fi_angle;
            dst = (FrameInfo *)&dst->fi_angle;
        }
    }
    /* gxfrm_left bit 1: the frame has a contour */
    if (((fiOther.fi_frame)->gxfrm_left & 2U) != 0) {
        contour = (fiOther.fi_frame)->gxfrm_contour;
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
            contourLeft = (fiOther.fi_xpos + firstColumn * -0x10000) - contour->gxcon_xoffset;
            lastColumn = 0;
            xColumn0 = contourRight;
        }
        feetY = (fi.fi_bottom - contour->gxcon_yoffset) - fiOther.fi_ypos;
        /* One lower corner above the surface */
        if ((contourLeft < fi.fi_right) && (fi.fi_right < contourRight)) {
            height = (uint)contour->gxcon_data[fi.fi_right - xColumn0 >> 0x10];
            if (feetY < (int)(height * 0x10000)) {
                return 1;
            }
        }
        /* The other lower corner */
        if (((contourLeft < backX) && (backX < contourRight)) && (feetY < (int)((uint)contour->gxcon_data[backX - xColumn0 >> 0x10] * 0x10000))) {
            return 1;
        }
        if (((fi.fi_right < frameLeft) || (contourLeft <= fi.fi_right)) && ((backX < frameLeft || (contourLeft <= backX)))) {
            /* Beside the contour but still in the frame: use the last column (reads 1 byte too far) */
            if ((contourRight <= fi.fi_right) && (((fi.fi_right < frameRight || ((contourRight <= fi.fi_right && (fi.fi_right < frameRight)))) && (feetY < (int)((uint)contour->gxcon_data[lastColumn] * 0x10000))))) {
                return 1;
            }
        }
        else if (feetY < (int)((uint)contour->gxcon_data[firstColumn] * 0x10000)) {
            return 1;
        }
    }
    return 0;
}
