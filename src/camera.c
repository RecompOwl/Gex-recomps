#include "gex.h"

static void CAM_SetWindow(int *window, int start, int end)
{
    window[0] = start;
    window[1] = end;
}

/* 0x40FE00
   Object type 206 init: camera barrier. Saves the object offset from the camera and snaps the camera once
   (CAM_ApplyStop with snap) */
void CamStopInit(CamStop *obj)
{
    obj->cst_screenX = obj->gob_xpos - iCameraX;
    obj->cst_screenY = obj->gob_ypos - iCameraY;
    obj->cst_cameraX = iCameraX;
    obj->cst_cameraY = iCameraY;
    if (iCurrentLevel == LV_BONUS_CARTOON && obj->cst_side == 0) {
        obj->gob_xpos += GEX_POS(1);
    }
    GOB_SetObjectDisplayPriority((GXObject *)obj, 9);
    CAM_ApplyStop(obj, 0x1400000, 1);
}

/* 0x40FE80
   Camera barrier. cst_side: 0 left edge, 1 right edge, 2 top, 3 bottom. When the object is on the screen at
   that edge and the camera moves past it, the camera is held so that the object stays at the edge. snap = at
   once. Saves the result in cst_screenX/Y and cst_cameraX/Y. Widescreen: hard-coded 320x240 screen */
void CAM_ApplyStop(CamStop *obj, int unused, int snap)
{
    int relX;
    int relY;
    int prevRelX;
    int prevRelY;
    bool bCorner;

    relX = obj->gob_xpos - iCameraX;
    relY = obj->gob_ypos - iCameraY;
    prevRelX = obj->gob_xpos - iPrevCameraX;
    prevRelY = obj->gob_ypos - iPrevCameraY;
    switch (obj->cst_side) {
    case 0:
        /* Object holds the left screen edge (camera may not scroll left past it). Within 20 pixels of a corner it
           holds when it is up to 20 pixels inside, elsewhere only when it was outside in the last tick */
        bCorner = relY < GEX_POS(20) || relY > GEX_POS(220);
        if (relY >= 0 && relY < GEX_POS(SCREEN_HEIGHT) && relX >= 0 &&
            (snap != 0 ? relX < GEX_POS(SCREEN_WIDTH)
                       : iCameraDeltaX < 0 && (bCorner ? relX < GEX_POS(20) : prevRelX <= 0))) {
            relX = prevRelX;
            iCameraX = obj->gob_xpos;
        }
        break;
    case 1:
        /* Right edge, camera x = object x - 320 */
        bCorner = relY < GEX_POS(20) || relY > GEX_POS(220);
        if (relY >= 0 && relY < GEX_POS(SCREEN_HEIGHT) && relX <= GEX_POS(SCREEN_WIDTH) &&
            (snap != 0 ? relX >= 0
                       : iCameraDeltaX > 0 && (bCorner ? relX > GEX_POS(300) : prevRelX >= GEX_POS(SCREEN_WIDTH)))) {
            relX = prevRelX;
            iCameraX = obj->gob_xpos - GEX_POS(SCREEN_WIDTH);
        }
        break;
    case 2:
        /* Top edge */
        bCorner = relX < GEX_POS(20) || relX > GEX_POS(300);
        if (relX >= 0 && relX < GEX_POS(SCREEN_WIDTH) && relY >= 0 &&
            (snap != 0 ? relY < GEX_POS(SCREEN_HEIGHT)
                       : iCameraDeltaY < 0 && (bCorner ? relY < GEX_POS(20) : prevRelY <= 0))) {
            relY = prevRelY;
            iCameraY = obj->gob_ypos;
        }
        break;
    case 3:
        /* Bottom edge, camera y = object y - 240 */
        bCorner = relX < GEX_POS(20) || relX > GEX_POS(300);
        if (relX >= 0 && relX < GEX_POS(SCREEN_WIDTH) && relY <= GEX_POS(SCREEN_HEIGHT) &&
            (snap != 0 ? relY >= 0
                       : iCameraDeltaY > 0 && (bCorner ? relY > GEX_POS(220) : prevRelY >= GEX_POS(SCREEN_HEIGHT)))) {
            relY = prevRelY;
            iCameraY = obj->gob_ypos - GEX_POS(SCREEN_HEIGHT);
        }
    }
    obj->cst_screenX = relX;
    obj->cst_screenY = relY;
    obj->cst_cameraX = iCameraX;
    obj->cst_cameraY = iCameraY;
}

/* 0x4101D0
   Object type 206 doit: CAM_ApplyStop while the object is active */
void CamStopDoit(GXObject *obj)
{
    if (OBI_CheckRemoveObject(obj) == 0) {
        CAM_ApplyStop((CamStop *)obj, 0x500000, 0);
    }
}

/* 0x410200
   Type 239 doit: while on the screen, sets the speed of the autoscroll camera */
void AutoscrollTriggerDoit(AutoscrollTrigger *obj)
{
    int screenX;
    int screenY;

    screenX = obj->gob_xpos - iCameraX;
    screenY = obj->gob_ypos - iCameraY;
    if (screenX >= 0 && screenX < GEX_POS(SCREEN_WIDTH) && screenY >= 0 && screenY < GEX_POS(SCREEN_HEIGHT)) {
        iAutoscrollSpeedX = obj->asc_speedX;
        iAutoscrollSpeedY = obj->asc_speedY;
    }
}

/* 0x410250
   Takes back the shake: camera = position without shake */
int CAM_ApplyBufferedPosition(void)
{
    iCameraX = iBufferedCameraX;
    iCameraY = iBufferedCameraY;
    iCameraShakeX = 0;
    iCameraShakeY = 0;
    return 0;
}

/* Writes value into a history of nEntries (a power of 2) values and keeps their sum */
static void CAM_AddToHistory(int *history, int nEntries, int *index, int *sum, int value)
{
    *sum += value - history[*index];
    history[*index] = value;
    *index = (*index + 1) & (nEntries - 1);
}

/* Speed limit for y: average of the last 32 ticks, so the camera starts softly */
static int CAM_SmoothYSpeed(int speed)
{
    CAM_AddToHistory(aCamYSpeedHistory, 32, &iCamYSpeedIndex, &iCamYSpeedSum, speed);
    return iCamYSpeedSum >> 5;
}

/* Changes to a moving window, which starts again at its default place */
static void CAM_TakeMovingWindow(int *window, int *moving, int *defaults)
{
    CAM_SetWindow(window, moving[0], moving[1]);
    CAM_SetWindow(moving, defaults[0], defaults[1]);
}

/* Window and target on the screen for x. Returns the largest step of the camera */
static int CAM_FollowPlayerX(int screenX, int playerDx)
{
    int lookDir;
    int maxStep;
    bool bLooksLeft;
    bool bLooksRight;

    maxStep = iCamMaxXSpeed + abs(playerDx);
    if (iCamMode == CAM_GROUND || iCamMode == CAM_DUCK) {
        bLooksLeft = true;
        bLooksRight = true;
        if (iCamPlayerState != PS_RunTurnStop) {
            /* 6 = Gex looks left, 10 = right */
            lookDir = CAM_GetPlayerDirection();
            if (lookDir == 6) {
                bLooksRight = false;
            }
            if (lookDir == 10) {
                bLooksLeft = false;
            }
        }
        /* Movement of the last 8 ticks; more than 13 pixels to one side moves the window */
        if (playerDx != 0) {
            CAM_AddToHistory(aCamPlayerDxHistory, 8, &iCamPlayerDxIndex, &iCamPlayerDxSum, playerDx);
        }
        if (playerDx > 0) {
            if (iCamPlayerDxSum > GEX_POS(13)) {
                if (bLooksRight) {
                    CAM_SetWindow(aCamWindowX, aCamWindowXMovingRight[0], aCamWindowXMovingRight[1]);
                }
                else {
                    /* Walks right but looks left: keep him near the middle */
                    CAM_SetWindow(aCamWindowX, GEX_POS(152), GEX_POS(160));
                }
            }
            CAM_SetWindow(aCamWindowXMovingRight, aCamWindowXRightDefault[0], aCamWindowXRightDefault[1]);
        }
        else if (playerDx < 0) {
            if (iCamPlayerDxSum < GEX_POS(-13)) {
                if (bLooksLeft) {
                    CAM_SetWindow(aCamWindowX, aCamWindowXMovingLeft[0], aCamWindowXMovingLeft[1]);
                }
                else {
                    CAM_SetWindow(aCamWindowX, GEX_POS(160), GEX_POS(168));
                }
            }
            CAM_SetWindow(aCamWindowXMovingLeft, aCamWindowXLeftDefault[0], aCamWindowXLeftDefault[1]);
        }
    }
    else if (playerDx < 0 && screenX < aCamWindowX[0]) {
        if (iCamPlayerState == PS_RunTurn) {
            CAM_TakeMovingWindow(aCamWindowX, aCamWindowXMovingRight, aCamWindowXRightDefault);
        }
        else {
            CAM_TakeMovingWindow(aCamWindowX, aCamWindowXMovingLeft, aCamWindowXLeftDefault);
        }
    }
    else if (playerDx > 0 && screenX > aCamWindowX[1]) {
        if (iCamPlayerState == PS_RunTurn) {
            CAM_TakeMovingWindow(aCamWindowX, aCamWindowXMovingLeft, aCamWindowXLeftDefault);
        }
        else {
            CAM_TakeMovingWindow(aCamWindowX, aCamWindowXMovingRight, aCamWindowXRightDefault);
        }
    }
    iCamTargetX = screenX;
    if (iCamMode == CAM_AIR) {
        /* In the air: to the middle, when he flies away from it */
        if (playerDx < 0 && screenX < GEX_POS(160)) {
            CAM_TakeMovingWindow(aCamWindowX, aCamWindowXMovingLeft, aCamWindowXLeftDefault);
        }
        else if (playerDx > 0 && screenX > GEX_POS(160)) {
            CAM_TakeMovingWindow(aCamWindowX, aCamWindowXMovingRight, aCamWindowXRightDefault);
        }
        else {
            return 0;
        }
        iCamTargetX = GEX_POS(160);
        return maxStep + GEX_POS(4);
    }
    if (screenX < aCamWindowX[0]) {
        maxStep += GEX_POS(4);
        iCamTargetX = aCamWindowX[0];
    }
    else if (screenX > aCamWindowX[1]) {
        maxStep += GEX_POS(4);
        iCamTargetX = aCamWindowX[1];
    }
    /* Average speed of the last 32 ticks, so the camera starts softly */
    CAM_AddToHistory(aCamXSpeedHistory, 32, &iCamXSpeedIndex, &iCamXSpeedSum, maxStep);
    return iCamXSpeedSum >> 5;
}

/* The same for y */
static int CAM_FollowPlayerY(int screenY, int playerDy)
{
    int maxStep;

    maxStep = iCamMaxYSpeed + abs(playerDy);
    if (pCamPlayerPlatform != NULL && (iCamMode == CAM_GROUND || iCamMode == CAM_DUCK)) {
        /* On a platform: looks ahead in its direction */
        CAM_AddToHistory(aCamPlayerDyHistory, 2, &iCamPlayerDyIndex, &iCamPlayerDySum, playerDy);
        if (playerDy < 0 && screenY < aCamWindowY[0]) {
            CAM_TakeMovingWindow(aCamWindowY, aCamWindowYMovingUp, aCamWindowYDefault);
            aCamWindowY[0] = GEX_POS(100);
        }
        else if (playerDy > 0 && screenY > aCamWindowY[1]) {
            CAM_TakeMovingWindow(aCamWindowY, aCamWindowYMovingDown, aCamWindowYDefault);
            aCamWindowY[0] = GEX_POS(100);
        }
        if (iCamPlayerDySum > GEX_POS(3)) {
            iCamYState = 2;
            iCamTargetY = aCamWindowY[0];
        }
        else if (iCamPlayerDySum < GEX_POS(-3)) {
            iCamYState = 2;
            iCamTargetY = aCamWindowY[1];
        }
        else if (playerDy < 0 && screenY < aCamWindowY[0]) {
            iCamTargetY = aCamWindowY[0];
        }
        else if (playerDy > 0 && screenY > aCamWindowY[1]) {
            iCamTargetY = aCamWindowY[1];
        }
        else {
            iCamTargetY = screenY;
        }
        return CAM_SmoothYSpeed(maxStep);
    }
    CAM_AddToHistory(aCamPlayerDyHistory, 2, &iCamPlayerDyIndex, &iCamPlayerDySum, 0);
    if (iCamPlayerState == PS_Slide45) {
        iCamTargetY = GEX_POS(150);
        return maxStep;
    }
    if (screenY < aCamWindowY[0]) {
        iCamTargetY = aCamWindowYMovingUp[0];
        CAM_TakeMovingWindow(aCamWindowY, aCamWindowYMovingUp, aCamWindowYDefault);
        return CAM_SmoothYSpeed(maxStep);
    }
    if (screenY > aCamWindowY[1]) {
        iCamTargetY = aCamWindowYMovingDown[1];
        CAM_TakeMovingWindow(aCamWindowY, aCamWindowYMovingDown, aCamWindowYDefault);
        return iCamMode == CAM_AIR ? maxStep : CAM_SmoothYSpeed(maxStep);
    }
    iCamTargetY = screenY;
    return iCamMaxYSpeed;
}

static int CAM_LimitStep(int distance, int maxStep)
{
    if (abs(distance) > maxStep) {
        return distance > 0 ? maxStep : -maxStep;
    }
    return distance;
}

/* 0x410280
   Moves the camera after Gex. Gex may move freely in a window on the screen (aCamWindowX and the y window);
   the window depends on where he looks, on the camera mode and on up/down */
void CAM_FollowPlayer(void)
{
    int playerDx;
    int playerDy;
    int screenX;
    int screenY;
    int targetX;
    int targetY;
    int maxStepX;
    int maxStepY;

    if (pPlayer == NULL || bCameraFollowEnabled == 0) {
        return;
    }
    iPrevCameraX = iCameraX;
    iPrevCameraY = iCameraY;
    screenX = pPlayer->gob_xpos - iCameraX + iCamPlayerXOffset;
    screenY = pPlayer->gob_ypos - iCameraY + iCamPlayerYOffset;
    /* How far Gex moved since the last tick */
    playerDx = iCamPlayerState == PS_Push ? 0 : pPlayer->gob_xpos - iPreservedPlayerX;
    playerDy = pPlayer->gob_ypos - iPreservedPlayerY;
    iPreservedPlayerX = pPlayer->gob_xpos;
    iPreservedPlayerY = pPlayer->gob_ypos;
    maxStepX = CAM_FollowPlayerX(screenX, playerDx);
    maxStepY = CAM_FollowPlayerY(screenY, playerDy);
    if (iCamTargetY == screenY && iCamYState == 1) {
        iCamYState = 2;
    }
    targetX = iCamTargetX;
    targetY = iCamTargetY;
    if (iCamMode == CAM_TUBE) {
        /* In a tube: keep Gex in the middle of the screen */
        targetX = GEX_POS(160);
        targetY = GEX_POS(120);
        maxStepX = GEX_POS(20);
        maxStepY = GEX_POS(20);
    }
    /* Go to the target, but not faster than the limit. Autoscroll: 0 = off, 0x7fffffff = stands still */
    if (iAutoscrollSpeedX == 0) {
        iCameraX += CAM_LimitStep(screenX - targetX, maxStepX);
    }
    else if (iAutoscrollSpeedX != 0x7fffffff) {
        iCameraX += iAutoscrollSpeedX;
    }
    if (iAutoscrollSpeedY == 0) {
        iCameraY += CAM_LimitStep(screenY - targetY, maxStepY);
    }
    else if (iAutoscrollSpeedY != 0x7fffffff) {
        iCameraY += iAutoscrollSpeedY;
    }
    /* Stay inside the map (320 x 240 view) */
    iCameraX = max(iCameraX, 0);
    iCameraY = max(iCameraY, 0);
    if (iCameraX >= pLevData->lvl_map->rmp_width - GEX_POS(SCREEN_WIDTH)) {
        iCameraX = pLevData->lvl_map->rmp_width - GEX_POS(321);
    }
    if (iCameraY >= pLevData->lvl_map->rmp_height - GEX_POS(SCREEN_HEIGHT)) {
        iCameraY = pLevData->lvl_map->rmp_height - GEX_POS(241);
    }
    iCameraDeltaX = iCameraX - iPrevCameraX;
    iCameraDeltaY = iCameraY - iPrevCameraY;
}

/* 0x410C60
   Adds the shake and keeps the camera inside the map (320x240 view). The position without shake is kept in
   iBufferedCameraX/Y */
void CAM_Clamp(void)
{
    int mapHeight;
    int mapWidth;

    iBufferedCameraX = iCameraX;
    /* The shake is taken away again from the buffered position */
    iCameraX += iCameraShakeX;
    iBufferedCameraY = iCameraY;
    iCameraY += iCameraShakeY;
    if (iCameraX < 0) {
        iCameraX = 0;
    }
    if (iCameraY < 0) {
        iCameraY = 0;
    }
    /* Right and lower edge: 320 x 240 view, fixed */
    mapWidth = pLevData->lvl_map->rmp_width;
    if (mapWidth - GEX_POS(SCREEN_WIDTH) <= iCameraX) {
        iCameraX = mapWidth - GEX_POS(321);
    }
    mapHeight = pLevData->lvl_map->rmp_height;
    if (mapHeight - GEX_POS(SCREEN_HEIGHT) <= iCameraY) {
        iCameraY = mapHeight - GEX_POS(241);
    }
}

/* 0x410D10
   Side crawl camera window from flags: 0x1000 / 0x100 low or middle y window, 0x10 / 1 x window */
void CAM_SetSideCrawlWindow(uint flags)
{
    if ((flags & 0x1000) != 0) {
        aCamWindowY[0] = GEX_POS(180);
        aCamWindowY[1] = GEX_POS(190);
        aCamWindowYDefault[0] = GEX_POS(180);
        aCamWindowYDefault[1] = GEX_POS(190);
    }
    if ((flags & 0x100) != 0) {
        aCamWindowY[0] = GEX_POS(160);
        aCamWindowY[1] = GEX_POS(180);
        aCamWindowYDefault[0] = GEX_POS(160);
        aCamWindowYDefault[1] = GEX_POS(180);
    }
    if ((flags & 0x10) != 0) {
        aCamWindowX[0] = GEX_POS(160);
        aCamWindowX[1] = GEX_POS(170);
        aCamWindowXLeftDefault[0] = GEX_POS(160);
        aCamWindowXLeftDefault[1] = GEX_POS(170);
        aCamWindowXRightDefault[0] = GEX_POS(160);
        aCamWindowXRightDefault[1] = GEX_POS(170);
    }
    if ((flags & 1) != 0) {
        aCamWindowX[0] = GEX_POS(150);
        aCamWindowX[1] = GEX_POS(160);
        aCamWindowXLeftDefault[0] = GEX_POS(150);
        aCamWindowXLeftDefault[1] = GEX_POS(160);
        aCamWindowXRightDefault[0] = GEX_POS(150);
        aCamWindowXRightDefault[1] = GEX_POS(160);
    }
}

/* 0x410DC0
   PlayerDoit: sets the camera speeds, offsets, mode and windows for the current player state */
void CAM_SetupForPlayerState(GXPlayer *player)
{
    int state;
    int orient;

    state = player->gob_state;
    iCamMaxXSpeed = aiPlayerStateCamXSpeed[state];
    iCamMaxYSpeed = aiPlayerStateCamYSpeed[state];
    if (bSpeedPowerUp != 0 && (auPlayerStateFlags[state] & PSF_SPEED_TWICE) != 0) {
        iCamMaxXSpeed += aiPlayerStateCamYSpeed[state];
        iCamMaxYSpeed += aiPlayerStateCamXSpeed[state];
    }
    iCamPlayerXOffset = aiPlayerStateCamXOffset[state];
    iCamPlayerYOffset = aiPlayerStateYOffset[state];
    iCamPlayerState = state;
    pCamPlayerPlatform = player->gob_platform;
    iCamMode = PSF_CAM_MODE(auPlayerStateFlags[state]);
    /* Windows per camera mode */
    switch (iCamMode) {
    case CAM_GROUND:
        if (iCamPlayerState == PS_Slide45) {
            iCamYState = 0;
        }
        else if (iCamYState == 0) {
            iCamYState = 1;
        }
        iCamSideOrientDelay = 0;
        iCamSideOrient = -1;
        CAM_SetWindow(aCamWindowXLeftDefault, GEX_POS(224), GEX_POS(232));
        CAM_SetWindow(aCamWindowXRightDefault, GEX_POS(88), GEX_POS(96));
        CAM_SetWindow(aCamWindowYDefault, iCamYState == 1 ? GEX_POS(180) : GEX_POS(120), GEX_POS(180));
        CAM_SetWindow(aCamWindowY, aCamWindowYDefault[0], aCamWindowYDefault[1]);
        iCamWindowYUnused = 0xb40000;
        break;
    case CAM_AIR:
        iCamYState = 0;
        /* fall through */
    case CAM_DUCK:
        iCamSideOrientDelay = 0;
        iCamSideOrient = -1;
        CAM_SetWindow(aCamWindowXLeftDefault, GEX_POS(224), GEX_POS(232));
        CAM_SetWindow(aCamWindowXRightDefault, GEX_POS(88), GEX_POS(96));
        CAM_SetWindow(aCamWindowYDefault, GEX_POS(120), GEX_POS(180));
        CAM_SetWindow(aCamWindowY, GEX_POS(120), GEX_POS(180));
        iCamWindowYUnused = 0xb40000;
        break;
    case CAM_SIDE_CRAWL:
        iCamYState = 0;
        /* Side crawl: follow a new orientation only after it held a few frames */
        orient = PlayerGetOrientation(player);
        iCamSideOrientDelay--;
        if (orient == iCamSideOrient) {
            iCamSideOrientDelay = 0;
        }
        else if (iCamSideOrientDelay <= 0) {
            iCamSideOrient = orient;
        }
        CAM_SetSideCrawlWindow(auCamSideWindowFlags[iCamSideOrient]);
        iCamWindowYUnused = 0;
        break;
    case CAM_FACE_CRAWL:
        iCamYState = 0;
        iCamSideOrientDelay = 0;
        iCamSideOrient = -1;
        CAM_SetWindow(aCamWindowXLeftDefault, GEX_POS(150), GEX_POS(170));
        CAM_SetWindow(aCamWindowXRightDefault, GEX_POS(150), GEX_POS(170));
        CAM_SetWindow(aCamWindowYDefault, GEX_POS(150), GEX_POS(170));
        CAM_SetWindow(aCamWindowX, GEX_POS(150), GEX_POS(170));
        CAM_SetWindow(aCamWindowY, GEX_POS(150), GEX_POS(170));
        iCamWindowYUnused = 0;
        break;
    case CAM_TUBE:
        iCamYState = 0;
        iCamWindowYUnused = 0;
    }
    if (bCamResetMovingWindows != 0) {
        CAM_SetWindow(aCamWindowXMovingLeft, aCamWindowXLeftDefault[0], aCamWindowXLeftDefault[1]);
        CAM_SetWindow(aCamWindowXMovingRight, aCamWindowXRightDefault[0], aCamWindowXRightDefault[1]);
        CAM_SetWindow(aCamWindowYMovingUp, aCamWindowYDefault[0], aCamWindowYDefault[1]);
        CAM_SetWindow(aCamWindowYMovingDown, aCamWindowYDefault[0], aCamWindowYDefault[1]);
    }
}
