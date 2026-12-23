#include "gex.h"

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
        obj->gob_xpos += 0x10000;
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
    int prevRelY;
    int prevRelX;
    int objY;
    bool hold;
    int objX;

    objX = obj->gob_xpos;
    objY = obj->gob_ypos;
    relX = objX - iCameraX;
    relY = objY - iCameraY;
    prevRelX = objX - iPrevCameraX;
    prevRelY = objY - iPrevCameraY;
    switch (obj->cst_side) {
    case 0:
        /* Side 0: object holds the left screen edge (camera may not scroll left past it) */
        if (relY >= 0 && relY < 0xf00000) {
            if (relY < 0x140000 || relY > 0xdc0000) {
                if (relX >= 0) {
                    if (snap == 0) {
                        if (relX >= 0x140000 || (hold = true, iCameraDeltaX >= 0)) {
                            hold = false;
                        }
                    }
                    else {
                        hold = relX < 0x1400000;
                    }
                    if (hold) {
                        relX = prevRelX;
                        iCameraX = objX;
                    }
                }
            }
            else if (relX >= 0) {
                if (snap == 0) {
                    if (prevRelX > 0 || (hold = true, iCameraDeltaX >= 0)) {
                        hold = false;
                    }
                }
                else {
                    hold = relX < 0x1400000;
                }
                if (hold) {
                    relX = prevRelX;
                    iCameraX = objX;
                }
            }
        }
        break;
    case 1:
        /* Side 1: right edge, camera x = object x - 320 */
        if (relY >= 0 && relY < 0xf00000) {
            if (relY < 0x140000 || relY > 0xdc0000) {
                if (relX <= 0x1400000) {
                    if (snap == 0) {
                        if (relX <= 0x12c0000 || (hold = true, iCameraDeltaX <= 0)) {
                            hold = false;
                        }
                    }
                    else {
                        hold = relX >= 0;
                    }
                    if (hold) {
                        relX = prevRelX;
                        iCameraX = objX - 0x1400000;
                    }
                }
            }
            else if (relX <= 0x1400000) {
                if (snap == 0) {
                    if (prevRelX < 0x1400000 || (hold = true, iCameraDeltaX <= 0)) {
                        hold = false;
                    }
                }
                else {
                    hold = relX >= 0;
                }
                if (hold) {
                    relX = prevRelX;
                    iCameraX = objX - 0x1400000;
                }
            }
        }
        break;
    case 2:
        /* Side 2: top edge */
        if (relX < 0 || relX >= 0x1400000) {
            break;
        }
        if (relX < 0x140000 || relX > 0x12c0000) {
            if (relY < 0) {
                break;
            }
            if (snap == 0) {
                if (relY >= 0x140000 || (hold = true, iCameraDeltaY >= 0)) {
                    hold = false;
                }
            }
            else {
                hold = relY < 0xf00000;
            }
        }
        else {
            if (relY < 0) {
                break;
            }
            if (snap == 0) {
                if (prevRelY > 0 || (hold = true, iCameraDeltaY >= 0)) {
                    hold = false;
                }
            }
            else {
                hold = relY < 0xf00000;
            }
        }
        if (!hold) {
            break;
        }
        goto LAB_00410180;
    case 3:
        /* Side 3: bottom edge, camera y = object y - 240 */
        if (relX < 0 || relX >= 0x1400000) {
            break;
        }
        if (relX < 0x140000 || relX > 0x12c0000) {
            if (relY > 0xf00000) {
                break;
            }
            if (snap == 0) {
                if (relY <= 0xdc0000 || (hold = true, iCameraDeltaY <= 0)) {
                    hold = false;
                }
            }
            else {
                hold = relY >= 0;
            }
        }
        else {
            if (relY > 0xf00000) {
                break;
            }
            if (snap == 0) {
                if (prevRelY < 0xf00000 || (hold = true, iCameraDeltaY <= 0)) {
                    hold = false;
                }
            }
            else {
                hold = relY >= 0;
            }
        }
        if (!hold) {
            break;
        }
        objY -= 0xf00000;
    LAB_00410180:
        relY = prevRelY;
        iCameraY = objY;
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
    if (screenX >= 0 && screenX < 0x1400000 && screenY >= 0 && screenY < 0xf00000) {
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

/* 0x410280
   Moves the camera after Gex. Gex may move freely in a window on the screen (aCamWindowX and the y window);
   the window depends on where he looks, on the camera mode and on up/down */
void CAM_FollowPlayer(void)
{
    uint lookDir;
    int targetX;
    int playerDy;
    int screenY;
    uint overY;
    int xSpeed;
    uint maxStepX;
    int screenX;
    uint overX;
    int ySpeedPlatDown;
    uint speedY;
    int ySpeedPlat;
    int ySpeedPlatUp;
    int ySpeed;
    bool bNotLeft;
    int playerDx;
    int bLooksRight;
    int playerY;
    int targetY;
    int bLooksLeft;
    int oldDx;
    int oldXSpeed;
    int windowTopUp;
    int oldSpeedDown;
    int oldSpeedUp;
    int oldDy;
    int oldSpeedPlatUp;
    int oldSpeedPlat;
    int oldSpeedPlatDown;
    int mapWidth;
    int mapHeight;
    int absDx;
    uint moveX;
    uint moveY;
    PlayerState camPlayerState;
    bool bMovesRight;

    speedY = iCamMaxYSpeed;
    if (pPlayer != NULL && bCameraFollowEnabled != 0) {
        iPrevCameraX = iCameraX;
        iPrevCameraY = iCameraY;
        /* Here bLooksLeft holds the x of Gex, the compiler uses its register twice */
        bLooksLeft = pPlayer->gob_xpos;
        /* How far Gex moved since the last tick */
        screenX = bLooksLeft - iCameraX + iCamPlayerXOffset;
        playerY = pPlayer->gob_ypos;
        screenY = playerY - iCameraY + iCamPlayerYOffset;
        if (iCamPlayerState == PS_Push) {
            playerDx = 0;
        }
        else {
            playerDx = bLooksLeft - iPreservedPlayerX;
        }
        bNotLeft = playerDx >= 0;
        bMovesRight = playerDx > 0;
        if (playerDx < 0) {
            absDx = -playerDx;
        }
        else {
            absDx = playerDx;
        }
        xSpeed = iCamMaxXSpeed + absDx;
        playerDy = playerY - iPreservedPlayerY;
        iPreservedPlayerY = pPlayer->gob_ypos;
        iPreservedPlayerX = bLooksLeft;
        if (iCamMode == CAM_GROUND || iCamMode == CAM_DUCK) {
            bLooksRight = bLooksLeft;
            if (iCamPlayerState != PS_RunTurnStop) {
                /* 6 = Gex looks left, 10 = right */
                lookDir = CAM_GetPlayerDirection();
                if (lookDir == 6) {
                    bLooksRight = 0;
                    bLooksLeft = 1;
                }
                if (lookDir == 10) {
                    bLooksRight = 1;
                    bLooksLeft = 0;
                }
            }
            if (bNotLeft) {
                if (bMovesRight) {
                    oldDx = aCamPlayerDxHistory[iCamPlayerDxIndex];
                    /* Movement of the last 8 ticks; more than 13 pixels to one side moves the window */
                    aCamPlayerDxHistory[iCamPlayerDxIndex] = playerDx;
                    iCamPlayerDxSum = iCamPlayerDxSum - oldDx + playerDx;
                    iCamPlayerDxIndex = (iCamPlayerDxIndex + 1U) & 7;
                    if (bLooksRight == 0) {
                        if (iCamPlayerDxSum > 0xd0000) {
                            /* Walks right but looks left: keep him near the middle */
                            aCamWindowX[0] = 0x980000;
                            aCamWindowX[1] = 0xa00000;
                        }
                    }
                    else if (iCamPlayerDxSum > 0xd0000) {
                        aCamWindowX[0] = aCamWindowXMovingRight[0];
                        aCamWindowX[1] = aCamWindowXMovingRight[1];
                    }
                    aCamWindowXMovingRight[0] = aCamWindowXRightDefault[0];
                    aCamWindowXMovingRight[1] = aCamWindowXRightDefault[1];
                }
            }
            else {
                iCamPlayerDxSum -= aCamPlayerDxHistory[iCamPlayerDxIndex];
                aCamPlayerDxHistory[iCamPlayerDxIndex] = playerDx;
                iCamPlayerDxSum += playerDx;
                iCamPlayerDxIndex = (iCamPlayerDxIndex + 1U) & 7;
                if (bLooksLeft == 0) {
                    if (iCamPlayerDxSum < -0xd0000) {
                        /* The same to the left */
                        aCamWindowX[0] = 0xa00000;
                        aCamWindowX[1] = 0xa80000;
                    }
                }
                else if (iCamPlayerDxSum < -0xd0000) {
                    aCamWindowX[0] = aCamWindowXMovingLeft[0];
                    aCamWindowX[1] = aCamWindowXMovingLeft[1];
                }
                aCamWindowXMovingLeft[0] = aCamWindowXLeftDefault[0];
                aCamWindowXMovingLeft[1] = aCamWindowXLeftDefault[1];
            }
        }
        else if (iCamPlayerState == PS_RunTurn) {
            if (bNotLeft || aCamWindowX[0] <= screenX) {
                if (bMovesRight && aCamWindowX[1] < screenX) {
                    aCamWindowX[0] = aCamWindowXMovingLeft[0];
                    aCamWindowX[1] = aCamWindowXMovingLeft[1];
                    aCamWindowXMovingLeft[0] = aCamWindowXLeftDefault[0];
                    aCamWindowXMovingLeft[1] = aCamWindowXLeftDefault[1];
                }
            }
            else {
                aCamWindowX[0] = aCamWindowXMovingRight[0];
                aCamWindowX[1] = aCamWindowXMovingRight[1];
                aCamWindowXMovingRight[0] = aCamWindowXRightDefault[0];
                aCamWindowXMovingRight[1] = aCamWindowXRightDefault[1];
            }
        }
        else if (bNotLeft || aCamWindowX[0] <= screenX) {
            if (bMovesRight && aCamWindowX[1] < screenX) {
                aCamWindowX[0] = aCamWindowXMovingRight[0];
                aCamWindowX[1] = aCamWindowXMovingRight[1];
                aCamWindowXMovingRight[0] = aCamWindowXRightDefault[0];
                aCamWindowXMovingRight[1] = aCamWindowXRightDefault[1];
            }
        }
        else {
            aCamWindowX[0] = aCamWindowXMovingLeft[0];
            aCamWindowX[1] = aCamWindowXMovingLeft[1];
            aCamWindowXMovingLeft[0] = aCamWindowXLeftDefault[0];
            aCamWindowXMovingLeft[1] = aCamWindowXLeftDefault[1];
        }
        iCamTargetX = screenX;
        if (iCamMode == CAM_AIR) {
            if (bNotLeft || screenX >= 0xa00000) {
                if (!bMovesRight || screenX <= 0xa00000) {
                    maxStepX = 0;
                }
                else {
                    aCamWindowX[0] = aCamWindowXMovingRight[0];
                    maxStepX = xSpeed + 0x40000;
                    aCamWindowX[1] = aCamWindowXMovingRight[1];
                    aCamWindowXMovingRight[0] = aCamWindowXRightDefault[0];
                    iCamTargetX = 0xa00000;
                    aCamWindowXMovingRight[1] = aCamWindowXRightDefault[1];
                }
            }
            else {
                aCamWindowX[0] = aCamWindowXMovingLeft[0];
                maxStepX = xSpeed + 0x40000;
                aCamWindowX[1] = aCamWindowXMovingLeft[1];
                aCamWindowXMovingLeft[0] = aCamWindowXLeftDefault[0];
                iCamTargetX = 0xa00000;
                aCamWindowXMovingLeft[1] = aCamWindowXLeftDefault[1];
            }
        }
        else {
            if (screenX < aCamWindowX[0]) {
                xSpeed += 0x40000;
                iCamTargetX = aCamWindowX[0];
            }
            else if (aCamWindowX[1] < screenX) {
                xSpeed += 0x40000;
                iCamTargetX = aCamWindowX[1];
            }
            oldXSpeed = aCamXSpeedHistory[iCamXSpeedIndex];
            /* Average speed of the last 32 ticks, so the camera starts softly */
            aCamXSpeedHistory[iCamXSpeedIndex] = xSpeed;
            iCamXSpeedSum = iCamXSpeedSum - oldXSpeed + xSpeed;
            maxStepX = iCamXSpeedSum >> 5;
            iCamXSpeedIndex = (iCamXSpeedIndex + 1U) & 0x1f;
        }
        camPlayerState = iCamPlayerState;
        overY = playerDy >> 31;
        if (pCamPlayerPlatform == NULL || (iCamMode != CAM_GROUND && iCamMode != CAM_DUCK)) {
            iCamPlayerDySum -= aCamPlayerDyHistory[iCamPlayerDyIndex];
            aCamPlayerDyHistory[iCamPlayerDyIndex] = 0;
            iCamTargetY = aCamWindowYMovingDown[1];
            windowTopUp = aCamWindowYMovingUp[0];
            iCamPlayerDyIndex = (iCamPlayerDyIndex + 1U) & 1;
            if (camPlayerState == PS_Slide45) {
                iCamTargetY = 0x960000;
                speedY = speedY - overY + (playerDy ^ overY);
            }
            else if (screenY < aCamWindowY[0]) {
                aCamWindowY[0] = aCamWindowYMovingUp[0];
                aCamWindowY[1] = aCamWindowYMovingUp[1];
                aCamWindowYMovingUp[0] = aCamWindowYDefault[0];
                aCamWindowYMovingUp[1] = aCamWindowYDefault[1];
                ySpeed = speedY - overY + (playerDy ^ overY);
                iCamTargetY = windowTopUp;
                oldSpeedUp = aCamYSpeedHistory[iCamYSpeedIndex];
                aCamYSpeedHistory[iCamYSpeedIndex] = ySpeed;
                iCamYSpeedSum = iCamYSpeedSum - oldSpeedUp + ySpeed;
                iCamYSpeedIndex = (iCamYSpeedIndex + 1U) & 0x1f;
                speedY = iCamYSpeedSum >> 5;
            }
            else if (aCamWindowY[1] < screenY) {
                aCamWindowY[0] = aCamWindowYMovingDown[0];
                aCamWindowY[1] = aCamWindowYMovingDown[1];
                aCamWindowYMovingDown[0] = aCamWindowYDefault[0];
                aCamWindowYMovingDown[1] = aCamWindowYDefault[1];
                speedY = speedY - overY + (playerDy ^ overY);
                if (iCamMode != CAM_AIR) {
                    oldSpeedDown = aCamYSpeedHistory[iCamYSpeedIndex];
                    aCamYSpeedHistory[iCamYSpeedIndex] = speedY;
                    iCamYSpeedSum = iCamYSpeedSum - oldSpeedDown + speedY;
                    speedY = iCamYSpeedSum >> 5;
                    iCamYSpeedIndex = (iCamYSpeedIndex + 1U) & 0x1f;
                }
            }
            else {
                iCamTargetY = screenY;
            }
        }
        else {
            oldDy = aCamPlayerDyHistory[iCamPlayerDyIndex];
            aCamPlayerDyHistory[iCamPlayerDyIndex] = playerDy;
            iCamPlayerDySum = iCamPlayerDySum - oldDy + playerDy;
            iCamPlayerDyIndex = (iCamPlayerDyIndex + 1U) & 1;
            if (playerDy >= 0 || aCamWindowY[0] <= screenY) {
                if (playerDy > 0 && aCamWindowY[1] < screenY) {
                    aCamWindowY[1] = aCamWindowYMovingDown[1];
                    aCamWindowYMovingDown[0] = aCamWindowYDefault[0];
                    aCamWindowYMovingDown[1] = aCamWindowYDefault[1];
                    aCamWindowY[0] = 0x640000;
                }
            }
            else {
                aCamWindowY[1] = aCamWindowYMovingUp[1];
                aCamWindowYMovingUp[0] = aCamWindowYDefault[0];
                aCamWindowYMovingUp[1] = aCamWindowYDefault[1];
                aCamWindowY[0] = 0x640000;
            }
            if (iCamPlayerDySum <= 0x30000) {
                if (iCamPlayerDySum < -0x30000) {
                    iCamYState = 2;
                    ySpeedPlat = speedY - overY + (playerDy ^ overY);
                    iCamTargetY = aCamWindowY[1];
                    oldSpeedPlat = aCamYSpeedHistory[iCamYSpeedIndex];
                    aCamYSpeedHistory[iCamYSpeedIndex] = ySpeedPlat;
                    iCamYSpeedSum = iCamYSpeedSum - oldSpeedPlat + ySpeedPlat;
                    iCamYSpeedIndex = (iCamYSpeedIndex + 1U) & 0x1f;
                    speedY = iCamYSpeedSum >> 5;
                }
                else {
                    if (playerDy >= 0 || aCamWindowY[0] <= screenY) {
                        if (playerDy <= 0 || screenY <= aCamWindowY[1]) {
                            iCamTargetY = screenY;
                        }
                        else {
                            iCamTargetY = aCamWindowY[1];
                        }
                    }
                    else {
                        iCamTargetY = aCamWindowY[0];
                    }
                    ySpeedPlatUp = speedY - overY + (playerDy ^ overY);
                    oldSpeedPlatUp = aCamYSpeedHistory[iCamYSpeedIndex];
                    aCamYSpeedHistory[iCamYSpeedIndex] = ySpeedPlatUp;
                    iCamYSpeedSum = iCamYSpeedSum - oldSpeedPlatUp + ySpeedPlatUp;
                    speedY = iCamYSpeedSum >> 5;
                    iCamYSpeedIndex = (iCamYSpeedIndex + 1U) & 0x1f;
                }
            }
            else {
                iCamYState = 2;
                ySpeedPlatDown = speedY - overY + (playerDy ^ overY);
                iCamTargetY = aCamWindowY[0];
                oldSpeedPlatDown = aCamYSpeedHistory[iCamYSpeedIndex];
                aCamYSpeedHistory[iCamYSpeedIndex] = ySpeedPlatDown;
                iCamYSpeedSum = iCamYSpeedSum - oldSpeedPlatDown + ySpeedPlatDown;
                iCamYSpeedIndex = (iCamYSpeedIndex + 1U) & 0x1f;
                speedY = iCamYSpeedSum >> 5;
            }
        }
        if (iCamTargetY == screenY && iCamYState == 1) {
            iCamYState = 2;
        }
        targetX = iCamTargetX;
        targetY = iCamTargetY;
        if (iCamMode == CAM_TUBE) {
            /* In a tube: keep Gex in the middle of the screen */
            targetX = 0xa00000;
            targetY = 0x780000;
            speedY = 0x140000;
            maxStepX = 0x140000;
        }
        /* Go to the target, but not faster than the limit */
        overX = screenX - targetX;
        overY = screenY - targetY;
        moveX = overX;
        if ((int)maxStepX < (int)((overX ^ ((int)overX >> 31)) - ((int)overX >> 31))) {
            moveX = maxStepX;
            if ((int)overX <= 0) {
                moveX = -maxStepX;
            }
        }
        moveY = overY;
        if ((int)speedY < (int)((overY ^ ((int)overY >> 31)) - ((int)overY >> 31))) {
            moveY = speedY;
            if ((int)overY <= 0) {
                moveY = -speedY;
            }
        }
        if (iAutoscrollSpeedX == 0) {
            iCameraX += moveX;
        }
        else if (iAutoscrollSpeedX != 0x7fffffff) {
            iCameraX += iAutoscrollSpeedX;
        }
        if (iAutoscrollSpeedY == 0) {
            iCameraY += moveY;
        }
        else if (iAutoscrollSpeedY != 0x7fffffff) {
            iCameraY += iAutoscrollSpeedY;
        }
        if (iCameraX < 0) {
            iCameraX = 0;
        }
        if (iCameraY < 0) {
            iCameraY = 0;
        }
        /* Stay inside the map (320 x 240 view) */
        mapWidth = pLevData->lvl_map->rmp_width;
        if (mapWidth - 0x1400000 <= iCameraX) {
            iCameraX = mapWidth - 0x1410000;
        }
        mapHeight = pLevData->lvl_map->rmp_height;
        if (mapHeight - 0xf00000 <= iCameraY) {
            iCameraY = mapHeight - 0xf10000;
        }
        iCameraDeltaX = iCameraX - iPrevCameraX;
        iCameraDeltaY = iCameraY - iPrevCameraY;
    }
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
    if (mapWidth - 0x1400000 <= iCameraX) {
        iCameraX = mapWidth - 0x1410000;
    }
    mapHeight = pLevData->lvl_map->rmp_height;
    if (mapHeight - 0xf00000 <= iCameraY) {
        iCameraY = mapHeight - 0xf10000;
    }
}

/* 0x410D10
   Side crawl camera window from flags: 0x1000 / 0x100 low or middle y window, 0x10 / 1 x window */
void CAM_SetSideCrawlWindow(uint flags)
{
    if ((flags & 0x1000) != 0) {
        aCamWindowY[0] = 0xb40000;
        aCamWindowY[1] = 0xbe0000;
        aCamWindowYDefault[0] = 0xb40000;
        aCamWindowYDefault[1] = 0xbe0000;
    }
    if ((flags & 0x100) != 0) {
        aCamWindowY[0] = 0xa00000;
        aCamWindowY[1] = 0xb40000;
        aCamWindowYDefault[0] = 0xa00000;
        aCamWindowYDefault[1] = 0xb40000;
    }
    if ((flags & 0x10) != 0) {
        aCamWindowX[0] = 0xa00000;
        aCamWindowX[1] = 0xaa0000;
        aCamWindowXLeftDefault[0] = 0xa00000;
        aCamWindowXLeftDefault[1] = 0xaa0000;
        aCamWindowXRightDefault[0] = 0xa00000;
        aCamWindowXRightDefault[1] = 0xaa0000;
    }
    if ((flags & 1) != 0) {
        aCamWindowX[0] = 0x960000;
        aCamWindowX[1] = 0xa00000;
        aCamWindowXLeftDefault[0] = 0x960000;
        aCamWindowXLeftDefault[1] = 0xa00000;
        aCamWindowXRightDefault[0] = 0x960000;
        aCamWindowXRightDefault[1] = 0xa00000;
    }
}

/* 0x410DC0
   PlayerDoit: sets the camera speeds, offsets, mode and windows for the current player state */
void CAM_SetupForPlayerState(GXPlayer *player)
{
    int extra;
    uint orient;

    if (bSpeedPowerUp == 0 || (auPlayerStateFlags[player->gob_state] & PSF_SPEED_TWICE) == 0) {
        extra = 0;
    }
    else {
        extra = aiPlayerStateCamYSpeed[player->gob_state];
    }
    iCamMaxXSpeed = aiPlayerStateCamXSpeed[player->gob_state] + extra;
    if (bSpeedPowerUp == 0 || (auPlayerStateFlags[player->gob_state] & PSF_SPEED_TWICE) == 0) {
        extra = 0;
    }
    else {
        extra = aiPlayerStateCamXSpeed[player->gob_state];
    }
    iCamMaxYSpeed = aiPlayerStateCamYSpeed[player->gob_state] + extra;
    iCamPlayerXOffset = aiPlayerStateCamXOffset[player->gob_state];
    iCamPlayerYOffset = aiPlayerStateYOffset[player->gob_state];
    iCamPlayerState = player->gob_state;
    pCamPlayerPlatform = player->gob_platform;
    iCamMode = auPlayerStateFlags[player->gob_state] >> 28;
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
        aCamWindowXLeftDefault[0] = 0xe00000;
        aCamWindowXLeftDefault[1] = 0xe80000;
        aCamWindowXRightDefault[0] = 0x580000;
        aCamWindowXRightDefault[1] = 0x600000;
        if (iCamYState == 1) {
            aCamWindowYDefault[0] = 0xb40000;
        }
        else {
            aCamWindowYDefault[0] = 0x780000;
        }
        aCamWindowYDefault[1] = 0xb40000;
        aCamWindowY[0] = aCamWindowYDefault[0];
        aCamWindowY[1] = 0xb40000;
        iCamWindowYUnused = 0xb40000;
        break;
    case CAM_DUCK:
        iCamSideOrientDelay = 0;
        iCamSideOrient = -1;
        aCamWindowXLeftDefault[0] = 0xe00000;
        aCamWindowYDefault[0] = 0x780000;
        aCamWindowYDefault[1] = 0xb40000;
        aCamWindowY[0] = 0x780000;
        aCamWindowY[1] = 0xb40000;
        aCamWindowXLeftDefault[1] = 0xe80000;
        aCamWindowXRightDefault[0] = 0x580000;
        aCamWindowXRightDefault[1] = 0x600000;
        iCamWindowYUnused = 0xb40000;
        break;
    case CAM_SIDE_CRAWL:
        iCamYState = 0;
        /* Side crawl: follow a new orientation only after it held a few frames */
        orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
        iCamSideOrientDelay--;
        if (orient == iCamSideOrient) {
            iCamSideOrientDelay = 0;
        }
        else if (iCamSideOrientDelay <= 0) {
            iCamSideOrient = orient;
        }
        else {
            orient = iCamSideOrient;
        }
        CAM_SetSideCrawlWindow(auCamSideWindowFlags[orient]);
        iCamWindowYUnused = 0;
        break;
    case CAM_FACE_CRAWL:
        iCamSideOrientDelay = 0;
        aCamWindowXLeftDefault[0] = 0x960000;
        aCamWindowXLeftDefault[1] = 0xaa0000;
        aCamWindowXRightDefault[0] = 0x960000;
        aCamWindowXRightDefault[1] = 0xaa0000;
        aCamWindowYDefault[0] = 0x960000;
        aCamWindowYDefault[1] = 0xaa0000;
        aCamWindowX[0] = 0x960000;
        aCamWindowX[1] = 0xaa0000;
        aCamWindowY[0] = 0x960000;
        iCamSideOrient = -1;
        aCamWindowY[1] = 0xaa0000;
        goto LAB_004110e2;
    case CAM_AIR:
        iCamSideOrient = -1;
        aCamWindowXLeftDefault[0] = 0xe00000;
        aCamWindowXLeftDefault[1] = 0xe80000;
        aCamWindowXRightDefault[0] = 0x580000;
        iCamYState = 0;
        iCamSideOrientDelay = 0;
        aCamWindowYDefault[1] = 0xb40000;
        aCamWindowYDefault[0] = 0x780000;
        aCamWindowY[0] = 0x780000;
        aCamWindowY[1] = 0xb40000;
        iCamWindowYUnused = 0xb40000;
        aCamWindowXRightDefault[1] = 0x600000;
        break;
    case CAM_TUBE:
    LAB_004110e2:
        iCamYState = 0;
        iCamWindowYUnused = 0;
    }
    if (bCamResetMovingWindows != 0) {
        aCamWindowXMovingLeft[0] = aCamWindowXLeftDefault[0];
        aCamWindowXMovingLeft[1] = aCamWindowXLeftDefault[1];
        aCamWindowXMovingRight[0] = aCamWindowXRightDefault[0];
        aCamWindowXMovingRight[1] = aCamWindowXRightDefault[1];
        aCamWindowYMovingUp[0] = aCamWindowYDefault[0];
        aCamWindowYMovingUp[1] = aCamWindowYDefault[1];
        aCamWindowYMovingDown[0] = aCamWindowYDefault[0];
        aCamWindowYMovingDown[1] = aCamWindowYDefault[1];
    }
}
