#include "gex.h"

/* 0x42E720
   ZOOM_ApplyToObject backwards: screen x to world x */
int ZOOM_UnscaleX(int x, int invZoom)
{
    int scaled;

    scaled = (x - iZoomCentreX) * 0x10;
    if ((invZoom & 0xfffffff0U) != 0) {
        scaled = scaled / (invZoom >> 4);
    }
    return scaled * 0x100 + iZoomCentreX;
}

/* 0x42E750
   Screen y to world y */
int ZOOM_UnscaleY(int y, int invZoom)
{
    int scaled;

    scaled = (y - iZoomCentreY) * 0x10;
    if ((invZoom & 0xfffffff0U) != 0) {
        scaled = scaled / (invZoom >> 4);
    }
    return scaled * 0x100 + iZoomCentreY;
}

/* 0x42E780
   Scales an object position and size about the zoom centre (iZoomCentreX/Y) by 1 / iZoom */
void ZOOM_ApplyToObject(GXObject *obj)
{
    int invZoom;
    uint zoom;

    if (obj->gob_type == OBT_PLAYER) {
        zoom = iZoom;
    }
    else {
        /* Every zoomed object can have its own extra zoom in gob_work2 */
        zoom = obj->gob_work2 + iZoom;
    }
    invZoom = 0x10000000;
    if (0xf < (int)((zoom ^ (int)zoom >> 0x1f) - ((int)zoom >> 0x1f))) {
        invZoom = (int)(0x10000000 / (__int64)((int)zoom >> 4));
    }
    invZoom = invZoom >> 8;
    obj->gob_xScale = (obj->gob_xScale >> 8) * invZoom;
    obj->gob_yScale = (obj->gob_yScale >> 8) * invZoom;
    obj->gob_xpos = (obj->gob_xpos - iZoomCentreX >> 8) * invZoom + iZoomCentreX;
    obj->gob_ypos = (obj->gob_ypos - iZoomCentreY >> 8) * invZoom + iZoomCentreY;
    obj->gob_last_x = (obj->gob_last_x - iZoomCentreX >> 8) * invZoom + iZoomCentreX;
    obj->gob_last_y = (obj->gob_last_y - iZoomCentreY >> 8) * invZoom + iZoomCentreY;
}

/* 0x42E850
   ZOOM_ApplyToObject plus the shift iZoomShiftX/Y */
void ZOOM_ApplyToObjectShifted(GXObject *obj)
{
    ZOOM_ApplyToObject(obj);
    obj->gob_xpos += iZoomShiftX;
    obj->gob_ypos += iZoomShiftY;
    obj->gob_last_x += iZoomShiftX;
    obj->gob_last_y += iZoomShiftY;
}

/* 0x42E8B0
   Boss run by code (types 229 and 234): runs the script of one state. A new state loads its saved context
   first. Returns 1 when the script has ended, and loads the context again */
int BOSS_RunStateScript(GXObject *boss, int state)
{
    byte *next;
    int nWords;
    GXAniScript *src;
    GXAniScript *dst;

    if (state == 4) {
        bUnusedBossState4 = 1;
    }
    if (iBossLastState != state) {
        src = aBossScripts + state;
        dst = boss->gob_scripts;
        for (nWords = 8; nWords != 0; nWords--) {
            dst->gas_scriptPtr = src->gas_scriptPtr;
            src = (GXAniScript *)&src->gas_waitCount;
            dst = (GXAniScript *)&dst->gas_waitCount;
        }
    }
    src = boss->gob_scripts;
    next = SCRIPT_RunForObject(boss,src,boss->gob_scripts[0].gas_scriptPtr,0);
    src->gas_scriptPtr = next;
    iBossLastState = state;
    if (src->gas_scriptPtr != NULL) {
        return 0;
    }
    dst = aBossScripts + state;
    for (nWords = 8; nWords != 0; nWords--) {
        src->gas_scriptPtr = dst->gas_scriptPtr;
        dst = (GXAniScript *)&dst->gas_waitCount;
        src = (GXAniScript *)&src->gas_waitCount;
    }
    return 1;
}

/* 0x42E930
   Camera x centred between the outer two of three x values (order case 1-6). Widescreen: hard-coded 320x240
   screen. */
void ZOOM_CentreCameraX(int a, int b, int c, int order)
{
    switch(order) {
    case 1:
        iCameraX = a - ((a - c) + 0x1400000 >> 1);
        return;
    case 2:
        iCameraX = a - ((a - b) + 0x1400000 >> 1);
        return;
    case 3:
        iCameraX = b - ((b - c) + 0x1400000 >> 1);
        return;
    case 4:
        iCameraX = b - ((b - a) + 0x1400000 >> 1);
        return;
    case 5:
        iCameraX = c - ((c - b) + 0x1400000 >> 1);
        return;
    case 6:
        iCameraX = c - ((c - a) + 0x1400000 >> 1);
    }
}

/* 0x42EA10
   Camera y centred between the outer two of three y values (order case 1-6). Widescreen: hard-coded 320x240
   screen. */
void ZOOM_CentreCameraY(int a, int b, int c, int order)
{
    switch(order) {
    case 1:
        iCameraY = a - ((a - c) + 0xf00000 >> 1);
        return;
    case 2:
        iCameraY = a - ((a - b) + 0xf00000 >> 1);
        return;
    case 3:
        iCameraY = b - ((b - c) + 0xf00000 >> 1);
        return;
    case 4:
        iCameraY = b - ((b - a) + 0xf00000 >> 1);
        return;
    case 5:
        iCameraY = c - ((c - b) + 0xf00000 >> 1);
        return;
    case 6:
        iCameraY = c - ((c - a) + 0xf00000 >> 1);
    }
}

/* 0x42EAF0
   Zoom camera: zoom so up to three objects fit (spread / 192 horizontally, / 112 vertically, clamped to
   iZoomMin..iZoomMax, averaged over 16 frames), then centres the camera between them. Widescreen: hard-coded
   320x240 screen. */
void ZOOM_FrameTargets(GXObject *a, GXObject *b, GXObject *c)
{
    int n;
    int *histSum;
    int invZoom;
    int minCamX;
    int viewLeft;
    int fracX;
    int shiftX;
    int fracY;
    int shiftY;
    int limitX;
    int limitY;
    int maxCamX;
    int offShift;
    int offSum;
    int rangeX;
    int floorDist;
    int rangeY;
    int minCamY;
    int leftWallX;
    int maxCamY;
    int invZoom8;
    int orderY;
    int zoomAxis;
    int spanY;
    int orderX;
    int rightWallX;
    int floorY;
    int baseY;
    int aYScaleOrig1;
    int bYOrig1;
    int cX1;
    int aYOrig;
    int bXOrig;
    int cX;
    int aLastYOrig1;
    int bYScaleOrig1;
    int cXOrig1;
    int aLastXOrig;
    int bXScaleOrig;
    int cXOrig;
    int aLastXOrig1;
    int bXScaleOrig1;
    int cY1;
    int aXScaleOrig;
    int bYOrig;
    int cY;
    int aX1;
    int aY1;
    int aLastYOrig;
    int bLastYOrig1;
    int bYScaleOrig;
    int cXScaleOrig1;
    int cYOrig;
    int cYScaleOrig1;
    int aX;
    int cYOrig1;
    int cLastYOrig1;
    int aY;
    int cLastYOrig2;
    int bLastXOrig;
    int cXScaleOrig;
    int bLastYOrig;
    int cYScaleOrig;
    int cLastXOrig;
    int aXOrig1;
    int spanX;
    int bX1;
    int aYScaleOrig;
    int bX;
    int viewTop;
    int *hist;
    int aXScaleOrig1;
    int bXOrig1;
    int bY1;
    int aXOrig;
    int bY;

    /* Positions of a, b, c at zoom 1.0. ZOOM_ApplyToObject changes the object, so it is saved and restored each
       time */
    iZoom = 0x10000;
    aXOrig1 = a->gob_xpos;
    spanY = a->gob_ypos;
    aXScaleOrig1 = a->gob_xScale;
    aYScaleOrig1 = a->gob_yScale;
    aLastXOrig1 = a->gob_last_x;
    aLastYOrig1 = a->gob_last_y;
    ZOOM_ApplyToObject(a);
    aX1 = a->gob_xpos;
    aY1 = a->gob_ypos;
    a->gob_last_x = aLastXOrig1;
    a->gob_last_y = aLastYOrig1;
    a->gob_xpos = aXOrig1;
    a->gob_ypos = spanY;
    a->gob_xScale = aXScaleOrig1;
    a->gob_yScale = aYScaleOrig1;
    if (b == NULL) {
        bX1 = aX1;
        orderY = aY1;
    }
    else {
        bXOrig1 = b->gob_xpos;
        bYOrig1 = b->gob_ypos;
        bXScaleOrig1 = b->gob_xScale;
        bYScaleOrig1 = b->gob_yScale;
        spanY = b->gob_last_x;
        bLastYOrig1 = b->gob_last_y;
        ZOOM_ApplyToObject(b);
        bX1 = b->gob_xpos;
        orderY = b->gob_ypos;
        b->gob_last_x = spanY;
        b->gob_last_y = bLastYOrig1;
        b->gob_xpos = bXOrig1;
        b->gob_ypos = bYOrig1;
        b->gob_xScale = bXScaleOrig1;
        b->gob_yScale = bYScaleOrig1;
    }
    bY1 = orderY;
    if (c == NULL) {
        cX1 = aX1 + bX1 >> 1;
        cY1 = aY1 + orderY >> 1;
    }
    else {
        cXOrig1 = c->gob_xpos;
        cYOrig1 = c->gob_ypos;
        cXScaleOrig1 = c->gob_xScale;
        cYScaleOrig1 = c->gob_yScale;
        spanY = c->gob_last_x;
        cLastYOrig1 = c->gob_last_y;
        ZOOM_ApplyToObject(c);
        cX1 = c->gob_xpos;
        cY1 = c->gob_ypos;
        c->gob_last_x = spanY;
        c->gob_last_y = cLastYOrig1;
        c->gob_xpos = cXOrig1;
        c->gob_ypos = cYOrig1;
        c->gob_xScale = cXScaleOrig1;
        c->gob_yScale = cYScaleOrig1;
    }
    if ((aX1 < bX1) && (bX1 < cX1)) {
        /* orderX / orderY: which two of a, b, c are the outer ones */
        orderX = 1;
        spanX = cX1 - aX1;
    }
    else if ((cX1 < aX1) || (bX1 < cX1)) {
        if ((aX1 < bX1) || (cX1 < aX1)) {
            if (cX1 < bX1) {
                if ((aX1 < cX1) || (bX1 < aX1)) goto LAB_0042ed13;
                orderX = 5;
                spanX = bX1 - cX1;
            }
            else if (aX1 < cX1) {
LAB_0042ed13:
                if ((bX1 < cX1) || (aX1 < bX1)) {
                    spanX = spanY;
                }
                else {
                    orderX = 6;
                    spanX = aX1 - cX1;
                }
            }
            else {
                orderX = 4;
                spanX = aX1 - bX1;
            }
        }
        else {
            orderX = 3;
            spanX = cX1 - bX1;
        }
    }
    else {
        orderX = 2;
        spanX = bX1 - aX1;
    }
    if ((orderY < aY1) || (cY1 < orderY)) {
        if ((cY1 < aY1) || (orderY < cY1)) {
            if ((aY1 < orderY) || (cY1 < aY1)) {
                if (cY1 < orderY) {
                    if ((aY1 < cY1) || (orderY < aY1)) goto LAB_0042edd3;
                    orderY = 5;
                    spanY = bY1 - cY1;
                }
                else if (aY1 < cY1) {
LAB_0042edd3:
                    if ((cY1 <= orderY) && (orderY <= aY1)) {
                        orderY = 6;
                        spanY = aY1 - cY1;
                    }
                }
                else {
                    orderY = 4;
                    spanY = aY1 - bY1;
                }
            }
            else {
                orderY = 3;
                spanY = cY1 - bY1;
            }
        }
        else {
            orderY = 2;
            spanY = bY1 - aY1;
        }
    }
    else {
        orderY = 1;
        spanY = cY1 - aY1;
    }
    /* Zoom so that the outer ones are at most 192 x 112 pixels apart */
    iZoom = spanY / 0x70;
    if (iZoom < spanX / 0xc0) {
        zoomAxis = 1;
        iZoom = spanX / 0xc0;
    }
    else {
        zoomAxis = 2;
    }
    if (iZoom < 0x10000) {
        zoomAxis = 0;
    }
    /* Zoom range of the fight plan */
    if (iZoomMax < iZoom) {
        iZoom = iZoomMax;
    }
    else if (iZoom < iZoomMin) {
        iZoom = iZoomMin;
    }
    n = 0xf;
    hist = aZoomHistory;
    do {
        n--;
        /* Average over 16 frames */
        *hist = hist[1];
        aZoomHistory[0xf] = iZoom;
        hist++;
    } while (n != 0);
    iZoom = 0;
    histSum = aZoomHistory;
    do {
        iZoom += *histSum;
        histSum++;
    } while (histSum < aZoomHistory + 16);
    iZoom = iZoom >> 4;
    aYScaleOrig = a->gob_yScale;
    aXOrig = a->gob_xpos;
    aYOrig = a->gob_ypos;
    aXScaleOrig = a->gob_xScale;
    aLastXOrig = a->gob_last_x;
    aLastYOrig = a->gob_last_y;
    ZOOM_ApplyToObject(a);
    aX = a->gob_xpos;
    aY = a->gob_ypos;
    a->gob_last_x = aLastXOrig;
    a->gob_last_y = aLastYOrig;
    a->gob_xpos = aXOrig;
    a->gob_ypos = aYOrig;
    a->gob_xScale = aXScaleOrig;
    a->gob_yScale = aYScaleOrig;
    if (b == NULL) {
        bY = aY;
        bX = aX;
    }
    else {
        bXOrig = b->gob_xpos;
        bYOrig = b->gob_ypos;
        bXScaleOrig = b->gob_xScale;
        bYScaleOrig = b->gob_yScale;
        /* Again, now with the new zoom */
        bLastXOrig = b->gob_last_x;
        bLastYOrig = b->gob_last_y;
        ZOOM_ApplyToObject(b);
        bX = b->gob_xpos;
        bY = b->gob_ypos;
        b->gob_last_x = bLastXOrig;
        b->gob_last_y = bLastYOrig;
        b->gob_xpos = bXOrig;
        b->gob_ypos = bYOrig;
        b->gob_xScale = bXScaleOrig;
        b->gob_yScale = bYScaleOrig;
    }
    if (c == NULL) {
        cX = aX + bX >> 1;
        cY = aY + bY >> 1;
    }
    else {
        cXOrig = c->gob_xpos;
        cYOrig = c->gob_ypos;
        cXScaleOrig = c->gob_xScale;
        cYScaleOrig = c->gob_yScale;
        cLastXOrig = c->gob_last_x;
        cLastYOrig2 = c->gob_last_y;
        ZOOM_ApplyToObject(c);
        cX = c->gob_xpos;
        cY = c->gob_ypos;
        c->gob_last_x = cLastXOrig;
        c->gob_last_y = cLastYOrig2;
        c->gob_xpos = cXOrig;
        c->gob_ypos = cYOrig;
        c->gob_xScale = cXScaleOrig;
        c->gob_yScale = cYScaleOrig;
    }
    if ((iZoomMin < iZoom) || (iZoomMin == iZoomMax)) {
        if (zoomAxis != 1) {
            if (zoomAxis == 2) {
                switch(orderY) {
                case 1:
                case 2:
                    iCameraY = aY + -0x400000;
                    break;
                case 3:
                    if (cY - bY < 0x700001) {
                        iCameraY = bY + -0x400000;
                    }
                    else if (aY - bY < 0x700001) {
                        iCameraY = bY + -0x400000;
                    }
                    else {
                        iCameraY = aY + -0xb00000;
                    }
                    break;
                case 4:
                case 6:
                    iCameraY = aY + -0xb00000;
                    break;
                case 5:
                    if ((bY - cY < 0x700001) || (aY - cY < 0x700001)) {
                        iCameraY = cY + -0x400000;
                    }
                    else {
                        iCameraY = aY + -0xb00000;
                    }
                }
                ZOOM_CentreCameraX(aX,bX,cX,orderX);
                goto LAB_0042f234;
            }
            goto LAB_0042f20f;
        }
        /* Gex (a) stays at least 64 pixels away from the screen edge */
        switch(orderX) {
        case 1:
        case 2:
            iCameraX = aX + -0x400000;
            break;
        case 3:
            if (cX - bX < 0xc00001) {
                iCameraX = bX + -0x400000;
            }
            else if (aX - bX < 0xc00001) {
                iCameraX = bX + -0x400000;
            }
            else {
                iCameraX = aX + -0x1000000;
            }
            break;
        case 4:
        case 6:
            iCameraX = aX + -0x1000000;
            break;
        case 5:
            if ((bX - cX < 0xc00001) || (aX - cX < 0xc00001)) {
                iCameraX = cX + -0x400000;
            }
            else {
                iCameraX = aX + -0x1000000;
            }
        }
    }
    else {
LAB_0042f20f:
        ZOOM_CentreCameraX(aX,bX,cX,orderX);
    }
    ZOOM_CentreCameraY(aY,bY,cY,orderY);
LAB_0042f234:
    if (iZoom < 0x11) {
        invZoom = 0x10000000;
    }
    else {
        invZoom = (int)(0x10000000 / (__int64)(iZoom >> 4));
    }
    invZoom8 = invZoom >> 8;
    minCamX = (0x1200000 - iZoomCentreX >> 8) * invZoom8 + iZoomCentreX;
    minCamY = (0xa00000 - iZoomCentreY >> 8) * invZoom8 + iZoomCentreY;
    /* Keep the camera inside the arena; 0x69 / 0x6a = at its left / right end */
    if ((iCameraX < minCamX) || (iZoomCamMode == RC_CAM_LEFT_END)) {
        iCameraX = minCamX;
    }
    maxCamX = (0x5400000 - iZoomCentreX >> 8) * invZoom8 + iZoomCentreX + -0x1400000;
    if ((maxCamX < iCameraX) || (iZoomCamMode == RC_CAM_RIGHT_END)) {
        iCameraX = maxCamX;
    }
    if (iCameraY < minCamY) {
        iCameraY = minCamY;
    }
    else {
        maxCamY = (0x2800000 - iZoomCentreY >> 8) * invZoom8 + iZoomCentreY + -0xf00000;
        if (maxCamY < iCameraY) {
            iCameraY = maxCamY;
        }
    }
    /* New zoom centre = middle of the screen, average over 16 frames */
    iZoomCentreX = ZOOM_UnscaleX(iCameraX + 0xa00000,invZoom);
    iZoomCentreY = ZOOM_UnscaleY(iCameraY + 0x780000,invZoom);
    offShift = 4;
    do {
        /* Forget the oldest entry of both histories (byte offsets, counted from entry 1) */
        *(uint *)((int)aiZoomCentreYHistory + offShift + 0x3c) = *(uint *)((int)aiZoomCentreXHistory + offShift);
        *(uint *)((int)aiZoomCentreYHistory + offShift - 4) = *(uint *)((int)aiZoomCentreYHistory + offShift);
        offShift += 4;
    } while (offShift < 0x40);
    aiZoomCentreXHistory[0xf] = iZoomCentreX;
    aiZoomCentreYHistory[0xf] = iZoomCentreY;
    offSum = 0;
    iZoomCentreX = 0;
    iZoomCentreY = 0;
    do {
        iZoomCentreX += *(int *)((int)aiZoomCentreXHistory + offSum);
        iZoomCentreY += *(int *)((int)aiZoomCentreYHistory + offSum);
        offSum += 4;
    } while (offSum < 0x40);
    iZoomCentreX = iZoomCentreX >> 4;
    iZoomCentreY = iZoomCentreY >> 4;
    viewLeft = iZoomCentreX + -0xa00000;
    viewTop = iZoomCentreY + -0x780000;
    leftWallX = (0x1600000 - iZoomCentreX >> 8) * invZoom8 + iZoomCentreX;
    rightWallX = (0x5000000 - iZoomCentreX >> 8) * invZoom8 + iZoomCentreX;
    if ((leftWallX < viewLeft) || (iZoomCentreX + 0xa00000 <= leftWallX)) {
        if ((rightWallX < viewLeft) || (iZoomCentreX + 0xa00000 <= rightWallX)) {
            fracX = viewLeft - leftWallX;
            rangeX = (rightWallX - viewLeft) + fracX + -0x1400000 >> 0x10;
            if (rangeX != 0) {
                fracX = fracX / rangeX;
            }
            fracX = fracX >> 8;
            shiftX = fracX * 0x8000 + 0x1600000;
            rightWallX = viewLeft;
        }
        else {
            shiftX = 0x3200000;
        }
        /* Shift, so that the walls and the floor of the arena stay where the tiles are */
        shiftX -= rightWallX;
    }
    else {
        shiftX = 0x1600000 - leftWallX;
    }
    iZoomShiftX = shiftX;
    floorDist = (0x2400000 - iZoomCentreY >> 8) * invZoom8;
    floorY = floorDist + iZoomCentreY;
    if ((floorY < viewTop) || (iZoomCentreY + 0x780000 <= floorY)) {
        fracY = viewTop - ((0xa00000 - iZoomCentreY >> 8) * invZoom8 + iZoomCentreY);
        rangeY = (fracY - viewTop) + floorY + -0xf00000 >> 0x10;
        if (rangeY != 0) {
            fracY = fracY / rangeY;
        }
        fracY = fracY >> 8;
        shiftY = fracY * 0x5000 + 0x1000000;
        baseY = viewTop;
    }
    else {
        shiftY = 0x2400000 - floorDist;
        baseY = iZoomCentreY;
    }
    shiftY -= baseY;
    iZoomShiftY = shiftY;
    iCameraX = viewLeft + shiftX;
    iCameraY = viewTop + shiftY;
    limitX = 0x1000000;
    if ((iCameraX < 0x1000000) || (limitX = 0x2400000, 0x2400000 < iCameraX)) {
        iCameraX = limitX;
    }
    limitY = 0x1000000;
    if ((iCameraY < 0x1000000) || (limitY = 0x1800000, 0x1800000 < iCameraY)) {
        iCameraY = limitY;
    }
    iZoomViewLeft = iCameraX;
    iZoomViewRight = iCameraX + 0x1400000;
    iZoomViewTop = iCameraY;
    iZoomViewBottom = iCameraY + 0xf00000;
}
