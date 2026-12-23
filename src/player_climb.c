#include "gex.h"

/* 0x411160
   Begin of SideCrawl (0x3D): clinging to a wall (group 0x49 frame 4), snapped to the tile edge; on a climb
   object PlatSideCrawl; sound 0x6b */
void InitPlayerSideCrawl(GXPlayer *player)
{
    uint x;

    PlayerBeginState(player);
    if (pClimbObject != NULL) {
        InitPlayerPlatSideCrawl(player);
        return;
    }
    player->gob_state = PS_SideCrawl;
    player->gob_currentFrameGroup = 73;
    player->gob_currentFrameIndex = 4;
    player->gob_yVel = 0;
    player->gob_xVel = 0;
    /* Orientation 0-15: low 3 bits = angle in steps of 45 degrees, bit 3 = mirrored */
    player->gob_work0 = 0;
    iBumperChain = 0;
    switch (((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)) {
    case 0:
    case 0xc:
        x = player->gob_xpos | 0x1f0000;
        break;
    default:
        iPlayerSoundRequest = 107;
        PlayerSideCrawl(player);
        return;
    case 4:
    case 8:
        x = player->gob_xpos & 0xffe00000;
    }
    player->gob_xpos = x;
    iPlayerSoundRequest = 107;
    PlayerSideCrawl(player);
}

/* 0x411230
   Box of pClimbObject in fi, plus the top surface y at its left and right ends (sloped hit area); 0 without a
   climb object */
int PlayerGetClimbObjectTop(GXObject *unused, FrameInfo *fi, int *yLeft, int *yRight)
{
    int rightColumn;
    int leftColumn;
    GXContour *contour;

    if (pClimbObject != NULL) {
        if (CLD_ComputeAngleEdges(pClimbObject, fi) != 0) {
            *yLeft = fi->fi_top;
            *yRight = fi->fi_top;
            if ((fi->fi_frame->gxfrm_left & 2) != 0) {
                contour = fi->fi_frame->gxfrm_contour;
                leftColumn = 0;
                if (fi->fi_xflip != 0) {
                    leftColumn = contour->gxcon_width - 1;
                }
                if (contour->gxcon_data[leftColumn] != 0) {
                    *yLeft = contour->gxcon_yoffset + (contour->gxcon_data[leftColumn] - 1) * 0x10000 + fi->fi_ypos;
                }
                rightColumn = 0;
                if (fi->fi_xflip == 0) {
                    rightColumn = contour->gxcon_width - 1;
                }
                if (contour->gxcon_data[rightColumn] != 0) {
                    *yRight = contour->gxcon_yoffset + (contour->gxcon_data[rightColumn] - 1) * 0x10000 + fi->fi_ypos;
                }
            }
            return 1;
        }
    }
    return 0;
}

/* 0x4112E0
   Puts Gex on a corner of pClimbObject (bit 0 right side, bit 4 bottom); prints 'Non supported plat corner'
   for -1 */
void PlayerSnapToPlatformCorner(GXPlayer *player, uint corner)
{
    int yRight;
    int yLeft;
    FrameInfo box;

    if (corner == 0xffffffff) {
        DEBUG_PrintToDebugger("Error: Non supported plat corner!?!?\n");
        return;
    }
    if (PlayerGetClimbObjectTop(pClimbObject, &box, &yLeft, &yRight) != 0) {
        if ((corner & 1) != 0) {
            box.fi_left = box.fi_right - 0x1f0000;
        }
        player->gob_xpos = box.fi_left;
        if ((corner & 0x10) != 0) {
            player->gob_ypos = box.fi_bottom - 0x1f0000;
            return;
        }
        if ((corner & 1) != 0) {
            player->gob_ypos = yRight;
            return;
        }
        player->gob_ypos = yLeft;
    }
}

/* 0x411380
   PlatSideCrawl (0x50): crawl on pClimbObject (moves with it): to its ends Getup/Outside90, into tiles
   Inside90; falls when it is gone */
void PlayerPlatSideCrawl(GXPlayer *player)
{
    int x;
    M1Block *block;
    int y;
    int speed;
    int frameStep;
    int yRight;
    int yLeft;
    FrameInfo fi;
    int newYFlip;
    int newXRight;
    int newY;
    int newXLeft;
    uint edgeX;
    char backHeld;
    uint footY;
    bool idle;

    PlayerFollowClimbObject(player);
    if (abPadPressed.jump != 0 || bScriptNoCrawl != 0 || PlayerCheckStillOnWall(player) == 0) {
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
    frameStep = 0;
    speed = abPadHeld.run == 0 ? 0x50000 : 0x70000;
    idle = false;
    if (PlayerGetClimbObjectTop(pClimbObject, &fi, &yLeft, &yRight) == 0) {
        InitPlayerFalling(player);
        return;
    }
    x = player->gob_xpos;
    y = player->gob_ypos;
    backHeld = abPadHeld.up;
    /* Orientation (see InitPlayerSideCrawl). 0 and 8: up the wall, 4 and 12: down, 2 and 14: along the ceiling */
    switch (((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)) {
    case 0:
        if (abPadHeld.up != 0) {
            newY = y - speed - 0x180000;
            if (M1_GetSolidFlagsAt(pLevData, x, newY) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 0, 1);
            }
            else if (newY < yRight) {
                pClimbObject = NULL;
                InitPlayerSideGetup(player);
            }
            else {
                player->gob_xpos = x;
                player->gob_ypos = y - speed;
                frameStep = 1;
            }
            break;
        }
        if (abPadHeld.down != 0) {
            InitPlayerSideUTurn(player);
            break;
        }
        idle = true;
        break;
    default:
        break;
    case 2:
        backHeld = abPadHeld.left;
        if (abPadHeld.right != 0) {
            newXRight = x + speed + 0x180000;
            if (M1_GetSolidFlagsAt(pLevData, newXRight, y) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 1, 0);
            }
            else if (newXRight < fi.fi_right) {
                player->gob_xpos = x + speed;
                player->gob_ypos = y;
                frameStep = 1;
            }
            else {
                InitPlayerSideOutside90Trans(player);
            }
            break;
        }
        if (backHeld == 0) {
            idle = true;
        }
        else {
            InitPlayerSideUTurn(player);
        }
        break;
    case 4:
        if (abPadHeld.down != 0) {
            y += speed;
            footY = x + 0x10000;
            block = M1_GetBlockAt(pLevData, footY, y + 0x180000);
            if (block->blk_contourID != 0 &&
                (speed = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, footY & 0x1f0000)) != 0 &&
                speed - 0x10000 <= (int)((y + 0x180000U) & 0x1f0000)) {
                StartPlayerSideInside90TransFromFloor(player);
                return;
            }
            block = M1_GetBlockAt(pLevData, footY, y - 0x80000U);
            if (block->blk_contourID != 0 &&
                (speed = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, footY & 0x1f0000)) != 0 &&
                ((y - 0x80000U) & 0xffe00000) + speed - 0x10000 <= y + 0x180000U) {
                StartPlayerSideInside90TransFromFloor(player);
                return;
            }
            if (y + 0x180000 < fi.fi_bottom) {
                player->gob_xpos = x;
                player->gob_ypos = y;
                frameStep = 1;
            }
            else {
                InitPlayerSideOutside90Trans(player);
            }
            break;
        }
        if (backHeld == 0) {
            idle = true;
        }
        else {
            InitPlayerSideUTurn(player);
        }
        break;
    case 6:
        InitPlayerStand(player);
        break;
    case 8:
        backHeld = abPadHeld.down;
        if (abPadHeld.up != 0) {
            newYFlip = y - speed - 0x180000;
            if (M1_GetSolidFlagsAt(pLevData, x, newYFlip) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 0, 1);
            }
            else if (yLeft < newYFlip) {
                player->gob_xpos = x;
                player->gob_ypos = y - speed;
                frameStep = 1;
            }
            else {
                InitPlayerSideGetup(player);
            }
            break;
        }
        if (backHeld == 0) {
            idle = true;
        }
        else {
            InitPlayerSideUTurn(player);
        }
        break;
    case 10:
        InitPlayerDuck(player);
        break;
    case 0xc:
        if (abPadHeld.down != 0) {
            y += speed;
            edgeX = x - 0x10000;
            footY = y + 0x180000;
            block = M1_GetBlockAt(pLevData, edgeX, footY);
            if (block->blk_contourID != 0 &&
                (speed = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, edgeX & 0x1f0000)) != 0 &&
                speed - 0x10000 <= (int)(footY & 0x1f0000)) {
                StartPlayerSideInside90TransFromFloor(player);
                return;
            }
            block = M1_GetBlockAt(pLevData, edgeX, y - 0x80000U);
            if (block->blk_contourID != 0 &&
                (speed = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, edgeX & 0x1f0000)) != 0 &&
                ((y - 0x80000U) & 0xffe00000) + speed - 0x10000 <= footY) {
                StartPlayerSideInside90TransFromFloor(player);
                return;
            }
            if ((int)footY < fi.fi_bottom) {
                player->gob_xpos = x;
                player->gob_ypos = y;
                frameStep = 1;
            }
            else {
                InitPlayerSideOutside90Trans(player);
            }
            break;
        }
        if (backHeld == 0) {
            idle = true;
        }
        else {
            InitPlayerSideUTurn(player);
        }
        break;
    case 0xe:
        backHeld = abPadHeld.right;
        if (abPadHeld.left != 0) {
            newXLeft = x - speed - 0x180000;
            if (M1_GetSolidFlagsAt(pLevData, newXLeft, y) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 1, 0);
            }
            else if (fi.fi_left < newXLeft) {
                player->gob_xpos = x - speed;
                player->gob_ypos = y;
                frameStep = 1;
            }
            else {
                InitPlayerSideOutside90Trans(player);
            }
            break;
        }
        if (backHeld == 0) {
            idle = true;
        }
        else {
            InitPlayerSideUTurn(player);
        }
    }
    if (idle) {
        if (player->gob_currentFrameGroup != 88) {
            player->gob_currentFrameGroup = 88;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        x = player->gob_work0;
        player->gob_work0 = x + 0x4000;
        if (player->gob_work0 > 0x10000) {
            player->gob_work0 = x - 0xc000;
            player->gob_currentFrameIndex++;
        }
    }
    else if (frameStep != 0) {
        if (player->gob_currentFrameGroup != 73) {
            player->gob_currentFrameGroup = 73;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        x = player->gob_work0;
        player->gob_work0 = x + 0x10000;
        if (player->gob_work0 > 0x10000) {
            player->gob_work0 = x;
            frameStep += player->gob_currentFrameIndex;
            player->gob_currentFrameIndex = frameStep;
            if (frameStep < 0) {
                player->gob_currentFrameIndex = 7;
                iPlayerSoundRequest = 107;
                return;
            }
            if (frameStep > 7) {
                iPlayerSoundRequest = 107;
            }
        }
    }
}

/* 0x411A40
   Begin of PlatSideCrawl (0x50): clinging to a climb object (group 0x49 frame 4), sound 0x6b */
void InitPlayerPlatSideCrawl(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_yVel = 0;
    player->gob_xVel = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_PlatSideCrawl;
    player->gob_currentFrameGroup = 73;
    player->gob_currentFrameIndex = 4;
    iPlayerSoundRequest = 107;
    PlayerPlatSideCrawl(player);
}

/* 0x411A90
   SideInside45Trans (0x3E): 4 frames moved by aSideIn45Steps, then the new orientation and SideCrawl */
void PlayerSideInside45Trans(GXPlayer *player)
{
    int value;
    int frame;
    uint y;
    uint orient;
    uint x;
    E_OB flags;
    uint snapX;

    if (PlayerRecordCrushSide(player) != 0) {
        value = player->gob_work0;
        player->gob_work0 = value + 0x8000;
        if (player->gob_work0 > 0x10000) {
            frame = player->gob_currentFrameIndex;
            orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
            player->gob_work0 = value - 0x8000;
            player->gob_currentFrameIndex = frame + 1;
            x = aSideIn45Steps[aSideIn45Rows[orient].xy_x][frame + 1] + player->gob_xpos;
            player->gob_xpos = x;
            y = aSideIn45Steps[aSideIn45Rows[orient].xy_y][frame + 1] + player->gob_ypos;
            player->gob_ypos = y;
            if (frame + 1 > 3) {
                orient = aSideIn45Orient[orient];
                flags = player->gob_flags & ~OB_FLIPX;
                player->gob_flags = flags;
                player->gob_angle = (orient & 7) << 21;
                if ((orient & 8) != 0) {
                    player->gob_flags = flags | OB_FLIPX;
                }
                x &= 0xffe00000;
                y &= 0xffe00000;
                player->gob_xpos = x;
                snapX = aSideSnapOut[orient].xy_x;
                player->gob_ypos = y;
                player->gob_xpos = snapX | x;
                player->gob_ypos = aSideSnapOut[orient].xy_y | y;
                InitPlayerSideCrawl(player);
            }
        }
    }
}

/* 0x411B90
   Begin of SideInside45Trans (0x3E): crawling into a 45-degree slope (group 0x4f) */
void InitPlayerSideInside45Trans(GXPlayer *player)
{
    uint x;
    uint y;
    uint orient;

    PlayerBeginState(player);
    player->gob_state = PS_SideInside45Trans;
    player->gob_currentFrameGroup = 79;
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    player->gob_work0 = 0;
    player->gob_currentFrameIndex = 0;
    x = player->gob_xpos & 0xffe00000;
    player->gob_xpos = x;
    x |= aSideSnapIn[orient].xy_x;
    y = player->gob_ypos & 0xffe00000;
    player->gob_xpos = x;
    player->gob_ypos = y;
    y |= aSideSnapIn[orient].xy_y;
    player->gob_ypos = y;
    player->gob_xpos = aSideIn45Steps[aSideIn45Rows[orient].xy_x][0] + x;
    player->gob_ypos = aSideIn45Steps[aSideIn45Rows[orient].xy_y][0] + y;
    PlayerSideInside45Trans(player);
}

/* 0x411C40
   SideInside45TransBackward (0x3F): unused in this build (empty) */
void PlayerSideInside45TransBackward(GXPlayer *player)
{
}

/* 0x411C50
   Begin of SideInside45TransBackward (0x3F): unused in this build (empty) */
void InitPlayerSideInside45TransBackward(GXPlayer *player)
{
}

/* 0x411C60
   SideOutside45Trans (0x40): 4 frames moved by aSideOut45Steps, then the new orientation and SideCrawl */
void PlayerSideOutside45Trans(GXPlayer *player)
{
    int value;
    int frame;
    uint y;
    E_OB flags;
    uint x;
    uint orient;
    uint snapX;

    if (PlayerRecordCrushSide(player) != 0) {
        value = player->gob_work0;
        player->gob_work0 = value + 0x8000;
        if (player->gob_work0 > 0x10000) {
            frame = player->gob_currentFrameIndex;
            orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
            player->gob_work0 = value - 0x8000;
            player->gob_currentFrameIndex = frame + 1;
            x = aSideOut45Steps[aSideOut45Rows[orient].xy_x][frame + 1] + player->gob_xpos;
            player->gob_xpos = x;
            y = aSideOut45Steps[aSideOut45Rows[orient].xy_y][frame + 1] + player->gob_ypos;
            player->gob_ypos = y;
            if (frame + 1 > 3) {
                orient = aSideOut45Orient[orient];
                flags = player->gob_flags & ~OB_FLIPX;
                player->gob_flags = flags;
                player->gob_angle = (orient & 7) << 21;
                if ((orient & 8) != 0) {
                    player->gob_flags = flags | OB_FLIPX;
                }
                x &= 0xffe00000;
                y &= 0xffe00000;
                player->gob_xpos = x;
                snapX = aSideSnapOut[orient].xy_x;
                player->gob_ypos = y;
                player->gob_xpos = snapX | x;
                player->gob_ypos = aSideSnapOut[orient].xy_y | y;
                InitPlayerSideCrawl(player);
            }
        }
    }
}

/* 0x411D70
   Begin of SideOutside45Trans (0x40): crawling over a 45-degree edge (group 0x50) */
void InitPlayerSideOutside45Trans(GXPlayer *player)
{
    uint x;
    uint y;
    uint orient;

    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    PlayerBeginState(player);
    player->gob_work0 = 0;
    player->gob_currentFrameIndex = 0;
    player->gob_state = PS_SideOutside45Trans;
    player->gob_currentFrameGroup = 80;
    x = player->gob_xpos & 0xffe00000;
    player->gob_xpos = x;
    x |= aSideSnapIn[orient].xy_x;
    y = player->gob_ypos & 0xffe00000;
    player->gob_xpos = x;
    player->gob_ypos = y;
    y |= aSideSnapIn[orient].xy_y;
    player->gob_ypos = y;
    player->gob_xpos = aSideOut45Steps[aSideOut45Rows[orient].xy_x][0] + x;
    player->gob_ypos = aSideOut45Steps[aSideOut45Rows[orient].xy_y][0] + y;
    PlayerSideOutside45Trans(player);
}

/* 0x411E20
   SideOutside45TransBackward (0x41): unused in this build (empty) */
void PlayerSideOutside45TransBackward(GXPlayer *player)
{
}

/* 0x411E30
   Begin of SideOutside45TransBackward (0x41): unused in this build (empty) */
void InitPlayerSideOutside45TransBackward(GXPlayer *player)
{
}

/* 0x411E40
   SideInside90Trans (0x42): concave corner: 4 frames moved by aSideIn90Steps, then the new orientation,
   snapped to the tile or climb object (gob_work4/5), and SideCrawl */
void PlayerSideInside90Trans(GXPlayer *player)
{
    int value;
    uint x;
    E_OB flags;
    uint orient;
    FrameInfo fi;

    PlayerFollowClimbObject(player);
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    /* Next frame every 2 ticks */
    if (player->gob_work0 <= 0x10000) {
        return;
    }
    player->gob_work0 = value - 0x8000;
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    value = player->gob_currentFrameIndex;
    player->gob_currentFrameIndex = value + 1;
    x = aSideIn90Steps[aSideIn90Rows[orient].xy_x][value + 1] + player->gob_xpos;
    player->gob_xpos = x;
    player->gob_ypos += aSideIn90Steps[aSideIn90Rows[orient].xy_y][value + 1];
    if (value + 1 < 4) {
        return;
    }
    /* After the last frame: orientation on the new wall */
    orient = aSideIn90Orient[orient];
    flags = player->gob_flags & ~OB_FLIPX;
    player->gob_angle = (orient & 7) << 21;
    player->gob_flags = flags;
    if ((orient & 8) != 0) {
        player->gob_flags = flags | OB_FLIPX;
    }
    /* Snap x to the wall: 2 = edge of the climb object, else the tile */
    if (player->gob_work4 != 0) {
        if (player->gob_work4 == 2) {
            if (pClimbObject == NULL || CLD_ComputeAngleEdges(pClimbObject, &fi) == 0) {
                goto LAB_00411f6f;
            }
            if (orient == 0) {
                fi.fi_left = fi.fi_right;
            }
        }
        else {
            x &= 0xffe00000;
            player->gob_xpos = x;
            fi.fi_left = aSideIn90Snap[orient].xy_x | x;
        }
        player->gob_xpos = fi.fi_left;
    }
LAB_00411f6f:
    /* The same for y */
    if (player->gob_work5 != 0) {
        if (player->gob_work5 == 2) {
            if (pClimbObject == NULL || CLD_ComputeAngleEdges(pClimbObject, &fi) == 0) {
                InitPlayerSideCrawl(player);
                return;
            }
        }
        else {
            x = player->gob_ypos & 0xffe00000;
            player->gob_ypos = x;
            fi.fi_bottom = aSideIn90Snap[orient].xy_y | x;
        }
        player->gob_ypos = fi.fi_bottom;
    }
    InitPlayerSideCrawl(player);
}

/* 0x411FD0
   Begin of SideInside90Trans (0x42), never used: only prints 'Error:InitPlayerSideInside90Trans, invalid'. The
   real begin is StartPlayerSideInside90Trans
   [OFFICIAL_STRING] */
void InitPlayerSideInside90Trans(GXPlayer *player)
{
    PlayerBeginState(player);
    DEBUG_PrintToDebugger("Error:InitPlayerSideInside90Trans, invalid\n");
}

/* 0x411FF0
   Enters SideInside90Trans (concave 90 degree corner), optionally snapping x/y to the tile grid */
void StartPlayerSideInside90Trans(GXPlayer *player, int snapX, int snapY)
{
    uint tileX;
    uint tileY;
    uint orient;
    int stepY;

    PlayerBeginState(player);
    player->gob_state = PS_SideInside90Trans;
    player->gob_currentFrameGroup = 81;
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    player->gob_work0 = 0;
    player->gob_currentFrameIndex = 0;
    if (snapX == 1) {
        tileX = player->gob_xpos & 0xffe00000;
        player->gob_xpos = tileX;
        player->gob_xpos = aSideSnapIn[orient].xy_x | tileX;
    }
    if (snapY == 1) {
        tileY = player->gob_ypos & 0xffe00000;
        player->gob_ypos = tileY;
        player->gob_ypos = aSideSnapIn[orient].xy_y | tileY;
    }
    player->gob_xpos += aSideIn90Steps[aSideIn90Rows[orient].xy_x][0];
    stepY = aSideIn90Steps[aSideIn90Rows[orient].xy_y][0];
    /* work4/5: how x/y are snapped at the end (0 = not, 2 = other side of the tile) */
    player->gob_work4 = snapX;
    player->gob_ypos += stepY;
    player->gob_work5 = snapY;
    PlayerSideInside90Trans(player);
}

/* 0x4120C0
   Enters SideInside90Trans from the floor: Gex walks into a climbable wall */
void StartPlayerSideInside90TransFromFloor(GXPlayer *player)
{
    uint tileX;
    int groundY;
    uint orient;
    uint wallX;
    int stepY;

    PlayerBeginState(player);
    player->gob_work0 = 0;
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    player->gob_currentFrameIndex = 0;
    player->gob_state = PS_SideInside90Trans;
    player->gob_currentFrameGroup = 81;
    tileX = player->gob_xpos & 0xffe00000;
    player->gob_xpos = tileX;
    wallX = aSideSnapIn[orient].xy_x | tileX;
    player->gob_ypos += 0x200000;
    player->gob_xpos = wallX;
    player->gob_xpos = (orient == 4 ? -0x10000 : 0x10000) + wallX;
    PlayerFollowGround(pLevData, player);
    groundY = player->gob_ypos - 0x180000;
    player->gob_xpos = wallX;
    player->gob_ypos = groundY;
    player->gob_xpos = aSideIn90Steps[aSideIn90Rows[orient].xy_x][player->gob_currentFrameIndex] + wallX;
    stepY = aSideIn90Steps[aSideIn90Rows[orient].xy_y][player->gob_currentFrameIndex];
    player->gob_work4 = 0;
    player->gob_ypos = stepY + groundY;
    player->gob_work5 = 0;
    PlayerSideInside90Trans(player);
}

/* 0x4121B0
   SideInside90Trans around a corner of pClimbObject */
void StartPlayerSideInside90TransOnObject(GXPlayer *player, int alongX, int alongY)
{
    FrameInfo box;

    PlayerBeginState(player);
    if (pClimbObject != NULL) {
        if (CLD_ComputeAngleEdges(pClimbObject, &box) != 0) {
            if (alongX != 0) {
                if ((((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)) == 0xe) {
                    box.fi_left = box.fi_right + 0x180000;
                }
                else {
                    box.fi_left -= 0x180000;
                }
                player->gob_xpos = box.fi_left;
            }
            if (alongY != 0) {
                player->gob_ypos = box.fi_bottom + 0x180000;
            }
            StartPlayerSideInside90Trans(player, alongX == 0 ? 0 : 2, alongY == 0 ? 0 : 2);
        }
    }
}

/* 0x412270
   SideInside90TransBackward (0x43): unused in this build (empty) */
void PlayerSideInside90TransBackward(GXPlayer *player)
{
}

/* 0x412280
   Begin of SideInside90TransBackward (0x43): unused in this build (empty) */
void InitPlayerSideInside90TransBackward(GXPlayer *player)
{
}

/* 0x412290
   SideOutside90Trans (0x44): 4 frames moved by aSideOut90Steps, then the new orientation and SideCrawl */
void PlayerSideOutside90Trans(GXPlayer *player)
{
    int value;
    uint y;
    E_OB flags;
    uint x;
    uint orient;

    if (PlayerRecordCrushSide(player) != 0) {
        PlayerFollowClimbObject(player);
        value = player->gob_work0;
        player->gob_work0 = value + 0x8000;
        if (player->gob_work0 > 0x10000) {
            player->gob_work0 = value - 0x8000;
            orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
            value = player->gob_currentFrameIndex;
            player->gob_currentFrameIndex = value + 1;
            x = aSideOut90Steps[aSideOut90Rows[orient].xy_x][value + 1] + player->gob_xpos;
            player->gob_xpos = x;
            y = aSideOut90Steps[aSideOut90Rows[orient].xy_y][value + 1] + player->gob_ypos;
            player->gob_ypos = y;
            if (value + 1 > 3) {
                orient = aSideOut90Orient[orient];
                flags = player->gob_flags & ~OB_FLIPX;
                player->gob_flags = flags;
                player->gob_angle = (orient & 7) << 21;
                if ((orient & 8) != 0) {
                    player->gob_flags = flags | OB_FLIPX;
                }
                if (pClimbObject == NULL) {
                    player->gob_xpos = x & 0xffe00000;
                    player->gob_ypos = y & 0xffe00000;
                }
                else {
                    PlayerSnapToPlatformCorner(player, aSidePlatCornerOut[orient]);
                }
                player->gob_xpos += aSideSnapOut[orient].xy_x;
                player->gob_ypos += aSideSnapOut[orient].xy_y;
                InitPlayerSideCrawl(player);
            }
        }
    }
}

/* 0x4123C0
   Begin of SideOutside90Trans (0x44): crawling round a convex corner (group 0x52), tile or climb object corner */
void InitPlayerSideOutside90Trans(GXPlayer *player)
{
    int y;
    int x;
    uint orient;

    PlayerBeginState(player);
    player->gob_state = PS_SideOutside90Trans;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = 82;
    player->gob_currentFrameIndex = 0;
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    if (pClimbObject == NULL) {
        player->gob_xpos &= 0xffe00000;
        player->gob_ypos &= 0xffe00000;
    }
    else {
        PlayerSnapToPlatformCorner(player, aSidePlatCornerIn[orient]);
    }
    x = aSideSnapIn[orient].xy_x + player->gob_xpos;
    player->gob_xpos = x;
    y = aSideSnapIn[orient].xy_y + player->gob_ypos;
    player->gob_ypos = y;
    player->gob_xpos = aSideOut90Steps[aSideOut90Rows[orient].xy_x][player->gob_currentFrameIndex] + x;
    player->gob_ypos = aSideOut90Steps[aSideOut90Rows[orient].xy_y][player->gob_currentFrameIndex] + y;
    PlayerSideOutside90Trans(player);
}

/* 0x4124A0
   SideOutside90TransBackward (0x45): unused in this build (empty) */
void PlayerSideOutside90TransBackward(GXPlayer *player)
{
}

/* 0x4124B0
   Begin of SideOutside90TransBackward (0x45): unused in this build (empty) */
void InitPlayerSideOutside90TransBackward(GXPlayer *player)
{
}

/* 0x4124C0
   SideGetup (0x46): climb-up frames moved by aSideGetupX/Y; then Stand (on pClimbObject as platform) */
void PlayerSideGetup(GXPlayer *player)
{
    int dx;
    int frame;
    int yLeft;
    int yRight;
    FrameInfo fi;

    if (PlayerRecordCrushSide(player) != 0) {
        player->gob_work0++;
        if (player->gob_work0 > 1) {
            frame = player->gob_currentFrameIndex + 1;
            player->gob_currentFrameIndex = frame;
            player->gob_work0 = 0;
            dx = aSideGetupX[frame];
            if ((player->gob_flags & OB_FLIPX) == 0) {
                dx = -dx;
            }
            player->gob_xpos += dx;
            player->gob_ypos += aSideGetupY[frame];
            if (frame > 3) {
                if (pClimbObject != NULL) {
                    PlayerGetClimbObjectTop(pClimbObject, &fi, &yLeft, &yRight);
                    player->gob_platHitType = 0;
                    player->gob_topEdge = 1;
                    player->gob_platform = pClimbObject;
                    pClimbObject = NULL;
                }
                PlayerFollowGround(pLevData, player);
                InitPlayerStand(player);
            }
        }
    }
}

/* 0x4125B0
   Begin of SideGetup (0x46): climbing up from a wall onto the floor above (group 0x4d) */
void InitPlayerSideGetup(GXPlayer *player)
{
    int dx;

    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_SideGetup;
    player->gob_currentFrameGroup = 77;
    if ((((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)) == 8) {
        player->gob_flags |= OB_FLIPX;
    }
    dx = aSideGetupX[0];
    if ((player->gob_flags & OB_FLIPX) == 0) {
        dx = -aSideGetupX[0];
    }
    player->gob_xpos += dx;
    player->gob_ypos += aSideGetupY[0];
    PlayerSideGetup(player);
}

/* 0x412630
   SideUTurn (0x47): 4 turn frames, then the aSideUTurnOrient orientation and SideCrawl; jump leaves */
void PlayerSideUTurn(GXPlayer *player)
{
    int value;
    int frame;
    uint newOrient;
    E_OB flags;

    if (bScriptNoCrawl == 0 && abPadPressed.jump == 0) {
        if (PlayerRecordCrushSide(player) != 0) {
            PlayerFollowClimbObject(player);
            value = player->gob_work0;
            player->gob_work0 = value + 0x10000;
            if (player->gob_work0 > 0x10000) {
                frame = player->gob_currentFrameIndex + 1;
                player->gob_work0 = value;
                player->gob_currentFrameIndex = frame;
                if ((player->gob_work1 & 0x10) != 0) {
                    newOrient = player->gob_work1 & 0xf;
                    player->gob_xpos += aSideStepDir[newOrient].xy_x * -0x50000;
                    player->gob_ypos += aSideStepDir[newOrient].xy_y * -0x50000;
                }
                if (frame > 3) {
                    flags = player->gob_flags & ~OB_FLIPX;
                    newOrient = aSideUTurnOrient[((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)];
                    player->gob_flags = flags;
                    player->gob_angle = (newOrient & 7) << 21;
                    if ((newOrient & 8) != 0) {
                        player->gob_flags = flags | OB_FLIPX;
                    }
                    InitPlayerSideCrawl(player);
                }
            }
        }
    }
    else {
        InitPlayerSideJump(player);
    }
}

/* 0x412750
   Begin of SideUTurn (0x47): turning round on a wall (group 0x4e); gob_work1 = orientation | 0x10 when it must
   nudge 5 px */
void InitPlayerSideUTurn(GXPlayer *player)
{
    uint value;
    E_TILE tileFlags;
    uint orient;

    PlayerBeginState(player);
    player->gob_state = PS_SideUTurn;
    player->gob_currentFrameGroup = 78;
    value = player->gob_angle >> 21;
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | value;
    player->gob_work0 = 0;
    player->gob_work1 = 0;
    player->gob_currentFrameIndex = 0;
    if ((value & 1) == 0 && pClimbObject == NULL) {
        tileFlags = M1_GetSolidFlagsAt(pLevData, aSideStepDir[orient].xy_x * 0x2d0000 + player->gob_xpos,
                                       aSideStepDir[orient].xy_y * 0x2d0000 + player->gob_ypos);
        /* BUG: 0x15 is a tile attribute number (inside corner), but these are flags, so this is never true */
        if (tileFlags == 0x15) {
            /* work1 = new orientation, 0x10 = nudge 5 px */
            player->gob_work1 = orient | 0x10;
        }
    }
    PlayerSideUTurn(player);
}

/* 0x412800
   PlatSideGetup (0x4F): unused in this build (empty) */
void PlayerPlatSideGetup(GXPlayer *player)
{
}

/* 0x412810
   Begin of PlatSideGetup (0x4F): unused: only sets the state */
void InitPlayerPlatSideGetup(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_PlatSideGetup;
    PlayerPlatSideGetup(player);
}

/* 0x412830
   PlatSideOutside90Trans (0x51): unused in this build (empty) */
void PlayerPlatSideOutside90Trans(GXPlayer *player)
{
}

/* 0x412840
   Begin of PlatSideOutside90Trans (0x51): unused: only sets the state */
void InitPlayerPlatSideOutside90Trans(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_PlatSideOutside90Trans;
    PlayerPlatSideOutside90Trans(player);
}

/* 0x412860
   PlatSideOutside90TransBackward (0x52): unused in this build (empty) */
void PlayerPlatSideOutside90TransBackward(GXPlayer *player)
{
}

/* 0x412870
   Begin of PlatSideOutside90TransBackward (0x52): unused in this build (empty) */
void InitPlayerPlatSideOutside90TransBackward(GXPlayer *player)
{
}

/* 0x412880
   SideTongueLash (0x3A): wall tongue, 12 frames, then SideCrawl or SideSwallow; tail SideSpin, jump leaves */
void PlayerSideTongueLash(GXPlayer *player)
{
    int value;

    if ((abPadPressed.tail == 0 && abPadPressed.jump == 0) || abPadPressed.tongue != 0) {
        if (PlayerRecordCrushSide(player) != 0) {
            PlayerFollowClimbObject(player);
            value = player->gob_work0;
            player->gob_work0 = value + 0x10000;
            if (player->gob_work0 >= 0x10000) {
                player->gob_work0 = value;
                player->gob_currentFrameIndex++;
                if (player->gob_currentFrameIndex > 12) {
                    PlayerClearMouthFull();
                    if (pEatenObject == NULL) {
                        InitPlayerSideCrawl(player);
                        return;
                    }
                    InitPlayerSideSwallow(player);
                    return;
                }
                PlayerBreatheOrSpit(player);
            }
            PlayerHoldEatenObject(player);
        }
        return;
    }
    PlayerClearMouthFull();
    if (pEatenObject != NULL) {
        InitPlayerSideSwallow(player);
        return;
    }
    if (abPadPressed.jump == 0) {
        InitPlayerSideSpin(player);
        return;
    }
    InitPlayerSideJump(player);
}

/* 0x412960
   Begin of SideTongueLash (0x3A): tongue on a wall (group 0x4a); holding away from the wall uses
   SideTongueLash90 */
void InitPlayerSideTongueLash(GXPlayer *player)
{
    uint awayDir;
    int padDir;
    uint wallDir;

    padDir = iPadDirection;
    wallDir = aSideWallDir[((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)];
    PlayerBeginState(player);
    if (padDir != 0) {
        awayDir = 0;
        if (padDir != 0) {
            awayDir = ((padDir + 3U) & 7) + 1;
        }
        if (wallDir == awayDir || (wallDir & 7) + 1 == awayDir || ((wallDir - 2) & 7) + 1 == awayDir) {
            InitPlayerSideTongueLash90(player);
            return;
        }
    }
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_SideTongueLash;
    player->gob_currentFrameGroup = 74;
    /* work2 = shots fired in this state */
    player->gob_work2 = 0;
    PlayerSideTongueLash(player);
}

/* 0x412A00
   Face crawl: angle from the d-pad (up 0, right 0x400000, down 0x800000, left 0xc00000), else gob_angle */
int PlayerFaceInputAngle(GXPlayer *player)
{
    if (abPadHeld.up != 0) {
        return 0;
    }
    if (abPadHeld.down != 0) {
        return 0x800000;
    }
    if (abPadHeld.left != 0) {
        return 0xc00000;
    }
    if (abPadHeld.right == 0) {
        return player->gob_angle;
    }
    return 0x400000;
}

/* 0x412A50
   FaceSpin (0x33): face spin wind-up, hitboxes on, breaks tiles; then FaceSpinAround; jump or bScriptNoCrawl
   leaves the wall */
void PlayerFaceSpin(GXPlayer *player)
{
    int frameTime;

    PlayerFollowFacePlatform(player);
    if (bScriptNoCrawl != 0 || abPadPressed.jump != 0) {
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerFaceTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    frameTime = player->gob_work0;
    player->gob_work0 = frameTime + 0x8000;
    if (player->gob_work0 >= 0x10000) {
        player->gob_work0 = frameTime - 0x8000;
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex < 3) {
            PlayerBreakTilesAtHotspots(player);
        }
        else {
            InitPlayerFaceSpinAround(player);
        }
    }
    bDrawFaceShadow = 1;
}

/* 0x412AF0
   Begin of FaceSpin (0x33): tail spin wind-up on a face wall (group 0x45) */
void InitPlayerFaceSpin(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_work0 = 0;
    /* work1 = rounds, work3 = tail pressed again */
    player->gob_work1 = 0;
    player->gob_work3 = 0;
    player->gob_state = PS_FaceSpin;
    player->gob_currentFrameGroup = 69;
    player->gob_currentFrameIndex = 0;
    PlayerFaceSpin(player);
}

/* 0x412B30
   FaceWiggle (0x36): unused (empty) */
void PlayerFaceWiggle(GXPlayer *player)
{
}

/* 0x412B40
   Begin of FaceWiggle (0x36): unused (empty) */
void InitPlayerFaceWiggle(GXPlayer *player)
{
}

/* 0x412B50
   FaceSpinAround (0x34): spinning on a face wall (sprite rotates 0x3c0000 a frame); a new tail press keeps
   spinning, the 3rd round plays sound 0x6a; then FaceUnspin */
void PlayerFaceSpinAround(GXPlayer *player)
{
    uint angle;

    PlayerFollowFacePlatform(player);
    if (bScriptNoCrawl != 0 || abPadPressed.jump != 0) {
        /* Stopped early: back to where the spin began */
        player->gob_xpos = player->gob_work4;
        player->gob_ypos = player->gob_work5;
        player->gob_angle = (player->gob_angle + 0x200000U) & 0xc00000;
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        player->gob_xpos = player->gob_work4;
        player->gob_ypos = player->gob_work5;
        player->gob_angle = (player->gob_angle + 0x200000U) & 0xc00000;
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    if (abPadHeld.tail == 0) {
        player->gob_work3 = 1;
    }
    angle = ((player->gob_flags & OB_FLIPX) == 0 ? -0x3c0000 : 0x3c0000) + player->gob_angle;
    player->gob_angle = angle;
    player->gob_angle = angle & 0xff0000;
    player->gob_work0++;
    if (player->gob_work0 > 8) {
        player->gob_work0 = 0;
        /* Tail must be held through a whole turn to go on */
        if (abPadHeld.tail == 0 || player->gob_work3 == 0) {
            player->gob_xpos = player->gob_work4;
            player->gob_ypos = player->gob_work5;
            InitPlayerFaceUnspin(player);
            return;
        }
        player->gob_work3 = 0;
        player->gob_work1++;
        /* From the third turn on: faster picture and sound */
        if (player->gob_work1 == 3) {
            player->gob_currentFrameIndex = 4;
            iPlayerSoundRequest = 106;
        }
        else {
            iPlayerSoundRequest = 103;
        }
        PlayerBreakTilesAtHotspots(player);
    }
    bDrawFaceShadow = 1;
}

/* 0x412D00
   Begin of FaceSpinAround (0x34): face spin: saves the angle and position (gob_work4/5), nudges onto the wall,
   spin sound 0x67 */
void InitPlayerFaceSpinAround(GXPlayer *player)
{
    int dx;
    int dy;
    uint quadrant;
    int x;
    int y;

    PlayerBeginState(player);
    iFaceSpinAngle = player->gob_angle;
    player->gob_state = PS_FaceSpinAround;
    player->gob_work0 = 0;
    x = player->gob_xpos;
    y = player->gob_ypos;
    player->gob_currentFrameGroup = 69;
    quadrant = ((player->gob_angle + 0x200000U) & 0xc00000) >> 22;
    player->gob_currentFrameIndex = 3;
    dx = aFaceSpinNudge[quadrant].dx;
    dy = aFaceSpinNudge[quadrant].dy;
    do {
        player->gob_xpos = x + dx;
        player->gob_ypos = y + dy;
        if (PlayerOnFaceWall(player) != 0) {
            break;
        }
        dx += aFaceSpinNudge[quadrant].stepX;
        dy += aFaceSpinNudge[quadrant].stepY;
    } while (dx != 0 || dy != 0);
    /* work4/5 = position before the nudge, restored every frame */
    player->gob_work4 = x;
    player->gob_work5 = y;
    iPlayerSoundRequest = 103;
    PlayerFaceSpinAround(player);
}

/* 0x412DE0
   FaceUnspin (0x35): face spin wind-down to frame 7, then FaceStick */
void PlayerFaceUnspin(GXPlayer *player)
{
    int value;

    PlayerFollowFacePlatform(player);
    if (bScriptNoCrawl != 0 || abPadPressed.jump != 0) {
        player->gob_angle = (player->gob_angle + 0x200000U) & 0xc00000;
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        player->gob_angle = (player->gob_angle + 0x200000U) & 0xc00000;
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    player->gob_angle = iFaceSpinAngle;
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 >= 0x10000) {
        player->gob_work0 = value - 0x8000;
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex < 8) {
            PlayerBreakTilesAtHotspots(player);
        }
        else {
            InitPlayerFaceStick(player);
        }
    }
    bDrawFaceShadow = 1;
}

/* 0x412EE0
   Begin of FaceUnspin (0x35): end of the face spin (group 0x45 frame 5): ends facing the held direction */
void InitPlayerFaceUnspin(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_FaceUnspin;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = 69;
    player->gob_currentFrameIndex = 5;
    player->gob_angle = iFaceSpinAngle;
    iFaceSpinAngle = PlayerFaceInputAngle(player);
    PlayerFaceUnspin(player);
}

/* 0x412F40
   SideTongueLash90 (0x3B): tongue out from the wall at half speed, 7 frames */
void PlayerSideTongueLash90(GXPlayer *player)
{
    int value;

    if ((abPadPressed.tail == 0 && abPadPressed.jump == 0) || abPadPressed.tongue != 0) {
        if (PlayerRecordCrushSide(player) != 0) {
            PlayerFollowClimbObject(player);
            value = player->gob_work0;
            player->gob_work0 = value + 0x8000;
            if (player->gob_work0 >= 0x10000) {
                player->gob_work0 = value - 0x8000;
                if (player->gob_work3 == 0 || player->gob_currentFrameIndex != 1) {
                    player->gob_currentFrameIndex++;
                }
                else {
                    player->gob_currentFrameIndex = 7;
                }
                if (player->gob_currentFrameIndex > 7) {
                    PlayerClearMouthFull();
                    if (pEatenObject == NULL) {
                        InitPlayerSideCrawl(player);
                        return;
                    }
                    InitPlayerSideSwallow(player);
                    return;
                }
                PlayerBreatheOrSpit(player);
            }
            PlayerHoldEatenObject(player);
        }
        return;
    }
    PlayerClearMouthFull();
    if (pEatenObject != NULL) {
        InitPlayerSideSwallow(player);
        return;
    }
    if (abPadPressed.jump == 0) {
        InitPlayerSideSpin(player);
        return;
    }
    InitPlayerSideJump(player);
}

/* 0x413050
   Begin of SideTongueLash90 (0x3B): tongue straight out from the wall (group 0x53); short version at a 0x57
   tile */
void InitPlayerSideTongueLash90(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_work2 = 0;
    player->gob_state = PS_SideTongueLash90;
    player->gob_currentFrameGroup = 83;
    /* Attribute 0x57: short tongue */
    /* work3 = 1: short version, stops after frame 1 */
    player->gob_work3 = PlayerAtNoLeapTile(player);
    PlayerSideTongueLash90(player);
}

/* 0x4130A0
   SideSpin (0x48): wall spin wind-up, hitboxes on; then SideSpinAround */
void PlayerSideSpin(GXPlayer *player)
{
    int value;

    if (bScriptNoCrawl != 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.jump != 0 || PlayerCheckStillOnWall(player) == 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerSideTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    PlayerFollowClimbObject(player);
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 < 0x10000) {
        return;
    }
    player->gob_work0 = value - 0x8000;
    player->gob_currentFrameIndex++;
    if (player->gob_currentFrameIndex < 3) {
        PlayerBreakTilesAtHotspots(player);
        return;
    }
    InitPlayerSideSpinAround(player);
}

/* 0x413170
   Begin of SideSpin (0x48): tail on a wall: towards the wall SideSlap, away from it SideTailWhap, else a spin
   (group 0x55) */
void InitPlayerSideSpin(GXPlayer *player)
{
    uint wallDirCw;
    uint wallDirCcw;
    uint awayDir;
    int padDir;
    uint wallDir;

    padDir = iPadDirection;
    wallDir = aSideWallDir[((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)];
    PlayerBeginState(player);
    wallDirCw = (wallDir & 7) + 1;
    wallDirCcw = ((wallDir - 2) & 7) + 1;
    if (wallDir == padDir || padDir == wallDirCw || padDir == wallDirCcw) {
        InitPlayerSideSlap(player);
        return;
    }
    awayDir = 0;
    if (padDir != 0) {
        awayDir = ((padDir + 3U) & 7) + 1;
    }
    if (wallDir == awayDir || awayDir == wallDirCw || awayDir == wallDirCcw) {
        InitPlayerSideTailWhap(player);
        return;
    }
    player->gob_state = PS_SideSpin;
    player->gob_work0 = 0;
    player->gob_work1 = 0;
    /* work3 = tail pressed again */
    player->gob_work3 = 0;
    player->gob_currentFrameIndex = 0;
    player->gob_currentFrameGroup = 85;
    PlayerSideSpin(player);
}

/* 0x413230
   SideSpinAround (0x49): wall spin frames 3-8, repeated while tail is pressed again; then SideUnspin */
void PlayerSideSpinAround(GXPlayer *player)
{
    int value;

    if (bScriptNoCrawl != 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.jump != 0 || PlayerCheckStillOnWall(player) == 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerSideTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    PlayerFollowClimbObject(player);
    if (abPadHeld.tail == 0) {
        player->gob_work3 = 1;
    }
    value = player->gob_work0;
    player->gob_work0 = value + 0x10000;
    if (player->gob_work0 < 0x10000) {
        return;
    }
    player->gob_work0 = value;
    player->gob_currentFrameIndex++;
    if (player->gob_currentFrameIndex > 8) {
        if (abPadHeld.tail == 0 || player->gob_work3 == 0) {
            InitPlayerSideUnspin(player);
            return;
        }
        player->gob_currentFrameIndex = 3;
        player->gob_work3 = 0;
        iPlayerSoundRequest = 103;
    }
    PlayerBreakTilesAtHotspots(player);
}

/* 0x413350
   Begin of SideSpinAround (0x49): wall spin (group 0x55 frame 3), sound 0x67 */
void InitPlayerSideSpinAround(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_SideSpinAround;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = 85;
    player->gob_currentFrameIndex = 3;
    iPlayerSoundRequest = 103;
    PlayerSideSpinAround(player);
}

/* 0x4133A0
   SideUnspin (0x4A): wall spin wind-down to frame 10, then SideCrawl */
void PlayerSideUnspin(GXPlayer *player)
{
    int value;

    if (bScriptNoCrawl != 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.jump != 0 || PlayerCheckStillOnWall(player) == 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerSideTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    PlayerFollowClimbObject(player);
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 < 0x10000) {
        return;
    }
    player->gob_work0 = value - 0x8000;
    player->gob_currentFrameIndex++;
    if (player->gob_currentFrameIndex < 11) {
        PlayerBreakTilesAtHotspots(player);
        return;
    }
    InitPlayerSideCrawl(player);
}

/* 0x413470
   Begin of SideUnspin (0x4A): end of the wall spin (group 0x55 frame 9) */
void InitPlayerSideUnspin(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_SideUnspin;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = 85;
    player->gob_currentFrameIndex = 9;
    PlayerSideUnspin(player);
}

/* 0x4134B0
   SideSlap (0x4B): tail slap, hitboxes on, breaks tiles; skips to frame 3 at a 0x57 tile; then SideCrawl */
void PlayerSideSlap(GXPlayer *player)
{
    int value;

    if (bScriptNoCrawl != 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.jump != 0 || PlayerCheckStillOnWall(player) == 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerSideTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    PlayerFollowClimbObject(player);
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 < 0x10000) {
        return;
    }
    player->gob_work0 = value - 0x8000;
    if (player->gob_work1 == 0 || player->gob_currentFrameIndex != 0) {
        player->gob_currentFrameIndex++;
    }
    else {
        player->gob_currentFrameIndex = 3;
    }
    if (player->gob_currentFrameIndex < 5) {
        PlayerBreakTilesAtHotspots(player);
        return;
    }
    InitPlayerSideCrawl(player);
}

/* 0x4135A0
   Begin of SideSlap (0x4B): tail slap into the wall (group 0x4b), voice 0x47 or sound 0x66 */
void InitPlayerSideSlap(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_SideSlap;
    player->gob_work0 = 0;
    /* Attribute 0x57: short slap */
    /* work1 = 1: at a 0x57 tile, skips to frame 3 */
    player->gob_work1 = PlayerAtNoLeapTile(player);
    player->gob_currentFrameGroup = 75;
    player->gob_currentFrameIndex = 0;
    if (SND_VoicePlayIfEnabled(71) == 0) {
        iPlayerSoundRequest = 102;
    }
    PlayerSideSlap(player);
}

/* 0x413600
   SideTailWhap (0x4C): tail whip, hitboxes on, breaks tiles; then SideCrawl */
void PlayerSideTailWhap(GXPlayer *player)
{
    int value;

    if (bScriptNoCrawl != 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.jump != 0 || PlayerCheckStillOnWall(player) == 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerSideTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    PlayerFollowClimbObject(player);
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 < 0x10000) {
        return;
    }
    player->gob_work0 = value - 0x8000;
    player->gob_currentFrameIndex++;
    if (player->gob_currentFrameIndex < 5) {
        PlayerBreakTilesAtHotspots(player);
        return;
    }
    InitPlayerSideCrawl(player);
}

/* 0x4136D0
   Begin of SideTailWhap (0x4C): tail whip away from the wall (group 0x4c), voice 0x47 or sound 0x66 */
void InitPlayerSideTailWhap(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_SideTailWhap;
    player->gob_currentFrameGroup = 76;
    player->gob_work0 = 0;
    /* Attribute 0x57: starts at frame 3 */
    player->gob_currentFrameIndex = PlayerAtNoLeapTile(player) == 0 ? 0 : 3;
    if (SND_VoicePlayIfEnabled(71) == 0) {
        iPlayerSoundRequest = 102;
    }
    PlayerSideTailWhap(player);
}

/* 0x413730
   SideJump (0x4D): flies off the wall at a fixed speed, spinning upright; 3 frames then Falling; lands in
   StopFall */
void PlayerSideJump(GXPlayer *player)
{
    uint angle;
    int frameTime;

    /* Fixed speed while he jumps off the wall, turning by work1 per tick */
    player->gob_xVel = player->gob_work4;
    player->gob_yVel = player->gob_work5;
    angle = player->gob_work1 + player->gob_angle;
    player->gob_angle = angle;
    player->gob_angle = angle & 0xff0000;
    frameTime = player->gob_work0;
    player->gob_work0 = frameTime + 0xc000;
    if (player->gob_work0 >= 0x10000) {
        player->gob_work0 = frameTime - 0x4000;
        player->gob_currentFrameIndex++;
        /* After 3 pictures: normal fall. The feet are 16 px lower than on the wall */
        if (player->gob_currentFrameIndex > 2) {
            player->gob_ypos += 0x100000;
            iPlayerFeetOffset = -0x20000;
            player->gob_oldContourDist = -0x20000;
            InitPlayerFalling(player);
            return;
        }
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    /* No movement in the first tick */
    if (player->gob_work2 != 0) {
        /* Which way first: x or y */
        if (player->gob_work3 == 0) {
            PlayerMoveX(player);
            PlayerCheckWalls(pLevData, player);
            PlayerMoveY(player);
            TILES_CheckYTileClid(pLevData, (GXObject *)player, (TileHitFunc *)PlayerHitFloorOrCeiling);
        }
        else {
            PlayerMoveY(player);
            TILES_CheckYTileClid(pLevData, (GXObject *)player, (TileHitFunc *)PlayerHitFloorOrCeiling);
            PlayerMoveX(player);
            PlayerCheckWalls(pLevData, player);
        }
        if (PlayerCheckBounceRequest(player) != 0) {
            player->gob_ypos += 0x100000;
            return;
        }
        if (PlayerCheckLanding(player) != 0) {
            player->gob_ypos += 0x100000;
            iPlayerFeetOffset = -0x20000;
            player->gob_oldContourDist = -0x20000;
            InitPlayerStopFall(player);
            return;
        }
    }
    player->gob_work2++;
}

/* 0x4138B0
   Begin of SideJump (0x4D): leap off a wall (group 0x56) in the held direction (aSideJump), voice 0xc; x1.5
   with speed; at a 0x57 tile still on the wall: refused */
void InitPlayerSideJump(GXPlayer *player)
{
    int value;
    uint orient;
    bool held;
    uint leap;

    PlayerBeginState(player);
    /* Attribute 0x57: no leap while still on the wall */
    value = PlayerAtNoLeapTile(player);
    if (value != 0 && (value = PlayerCheckStillOnWall(player)) != 0) {
        return;
    }
    player->gob_state = PS_SideJump;
    player->gob_currentFrameGroup = 86;
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    /* work2 = 0: first frame, work3 = then y is moved first */
    player->gob_work2 = 0;
    player->gob_xVel = 0;
    player->gob_yVel = 0;
    player->gob_xAccl = 0;
    player->gob_maxxVel = 0xa0000;
    orient = ((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21);
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    leap = aSideJump[orient].dirFlags;
    value = aSideJump[orient].turn;
    if (((leap & 0x1000) == 0 || abPadHeld.left == 0) && ((leap & 0x100) == 0 || abPadHeld.right == 0)) {
        held = false;
    }
    else {
        held = true;
    }
    player->gob_work3 = aSideJump[orient].bYFirst;
    if ((leap & 0x1000) != 0) {
        player->gob_xVel = !held ? -0x10000 : -0xa0000;
    }
    if ((leap & 0x100) != 0) {
        player->gob_xVel = !held ? 0x10000 : 0xa0000;
    }
    if ((leap & 0x10) != 0) {
        player->gob_yVel = !held ? -0x80000 : -0x100000;
    }
    if ((leap & 1) != 0) {
        player->gob_yVel = !held ? 0x80000 : 0xa0000;
    }
    if ((leap & 0x10000) != 0) {
        player->gob_yVel += abPadHeld.up == 0 ? -0x80000 : -0x100000;
    }
    if (bSpeedPowerUp != 0) {
        player->gob_xVel = (player->gob_xVel >> 8) * 0x180;
        player->gob_yVel = (player->gob_yVel >> 8) * 0x180;
    }
    value *= 0x10000;
    /* work1 = turn per frame, 8 frames until upright */
    player->gob_work1 = value / 8;
    SND_VoicePlay(12);
    pClimbObject = NULL;
    /* work4/5 = speed kept while leaping */
    player->gob_work4 = player->gob_xVel;
    player->gob_work5 = player->gob_yVel;
    iPlayerFeetOffset = -0x20000;
    player->gob_oldContourDist = -0x20000;
    PlayerSideJump(player);
}

/* 0x413AC0
   FaceTongueLash (0x2F): face-wall tongue at half speed; 8 frames then FaceStick or FaceSwallow; tail
   FaceSpin, jump leaves */
void PlayerFaceTongueLash(GXPlayer *player)
{
    int frameTime;

    if ((abPadPressed.tail == 0 && abPadPressed.jump == 0) || abPadPressed.tongue != 0) {
        PlayerFollowFacePlatform(player);
        frameTime = player->gob_work0;
        player->gob_work0 = frameTime + 0x8000;
        if (player->gob_work0 >= 0x10000) {
            player->gob_work0 = frameTime - 0x8000;
            player->gob_currentFrameIndex++;
            if (player->gob_currentFrameIndex > 8) {
                PlayerClearMouthFull();
                if (pEatenObject == NULL) {
                    InitPlayerFaceStick(player);
                    return;
                }
                InitPlayerFaceSwallow(player);
                return;
            }
            PlayerBreatheOrSpit(player);
        }
        bDrawFaceShadow = 1;
        PlayerHoldEatenObject(player);
        return;
    }
    PlayerClearMouthFull();
    if (pEatenObject != NULL) {
        InitPlayerFaceSwallow(player);
        return;
    }
    if (abPadPressed.jump == 0) {
        InitPlayerFaceSpin(player);
        return;
    }
    InitPlayerFaceCrawlToAir(player);
}

/* 0x413BA0
   Begin of FaceTongueLash (0x2F): tongue on a face wall (group 0x44) */
void InitPlayerFaceTongueLash(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    /* work2 = shots fired in this state */
    player->gob_work2 = 0;
    player->gob_state = PS_FaceTongueLash;
    player->gob_currentFrameGroup = 68;
    PlayerFaceTongueLash(player);
}

/* 0x413BE0
   TailBounce (0x03): tail spring frames 3-8 with hitboxes on and tile breaking, then BounceRise */
void PlayerTailBounce(GXPlayer *player)
{
    int value;

    bAltHitboxActive = 1;
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 >= 0x10000) {
        player->gob_work0 = value - 0x8000;
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex == 9) {
            bBouncedOffObject = 0;
            InitPlayerBounceRise(player);
            return;
        }
        GOB_KeepOutOfTiles((GXObject *)player);
        PlayerBreakTilesAtHotspots(player);
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
    if (bBouncedOffObject == 0) {
        PlayerFollowGround(pLevData, player);
    }
}

/* 0x413C80
   Begin of TailBounce (0x03): bounce dive landing (group 0x2e frame 3): stops, puffs both sides, voice 0x14 or
   sound 0x69, bPlayerLanded */
void InitPlayerTailBounce(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_TailBounce;
    player->gob_currentFrameIndex = 3;
    player->gob_currentFrameGroup = 46;
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    player->gob_angle = 0;
    bPlayerLanded = 1;
    PlayerFollowGround(pLevData, player);
    EFECT_AddPuff(player->gob_xpos, player->gob_ypos, player->gob_flags & OB_FLIPX, player->gob_angle,
                  player->gob_flags & OB_LAYER_MASK);
    EFECT_AddPuff(player->gob_xpos, player->gob_ypos, (player->gob_flags & OB_FLIPX) ^ OB_FLIPX, player->gob_angle,
                  player->gob_flags & OB_LAYER_MASK);
    if (SND_VoicePlayIfEnabled(20) == 0) {
        iPlayerSoundRequest = 105;
    }
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerTailBounce(player);
}

/* 0x413D60
   BounceFall (0x04): bounce dive while down is held: hitboxes on; hitting a breakable tile or the ground
   springs (TailBounce / StopFall); releasing down -> BounceUnFall */
void PlayerBounceFall(GXPlayer *player)
{
    uint broke;

    bAltHitboxActive = 1;
    if (abPadHeld.down == 0) {
        InitPlayerBounceUnFall(player);
    }
    if (player->gob_yVel > 0x20000) {
        player->gob_currentFrameIndex = 1;
    }
    if (player->gob_yVel > 0x50000) {
        player->gob_currentFrameIndex = 2;
    }
    if (PlayerCheckAirActions(player) == 0) {
        PlayerAirSteer(player, 0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData, player);
        if (PlayerTryGrabWall(player) == 0) {
            PlayerMoveY(player);
            broke = PlayerBreakTilesAtHotspots(player);
            TILES_CheckYTileClid(pLevData, (GXObject *)player, (TileHitFunc *)PlayerHitFloorOrCeiling);
            /* Smashed a tile: spring back up */
            if (broke != 0) {
                InitPlayerTailBounce(player);
                return;
            }
            PlayerCheckSplash(player);
            if (PlayerCheckBounceRequest(player) == 0) {
                if (PlayerCheckLanding(player) != 0) {
                    InitPlayerStopFall(player);
                }
            }
        }
    }
}

/* 0x413E60
   Begin of BounceFall (0x04): bounce dive (group 0x2e), frame from the fall speed */
void InitPlayerBounceFall(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_BounceFall;
    player->gob_currentFrameGroup = 46;
    player->gob_angle = 0;
    if (player->gob_yVel > 0x20000) {
        player->gob_currentFrameIndex = 1;
    }
    if (player->gob_yVel > 0x50000) {
        player->gob_currentFrameIndex = 2;
    }
    PlayerResetAngleAndScale(player);
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerBounceFall(player);
}

/* 0x413ED0
   BounceUnFall (0x59): goes straight to Fall */
void PlayerBounceUnFall(GXPlayer *player)
{
    InitPlayerFall(player);
}

/* 0x413EE0
   Begin of BounceUnFall (0x59): bounce dive cancelled */
void InitPlayerBounceUnFall(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_BounceUnFall;
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerBounceUnFall(player);
}

/* 0x413F10
   BounceRise (0x05): rising after a bounce; down held when falling again dives again (BounceFall), else Fall;
   lands in Stand */
void PlayerBounceRise(GXPlayer *player)
{
    if (player->gob_yVel > -0xe0000) {
        player->gob_currentFrameIndex = 10;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    if (player->gob_yVel > -0x90000) {
        player->gob_currentFrameIndex = 0;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    if (player->gob_work0 != 0) {
        player->gob_work0--;
        player->gob_yVel = player->gob_work1;
    }
    if (PlayerCheckAirActions(player) == 0) {
        if (player->gob_yVel > 0x20000) {
            if (abPadHeld.down == 0) {
                InitPlayerFall(player);
                return;
            }
            InitPlayerBounceFall(player);
            return;
        }
        PlayerAirSteer(player, 0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData, player);
        if (PlayerTryGrabWall(player) == 0) {
            PlayerMoveY(player);
            TILES_CheckYTileClid(pLevData, (GXObject *)player, (TileHitFunc *)PlayerHitFloorOrCeiling);
            PlayerCheckSplash(player);
            if (PlayerCheckLanding(player) != 0) {
                InitPlayerStand(player);
            }
        }
    }
}

/* 0x414030
   Begin of BounceRise (0x05): bounce spring: yVel -10 px (-14 with up+jump held) for 5 frames, adds the
   platform speed */
void InitPlayerBounceRise(GXPlayer *player)
{
    int platX;
    int platXOld;
    GXObject *platform;

    PlayerBeginState(player);
    player->gob_state = PS_BounceRise;
    /* work0 = frames the speed in work1 is held */
    player->gob_work0 = 5;
    player->gob_currentFrameGroup = 46;
    player->gob_currentFrameIndex = 9;
    if (abPadHeld.up == 0 || abPadHeld.jump == 0) {
        player->gob_yVel = -0xa0000;
    }
    else {
        player->gob_yVel = -0xe0000;
    }
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    player->gob_work1 = player->gob_yVel;
    platform = player->gob_platform;
    if (platform != NULL) {
        platX = platform->gob_xpos;
        platXOld = platform->gob_xold;
        player->gob_platform = NULL;
        player->gob_xVel += platX - platXOld;
    }
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerBounceRise(player);
}

/* 0x4140F0
   AirToSideCrawl (0x37): 5 frames, then SideCrawl */
void PlayerAirToSideCrawl(GXPlayer *player)
{
    player->gob_work0++;
    if (player->gob_work0 > 0) {
        if (player->gob_currentFrameIndex == 4) {
            InitPlayerSideCrawl(player);
            return;
        }
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
    }
}

/* 0x414130
   Begin of AirToSideCrawl (0x37): grabbing a wall from the air (group 0x59), snapped to the wall ('Bad Initial
   Side Stick Angle') */
void InitPlayerAirToSideCrawl(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_AirToSideCrawl;
    player->gob_currentFrameGroup = 89;
    switch (((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)) {
    case 0:
    case 0xc:
        player->gob_ypos -= 0x200000;
        if (pClimbObject == NULL) {
            player->gob_xpos = player->gob_checkXpos | 0x1f0000;
            PlayerAirToSideCrawl(player);
            return;
        }
        break;
    default:
        DEBUG_Printf("Bad Initial Side Stick Angle\n");
        PlayerAirToSideCrawl(player);
        return;
    case 2:
    case 0xe:
        if (pClimbObject == NULL) {
            player->gob_ypos = player->gob_checkYpos | 0x1f0000;
            PlayerAirToSideCrawl(player);
            return;
        }
        break;
    case 4:
    case 8:
        player->gob_ypos -= 0x200000;
        if (pClimbObject == NULL) {
            player->gob_xpos = player->gob_checkXpos & 0xffe00000;
        }
    }
    PlayerAirToSideCrawl(player);
}

/* 0x414240
   PlatAirToSideCrawl (0x4E): follows the climb object for 5 frames, then PlatSideCrawl */
void PlayerPlatAirToSideCrawl(GXPlayer *player)
{
    PlayerFollowClimbObject(player);
    player->gob_work0++;
    if (player->gob_work0 > 0) {
        if (player->gob_currentFrameIndex == 4) {
            InitPlayerPlatSideCrawl(player);
            return;
        }
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
    }
}

/* 0x414290
   Begin of PlatAirToSideCrawl (0x4E): grabbing a climb object from the air (group 0x59) */
void InitPlayerPlatAirToSideCrawl(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_PlatAirToSideCrawl;
    player->gob_currentFrameGroup = 89;
    switch (((player->gob_flags & OB_FLIPX) >> 28) | (player->gob_angle >> 21)) {
    case 0:
    case 0xc:
        player->gob_ypos -= 0x200000;
        PlayerPlatAirToSideCrawl(player);
        return;
    case 4:
    case 8:
        player->gob_ypos -= 0x200000;
    }
    PlayerPlatAirToSideCrawl(player);
}

/* 0x414330
   AirToFaceCrawl (0x38): 4 frames, then FaceStick */
void PlayerAirToFaceCrawl(GXPlayer *player)
{
    player->gob_work0++;
    if (player->gob_work0 > 0) {
        if (player->gob_currentFrameIndex == 3) {
            InitPlayerFaceStick(player);
            return;
        }
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
    }
}

/* 0x414370
   Begin of AirToFaceCrawl (0x38): jumping onto a face wall (group 0x5b): sprite raised 32 px */
void InitPlayerAirToFaceCrawl(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_ypos -= 0x200000;
    player->gob_state = PS_AirToFaceCrawl;
    player->gob_currentFrameGroup = 91;
    PlayerAirToFaceCrawl(player);
}

/* 0x4143B0
   FaceCrawlToAir (0x39): flies off the face wall at a fixed speed for 3 frames, then Falling; lands in
   StopFall */
void PlayerFaceCrawlToAir(GXPlayer *player)
{
    player->gob_xVel = player->gob_work4;
    player->gob_yVel = player->gob_work5;
    PlayerEaseUpright(player);
    player->gob_work0++;
    if (player->gob_work0 > 0) {
        /* Back to the normal sprite height */
        if (player->gob_currentFrameIndex == 2) {
            player->gob_ypos += 0x200000;
            iPlayerFeetOffset = -0x200000;
            player->gob_oldContourDist = -0x200000;
            InitPlayerFalling(player);
            return;
        }
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    PlayerAirSteer(player, 0x10000);
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
    if (PlayerTryGrabWall(player) == 0) {
        PlayerMoveY(player);
        TILES_CheckYTileClid(pLevData, (GXObject *)player, (TileHitFunc *)PlayerHitFloorOrCeiling);
        PlayerCheckSplash(player);
        if (PlayerCheckBounceRequest(player) != 0) {
            player->gob_ypos += 0x200000;
            return;
        }
        if (PlayerCheckLanding(player) != 0) {
            player->gob_ypos += 0x200000;
            iPlayerFeetOffset = -0x200000;
            player->gob_oldContourDist = -0x200000;
            InitPlayerStopFall(player);
        }
    }
}

/* 0x4144E0
   Begin of FaceCrawlToAir (0x39): jumping off a face wall (group 0x5a) in the held direction (x 4 px, y 2/4/8
   px; x1.5 with speed) */
void InitPlayerFaceCrawlToAir(GXPlayer *player)
{
    int maxXVel;

    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_FaceCrawlToAir;
    player->gob_currentFrameGroup = 90;
    maxXVel = iAirMaxXVel;
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    player->gob_maxxVel = maxXVel;
    player->gob_oldContourDist = -0x200000;
    iPlayerFeetOffset = -0x200000;
    player->gob_yVel = 0x20000;
    player->gob_xVel = 0;
    if (abPadHeld.left == 0) {
        if (abPadHeld.right != 0) {
            player->gob_xVel = 0x40000;
        }
    }
    else {
        player->gob_xVel = -0x40000;
    }
    if (abPadHeld.up == 0) {
        if (abPadHeld.down != 0) {
            player->gob_yVel = 0x40000;
        }
    }
    else {
        player->gob_yVel = 0x80000;
    }
    if (bSpeedPowerUp != 0) {
        player->gob_xVel = (player->gob_xVel >> 8) * 0x180;
        player->gob_yVel = (player->gob_yVel >> 8) * 0x180;
    }
    /* work4/5 = speed kept while leaping */
    player->gob_work4 = player->gob_xVel;
    player->gob_work5 = player->gob_yVel;
    abPadPressed.jump = 0;
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerFaceCrawlToAir(player);
}
