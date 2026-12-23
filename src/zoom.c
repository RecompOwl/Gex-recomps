#include "gex.h"

/* 0x42E720
   ZOOM_ApplyToObject backwards: screen x to world x */
int ZOOM_UnscaleX(int x, int invZoom)
{
    int scaled;

    scaled = (x - iZoomCentreX) * 16;
    if ((invZoom & 0xfffffff0) != 0) {
        scaled /= invZoom >> 4;
    }
    return scaled * 0x100 + iZoomCentreX;
}

/* 0x42E750
   Screen y to world y */
int ZOOM_UnscaleY(int y, int invZoom)
{
    int scaled;

    scaled = (y - iZoomCentreY) * 16;
    if ((invZoom & 0xfffffff0) != 0) {
        scaled /= invZoom >> 4;
    }
    return scaled * 0x100 + iZoomCentreY;
}

/* 0x42E780
   Scales an object position and size about the zoom centre (iZoomCentreX/Y) by 1 / iZoom */
void ZOOM_ApplyToObject(GXObject *obj)
{
    int zoom;
    int invZoom;

    zoom = iZoom;
    if (obj->gob_type != OBT_PLAYER) {
        /* Every zoomed object can have its own extra zoom in gob_work2 */
        zoom += obj->gob_work2;
    }
    invZoom = abs(zoom) < 16 ? 0x10000000 : 0x10000000 / (zoom >> 4);
    invZoom >>= 8;
    obj->gob_xScale = (obj->gob_xScale >> 8) * invZoom;
    obj->gob_yScale = (obj->gob_yScale >> 8) * invZoom;
    obj->gob_xpos = ((obj->gob_xpos - iZoomCentreX) >> 8) * invZoom + iZoomCentreX;
    obj->gob_ypos = ((obj->gob_ypos - iZoomCentreY) >> 8) * invZoom + iZoomCentreY;
    obj->gob_last_x = ((obj->gob_last_x - iZoomCentreX) >> 8) * invZoom + iZoomCentreX;
    obj->gob_last_y = ((obj->gob_last_y - iZoomCentreY) >> 8) * invZoom + iZoomCentreY;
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
    GXAniScript *src;

    if (state == 4) {
        bUnusedBossState4 = 1;
    }
    if (iBossLastState != state) {
        boss->gob_scripts[0] = aBossScripts[state];
    }
    src = boss->gob_scripts;
    src->gas_scriptPtr = SCRIPT_RunForObject(boss, src, boss->gob_scripts[0].gas_scriptPtr, 0);
    iBossLastState = state;
    if (src->gas_scriptPtr != NULL) {
        return 0;
    }
    *src = aBossScripts[state];
    return 1;
}

/* 0x42E930
   Camera x centred between the outer two of three x values (order case 1-6). Widescreen: hard-coded 320x240
   screen. */
void ZOOM_CentreCameraX(int a, int b, int c, int order)
{
    switch (order) {
    case 1:
        iCameraX = a - ((a - c + GEX_POS(SCREEN_WIDTH)) >> 1);
        return;
    case 2:
        iCameraX = a - ((a - b + GEX_POS(SCREEN_WIDTH)) >> 1);
        return;
    case 3:
        iCameraX = b - ((b - c + GEX_POS(SCREEN_WIDTH)) >> 1);
        return;
    case 4:
        iCameraX = b - ((b - a + GEX_POS(SCREEN_WIDTH)) >> 1);
        return;
    case 5:
        iCameraX = c - ((c - b + GEX_POS(SCREEN_WIDTH)) >> 1);
        return;
    case 6:
        iCameraX = c - ((c - a + GEX_POS(SCREEN_WIDTH)) >> 1);
    }
}

/* 0x42EA10
   Camera y centred between the outer two of three y values (order case 1-6). Widescreen: hard-coded 320x240
   screen. */
void ZOOM_CentreCameraY(int a, int b, int c, int order)
{
    switch (order) {
    case 1:
        iCameraY = a - ((a - c + GEX_POS(SCREEN_HEIGHT)) >> 1);
        return;
    case 2:
        iCameraY = a - ((a - b + GEX_POS(SCREEN_HEIGHT)) >> 1);
        return;
    case 3:
        iCameraY = b - ((b - c + GEX_POS(SCREEN_HEIGHT)) >> 1);
        return;
    case 4:
        iCameraY = b - ((b - a + GEX_POS(SCREEN_HEIGHT)) >> 1);
        return;
    case 5:
        iCameraY = c - ((c - b + GEX_POS(SCREEN_HEIGHT)) >> 1);
        return;
    case 6:
        iCameraY = c - ((c - a + GEX_POS(SCREEN_HEIGHT)) >> 1);
    }
}

/* Position of an object at the zoom iZoom (inlined in the original). ZOOM_ApplyToObject changes the object, so
   everything it writes is put back */
static __inline void ZOOM_GetPosition(GXObject *obj, int *x, int *y)
{
    int xpos;
    int ypos;
    int xScale;
    int yScale;
    int last_x;
    int last_y;

    xpos = obj->gob_xpos;
    ypos = obj->gob_ypos;
    xScale = obj->gob_xScale;
    yScale = obj->gob_yScale;
    last_x = obj->gob_last_x;
    last_y = obj->gob_last_y;
    ZOOM_ApplyToObject(obj);
    *x = obj->gob_xpos;
    *y = obj->gob_ypos;
    obj->gob_last_x = last_x;
    obj->gob_last_y = last_y;
    obj->gob_xpos = xpos;
    obj->gob_ypos = ypos;
    obj->gob_xScale = xScale;
    obj->gob_yScale = yScale;
}

/* 0x42EAF0
   Zoom camera: zoom so up to three objects fit (spread / 192 horizontally, / 112 vertically, clamped to
   iZoomMin..iZoomMax, averaged over 16 frames), then centres the camera between them. Widescreen: hard-coded
   320x240 screen. */
void ZOOM_FrameTargets(GXObject *a, GXObject *b, GXObject *c)
{
    int aX;
    int aY;
    int bX;
    int bY;
    int cX;
    int cY;
    int orderX;
    int orderY;
    int spanX;
    int spanY;
    int zoomAxis;
    int invZoom;
    int invZoom8;
    int minX;
    int maxX;
    int minY;
    int maxY;
    int leftWallX;
    int rightWallX;
    int topY;
    int floorY;
    int frac;
    int range;
    int i;

    /* Positions of a, b, c at zoom 1.0 */
    iZoom = FIXED(1);
    ZOOM_GetPosition(a, &aX, &aY);
    if (b == NULL) {
        bX = aX;
        bY = aY;
    }
    else {
        ZOOM_GetPosition(b, &bX, &bY);
    }
    if (c == NULL) {
        cX = (aX + bX) >> 1;
        cY = (aY + bY) >> 1;
    }
    else {
        ZOOM_GetPosition(c, &cX, &cY);
    }
    /* Which two of a, b, c are the outer ones, and how far are they apart? */
    if (aX < bX && bX < cX) {
        orderX = 1;
        spanX = cX - aX;
    }
    else if (aX <= cX && cX <= bX) {
        orderX = 2;
        spanX = bX - aX;
    }
    else if (bX <= aX && aX <= cX) {
        orderX = 3;
        spanX = cX - bX;
    }
    else if (bX <= cX && cX <= aX) {
        orderX = 4;
        spanX = aX - bX;
    }
    else if (cX <= aX && aX <= bX) {
        orderX = 5;
        spanX = bX - cX;
    }
    else {
        orderX = 6;
        spanX = aX - cX;
    }
    if (aY <= bY && bY <= cY) {
        orderY = 1;
        spanY = cY - aY;
    }
    else if (aY <= cY && cY <= bY) {
        orderY = 2;
        spanY = bY - aY;
    }
    else if (bY <= aY && aY <= cY) {
        orderY = 3;
        spanY = cY - bY;
    }
    else if (bY <= cY && cY <= aY) {
        orderY = 4;
        spanY = aY - bY;
    }
    else if (cY <= aY && aY <= bY) {
        orderY = 5;
        spanY = bY - cY;
    }
    else {
        orderY = 6;
        spanY = aY - cY;
    }
    /* Zoom so that the outer ones are at most 192 x 112 pixels apart */
    if (spanX / 192 > spanY / 112) {
        zoomAxis = 1;
        iZoom = spanX / 192;
    }
    else {
        zoomAxis = 2;
        iZoom = spanY / 112;
    }
    if (iZoom < FIXED(1)) {
        zoomAxis = 0;
    }
    /* Zoom range of the fight plan */
    if (iZoom > iZoomMax) {
        iZoom = iZoomMax;
    }
    else if (iZoom < iZoomMin) {
        iZoom = iZoomMin;
    }
    /* Average over 16 frames */
    for (i = 0; i < 15; i++) {
        aZoomHistory[i] = aZoomHistory[i + 1];
    }
    aZoomHistory[15] = iZoom;
    iZoom = 0;
    for (i = 0; i < 16; i++) {
        iZoom += aZoomHistory[i];
    }
    iZoom >>= 4;
    /* Positions with the new zoom */
    ZOOM_GetPosition(a, &aX, &aY);
    if (b == NULL) {
        bX = aX;
        bY = aY;
    }
    else {
        ZOOM_GetPosition(b, &bX, &bY);
    }
    if (c == NULL) {
        cX = (aX + bX) >> 1;
        cY = (aY + bY) >> 1;
    }
    else {
        ZOOM_GetPosition(c, &cX, &cY);
    }
    /* On the axis that gave the zoom, Gex (a) stays at least 64 pixels away from the screen edge */
    if (iZoom <= iZoomMin && iZoomMin != iZoomMax) {
        zoomAxis = 0;
    }
    if (zoomAxis == 1) {
        switch (orderX) {
        case 1:
        case 2:
            iCameraX = aX - GEX_POS(64);
            break;
        case 3:
            if (cX - bX <= GEX_POS(192) || aX - bX <= GEX_POS(192)) {
                iCameraX = bX - GEX_POS(64);
            }
            else {
                iCameraX = aX - GEX_POS(256);
            }
            break;
        case 4:
        case 6:
            iCameraX = aX - GEX_POS(256);
            break;
        case 5:
            if (bX - cX <= GEX_POS(192) || aX - cX <= GEX_POS(192)) {
                iCameraX = cX - GEX_POS(64);
            }
            else {
                iCameraX = aX - GEX_POS(256);
            }
        }
        ZOOM_CentreCameraY(aY, bY, cY, orderY);
    }
    else if (zoomAxis == 2) {
        switch (orderY) {
        case 1:
        case 2:
            iCameraY = aY - GEX_POS(64);
            break;
        case 3:
            if (cY - bY <= GEX_POS(112) || aY - bY <= GEX_POS(112)) {
                iCameraY = bY - GEX_POS(64);
            }
            else {
                iCameraY = aY - GEX_POS(176);
            }
            break;
        case 4:
        case 6:
            iCameraY = aY - GEX_POS(176);
            break;
        case 5:
            if (bY - cY <= GEX_POS(112) || aY - cY <= GEX_POS(112)) {
                iCameraY = cY - GEX_POS(64);
            }
            else {
                iCameraY = aY - GEX_POS(176);
            }
        }
        ZOOM_CentreCameraX(aX, bX, cX, orderX);
    }
    else {
        ZOOM_CentreCameraX(aX, bX, cX, orderX);
        ZOOM_CentreCameraY(aY, bY, cY, orderY);
    }
    if (iZoom <= 16) {
        invZoom = 0x10000000;
    }
    else {
        invZoom = 0x10000000 / (iZoom >> 4);
    }
    invZoom8 = invZoom >> 8;
    /* Keep the camera inside the arena; it is told to be at the left or right end in some parts of the fight */
    minX = ((GEX_POS(288) - iZoomCentreX) >> 8) * invZoom8 + iZoomCentreX;
    maxX = ((GEX_POS(1344) - iZoomCentreX) >> 8) * invZoom8 + iZoomCentreX - GEX_POS(SCREEN_WIDTH);
    minY = ((GEX_POS(160) - iZoomCentreY) >> 8) * invZoom8 + iZoomCentreY;
    maxY = ((GEX_POS(640) - iZoomCentreY) >> 8) * invZoom8 + iZoomCentreY - GEX_POS(SCREEN_HEIGHT);
    if (iCameraX < minX || iZoomCamMode == RC_CAM_LEFT_END) {
        iCameraX = minX;
    }
    if (iCameraX > maxX || iZoomCamMode == RC_CAM_RIGHT_END) {
        iCameraX = maxX;
    }
    if (iCameraY < minY) {
        iCameraY = minY;
    }
    else if (iCameraY > maxY) {
        iCameraY = maxY;
    }
    /* New zoom centre = middle of the screen, average over 16 frames */
    iZoomCentreX = ZOOM_UnscaleX(iCameraX + GEX_POS(160), invZoom);
    iZoomCentreY = ZOOM_UnscaleY(iCameraY + GEX_POS(120), invZoom);
    for (i = 0; i < 15; i++) {
        aiZoomCentreXHistory[i] = aiZoomCentreXHistory[i + 1];
        aiZoomCentreYHistory[i] = aiZoomCentreYHistory[i + 1];
    }
    aiZoomCentreXHistory[15] = iZoomCentreX;
    aiZoomCentreYHistory[15] = iZoomCentreY;
    iZoomCentreX = 0;
    iZoomCentreY = 0;
    for (i = 0; i < 16; i++) {
        iZoomCentreX += aiZoomCentreXHistory[i];
        iZoomCentreY += aiZoomCentreYHistory[i];
    }
    iZoomCentreX >>= 4;
    iZoomCentreY >>= 4;
    iCameraX = iZoomCentreX - GEX_POS(160);
    iCameraY = iZoomCentreY - GEX_POS(120);
    /* Shift, so that the walls and the floor of the arena stay where the tiles are */
    leftWallX = ((GEX_POS(352) - iZoomCentreX) >> 8) * invZoom8 + iZoomCentreX;
    rightWallX = ((GEX_POS(1280) - iZoomCentreX) >> 8) * invZoom8 + iZoomCentreX;
    if (leftWallX >= iCameraX && leftWallX < iCameraX + GEX_POS(SCREEN_WIDTH)) {
        iZoomShiftX = GEX_POS(352) - leftWallX;
    }
    else if (rightWallX >= iCameraX && rightWallX < iCameraX + GEX_POS(SCREEN_WIDTH)) {
        iZoomShiftX = GEX_POS(800) - rightWallX;
    }
    else {
        /* Between the walls */
        frac = iCameraX - leftWallX;
        range = GEX_POS_PIXEL(rightWallX - iCameraX + frac - GEX_POS(SCREEN_WIDTH));
        if (range != 0) {
            frac /= range;
        }
        iZoomShiftX = (frac >> 8) * 0x8000 + 0x1600000 - iCameraX;
    }
    topY = ((GEX_POS(160) - iZoomCentreY) >> 8) * invZoom8 + iZoomCentreY;
    floorY = ((GEX_POS(576) - iZoomCentreY) >> 8) * invZoom8 + iZoomCentreY;
    if (floorY >= iCameraY && floorY < iCameraY + GEX_POS(SCREEN_HEIGHT)) {
        iZoomShiftY = GEX_POS(576) - floorY;
    }
    else {
        frac = iCameraY - topY;
        range = GEX_POS_PIXEL(floorY - iCameraY + frac - GEX_POS(SCREEN_HEIGHT));
        if (range != 0) {
            frac /= range;
        }
        iZoomShiftY = (frac >> 8) * 0x5000 + 0x1000000 - iCameraY;
    }
    iCameraX += iZoomShiftX;
    iCameraY += iZoomShiftY;
    if (iCameraX < GEX_POS(256)) {
        iCameraX = GEX_POS(256);
    }
    else if (iCameraX > GEX_POS(576)) {
        iCameraX = GEX_POS(576);
    }
    if (iCameraY < GEX_POS(256)) {
        iCameraY = GEX_POS(256);
    }
    else if (iCameraY > GEX_POS(384)) {
        iCameraY = GEX_POS(384);
    }
    iZoomViewLeft = iCameraX;
    iZoomViewRight = iCameraX + GEX_POS(SCREEN_WIDTH);
    iZoomViewTop = iCameraY;
    iZoomViewBottom = iCameraY + GEX_POS(SCREEN_HEIGHT);
}
