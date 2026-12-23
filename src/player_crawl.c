#include "gex.h"

/* 0x427D30
   SideCrawl (0x3D): wall crawl: forward/back along the surface (5 px, 7 px with run); probes ahead for corners
   (Inside/Outside 45/90 transitions, Getup onto a floor, climb objects); the other direction UTurn;
   jump/tongue/tail; upright -> Stand/Duck */
void PlayerSideCrawl(GXPlayer *player)
{
    M1Block *block;
    E_TILE ahead;
    E_TILE beside;
    E_TILE inside45;
    E_TILE outside45;
    E_TILE sameSlope;
    uint orient;
    int speed;
    int dirX;
    int dirY;
    int newX;
    int newY;
    int probeX;
    int probeY;
    int xAway;
    int height;
    int dist;
    int frameStep;
    bool forward;
    bool back;

    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    /* Direction of the head in steps of 45 degrees (0 = up, 2 = right ...), +8 when flipped */
    orient = PlayerGetOrientation(player);
    /* Jump, script, or off the wall: leap off */
    if (abPadPressed.jump != 0 || bScriptNoCrawl != 0 ||
        (orient != 6 && orient != 10 && PlayerCheckStillOnWall(player) == 0)) {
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
    speed = abPadHeld.run == 0 ? 0x50000 : 0x70000;
    switch (orient) {
    case 0:
    case 8:
        /* Up */
        dirX = 0;
        dirY = -1;
        forward = abPadHeld.up != 0;
        back = abPadHeld.down != 0;
        break;
    case 1:
    case 9:
        /* Up and right */
        dirX = 1;
        dirY = -1;
        forward = abPadHeld.up != 0 || abPadHeld.right != 0;
        back = abPadHeld.down != 0 || abPadHeld.left != 0;
        break;
    case 2:
        /* Right, on a ceiling */
        dirX = 1;
        dirY = 0;
        forward = abPadHeld.right != 0;
        back = abPadHeld.left != 0;
        break;
    case 3:
    case 11:
        /* Down and right */
        dirX = 1;
        dirY = 1;
        forward = abPadHeld.down != 0 || abPadHeld.right != 0;
        back = abPadHeld.up != 0 || abPadHeld.left != 0;
        break;
    case 4:
    case 12:
        /* Down */
        dirX = 0;
        dirY = 1;
        forward = abPadHeld.down != 0;
        back = abPadHeld.up != 0;
        break;
    case 5:
    case 13:
        /* Down and left */
        dirX = -1;
        dirY = 1;
        forward = abPadHeld.down != 0 || abPadHeld.left != 0;
        back = abPadHeld.up != 0 || abPadHeld.right != 0;
        break;
    case 6:
        /* Upright on a floor */
        InitPlayerStand(player);
        return;
    case 7:
    case 15:
        /* Up and left */
        dirX = -1;
        dirY = -1;
        forward = abPadHeld.up != 0 || abPadHeld.left != 0;
        back = abPadHeld.down != 0 || abPadHeld.right != 0;
        break;
    case 10:
        /* Upright on a floor */
        InitPlayerDuck(player);
        return;
    case 14:
        /* Left, on a ceiling */
        dirX = -1;
        dirY = 0;
        forward = abPadHeld.left != 0;
        back = abPadHeld.right != 0;
        break;
    default:
        return;
    }
    if (!forward) {
        if (back) {
            InitPlayerSideUTurn(player);
            return;
        }
        /* Idle animation */
        if (player->gob_currentFrameGroup != GXA_SIDE_WAIT) {
            player->gob_currentFrameGroup = GXA_SIDE_WAIT;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        player->gob_work0 += 0x4000;
        if (player->gob_work0 > 0x10000) {
            player->gob_work0 -= 0x10000;
            player->gob_currentFrameIndex++;
        }
        return;
    }
    newX = player->gob_xpos + dirX * speed;
    newY = player->gob_ypos + dirY * speed;
    /* The tile 24 pixels ahead decides: go on, or start a corner transition. A TIL_NO_CORNER tile fits no case:
       Gex stops */
    probeX = newX + dirX * 0x180000;
    probeY = newY + dirY * 0x180000;
    if (dirX != 0 && dirY != 0) {
        /* On a 45-degree slope */
        switch (orient) {
        case 1:
        case 13:
            sameSlope = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL;
            break;
        case 3:
        case 15:
            sameSlope = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR;
            break;
        case 5:
        case 9:
            sameSlope = TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_R;
            break;
        default:
            sameSlope = TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_L;
        }
        ahead = M1_GetSolidFlagsAt(pLevData, probeX, probeY);
        if (ahead == (TIL_SOLID | TIL_CLIMB)) {
            InitPlayerSideInside45Trans(player);
            return;
        }
        if (ahead == 0) {
            InitPlayerSideOutside45Trans(player);
            return;
        }
        if (ahead != sameSlope) {
            return;
        }
    }
    else {
        /* Straight up, down, or along a ceiling. Another object ahead: onto it */
        if (dirY < 0 && pTouchedSolid != NULL && iTouchedSolidSide == 3) {
            pClimbObject = pTouchedSolid;
            StartPlayerSideInside90TransOnObject(player, 0, 1);
            return;
        }
        if (dirY == 0 && pTouchedSolid != NULL && iTouchedSolidSide == (dirX > 0 ? 1 : 2)) {
            pClimbObject = pTouchedSolid;
            StartPlayerSideInside90TransOnObject(player, 1, 0);
            return;
        }
        switch (orient) {
        case 0:
            inside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL;
            outside45 = TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_L;
            break;
        case 2:
            inside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR;
            outside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL;
            break;
        case 4:
            inside45 = TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_R;
            outside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR;
            break;
        case 8:
            inside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR;
            outside45 = TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_R;
            break;
        case 12:
            inside45 = TIL_SOLID | TIL_CLIMB | TIL_SLOPE_UP_L;
            outside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL;
            break;
        default:
            inside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TL;
            outside45 = TIL_SOLID | TIL_CLIMB | TIL_CEIL_SOLID_TR;
        }
        ahead = M1_GetSolidFlagsAt(pLevData, probeX, probeY);
        if (ahead == (TIL_SOLID | TIL_CLIMB | TIL_INSIDE_CORNER)) {
            StartPlayerSideInside90Trans(player, 1, 1);
            return;
        }
        if (ahead == inside45) {
            InitPlayerSideInside45Trans(player);
            return;
        }
        if (ahead == outside45) {
            InitPlayerSideOutside45Trans(player);
            return;
        }
        if (ahead != (TIL_SOLID | TIL_CLIMB) && ahead != 0) {
            return;
        }
        /* 1 pixel away from the wall */
        xAway = player->gob_xpos + (orient == 0 || orient == 12 ? GEX_POS(1) : GEX_POS(-1));
        if (dirY <= 0) {
            beside = dirY < 0 ? M1_GetSolidFlagsAt(pLevData, xAway, probeY)
                              : M1_GetSolidFlagsAt(pLevData, probeX, player->gob_ypos + GEX_POS(1));
            if (beside == (TIL_SOLID | TIL_CLIMB)) {
                StartPlayerSideInside90Trans(player, 1, 1);
                return;
            }
            if (ahead == 0) {
                /* The wall ends: onto its top, or round the corner of the ceiling */
                if (dirY < 0) {
                    InitPlayerSideGetup(player);
                }
                else {
                    InitPlayerSideOutside90Trans(player);
                }
                return;
            }
        }
        else if (ahead == 0) {
            beside = M1_GetSolidFlagsAt(pLevData, xAway, probeY);
            if (beside != (TIL_SOLID | TIL_CLIMB) && beside != TIL_SOLID &&
                M1_GetBlockAt(pLevData, player->gob_xpos, probeY)->blk_contourID == 0) {
                InitPlayerSideOutside90Trans(player);
            }
            return;
        }
        else {
            /* A floor below: 24 pixels ahead, or closer */
            block = M1_GetBlockAt(pLevData, xAway, probeY);
            if (block->blk_contourID != 0) {
                height = M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_WHOLE_IN_TILE(xAway));
                if (height != 0 && height - GEX_POS(1) <= GEX_POS_WHOLE_IN_TILE(probeY)) {
                    StartPlayerSideInside90TransFromFloor(player);
                    return;
                }
            }
            block = M1_GetBlockAt(pLevData, xAway, newY - GEX_POS(8));
            if (block->blk_contourID != 0) {
                height = M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_WHOLE_IN_TILE(xAway));
                if (height != 0) {
                    dist = newY - GEX_POS_TILE_START((newY - GEX_POS(8))) - height + GEX_POS(25);
                    if (dist > 0 && dist < GEX_POS(16)) {
                        StartPlayerSideInside90TransFromFloor(player);
                        return;
                    }
                }
            }
        }
    }
    player->gob_xpos = newX;
    player->gob_ypos = newY;
    /* Crawl animation, 8 frames */
    frameStep = 1;
    if (player->gob_currentFrameGroup != GXA_SIDE_CRAWL) {
        player->gob_currentFrameGroup = GXA_SIDE_CRAWL;
        player->gob_currentFrameIndex = 0;
        player->gob_work0 = 0;
    }
    player->gob_work0 += 0x10000;
    if (player->gob_work0 > 0x10000) {
        player->gob_work0 -= 0x10000;
        player->gob_currentFrameIndex += frameStep;
        if (player->gob_currentFrameIndex < 0) {
            iPlayerSoundRequest = SFX_CRAWL_STEP;
            player->gob_currentFrameIndex = 7;
        }
        if (player->gob_currentFrameIndex > 7) {
            iPlayerSoundRequest = SFX_CRAWL_STEP;
        }
    }
}
