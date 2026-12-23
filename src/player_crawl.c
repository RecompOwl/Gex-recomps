#include "gex.h"

/* 0x427D30
   SideCrawl (0x3D): wall crawl: forward/back along the surface (5 px, 7 px with run); probes ahead for corners
   (Inside/Outside 45/90 transitions, Getup onto a floor, climb objects); the other direction UTurn;
   jump/tongue/tail; upright -> Stand/Duck */
void PlayerSideCrawl(GXPlayer *player)
{
    E_TILE ahead0;
    E_TILE ahead2;
    E_TILE ahead4;
    int height4;
    int heightAbove4;
    E_TILE beside4;
    E_TILE ahead8;
    E_TILE ahead12;
    M1Block *block;
    int height12;
    int heightAbove12;
    E_TILE beside12;
    E_TILE ahead14;
    E_TILE tileFlags;
    int speed;
    int distAbove4;
    int distAbove12;
    int newY4;
    int newY12;
    uint orient;
    int frameStep;
    int probeY8;
    int probeX2;
    int probeY0;
    int newX;
    int x;
    int frameTime;
    int idleTime;
    int newY;
    int y;
    uint probeY12;
    uint probeY4;
    int probeX14;
    bool idle;
    uint xWall;

    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    /* Jump, script, or off the wall: leap off */
    if (abPadPressed.jump != 0 || bScriptNoCrawl != 0 ||
        (orient != 6 && orient != 0xa && PlayerCheckStillOnWall(player) == 0)) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.tongue != 0) {
        InitPlayerSideTongueLash(player);
        return;
    }
    if (abPadPressed.tail != 0) {
        InitPlayerSideSpin(player);
        return;
    }
    x = player->gob_xpos;
    frameStep = 0;
    y = player->gob_ypos;
    idle = false;
    speed = abPadHeld.run == 0 ? 0x50000 : 0x70000;
    /* Per orientation: move or start a corner transition. A TIL_NO_CORNER tile ahead fits no case: Gex stops */
    switch (orient) {
    case 0:
        if (abPadHeld.up == 0) {
            if (abPadHeld.down == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        if (pTouchedSolid != NULL && iTouchedSolidSide == 3) {
            pClimbObject = pTouchedSolid;
            StartPlayerSideInside90TransOnObject(player, 0, 1);
            break;
        }
        probeY0 = y - speed - 0x180000;
        ahead0 = M1_GetSolidFlagsAt(pLevData, x, probeY0);
        if ((int)ahead0 < -0x3fff7fff) {
            if (ahead0 == (TIL_SOLID | TIL_CLIMB | TIL_INSIDE_CORNER)) {
                StartPlayerSideInside90Trans(player, 1, 1);
            }
            else if (ahead0 == (TIL_SOLID | TIL_CLIMB)) {
                if (M1_GetSolidFlagsAt(pLevData, x + 0x10000, probeY0) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    player->gob_xpos = x;
                    player->gob_ypos = y - speed;
                    frameStep = 1;
                }
            }
            break;
        }
        if (ahead0 == (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (ahead0 != (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_L)) {
            if (ahead0 == 0) {
                if (M1_GetSolidFlagsAt(pLevData, x + 0x10000, probeY0) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    InitPlayerSideGetup(player);
                }
            }
            break;
        }
        InitPlayerSideOutside45Trans(player);
        break;
    case 1:
        if (abPadHeld.up == 0 && abPadHeld.right == 0) {
            if (abPadHeld.down == 0 && abPadHeld.left == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x + speed;
        newY = y - speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX + 0x180000, newY - 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (tileFlags == (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL)) {
            goto LAB_00428afd;
        }
        goto joined_r0x00428af1;
    case 2:
        if (abPadHeld.right == 0) {
            if (abPadHeld.left == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        if (pTouchedSolid != NULL && iTouchedSolidSide == 1) {
            pClimbObject = pTouchedSolid;
            StartPlayerSideInside90TransOnObject(player, 1, 0);
            break;
        }
        probeX2 = x + speed + 0x180000;
        ahead2 = M1_GetSolidFlagsAt(pLevData, probeX2, y);
        if ((int)ahead2 < -0x3fff7fff) {
            if (ahead2 == (TIL_SOLID | TIL_CLIMB | TIL_INSIDE_CORNER)) {
                StartPlayerSideInside90Trans(player, 1, 1);
            }
            else if (ahead2 == (TIL_SOLID | TIL_CLIMB)) {
                if (M1_GetSolidFlagsAt(pLevData, probeX2, y + 0x10000) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    player->gob_xpos = x + speed;
                    player->gob_ypos = y;
                    frameStep = 1;
                }
            }
            break;
        }
        if (ahead2 == (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (ahead2 != (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL)) {
            if (ahead2 == 0) {
                if (M1_GetSolidFlagsAt(pLevData, probeX2, y + 0x10000) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    /* No wall ahead and no TIL_NO_CORNER: round the corner */
                    InitPlayerSideOutside90Trans(player);
                }
            }
            break;
        }
        InitPlayerSideOutside45Trans(player);
        break;
    case 3:
        if (abPadHeld.down == 0 && abPadHeld.right == 0) {
            if (abPadHeld.up == 0 && abPadHeld.left == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x + speed;
        newY = y + speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX + 0x180000, newY + 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        goto joined_r0x00428aed;
    case 4:
        if (abPadHeld.down == 0) {
            if (abPadHeld.up == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newY4 = y + speed;
        probeY4 = newY4 + 0x180000;
        ahead4 = M1_GetSolidFlagsAt(pLevData, x, probeY4);
        if ((int)ahead4 < -0x3fff7fff) {
            if (ahead4 == (TIL_SOLID | TIL_CLIMB | TIL_INSIDE_CORNER)) {
                StartPlayerSideInside90Trans(player, 1, 1);
            }
            else if (ahead4 == (TIL_SOLID | TIL_CLIMB)) {
                xWall = x - 0x10000;
                block = M1_GetBlockAt(pLevData, xWall, probeY4);
                if (block->blk_contourID != 0 &&
                    (height4 = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, xWall & 0x1f0000)) != 0 &&
                    height4 - 0x10000 <= (int)(probeY4 & 0x1f0000)) {
                    StartPlayerSideInside90TransFromFloor(player);
                    return;
                }
                block = M1_GetBlockAt(pLevData, xWall, newY4 - 0x80000U);
                if (block->blk_contourID != 0 &&
                    (heightAbove4 = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, xWall & 0x1f0000)) != 0) {
                    distAbove4 = newY4 - ((newY4 - 0x80000U) & 0xffe00000) - heightAbove4 + 0x190000;
                    if (distAbove4 > 0 && distAbove4 < 0x100000) {
                        StartPlayerSideInside90TransFromFloor(player);
                        return;
                    }
                }
                player->gob_xpos = x;
                player->gob_ypos = newY4;
                frameStep = 1;
            }
            break;
        }
        if (ahead4 != (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR)) {
            if (ahead4 == (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_R)) {
                InitPlayerSideInside45Trans(player);
            }
            else if (ahead4 == 0 &&
                     (beside4 = M1_GetSolidFlagsAt(pLevData, x - 0x10000, probeY4)) != (TIL_SOLID | TIL_CLIMB) &&
                     beside4 != TIL_SOLID) {
                if (M1_GetBlockAt(pLevData, x, probeY4)->blk_contourID == 0) {
                    InitPlayerSideOutside90Trans(player);
                }
            }
            break;
        }
        InitPlayerSideOutside45Trans(player);
        break;
    case 5:
        if (abPadHeld.down == 0 && abPadHeld.left == 0) {
            if (abPadHeld.up == 0 && abPadHeld.right == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x - speed;
        newY = y + speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX - 0x180000, newY + 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (tileFlags != (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_R)) {
            goto joined_r0x00428af1;
        }
        goto LAB_00428afd;
    case 6:
        InitPlayerStand(player);
        break;
    case 7:
        if (abPadHeld.up == 0 && abPadHeld.left == 0) {
            if (abPadHeld.down == 0 && abPadHeld.right == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x - speed;
        newY = y - speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX - 0x180000, newY - 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (tileFlags != (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_L)) {
            goto joined_r0x00428af1;
        }
        goto LAB_00428afd;
    case 8:
        if (abPadHeld.up == 0) {
            if (abPadHeld.down == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        if (pTouchedSolid != NULL && iTouchedSolidSide == 3) {
            pClimbObject = pTouchedSolid;
            StartPlayerSideInside90TransOnObject(player, 0, 1);
            break;
        }
        probeY8 = y - speed - 0x180000;
        ahead8 = M1_GetSolidFlagsAt(pLevData, x, probeY8);
        if ((int)ahead8 < -0x3fff7fff) {
            if (ahead8 == (TIL_SOLID | TIL_CLIMB | TIL_INSIDE_CORNER)) {
                StartPlayerSideInside90Trans(player, 1, 1);
            }
            else if (ahead8 == (TIL_SOLID | TIL_CLIMB)) {
                if (M1_GetSolidFlagsAt(pLevData, x - 0x10000, probeY8) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    player->gob_xpos = x;
                    player->gob_ypos = y - speed;
                    frameStep = 1;
                }
            }
            break;
        }
        if (ahead8 == (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (ahead8 != (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_R)) {
            if (ahead8 == 0) {
                if (M1_GetSolidFlagsAt(pLevData, x - 0x10000, probeY8) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    InitPlayerSideGetup(player);
                }
            }
            break;
        }
        InitPlayerSideOutside45Trans(player);
        break;
    case 9:
        if (abPadHeld.up == 0 && abPadHeld.right == 0) {
            if (abPadHeld.down == 0 && abPadHeld.left == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x + speed;
        newY = y - speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX + 0x180000, newY - 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (tileFlags != (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_R)) {
            goto joined_r0x00428af1;
        }
        goto LAB_00428afd;
    case 10:
        InitPlayerDuck(player);
        break;
    case 0xb:
        if (abPadHeld.down == 0 && abPadHeld.right == 0) {
            if (abPadHeld.up == 0 && abPadHeld.left == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x + speed;
        newY = y + speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX + 0x180000, newY + 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (tileFlags != (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_L)) {
            goto joined_r0x00428af1;
        }
        goto LAB_00428afd;
    case 0xc:
        if (abPadHeld.down == 0) {
            if (abPadHeld.up == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newY12 = y + speed;
        probeY12 = newY12 + 0x180000;
        ahead12 = M1_GetSolidFlagsAt(pLevData, x, probeY12);
        if ((int)ahead12 < -0x3fff7fff) {
            if (ahead12 == (TIL_SOLID | TIL_CLIMB | TIL_INSIDE_CORNER)) {
                StartPlayerSideInside90Trans(player, 1, 1);
            }
            else if (ahead12 == (TIL_SOLID | TIL_CLIMB)) {
                xWall = x + 0x10000;
                block = M1_GetBlockAt(pLevData, xWall, probeY12);
                if (block->blk_contourID != 0 &&
                    (height12 = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, xWall & 0x1f0000)) != 0 &&
                    height12 - 0x10000 <= (int)(probeY12 & 0x1f0000)) {
                    StartPlayerSideInside90TransFromFloor(player);
                    return;
                }
                block = M1_GetBlockAt(pLevData, xWall, newY12 - 0x80000U);
                if (block->blk_contourID != 0 && (heightAbove12 = M1_GetContourHeight(
                                                      pLevData, (uint)block->blk_contourID, xWall & 0x1f0000)) != 0) {
                    distAbove12 = newY12 - ((newY12 - 0x80000U) & 0xffe00000) - heightAbove12 + 0x190000;
                    if (distAbove12 > 0 && distAbove12 < 0x100000) {
                        StartPlayerSideInside90TransFromFloor(player);
                        return;
                    }
                }
                player->gob_xpos = x;
                player->gob_ypos = newY12;
                frameStep = 1;
            }
            break;
        }
        if (ahead12 != (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL)) {
            if (ahead12 == (TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_L)) {
                InitPlayerSideInside45Trans(player);
            }
            else if (ahead12 == 0 &&
                     (beside12 = M1_GetSolidFlagsAt(pLevData, x + 0x10000, probeY12)) != (TIL_SOLID | TIL_CLIMB) &&
                     beside12 != TIL_SOLID) {
                if (M1_GetBlockAt(pLevData, x, probeY12)->blk_contourID == 0) {
                    InitPlayerSideOutside90Trans(player);
                }
            }
            break;
        }
        InitPlayerSideOutside45Trans(player);
        break;
    case 0xd:
        if (abPadHeld.down == 0 && abPadHeld.left == 0) {
            if (abPadHeld.up == 0 && abPadHeld.right == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x - speed;
        newY = y + speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX - 0x180000, newY + 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
        if (tileFlags != (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL)) {
            goto joined_r0x00428af1;
        }
        goto LAB_00428afd;
    case 0xe:
        if (abPadHeld.left == 0) {
            if (abPadHeld.right == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        if (pTouchedSolid != NULL && iTouchedSolidSide == 2) {
            pClimbObject = pTouchedSolid;
            StartPlayerSideInside90TransOnObject(player, 1, 0);
            break;
        }
        probeX14 = x - speed - 0x180000;
        ahead14 = M1_GetSolidFlagsAt(pLevData, probeX14, y);
        if ((int)ahead14 < -0x3fff7fff) {
            if (ahead14 == (TIL_SOLID | TIL_CLIMB | TIL_INSIDE_CORNER)) {
                StartPlayerSideInside90Trans(player, 1, 1);
            }
            else if (ahead14 == (TIL_SOLID | TIL_CLIMB)) {
                if (M1_GetSolidFlagsAt(pLevData, probeX14, y + 0x10000) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    player->gob_xpos = x - speed;
                    player->gob_ypos = y;
                    frameStep = 1;
                }
            }
            break;
        }
        if (ahead14 != (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR)) {
            if (ahead14 == (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL)) {
                InitPlayerSideInside45Trans(player);
            }
            else if (ahead14 == 0) {
                if (M1_GetSolidFlagsAt(pLevData, probeX14, y + 0x10000) == (TIL_SOLID | TIL_CLIMB)) {
                    StartPlayerSideInside90Trans(player, 1, 1);
                }
                else {
                    InitPlayerSideOutside90Trans(player);
                }
            }
            break;
        }
        InitPlayerSideOutside45Trans(player);
        break;
    case 0xf:
        if (abPadHeld.up == 0 && abPadHeld.left == 0) {
            if (abPadHeld.down == 0 && abPadHeld.right == 0) {
                idle = true;
            }
            else {
                InitPlayerSideUTurn(player);
            }
            break;
        }
        newX = x - speed;
        newY = y - speed;
        tileFlags = M1_GetSolidFlagsAt(pLevData, newX - 0x180000, newY - 0x180000);
        if (tileFlags == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            break;
        }
    joined_r0x00428aed:
        if (tileFlags == (TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR)) {
        LAB_00428afd:
            player->gob_xpos = newX;
            player->gob_ypos = newY;
            frameStep = 1;
            break;
        }
    joined_r0x00428af1:
        if (tileFlags != 0) {
            break;
        }
        InitPlayerSideOutside45Trans(player);
        break;
    default:;
    }
    /* Idle animation (group 0x58) or crawl animation (0x49) */
    if (idle) {
        if (player->gob_currentFrameGroup != 88) {
            player->gob_currentFrameGroup = 88;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        idleTime = player->gob_work0;
        player->gob_work0 = idleTime + 0x4000;
        if (player->gob_work0 > 0x10000) {
            player->gob_work0 = idleTime - 0xc000;
            player->gob_currentFrameIndex++;
        }
    }
    else if (frameStep != 0) {
        if (player->gob_currentFrameGroup != 73) {
            player->gob_currentFrameGroup = 73;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        frameTime = player->gob_work0;
        player->gob_work0 = frameTime + 0x10000;
        if (player->gob_work0 > 0x10000) {
            player->gob_work0 = frameTime;
            player->gob_currentFrameIndex += frameStep;
            if (player->gob_currentFrameIndex < 0) {
                iPlayerSoundRequest = 107;
                player->gob_currentFrameIndex = 7;
            }
            if (player->gob_currentFrameIndex > 7) {
                iPlayerSoundRequest = 107;
            }
        }
    }
}
