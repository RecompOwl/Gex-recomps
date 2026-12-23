#include "gex.h"

/* 0x411160
   Begin of SideCrawl (0x3D): clinging to a wall (group 0x49 frame 4), snapped to the tile edge; on a climb
   object PlatSideCrawl; sound 0x6b */
void InitPlayerSideCrawl(GXPlayer *player)
{

    PlayerBeginState(player);
    if (pClimbObject != NULL) {
        InitPlayerPlatSideCrawl(player);
        return;
    }
    player->gob_state = PS_SideCrawl;
    player->gob_currentFrameGroup = GXA_SIDE_CRAWL;
    player->gob_currentFrameIndex = 4;
    player->gob_yVel = 0;
    player->gob_xVel = 0;
    player->gob_work0 = 0;
    iBumperChain = 0;
    /* On a wall: exactly at its edge */
    switch (PlayerGetOrientation(player)) {
    case ORIENT(0):
    case ORIENT_FLIPPED | ORIENT(180):
        player->gob_xpos = GEX_POS_TILE_LAST(player->gob_xpos);
        break;
    case ORIENT(180):
    case ORIENT_FLIPPED | ORIENT(0):
        player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos);
        break;
    }
    iPlayerSoundRequest = SFX_CRAWL_STEP;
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
            if ((fi->fi_frame->gxfrm_left & FRM_HAS_CONTOUR) != 0) {
                contour = fi->fi_frame->gxfrm_contour;
                leftColumn = 0;
                if (fi->fi_xflip != 0) {
                    leftColumn = contour->gxcon_width - 1;
                }
                if (contour->gxcon_data[leftColumn] != 0) {
                    *yLeft = contour->gxcon_yoffset + GEX_POS(contour->gxcon_data[leftColumn] - 1) + fi->fi_ypos;
                }
                rightColumn = 0;
                if (fi->fi_xflip == 0) {
                    rightColumn = contour->gxcon_width - 1;
                }
                if (contour->gxcon_data[rightColumn] != 0) {
                    *yRight = contour->gxcon_yoffset + GEX_POS(contour->gxcon_data[rightColumn] - 1) + fi->fi_ypos;
                }
            }
            return 1;
        }
    }
    return 0;
}

/* 0x4112E0
   Puts Gex on a corner of pClimbObject (CORNER_RIGHT, CORNER_BOTTOM; 0 = upper left); prints 'Non supported
   plat corner' for CORNER_NONE */
void PlayerSnapToPlatformCorner(GXPlayer *player, uint corner)
{
    int yRight;
    int yLeft;
    FrameInfo box;

    if (corner == CORNER_NONE) {
        DEBUG_PrintToDebugger("Error: Non supported plat corner!?!?\n");
        return;
    }
    if (PlayerGetClimbObjectTop(pClimbObject, &box, &yLeft, &yRight) != 0) {
        player->gob_xpos = (corner & CORNER_RIGHT) != 0 ? box.fi_right - GEX_POS(31) : box.fi_left;
        if ((corner & CORNER_BOTTOM) != 0) {
            player->gob_ypos = box.fi_bottom - GEX_POS(31);
        }
        else {
            player->gob_ypos = (corner & CORNER_RIGHT) != 0 ? yRight : yLeft;
        }
    }
}

/* Height of the floor in the tile at this position, 0 = none */
static int PlayerFloorHeightAt(int x, int y)
{
    M1Block *block;

    block = M1_GetBlockAt(pLevData, x, y);
    if (block->blk_contourID == 0) {
        return 0;
    }
    return M1_GetContourHeight(pLevData, (uint)block->blk_contourID, GEX_POS_WHOLE_IN_TILE(x));
}

/* Crawling down: is there a floor less than 24 px below Gex? */
static bool PlayerCrawlsIntoFloor(int x, int y)
{
    int footY;
    int height;

    footY = y + GEX_POS(24);
    height = PlayerFloorHeightAt(x, footY);
    if (height != 0 && height - GEX_POS(1) <= (int)GEX_POS_WHOLE_IN_TILE(footY)) {
        return true;
    }
    height = PlayerFloorHeightAt(x, y - GEX_POS(8));
    return height != 0 && GEX_POS_TILE_START(y - GEX_POS(8)) + height - GEX_POS(1) <= (uint)footY;
}

/* 0x411380
   PlatSideCrawl (0x50): crawl on pClimbObject (moves with it): to its ends Getup/Outside90, into tiles
   Inside90; falls when it is gone */
void PlayerPlatSideCrawl(GXPlayer *player)
{
    int x;
    int y;
    int speed;
    int yRight;
    int yLeft;
    FrameInfo fi;
    int headX;
    int headY;
    bool bMoves;
    bool bIdle;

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
    speed = abPadHeld.run == 0 ? GEX_POS(5) : GEX_POS(7);
    if (PlayerGetClimbObjectTop(pClimbObject, &fi, &yLeft, &yRight) == 0) {
        InitPlayerFalling(player);
        return;
    }
    bMoves = false;
    bIdle = false;
    x = player->gob_xpos;
    y = player->gob_ypos;
    switch (PlayerGetOrientation(player)) {
    case ORIENT(0):
        /* Up the right side */
        if (abPadHeld.up != 0) {
            headY = y - speed - GEX_POS(24);
            if (M1_GetSolidFlagsAt(pLevData, x, headY) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 0, 1);
            }
            else if (headY < yRight) {
                pClimbObject = NULL;
                InitPlayerSideGetup(player);
            }
            else {
                y -= speed;
                bMoves = true;
            }
        }
        else if (abPadHeld.down != 0) {
            InitPlayerSideUTurn(player);
        }
        else {
            bIdle = true;
        }
        break;
    case ORIENT_FLIPPED | ORIENT(0):
        /* Up the left side */
        if (abPadHeld.up != 0) {
            headY = y - speed - GEX_POS(24);
            if (M1_GetSolidFlagsAt(pLevData, x, headY) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 0, 1);
            }
            else if (headY > yLeft) {
                y -= speed;
                bMoves = true;
            }
            else {
                InitPlayerSideGetup(player);
            }
        }
        else if (abPadHeld.down != 0) {
            InitPlayerSideUTurn(player);
        }
        else {
            bIdle = true;
        }
        break;
    case ORIENT(90):
        /* To the right along the bottom */
        if (abPadHeld.right != 0) {
            headX = x + speed + GEX_POS(24);
            if (M1_GetSolidFlagsAt(pLevData, headX, y) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 1, 0);
            }
            else if (headX < fi.fi_right) {
                x += speed;
                bMoves = true;
            }
            else {
                InitPlayerSideOutside90Trans(player);
            }
        }
        else if (abPadHeld.left != 0) {
            InitPlayerSideUTurn(player);
        }
        else {
            bIdle = true;
        }
        break;
    case ORIENT_FLIPPED | ORIENT(270):
        /* To the left along the bottom */
        if (abPadHeld.left != 0) {
            headX = x - speed - GEX_POS(24);
            if (M1_GetSolidFlagsAt(pLevData, headX, y) == (TIL_SOLID | TIL_CLIMB)) {
                pClimbObject = NULL;
                StartPlayerSideInside90Trans(player, 1, 0);
            }
            else if (headX > fi.fi_left) {
                x -= speed;
                bMoves = true;
            }
            else {
                InitPlayerSideOutside90Trans(player);
            }
        }
        else if (abPadHeld.right != 0) {
            InitPlayerSideUTurn(player);
        }
        else {
            bIdle = true;
        }
        break;
    case ORIENT(180):
    case ORIENT_FLIPPED | ORIENT(180):
        /* Down the left or right side */
        if (abPadHeld.down != 0) {
            y += speed;
            if (PlayerCrawlsIntoFloor(PlayerGetOrientation(player) == ORIENT(180) ? x + GEX_POS(1) : x - GEX_POS(1),
                                      y)) {
                StartPlayerSideInside90TransFromFloor(player);
                return;
            }
            if (y + GEX_POS(24) < fi.fi_bottom) {
                bMoves = true;
            }
            else {
                InitPlayerSideOutside90Trans(player);
            }
        }
        else if (abPadHeld.up != 0) {
            InitPlayerSideUTurn(player);
        }
        else {
            bIdle = true;
        }
        break;
    case ORIENT(270):
        InitPlayerStand(player);
        break;
    case ORIENT_FLIPPED | ORIENT(90):
        InitPlayerDuck(player);
        break;
    }
    if (bIdle) {
        if (player->gob_currentFrameGroup != GXA_SIDE_WAIT) {
            player->gob_currentFrameGroup = GXA_SIDE_WAIT;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        player->gob_work0 += FIXED(0.25);
        if (player->gob_work0 > FIXED(1)) {
            player->gob_work0 -= FIXED(1);
            player->gob_currentFrameIndex++;
        }
    }
    else if (bMoves) {
        player->gob_xpos = x;
        player->gob_ypos = y;
        if (player->gob_currentFrameGroup != GXA_SIDE_CRAWL) {
            player->gob_currentFrameGroup = GXA_SIDE_CRAWL;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        player->gob_work0 += FIXED(1);
        if (player->gob_work0 > FIXED(1)) {
            player->gob_work0 -= FIXED(1);
            player->gob_currentFrameIndex++;
            if (player->gob_currentFrameIndex < 0) {
                player->gob_currentFrameIndex = 7;
                iPlayerSoundRequest = SFX_CRAWL_STEP;
            }
            else if (player->gob_currentFrameIndex > 7) {
                iPlayerSoundRequest = SFX_CRAWL_STEP;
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
    player->gob_currentFrameGroup = GXA_SIDE_CRAWL;
    player->gob_currentFrameIndex = 4;
    iPlayerSoundRequest = SFX_CRAWL_STEP;
    PlayerPlatSideCrawl(player);
}

/* 0x411A90
   SideInside45Trans (0x3E): 4 frames moved by aSideIn45Steps, then the new orientation and SideCrawl */
void PlayerSideInside45Trans(GXPlayer *player)
{
    uint orient;

    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    /* Next frame every 2 ticks */
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 <= FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
    player->gob_currentFrameIndex++;
    orient = PlayerGetOrientation(player);
    player->gob_xpos += aSideIn45Steps[aSideIn45Rows[orient].xy_x][player->gob_currentFrameIndex];
    player->gob_ypos += aSideIn45Steps[aSideIn45Rows[orient].xy_y][player->gob_currentFrameIndex];
    if (player->gob_currentFrameIndex < 4) {
        return;
    }
    /* After the last frame: orientation and place in the tile on the new wall */
    orient = aSideIn45Orient[orient];
    PlayerSetOrientation(player, orient);
    player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos) | aSideSnapOut[orient].xy_x;
    player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos) | aSideSnapOut[orient].xy_y;
    InitPlayerSideCrawl(player);
}

/* 0x411B90
   Begin of SideInside45Trans (0x3E): crawling into a 45-degree slope (group 0x4f) */
void InitPlayerSideInside45Trans(GXPlayer *player)
{
    uint orient;

    PlayerBeginState(player);
    player->gob_state = PS_SideInside45Trans;
    player->gob_currentFrameGroup = GXA_SIDE_INSIDE_45;
    orient = PlayerGetOrientation(player);
    player->gob_work0 = 0;
    player->gob_currentFrameIndex = 0;
    player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos) | aSideSnapIn[orient].xy_x;
    player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos) | aSideSnapIn[orient].xy_y;
    player->gob_xpos += aSideIn45Steps[aSideIn45Rows[orient].xy_x][0];
    player->gob_ypos += aSideIn45Steps[aSideIn45Rows[orient].xy_y][0];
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
    uint orient;

    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    /* Next frame every 2 ticks */
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 <= FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
    player->gob_currentFrameIndex++;
    orient = PlayerGetOrientation(player);
    player->gob_xpos += aSideOut45Steps[aSideOut45Rows[orient].xy_x][player->gob_currentFrameIndex];
    player->gob_ypos += aSideOut45Steps[aSideOut45Rows[orient].xy_y][player->gob_currentFrameIndex];
    if (player->gob_currentFrameIndex < 4) {
        return;
    }
    /* After the last frame: orientation and place in the tile on the new wall */
    orient = aSideOut45Orient[orient];
    PlayerSetOrientation(player, orient);
    player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos) | aSideSnapOut[orient].xy_x;
    player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos) | aSideSnapOut[orient].xy_y;
    InitPlayerSideCrawl(player);
}

/* 0x411D70
   Begin of SideOutside45Trans (0x40): crawling over a 45-degree edge (group 0x50) */
void InitPlayerSideOutside45Trans(GXPlayer *player)
{
    uint orient;

    orient = PlayerGetOrientation(player);
    PlayerBeginState(player);
    player->gob_work0 = 0;
    player->gob_currentFrameIndex = 0;
    player->gob_state = PS_SideOutside45Trans;
    player->gob_currentFrameGroup = GXA_SIDE_OUTSIDE_45;
    player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos) | aSideSnapIn[orient].xy_x;
    player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos) | aSideSnapIn[orient].xy_y;
    player->gob_xpos += aSideOut45Steps[aSideOut45Rows[orient].xy_x][0];
    player->gob_ypos += aSideOut45Steps[aSideOut45Rows[orient].xy_y][0];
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
    FrameInfo fi;
    int orient;

    PlayerFollowClimbObject(player);
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    /* Next frame every 2 ticks */
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 <= FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
    orient = PlayerGetOrientation(player);
    player->gob_currentFrameIndex++;
    player->gob_xpos += aSideIn90Steps[aSideIn90Rows[orient].xy_x][player->gob_currentFrameIndex];
    player->gob_ypos += aSideIn90Steps[aSideIn90Rows[orient].xy_y][player->gob_currentFrameIndex];
    if (player->gob_currentFrameIndex < 4) {
        return;
    }
    /* After the last frame: orientation on the new wall */
    orient = aSideIn90Orient[orient];
    PlayerSetOrientation(player, orient);
    /* Snap x and y to the wall: 2 = edge of the climb object, else the tile */
    if (player->gob_work4 == 2) {
        if (pClimbObject != NULL && CLD_ComputeAngleEdges(pClimbObject, &fi) != 0) {
            player->gob_xpos = orient == 0 ? fi.fi_right : fi.fi_left;
        }
    }
    else if (player->gob_work4 != 0) {
        player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos) | aSideIn90Snap[orient].xy_x;
    }
    if (player->gob_work5 == 2) {
        if (pClimbObject != NULL && CLD_ComputeAngleEdges(pClimbObject, &fi) != 0) {
            player->gob_ypos = fi.fi_bottom;
        }
    }
    else if (player->gob_work5 != 0) {
        player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos) | aSideIn90Snap[orient].xy_y;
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
    uint orient;

    PlayerBeginState(player);
    player->gob_state = PS_SideInside90Trans;
    player->gob_currentFrameGroup = GXA_SIDE_INSIDE_90;
    orient = PlayerGetOrientation(player);
    player->gob_work0 = 0;
    player->gob_currentFrameIndex = 0;
    if (snapX == 1) {
        player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos) | aSideSnapIn[orient].xy_x;
    }
    if (snapY == 1) {
        player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos) | aSideSnapIn[orient].xy_y;
    }
    player->gob_xpos += aSideIn90Steps[aSideIn90Rows[orient].xy_x][0];
    player->gob_ypos += aSideIn90Steps[aSideIn90Rows[orient].xy_y][0];
    /* work4/5: how x/y are snapped at the end (0 = not, 2 = edge of the climb object) */
    player->gob_work4 = snapX;
    player->gob_work5 = snapY;
    PlayerSideInside90Trans(player);
}

/* 0x4120C0
   Enters SideInside90Trans from the floor: Gex walks into a climbable wall */
void StartPlayerSideInside90TransFromFloor(GXPlayer *player)
{
    uint orient;
    uint wallX;

    PlayerBeginState(player);
    player->gob_work0 = 0;
    orient = PlayerGetOrientation(player);
    player->gob_currentFrameIndex = 0;
    player->gob_state = PS_SideInside90Trans;
    player->gob_currentFrameGroup = GXA_SIDE_INSIDE_90;
    wallX = GEX_POS_TILE_START(player->gob_xpos) | aSideSnapIn[orient].xy_x;
    /* Height of the ground one pixel beside the wall */
    player->gob_xpos = wallX + (orient == ORIENT(180) ? GEX_POS(-1) : GEX_POS(1));
    player->gob_ypos += GEX_POS(32);
    PlayerFollowGround(pLevData, player);
    player->gob_xpos = wallX + aSideIn90Steps[aSideIn90Rows[orient].xy_x][player->gob_currentFrameIndex];
    player->gob_ypos += aSideIn90Steps[aSideIn90Rows[orient].xy_y][player->gob_currentFrameIndex] - GEX_POS(24);
    player->gob_work4 = 0;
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
                if (PlayerGetOrientation(player) == (ORIENT_FLIPPED | ORIENT(270))) {
                    box.fi_left = box.fi_right + GEX_POS(24);
                }
                else {
                    box.fi_left -= GEX_POS(24);
                }
                player->gob_xpos = box.fi_left;
            }
            if (alongY != 0) {
                player->gob_ypos = box.fi_bottom + GEX_POS(24);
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
    uint orient;

    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    PlayerFollowClimbObject(player);
    /* Next frame every 2 ticks */
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 <= FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
    player->gob_currentFrameIndex++;
    orient = PlayerGetOrientation(player);
    player->gob_xpos += aSideOut90Steps[aSideOut90Rows[orient].xy_x][player->gob_currentFrameIndex];
    player->gob_ypos += aSideOut90Steps[aSideOut90Rows[orient].xy_y][player->gob_currentFrameIndex];
    if (player->gob_currentFrameIndex < 4) {
        return;
    }
    /* After the last frame: orientation and place on the new wall */
    orient = aSideOut90Orient[orient];
    PlayerSetOrientation(player, orient);
    if (pClimbObject == NULL) {
        player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos);
        player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos);
    }
    else {
        PlayerSnapToPlatformCorner(player, aSidePlatCornerOut[orient]);
    }
    player->gob_xpos += aSideSnapOut[orient].xy_x;
    player->gob_ypos += aSideSnapOut[orient].xy_y;
    InitPlayerSideCrawl(player);
}

/* 0x4123C0
   Begin of SideOutside90Trans (0x44): crawling round a convex corner (group 0x52), tile or climb object corner */
void InitPlayerSideOutside90Trans(GXPlayer *player)
{
    uint orient;

    PlayerBeginState(player);
    player->gob_state = PS_SideOutside90Trans;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = GXA_SIDE_OUTSIDE_90;
    player->gob_currentFrameIndex = 0;
    orient = PlayerGetOrientation(player);
    if (pClimbObject == NULL) {
        player->gob_xpos = GEX_POS_TILE_START(player->gob_xpos);
        player->gob_ypos = GEX_POS_TILE_START(player->gob_ypos);
    }
    else {
        PlayerSnapToPlatformCorner(player, aSidePlatCornerIn[orient]);
    }
    player->gob_xpos += aSideSnapIn[orient].xy_x + aSideOut90Steps[aSideOut90Rows[orient].xy_x][0];
    player->gob_ypos += aSideSnapIn[orient].xy_y + aSideOut90Steps[aSideOut90Rows[orient].xy_y][0];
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
    int yLeft;
    int yRight;
    FrameInfo fi;

    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    player->gob_work0++;
    if (player->gob_work0 < 2) {
        return;
    }
    player->gob_work0 = 0;
    player->gob_currentFrameIndex++;
    dx = aSideGetupX[player->gob_currentFrameIndex];
    player->gob_xpos += (player->gob_flags & OB_FLIPX) == 0 ? -dx : dx;
    player->gob_ypos += aSideGetupY[player->gob_currentFrameIndex];
    if (player->gob_currentFrameIndex > 3) {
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

/* 0x4125B0
   Begin of SideGetup (0x46): climbing up from a wall onto the floor above (group 0x4d) */
void InitPlayerSideGetup(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_SideGetup;
    player->gob_currentFrameGroup = GXA_SIDE_GET_UP;
    if (PlayerGetOrientation(player) == (ORIENT_FLIPPED | ORIENT(0))) {
        player->gob_flags |= OB_FLIPX;
    }
    player->gob_xpos += (player->gob_flags & OB_FLIPX) == 0 ? -aSideGetupX[0] : aSideGetupX[0];
    player->gob_ypos += aSideGetupY[0];
    PlayerSideGetup(player);
}

/* 0x412630
   SideUTurn (0x47): 4 turn frames, then the aSideUTurnOrient orientation and SideCrawl; jump leaves */
void PlayerSideUTurn(GXPlayer *player)
{
    uint orient;

    if (bScriptNoCrawl != 0 || abPadPressed.jump != 0) {
        InitPlayerSideJump(player);
        return;
    }
    if (PlayerRecordCrushSide(player) == 0) {
        return;
    }
    PlayerFollowClimbObject(player);
    player->gob_work0 += FIXED(1);
    if (player->gob_work0 <= FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
    player->gob_currentFrameIndex++;
    if ((player->gob_work1 & UTURN_NUDGE) != 0) {
        orient = player->gob_work1 & 0xf;
        player->gob_xpos -= aSideStepDir[orient].xy_x * GEX_POS(5);
        player->gob_ypos -= aSideStepDir[orient].xy_y * GEX_POS(5);
    }
    if (player->gob_currentFrameIndex > 3) {
        PlayerSetOrientation(player, aSideUTurnOrient[PlayerGetOrientation(player)]);
        InitPlayerSideCrawl(player);
    }
}

/* 0x412750
   Begin of SideUTurn (0x47): turning round on a wall (group 0x4e); gob_work1 = orientation | UTURN_NUDGE when
   Gex must move away from a corner */
void InitPlayerSideUTurn(GXPlayer *player)
{
    E_TILE tileFlags;
    uint orient;

    PlayerBeginState(player);
    player->gob_state = PS_SideUTurn;
    player->gob_currentFrameGroup = GXA_SIDE_U_TURN;
    orient = PlayerGetOrientation(player);
    player->gob_work0 = 0;
    player->gob_work1 = 0;
    player->gob_currentFrameIndex = 0;
    /* Not on slopes */
    if (orient % 2 == 0 && pClimbObject == NULL) {
        tileFlags = M1_GetSolidFlagsAt(pLevData, player->gob_xpos + aSideStepDir[orient].xy_x * GEX_POS(45),
                                       player->gob_ypos + aSideStepDir[orient].xy_y * GEX_POS(45));
        /* BUG: 0x15 is a tile attribute number (inside corner), but these are flags, so this is never true */
        if (tileFlags == 0x15) {
            player->gob_work1 = orient | UTURN_NUDGE;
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
    if ((abPadPressed.tail == 0 && abPadPressed.jump == 0) || abPadPressed.tongue != 0) {
        if (PlayerRecordCrushSide(player) != 0) {
            PlayerFollowClimbObject(player);
            player->gob_work0 += FIXED(1);
            if (player->gob_work0 >= FIXED(1)) {
                player->gob_work0 -= FIXED(1);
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
    int padDir;
    int awayDir;
    int wallDir;

    padDir = iPadDirection;
    wallDir = aSideWallDir[PlayerGetOrientation(player)];
    PlayerBeginState(player);
    if (padDir != DIR_NONE) {
        awayDir = DIR_TURN(padDir, 4);
        if (awayDir == wallDir || awayDir == DIR_TURN(wallDir, 1) || awayDir == DIR_TURN(wallDir, -1)) {
            InitPlayerSideTongueLash90(player);
            return;
        }
    }
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_SideTongueLash;
    player->gob_currentFrameGroup = GXA_SIDE_TONGUE;
    /* work2 = shots fired in this state */
    player->gob_work2 = 0;
    PlayerSideTongueLash(player);
}

/* 0x412A00
   Face crawl: angle from the d-pad, else gob_angle */
int PlayerFaceInputAngle(GXPlayer *player)
{
    if (abPadHeld.up != 0) {
        return 0;
    }
    if (abPadHeld.down != 0) {
        return GEX_ANGLE(180);
    }
    if (abPadHeld.left != 0) {
        return GEX_ANGLE(270);
    }
    if (abPadHeld.right == 0) {
        return player->gob_angle;
    }
    return GEX_ANGLE(90);
}

/* 0x412A50
   FaceSpin (0x33): face spin wind-up, hitboxes on, breaks tiles; then FaceSpinAround; jump or bScriptNoCrawl
   leaves the wall */
void PlayerFaceSpin(GXPlayer *player)
{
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
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 >= FIXED(1)) {
        player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_FACE_SPIN;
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
   FaceSpinAround (0x34): spinning on a face wall (sprite rotates 60 of 256 steps a frame); a new tail press keeps
   spinning, the 3rd round plays sound 0x6a; then FaceUnspin */
void PlayerFaceSpinAround(GXPlayer *player)
{

    PlayerFollowFacePlatform(player);
    if (bScriptNoCrawl != 0 || abPadPressed.jump != 0) {
        /* Stopped early: back to where the spin began */
        player->gob_xpos = player->gob_work4;
        player->gob_ypos = player->gob_work5;
        player->gob_angle = GEX_ANGLE_ROUND_90(player->gob_angle);
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        player->gob_xpos = player->gob_work4;
        player->gob_ypos = player->gob_work5;
        player->gob_angle = GEX_ANGLE_ROUND_90(player->gob_angle);
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    if (abPadHeld.tail == 0) {
        player->gob_work3 = 1;
    }
    player->gob_angle += (player->gob_flags & OB_FLIPX) == 0 ? FIXED(-60) : FIXED(60);
    player->gob_angle = GEX_ANGLE_WRAP(player->gob_angle);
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
            iPlayerSoundRequest = SFX_FACE_SPIN;
        }
        else {
            iPlayerSoundRequest = SFX_TAIL_SPIN;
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
    player->gob_currentFrameGroup = GXA_FACE_SPIN;
    quadrant = GEX_ANGLE_QUARTER(GEX_ANGLE_ROUND_90(player->gob_angle));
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
    iPlayerSoundRequest = SFX_TAIL_SPIN;
    PlayerFaceSpinAround(player);
}

/* 0x412DE0
   FaceUnspin (0x35): face spin wind-down to frame 7, then FaceStick */
void PlayerFaceUnspin(GXPlayer *player)
{
    PlayerFollowFacePlatform(player);
    if (bScriptNoCrawl != 0 || abPadPressed.jump != 0) {
        player->gob_angle = GEX_ANGLE_ROUND_90(player->gob_angle);
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        player->gob_angle = GEX_ANGLE_ROUND_90(player->gob_angle);
        player->gob_angle = PlayerFaceInputAngle(player);
        InitPlayerFaceTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    player->gob_angle = iFaceSpinAngle;
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 >= FIXED(1)) {
        player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_FACE_SPIN;
    player->gob_currentFrameIndex = 5;
    player->gob_angle = iFaceSpinAngle;
    iFaceSpinAngle = PlayerFaceInputAngle(player);
    PlayerFaceUnspin(player);
}

/* 0x412F40
   SideTongueLash90 (0x3B): tongue out from the wall at half speed, 7 frames */
void PlayerSideTongueLash90(GXPlayer *player)
{
    if ((abPadPressed.tail == 0 && abPadPressed.jump == 0) || abPadPressed.tongue != 0) {
        if (PlayerRecordCrushSide(player) != 0) {
            PlayerFollowClimbObject(player);
            player->gob_work0 += FIXED(0.5);
            if (player->gob_work0 >= FIXED(1)) {
                player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_SIDE_TONGUE_90;
    /* Attribute 0x57: short tongue */
    /* work3 = 1: short version, stops after frame 1 */
    player->gob_work3 = PlayerAtNoLeapTile(player);
    PlayerSideTongueLash90(player);
}

/* 0x4130A0
   SideSpin (0x48): wall spin wind-up, hitboxes on; then SideSpinAround */
void PlayerSideSpin(GXPlayer *player)
{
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
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 < FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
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
    int wallDirCw;
    int wallDirCcw;
    int padDir;
    int awayDir;
    int wallDir;

    padDir = iPadDirection;
    wallDir = aSideWallDir[PlayerGetOrientation(player)];
    PlayerBeginState(player);
    /* Also in the directions beside it */
    wallDirCw = DIR_TURN(wallDir, 1);
    wallDirCcw = DIR_TURN(wallDir, -1);
    if (padDir == wallDir || padDir == wallDirCw || padDir == wallDirCcw) {
        InitPlayerSideSlap(player);
        return;
    }
    awayDir = padDir == DIR_NONE ? DIR_NONE : DIR_TURN(padDir, 4);
    if (awayDir == wallDir || awayDir == wallDirCw || awayDir == wallDirCcw) {
        InitPlayerSideTailWhap(player);
        return;
    }
    player->gob_state = PS_SideSpin;
    player->gob_work0 = 0;
    player->gob_work1 = 0;
    /* work3 = tail pressed again */
    player->gob_work3 = 0;
    player->gob_currentFrameIndex = 0;
    player->gob_currentFrameGroup = GXA_SIDE_SPIN;
    PlayerSideSpin(player);
}

/* 0x413230
   SideSpinAround (0x49): wall spin frames 3-8, repeated while tail is pressed again; then SideUnspin */
void PlayerSideSpinAround(GXPlayer *player)
{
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
    player->gob_work0 += FIXED(1);
    if (player->gob_work0 < FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
    player->gob_currentFrameIndex++;
    if (player->gob_currentFrameIndex > 8) {
        if (abPadHeld.tail == 0 || player->gob_work3 == 0) {
            InitPlayerSideUnspin(player);
            return;
        }
        player->gob_currentFrameIndex = 3;
        player->gob_work3 = 0;
        iPlayerSoundRequest = SFX_TAIL_SPIN;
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
    player->gob_currentFrameGroup = GXA_SIDE_SPIN;
    player->gob_currentFrameIndex = 3;
    iPlayerSoundRequest = SFX_TAIL_SPIN;
    PlayerSideSpinAround(player);
}

/* 0x4133A0
   SideUnspin (0x4A): wall spin wind-down to frame 10, then SideCrawl */
void PlayerSideUnspin(GXPlayer *player)
{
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
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 < FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_SIDE_SPIN;
    player->gob_currentFrameIndex = 9;
    PlayerSideUnspin(player);
}

/* 0x4134B0
   SideSlap (0x4B): tail slap, hitboxes on, breaks tiles; skips to frame 3 at a 0x57 tile; then SideCrawl */
void PlayerSideSlap(GXPlayer *player)
{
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
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 < FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_SIDE_SLAP;
    player->gob_currentFrameIndex = 0;
    if (SND_VoicePlayIfEnabled(VS_TAIL_ATTACK) == 0) {
        iPlayerSoundRequest = SFX_TAIL_WHIP;
    }
    PlayerSideSlap(player);
}

/* 0x413600
   SideTailWhap (0x4C): tail whip, hitboxes on, breaks tiles; then SideCrawl */
void PlayerSideTailWhap(GXPlayer *player)
{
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
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 < FIXED(1)) {
        return;
    }
    player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_SIDE_TAIL_WHAP;
    player->gob_work0 = 0;
    /* Attribute 0x57: starts at frame 3 */
    player->gob_currentFrameIndex = PlayerAtNoLeapTile(player) == 0 ? 0 : 3;
    if (SND_VoicePlayIfEnabled(VS_TAIL_ATTACK) == 0) {
        iPlayerSoundRequest = SFX_TAIL_WHIP;
    }
    PlayerSideTailWhap(player);
}

/* 0x413730
   SideJump (0x4D): flies off the wall at a fixed speed, spinning upright; 3 frames then Falling; lands in
   StopFall */
void PlayerSideJump(GXPlayer *player)
{

    /* Fixed speed while he jumps off the wall, turning by work1 per tick */
    player->gob_xVel = player->gob_work4;
    player->gob_yVel = player->gob_work5;
    player->gob_angle = GEX_ANGLE_WRAP(player->gob_angle + player->gob_work1);
    player->gob_work0 += FIXED(0.75);
    if (player->gob_work0 >= FIXED(1)) {
        player->gob_work0 -= FIXED(1);
        player->gob_currentFrameIndex++;
        /* After 3 pictures: normal fall. The feet are 16 px lower than on the wall */
        if (player->gob_currentFrameIndex > 2) {
            player->gob_ypos += GEX_POS(16);
            iPlayerFeetOffset = GEX_POS(-2);
            player->gob_oldContourDist = GEX_POS(-2);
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
            player->gob_ypos += GEX_POS(16);
            return;
        }
        if (PlayerCheckLanding(player) != 0) {
            player->gob_ypos += GEX_POS(16);
            iPlayerFeetOffset = GEX_POS(-2);
            player->gob_oldContourDist = GEX_POS(-2);
            InitPlayerStopFall(player);
            return;
        }
    }
    player->gob_work2++;
}

/* 0x4138B0
   Begin of SideJump (0x4D): leap off a wall (group 0x56) in the held direction (aSideJump), voice VS_SIDE_JUMP;
   x1.5 with speed; at a TA_TIGHT tile still on the wall: refused */
void InitPlayerSideJump(GXPlayer *player)
{
    uint orient;
    bool held;
    uint leap;

    PlayerBeginState(player);
    if (PlayerAtNoLeapTile(player) != 0 && PlayerCheckStillOnWall(player) != 0) {
        return;
    }
    player->gob_state = PS_SideJump;
    player->gob_currentFrameGroup = GXA_SIDE_JUMP;
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    /* work2 = 0: first frame, work3 = then y is moved first */
    player->gob_work2 = 0;
    player->gob_xVel = 0;
    player->gob_yVel = 0;
    player->gob_xAccl = 0;
    player->gob_maxxVel = GEX_POS(10);
    player->gob_yAccl = GEX_POS(1.25);
    player->gob_maxyVel = GEX_POS(14);
    orient = PlayerGetOrientation(player);
    player->gob_work3 = aSideJump[orient].bYFirst;
    /* Faster when the pad is held away from the wall */
    leap = aSideJump[orient].dirFlags;
    held = ((leap & SIDE_LEFT) != 0 && abPadHeld.left != 0) || ((leap & SIDE_RIGHT) != 0 && abPadHeld.right != 0);
    if ((leap & SIDE_LEFT) != 0) {
        player->gob_xVel = held ? GEX_POS(-10) : GEX_POS(-1);
    }
    if ((leap & SIDE_RIGHT) != 0) {
        player->gob_xVel = held ? GEX_POS(10) : GEX_POS(1);
    }
    if ((leap & SIDE_TOP) != 0) {
        player->gob_yVel = held ? GEX_POS(-16) : GEX_POS(-8);
    }
    if ((leap & SIDE_BOTTOM) != 0) {
        player->gob_yVel = held ? GEX_POS(10) : GEX_POS(8);
    }
    if ((leap & LEAP_UP) != 0) {
        player->gob_yVel += abPadHeld.up != 0 ? GEX_POS(-16) : GEX_POS(-8);
    }
    if (bSpeedPowerUp != 0) {
        player->gob_xVel = FIXED_MUL(player->gob_xVel, FIXED(1.5));
        player->gob_yVel = FIXED_MUL(player->gob_yVel, FIXED(1.5));
    }
    /* work1 = turn per frame, 8 frames until upright */
    player->gob_work1 = FIXED(aSideJump[orient].turn) / 8;
    SND_VoicePlay(VS_SIDE_JUMP);
    pClimbObject = NULL;
    /* work4/5 = speed kept while leaping */
    player->gob_work4 = player->gob_xVel;
    player->gob_work5 = player->gob_yVel;
    iPlayerFeetOffset = GEX_POS(-2);
    player->gob_oldContourDist = GEX_POS(-2);
    PlayerSideJump(player);
}

/* 0x413AC0
   FaceTongueLash (0x2F): face-wall tongue at half speed; 8 frames then FaceStick or FaceSwallow; tail
   FaceSpin, jump leaves */
void PlayerFaceTongueLash(GXPlayer *player)
{
    if ((abPadPressed.tail == 0 && abPadPressed.jump == 0) || abPadPressed.tongue != 0) {
        PlayerFollowFacePlatform(player);
        player->gob_work0 += FIXED(0.5);
        if (player->gob_work0 >= FIXED(1)) {
            player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_FACE_TONGUE;
    PlayerFaceTongueLash(player);
}

/* 0x413BE0
   TailBounce (0x03): tail spring frames 3-8 with hitboxes on and tile breaking, then BounceRise */
void PlayerTailBounce(GXPlayer *player)
{
    bAltHitboxActive = 1;
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 >= FIXED(1)) {
        player->gob_work0 -= FIXED(1);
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
    player->gob_currentFrameGroup = GXA_TAIL_BOUNCE;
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
    if (SND_VoicePlayIfEnabled(VS_TAIL_BOUNCE) == 0) {
        iPlayerSoundRequest = SFX_TAIL_BOUNCE;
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
    if (player->gob_yVel > GEX_POS(2)) {
        player->gob_currentFrameIndex = 1;
    }
    if (player->gob_yVel > GEX_POS(5)) {
        player->gob_currentFrameIndex = 2;
    }
    if (PlayerCheckAirActions(player) == 0) {
        PlayerAirSteer(player, GEX_POS(1));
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
    player->gob_currentFrameGroup = GXA_TAIL_BOUNCE;
    player->gob_angle = 0;
    if (player->gob_yVel > GEX_POS(2)) {
        player->gob_currentFrameIndex = 1;
    }
    if (player->gob_yVel > GEX_POS(5)) {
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
    if (player->gob_yVel > GEX_POS(-14)) {
        player->gob_currentFrameIndex = 10;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    if (player->gob_yVel > GEX_POS(-9)) {
        player->gob_currentFrameIndex = 0;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    if (player->gob_work0 != 0) {
        player->gob_work0--;
        player->gob_yVel = player->gob_work1;
    }
    if (PlayerCheckAirActions(player) == 0) {
        if (player->gob_yVel > GEX_POS(2)) {
            if (abPadHeld.down == 0) {
                InitPlayerFall(player);
                return;
            }
            InitPlayerBounceFall(player);
            return;
        }
        PlayerAirSteer(player, GEX_POS(1));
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
    player->gob_currentFrameGroup = GXA_TAIL_BOUNCE;
    player->gob_currentFrameIndex = 9;
    if (abPadHeld.up == 0 || abPadHeld.jump == 0) {
        player->gob_yVel = GEX_POS(-10);
    }
    else {
        player->gob_yVel = GEX_POS(-14);
    }
    player->gob_yAccl = GEX_POS(1.25);
    player->gob_maxyVel = GEX_POS(14);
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
    player->gob_currentFrameGroup = GXA_AIR_TO_SIDE;
    switch (PlayerGetOrientation(player)) {
    case ORIENT(0):
    case ORIENT_FLIPPED | ORIENT(180):
        player->gob_ypos -= GEX_POS(32);
        if (pClimbObject == NULL) {
            player->gob_xpos = GEX_POS_TILE_LAST(player->gob_checkXpos);
        }
        break;
    case ORIENT(90):
    case ORIENT_FLIPPED | ORIENT(270):
        if (pClimbObject == NULL) {
            player->gob_ypos = GEX_POS_TILE_LAST(player->gob_checkYpos);
        }
        break;
    case ORIENT(180):
    case ORIENT_FLIPPED | ORIENT(0):
        player->gob_ypos -= GEX_POS(32);
        if (pClimbObject == NULL) {
            player->gob_xpos = GEX_POS_TILE_START(player->gob_checkXpos);
        }
        break;
    default:
        DEBUG_Printf("Bad Initial Side Stick Angle\n");
        break;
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
    player->gob_currentFrameGroup = GXA_AIR_TO_SIDE;
    switch (PlayerGetOrientation(player)) {
    case ORIENT(0):
    case ORIENT(180):
    case ORIENT_FLIPPED | ORIENT(0):
    case ORIENT_FLIPPED | ORIENT(180):
        player->gob_ypos -= GEX_POS(32);
        break;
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
    player->gob_ypos -= GEX_POS(32);
    player->gob_state = PS_AirToFaceCrawl;
    player->gob_currentFrameGroup = GXA_AIR_TO_FACE;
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
            player->gob_ypos += GEX_POS(32);
            iPlayerFeetOffset = GEX_POS(-32);
            player->gob_oldContourDist = GEX_POS(-32);
            InitPlayerFalling(player);
            return;
        }
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    PlayerAirSteer(player, GEX_POS(1));
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
    if (PlayerTryGrabWall(player) == 0) {
        PlayerMoveY(player);
        TILES_CheckYTileClid(pLevData, (GXObject *)player, (TileHitFunc *)PlayerHitFloorOrCeiling);
        PlayerCheckSplash(player);
        if (PlayerCheckBounceRequest(player) != 0) {
            player->gob_ypos += GEX_POS(32);
            return;
        }
        if (PlayerCheckLanding(player) != 0) {
            player->gob_ypos += GEX_POS(32);
            iPlayerFeetOffset = GEX_POS(-32);
            player->gob_oldContourDist = GEX_POS(-32);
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
    player->gob_currentFrameGroup = GXA_FACE_TO_AIR;
    maxXVel = iAirMaxXVel;
    player->gob_yAccl = GEX_POS(1.25);
    player->gob_maxyVel = GEX_POS(14);
    player->gob_maxxVel = maxXVel;
    player->gob_oldContourDist = GEX_POS(-32);
    iPlayerFeetOffset = GEX_POS(-32);
    player->gob_yVel = GEX_POS(2);
    player->gob_xVel = 0;
    if (abPadHeld.left == 0) {
        if (abPadHeld.right != 0) {
            player->gob_xVel = GEX_POS(4);
        }
    }
    else {
        player->gob_xVel = GEX_POS(-4);
    }
    if (abPadHeld.up == 0) {
        if (abPadHeld.down != 0) {
            player->gob_yVel = GEX_POS(4);
        }
    }
    else {
        player->gob_yVel = GEX_POS(8);
    }
    if (bSpeedPowerUp != 0) {
        player->gob_xVel = FIXED_MUL(player->gob_xVel, FIXED(1.5));
        player->gob_yVel = FIXED_MUL(player->gob_yVel, FIXED(1.5));
    }
    /* work4/5 = speed kept while leaping */
    player->gob_work4 = player->gob_xVel;
    player->gob_work5 = player->gob_yVel;
    abPadPressed.jump = 0;
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerFaceCrawlToAir(player);
}
