#include "gex.h"

/* 0x42E720
   ZOOM_ApplyToObject backwards: screen x to world x */
int ZOOM_UnscaleX(int x, int invZoom)
{
    int scaled;

    scaled = (x - iZoomCentreX) * 16;
    if (invZoom >> 4 != 0) {
        scaled /= invZoom >> 4;
    }
    return scaled * 256 + iZoomCentreX;
}

/* 0x42E750
   Screen y to world y */
int ZOOM_UnscaleY(int y, int invZoom)
{
    int scaled;

    scaled = (y - iZoomCentreY) * 16;
    if (invZoom >> 4 != 0) {
        scaled /= invZoom >> 4;
    }
    return scaled * 256 + iZoomCentreY;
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
    invZoom = abs(zoom) < 16 ? FIXED_INVERSE_MAX : FIXED_INVERSE(zoom);
    obj->gob_xScale = FIXED_MUL(obj->gob_xScale, invZoom);
    obj->gob_yScale = FIXED_MUL(obj->gob_yScale, invZoom);
    obj->gob_xpos = ZOOM_SCALE(obj->gob_xpos, iZoomCentreX, invZoom);
    obj->gob_ypos = ZOOM_SCALE(obj->gob_ypos, iZoomCentreY, invZoom);
    obj->gob_last_x = ZOOM_SCALE(obj->gob_last_x, iZoomCentreX, invZoom);
    obj->gob_last_y = ZOOM_SCALE(obj->gob_last_y, iZoomCentreY, invZoom);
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
    GXAniScript *script;

    if (state == 4) {
        bUnusedBossState4 = 1;
    }
    script = &boss->gob_scripts[0];
    if (iBossLastState != state) {
        *script = aBossScripts[state];
    }
    script->gas_scriptPtr = SCRIPT_RunForObject(boss, script, script->gas_scriptPtr, SEV_NONE);
    iBossLastState = state;
    if (script->gas_scriptPtr != NULL) {
        return 0;
    }
    *script = aBossScripts[state];
    return 1;
}

/* Zoom of three positions: the camera between them. order: E_ZOOMORDER */
static void ZOOM_CentreCamera(int *pCamera, int a, int b, int c, int order, int screenSize)
{
    int first;
    int last;

    switch (order) {
    case ZO_ABC:
        first = a;
        last = c;
        break;
    case ZO_ACB:
        first = a;
        last = b;
        break;
    case ZO_BAC:
        first = b;
        last = c;
        break;
    case ZO_BCA:
        first = b;
        last = a;
        break;
    case ZO_CAB:
        first = c;
        last = b;
        break;
    case ZO_CBA:
        first = c;
        last = a;
        break;
    default:
        return;
    }
    *pCamera = first - ((first - last + screenSize) >> 1);
}

/* 0x42E930
   Camera x centred between the outer two of three x values */
void ZOOM_CentreCameraX(int a, int b, int c, int order)
{
    ZOOM_CentreCamera(&iCameraX, a, b, c, order, GEX_POS(SCREEN_WIDTH));
}

/* 0x42EA10
   Camera y centred between the outer two of three y values */
void ZOOM_CentreCameraY(int a, int b, int c, int order)
{
    ZOOM_CentreCamera(&iCameraY, a, b, c, order, GEX_POS(SCREEN_HEIGHT));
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

/* Positions of the three targets on one axis: their order (E_ZOOMORDER) and the distance of the outer ones. In the first
   test the original compares x with < and y with <= */
static int ZOOM_GetOrder(int a, int b, int c, bool bStrict, int *span)
{
    if (bStrict ? a < b && b < c : a <= b && b <= c) {
        *span = c - a;
        return ZO_ABC;
    }
    if (a <= c && c <= b) {
        *span = b - a;
        return ZO_ACB;
    }
    if (b <= a && a <= c) {
        *span = c - b;
        return ZO_BAC;
    }
    if (b <= c && c <= a) {
        *span = a - b;
        return ZO_BCA;
    }
    if (c <= a && a <= b) {
        *span = b - c;
        return ZO_CAB;
    }
    *span = a - c;
    return ZO_CBA;
}

/* Camera position that keeps the target a (Gex) ZOOM_MARGIN pixels away from the edge of the screen */
static int ZOOM_KeepInView(int a, int b, int c, int order, int screenSize)
{
    int inner;

    inner = screenSize - 2 * GEX_POS(ZOOM_MARGIN);
    switch (order) {
    case ZO_ABC:
    case ZO_ACB:
        return a - GEX_POS(ZOOM_MARGIN);
    case ZO_BAC:
        if (c - b <= inner || a - b <= inner) {
            return b - GEX_POS(ZOOM_MARGIN);
        }
        break;
    case ZO_CAB:
        if (b - c <= inner || a - c <= inner) {
            return c - GEX_POS(ZOOM_MARGIN);
        }
    }
    return a - (screenSize - GEX_POS(ZOOM_MARGIN));
}

/* Positions of up to three targets at the zoom iZoom. A missing one gets a place that changes nothing */
static void ZOOM_GetTargets(GXObject *a, GXObject *b, GXObject *c, IntPoint *pos)
{
    ZOOM_GetPosition(a, &pos[0].x, &pos[0].y);
    if (b == NULL) {
        pos[1] = pos[0];
    }
    else {
        ZOOM_GetPosition(b, &pos[1].x, &pos[1].y);
    }
    if (c == NULL) {
        pos[2].x = (pos[0].x + pos[1].x) >> 1;
        pos[2].y = (pos[0].y + pos[1].y) >> 1;
    }
    else {
        ZOOM_GetPosition(c, &pos[2].x, &pos[2].y);
    }
}

/* Adds a value to its history and returns the average of the last 16 ticks */
static int ZOOM_Smooth(int *history, int value)
{
    int sum;
    int i;

    for (i = 0; i < NUM_ZOOM_HISTORY - 1; i++) {
        history[i] = history[i + 1];
    }
    history[NUM_ZOOM_HISTORY - 1] = value;
    sum = 0;
    for (i = 0; i < NUM_ZOOM_HISTORY; i++) {
        sum += history[i];
    }
    return sum >> 4;
}

/* The tiles of the arena are not zoomed. Shift of all objects on one axis, so that they stand on the tiles: exact when the
   wall at the start or at the end is on the screen, in between the camera goes from tileStart to tileEnd */
static int ZOOM_GetShift(int camera, int screenSize, int start, int end, int tileStart, int tileEnd)
{
    int way;
    int range;

    way = camera - start;
    range = GEX_POS_PIXEL(end - camera + way - screenSize);
    if (range != 0) {
        way /= range;
    }
    return FIXED_MUL(way, tileEnd - tileStart - screenSize) + tileStart - camera;
}

/* 0x42EAF0
   Zoom camera: zoom so that up to three objects fit on the screen (between iZoomMin and iZoomMax, average of 16
   ticks), then puts the camera between them. a is the one that must stay visible */
void ZOOM_FrameTargets(GXObject *a, GXObject *b, GXObject *c)
{
    IntPoint pos[3];
    int orderX;
    int orderY;
    int spanX;
    int spanY;
    int zoomX;
    int zoomY;
    int zoomAxis;
    int invZoom;
    int minX;
    int maxX;
    int minY;
    int maxY;
    int leftWallX;
    int rightWallX;
    int topY;
    int floorY;

    iZoom = FIXED(1);
    ZOOM_GetTargets(a, b, c, pos);
    orderX = ZOOM_GetOrder(pos[0].x, pos[1].x, pos[2].x, true, &spanX);
    orderY = ZOOM_GetOrder(pos[0].y, pos[1].y, pos[2].y, false, &spanY);
    zoomX = spanX / (SCREEN_WIDTH - 2 * ZOOM_MARGIN);
    zoomY = spanY / (SCREEN_HEIGHT - 2 * ZOOM_MARGIN);
    if (zoomX > zoomY) {
        zoomAxis = ZOOM_AXIS_X;
        iZoom = zoomX;
    }
    else {
        zoomAxis = ZOOM_AXIS_Y;
        iZoom = zoomY;
    }
    if (iZoom < FIXED(1)) {
        zoomAxis = ZOOM_AXIS_NONE;
    }
    /* Zoom range of the fight plan */
    if (iZoom > iZoomMax) {
        iZoom = iZoomMax;
    }
    else if (iZoom < iZoomMin) {
        iZoom = iZoomMin;
    }
    iZoom = ZOOM_Smooth(aZoomHistory, iZoom);

    /* Again with the new zoom; the order stays */
    ZOOM_GetTargets(a, b, c, pos);
    if (iZoom <= iZoomMin && iZoomMin != iZoomMax) {
        zoomAxis = ZOOM_AXIS_NONE;
    }
    if (zoomAxis == ZOOM_AXIS_X) {
        iCameraX = ZOOM_KeepInView(pos[0].x, pos[1].x, pos[2].x, orderX, GEX_POS(SCREEN_WIDTH));
    }
    else {
        ZOOM_CentreCameraX(pos[0].x, pos[1].x, pos[2].x, orderX);
    }
    if (zoomAxis == ZOOM_AXIS_Y) {
        iCameraY = ZOOM_KeepInView(pos[0].y, pos[1].y, pos[2].y, orderY, GEX_POS(SCREEN_HEIGHT));
    }
    else {
        ZOOM_CentreCameraY(pos[0].y, pos[1].y, pos[2].y, orderY);
    }

    /* Keep the camera inside the arena; it is told to be at the left or right end in some parts of the fight */
    invZoom = ZOOM_GetInverse();
    minX = ZOOM_SCALE(GEX_POS(288), iZoomCentreX, invZoom);
    maxX = ZOOM_SCALE(GEX_POS(1344), iZoomCentreX, invZoom) - GEX_POS(SCREEN_WIDTH);
    minY = ZOOM_SCALE(GEX_POS(160), iZoomCentreY, invZoom);
    maxY = ZOOM_SCALE(GEX_POS(640), iZoomCentreY, invZoom) - GEX_POS(SCREEN_HEIGHT);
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

    /* The new zoom centre is the middle of the screen */
    iZoomCentreX = ZOOM_UnscaleX(iCameraX + SCREEN_MIDDLE_X, invZoom);
    iZoomCentreY = ZOOM_UnscaleY(iCameraY + SCREEN_MIDDLE_Y, invZoom);
    iZoomCentreX = ZOOM_Smooth(aiZoomCentreXHistory, iZoomCentreX);
    iZoomCentreY = ZOOM_Smooth(aiZoomCentreYHistory, iZoomCentreY);
    iCameraX = iZoomCentreX - SCREEN_MIDDLE_X;
    iCameraY = iZoomCentreY - SCREEN_MIDDLE_Y;

    /* Shift the objects onto the tiles */
    leftWallX = ZOOM_SCALE(GEX_POS(REZ_ARENA_LEFT), iZoomCentreX, invZoom);
    rightWallX = ZOOM_SCALE(GEX_POS(REZ_ARENA_RIGHT), iZoomCentreX, invZoom);
    if (leftWallX >= iCameraX && leftWallX < iCameraX + GEX_POS(SCREEN_WIDTH)) {
        iZoomShiftX = GEX_POS(REZ_TILES_LEFT) - leftWallX;
    }
    else if (rightWallX >= iCameraX && rightWallX < iCameraX + GEX_POS(SCREEN_WIDTH)) {
        iZoomShiftX = GEX_POS(REZ_TILES_RIGHT) - rightWallX;
    }
    else {
        iZoomShiftX = ZOOM_GetShift(iCameraX, GEX_POS(SCREEN_WIDTH), leftWallX, rightWallX, GEX_POS(REZ_TILES_LEFT),
                                    GEX_POS(REZ_TILES_RIGHT));
    }
    topY = ZOOM_SCALE(GEX_POS(REZ_ARENA_TOP), iZoomCentreY, invZoom);
    floorY = ZOOM_SCALE(GEX_POS(REZ_ARENA_FLOOR), iZoomCentreY, invZoom);
    if (floorY >= iCameraY && floorY < iCameraY + GEX_POS(SCREEN_HEIGHT)) {
        iZoomShiftY = GEX_POS(REZ_TILES_FLOOR) - floorY;
    }
    else {
        iZoomShiftY = ZOOM_GetShift(iCameraY, GEX_POS(SCREEN_HEIGHT), topY, floorY, GEX_POS(REZ_TILES_TOP),
                                    GEX_POS(REZ_TILES_FLOOR));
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
