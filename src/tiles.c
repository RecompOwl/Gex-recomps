#include "gex.h"

/* Walls at the left and right edge of the screen in autoscroll levels */
#define SCROLL_WALL_LEFT GEX_POS(16)
#define SCROLL_WALL_RIGHT GEX_POS(SCREEN_WIDTH - 16)
/* The points of an object that are tested against the tiles: from this far inside its box, one per tile */
#define PROBE_INSET GEX_POS(8)

/* 0x42CC70
   Crushed or touched a deadly tile: PlayerKill if obj is Gex */
void TILE_KillPlayer(int unused, GXObject *obj)
{
    if (obj == (GXObject *)pPlayer) {
        PlayerKill();
    }
}

/* Pushed from both sides in one tick: crushed */
static void TILE_CheckCrushed(GXObject *obj, int oppositeEdge)
{
    if (oppositeEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
}

/* The object is at an edge of the screen */
static void TILES_CallHitFunc(GXObject *obj, TileHitFunc *pfnHit)
{
    if (pfnHit != NULL) {
        pfnHit(obj, NULL);
    }
}

/* 0x42CC90
   Autoscroll: keeps the object inside the screen, crushing Gex between the edge and a wall
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x15984 */
int TILES_CheckHorizForcedScroll(GXObject *obj, TileHitFunc *pfnHit)
{
    FrameInfo fi;

    /* The left and right edges are walls */
    if (iAutoscrollSpeedX != 0) {
        if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
            return 0;
        }
        if (fi.fi_right - iCameraX >= SCROLL_WALL_RIGHT) {
            bTileHitInFront = 1;
            obj->gob_xpos += SCROLL_WALL_RIGHT - GEX_POS(1) - (fi.fi_right - iCameraX);
            TILES_CallHitFunc(obj, pfnHit);
            obj->gob_leftEdge = iCameraX + SCROLL_WALL_RIGHT - GEX_POS(1);
            TILE_CheckCrushed(obj, obj->gob_rightEdge);
        }
        if (fi.fi_left - iCameraX < SCROLL_WALL_LEFT) {
            bTileHitInFront = 1;
            obj->gob_xpos += SCROLL_WALL_LEFT + GEX_POS(1) - (fi.fi_left - iCameraX);
            TILES_CallHitFunc(obj, pfnHit);
            obj->gob_rightEdge = iCameraX + SCROLL_WALL_LEFT + GEX_POS(1);
            TILE_CheckCrushed(obj, obj->gob_leftEdge);
        }
    }
    return 0;
}

/* 0x42CD90
   Autoscroll: keeps the object inside the screen, crushing Gex between the edge and a floor
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x15B10 */
int TILES_CheckVertForcedScroll(GXObject *obj, TileHitFunc *pfnHit)
{
    FrameInfo fi;

    /* The upper and lower edges are walls */
    if (iAutoscrollSpeedY != 0) {
        if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
            return 0;
        }
        if (fi.fi_bottom - iCameraY >= GEX_POS(SCREEN_HEIGHT)) {
            /* BUG (tested): should subtract, this pushes the object further down */
            obj->gob_ypos += fi.fi_bottom - iCameraY - (GEX_POS(SCREEN_HEIGHT) + 1);
            TILES_CallHitFunc(obj, pfnHit);
            /* BUG (tested): should be iCameraY */
            obj->gob_topEdge = iCameraX + GEX_POS(SCREEN_HEIGHT);
            TILE_CheckCrushed(obj, obj->gob_bottomEdge);
        }
        if (fi.fi_top - iCameraY < 0) {
            obj->gob_ypos -= fi.fi_top - iCameraY;
            TILES_CallHitFunc(obj, pfnHit);
            obj->gob_bottomEdge = iCameraY;
            TILE_CheckCrushed(obj, obj->gob_topEdge);
        }
    }
    return 0;
}

/* 0x42CE70
   Block at a world position. Off the map: wall left and right, nothing above, deadly below
   [OFFICIAL_ALPHA] name verified against alpha 0x11e18 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11E18
   3DO retail (LaunchMe) address: 0x15C68 */
M1Block *TILES_GetBlockAddress(RM_Map *map, M1Block *PTR32 *blocks, int x, int y)
{
    if (x < 0) {
        return &blkOffMapLeft;
    }
    if (x >= map->rmp_width) {
        return &blkOffMapRight;
    }
    if (y < 0) {
        return &blkOffMapAbove;
    }
    if (y >= map->rmp_height) {
        return &blkOffMapBelow;
    }
    return RM_GetBlockAt(map, blocks, x, y);
}

typedef enum TileSide { TILESIDE_LEFT, TILESIDE_RIGHT, TILESIDE_UP, TILESIDE_DOWN } TileSide;

/* Calls the handler of the tile at (x, y) for this side of the object. Returns the block if the object was pushed out of
   the tile, else NULL */
static M1Block *TILES_HitTileAt(GXObject *obj, int x, int y, TileSide side)
{
    M1Block *block;
    TileData *tile;
    TileHitFunc *handler;

    block = TILES_GetBlockAddress(pLevData->lvl_map, pLevData->lvl_blocks, x, y);
    if (block == NULL) {
        return NULL;
    }
    obj->gob_checkXpos = x;
    obj->gob_checkYpos = y;
    if (block->blk_attributeID >= NUM_TILE_ATTRIBUTES) {
        return NULL;
    }
    tile = &aTileAttributes[block->blk_attributeID];
    switch (side) {
    case TILESIDE_LEFT:
        handler = tile->til_leftFunc;
        break;
    case TILESIDE_RIGHT:
        handler = tile->til_rightFunc;
        break;
    case TILESIDE_UP:
        handler = tile->til_upFunc;
        break;
    default:
        handler = tile->til_downFunc;
    }
    if (handler == NULL || handler(obj, block) == 0) {
        return NULL;
    }
    return block;
}

/* 0x42CEC0
   Like TILES_CheckXTileClid, but with one probe at gob_ypos + yOffset
   [OFFICIAL_ALPHA] name verified against alpha 0x11ee8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11EE8
   3DO retail (LaunchMe) address: 0x15D34 */
int TILES_CheckOneXPoint(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit, int yOffset)
{
    M1Block *block;
    int edgeX;
    bool movingLeft;
    FrameInfo fi;

    if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
        return 0;
    }
    /* One probe at the front edge */
    bTileHitInFront = 0;
    movingLeft = obj->gob_xpos - obj->gob_xold < 0;
    block = TILES_HitTileAt(obj, movingLeft ? fi.fi_left : fi.fi_right, obj->gob_ypos + yOffset,
                            movingLeft ? TILESIDE_LEFT : TILESIDE_RIGHT);
    if (block != NULL) {
        bTileHitInFront = 1;
        if (pfnHit != NULL) {
            pfnHit(obj, block);
        }
    }
    bTileHitInFront = 0;
    /* Screen edge as a wall */
    if (iAutoscrollSpeedX != 0) {
        if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
            return 0;
        }
        if (movingLeft) {
            edgeX = fi.fi_left - iCameraX;
            if (edgeX < SCROLL_WALL_LEFT) {
                obj->gob_xpos += SCROLL_WALL_LEFT + GEX_POS(1) - edgeX;
                bTileHitInFront = 1;
                TILES_CallHitFunc(obj, pfnHit);
            }
        }
        else {
            edgeX = fi.fi_right - iCameraX;
            if (edgeX >= SCROLL_WALL_RIGHT) {
                obj->gob_xpos += SCROLL_WALL_RIGHT - GEX_POS(1) - edgeX;
                bTileHitInFront = 1;
                TILES_CallHitFunc(obj, pfnHit);
            }
        }
    }
    return 0;
}

/* 0x42D060
   Pushes obj out of tiles in x: calls the handler of each tile it touches, then pfnHit
   [OFFICIAL_ALPHA] name verified against alpha 0x12138 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x12138
   3DO retail (LaunchMe) address: 0x15FC0 */
int TILES_CheckXTileClid(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit)
{
    FrameInfo fi;
    M1Block *block;
    int y;
    int yLast;
    bool movingLeft;

    iWallProbePoints = 0;
    bWallFirstProbeMissed = 0;
    bTileHitInFront = 0;
    iWallHitY = -1;
    if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
        return 0;
    }
    movingLeft = obj->gob_xpos - obj->gob_xold < 0;
    /* Points one tile apart from the top to the bottom */
    yLast = fi.fi_bottom - PROBE_INSET;
    /* 1. Front edge */
    y = fi.fi_top + PROBE_INSET;
    while (true) {
        iWallProbePoints++;
        CLD_ComputeAngleEdges(obj, &fi);
        if (movingLeft) {
            block = TILES_HitTileAt(obj, fi.fi_left, y, TILESIDE_LEFT);
        }
        else {
            block = TILES_HitTileAt(obj, fi.fi_right, y, TILESIDE_RIGHT);
        }
        if (block != NULL && pfnHit != NULL) {
            bTileHitInFront = 1;
            /* The callback returns 0 to stop */
            if (pfnHit(obj, block) == 0) {
                break;
            }
        }
        /* For the crawl code: the wall starts below the first probe */
        if (iWallProbePoints == 1 && iWallHitPoints == 0) {
            bWallFirstProbeMissed = 1;
        }
        if (y == yLast) {
            break;
        }
        y = min(y + TILE_SIZE, yLast);
    }
    /* 2. Back edge */
    y = fi.fi_top + PROBE_INSET;
    while (true) {
        CLD_ComputeAngleEdges(obj, &fi);
        if (movingLeft) {
            block = TILES_HitTileAt(obj, fi.fi_right, y, TILESIDE_RIGHT);
        }
        else {
            block = TILES_HitTileAt(obj, fi.fi_left, y, TILESIDE_LEFT);
        }
        if (block != NULL && pfnHit != NULL) {
            pfnHit(obj, block);
        }
        if (y == yLast) {
            break;
        }
        y = min(y + TILE_SIZE, yLast);
    }
    /* 3. Screen edges in autoscroll levels */
    bTileHitInFront = 0;
    CLD_ComputeAngleEdges(obj, &fi);
    obj->gob_checkXpos = movingLeft ? fi.fi_left : fi.fi_right;
    TILES_CheckHorizForcedScroll(obj, pfnHit);
    return 0;
}

/* 0x42D2C0
   Pushes obj out of tiles in y: calls the handler of each tile it touches, then pfnHit
   [OFFICIAL_ALPHA] name verified against alpha 0x1253c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1253C
   3DO retail (LaunchMe) address: 0x16450 */
int TILES_CheckYTileClid(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit)
{
    FrameInfo fi;
    M1Block *block;
    int x;
    int xLast;
    int pass;
    bool movingUp;

    iWallProbePoints = 0;
    if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
        return 0;
    }
    movingUp = obj->gob_ypos - obj->gob_yold < 0;
    /* Points one tile apart from left to right */
    xLast = fi.fi_right - PROBE_INSET;
    /* 1. Back edge, 2. front edge (opposite order of TILES_CheckXTileClid) */
    for (pass = 1; pass <= 2; pass++) {
        x = fi.fi_left + PROBE_INSET;
        while (true) {
            iWallProbePoints++;
            CLD_ComputeAngleEdges(obj, &fi);
            if (movingUp == (pass == 2)) {
                block = TILES_HitTileAt(obj, x, fi.fi_top, TILESIDE_UP);
            }
            else {
                block = TILES_HitTileAt(obj, x, fi.fi_bottom, TILESIDE_DOWN);
            }
            /* The callback returns 0 to stop */
            if (block != NULL && pfnHit != NULL && pfnHit(obj, block) == 0) {
                break;
            }
            if (x == xLast) {
                break;
            }
            x = min(x + TILE_SIZE, xLast);
        }
    }
    /* 3. Screen edges in autoscroll levels */
    CLD_ComputeAngleEdges(obj, &fi);
    obj->gob_checkYpos = movingUp ? fi.fi_top : fi.fi_bottom;
    TILES_CheckVertForcedScroll(obj, pfnHit);
    return 0;
}

/* Whether the tested point of the object is in the solid part of the tile. surfaceY: the surface inside a tile with a
   contour (solid below it), else 0 */
static bool TILE_IsSolidAtProbe(GXObject *obj, M1Block *block, int *surfaceY)
{
    *surfaceY = 0;
    if (!HAS_SURFACE(block->blk_contourID)) {
        return true;
    }
    *surfaceY = M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_IN_TILE(obj->gob_checkXpos));
    return *surfaceY != 0 && (int)GEX_POS_IN_TILE(obj->gob_checkYpos) >= *surfaceY - GEX_POS(1);
}

/* 0x42D4E0
   Wall touched with the left edge: pushes the object right; 1 = pushed */
int TILE_PushRight(GXObject *obj, M1Block *block)
{
    int surfaceY;

    if (!TILE_IsSolidAtProbe(obj, block, &surfaceY)) {
        return 0;
    }
    obj->gob_rightEdge = GEX_POS_TILE_START(obj->gob_checkXpos) + TILE_SIZE;
    obj->gob_xpos += obj->gob_rightEdge - obj->gob_checkXpos;
    TILE_CheckCrushed(obj, obj->gob_leftEdge);
    return 1;
}

/* 0x42D5C0
   Wall touched with the right edge: pushes the object left; 1 = pushed */
int TILE_PushLeft(GXObject *obj, M1Block *block)
{
    int surfaceY;

    if (!TILE_IsSolidAtProbe(obj, block, &surfaceY)) {
        return 0;
    }
    obj->gob_leftEdge = GEX_POS_TILE_START(obj->gob_checkXpos) - 1;
    obj->gob_xpos += obj->gob_leftEdge - obj->gob_checkXpos;
    TILE_CheckCrushed(obj, obj->gob_rightEdge);
    return 1;
}

/* 0x42D680
   Ceiling touched with the top edge: pushes the object down */
int TILE_PushDown(GXObject *obj, M1Block *block)
{
    obj->gob_bottomEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + TILE_SIZE;
    obj->gob_ypos += obj->gob_bottomEdge - obj->gob_checkYpos;
    TILE_CheckCrushed(obj, obj->gob_topEdge);
    return 1;
}

/* 0x42D6E0
   Floor touched with the bottom edge: pushes the object up; 1 = pushed */
int TILE_PushUp(GXObject *obj, M1Block *block)
{
    int surfaceY;

    if (!TILE_IsSolidAtProbe(obj, block, &surfaceY)) {
        return 0;
    }
    /* Onto the surface, or just above the tile */
    obj->gob_topEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + (surfaceY != 0 ? surfaceY : -1);
    obj->gob_ypos += obj->gob_topEdge - obj->gob_checkYpos;
    TILE_CheckCrushed(obj, obj->gob_bottomEdge);
    return 1;
}

/* 0x42D7B0
   Til_groundFunc of solid tiles; never called on PC */
int TILE_SolidGround(GXObject *obj, M1Block *block)
{
    return 0;
}

/* For the wall crawl: counts the points that hit the wall and remembers the top of the first one */
static void TILE_CountWallHit(GXObject *obj, int surfaceY)
{
    iWallHitPoints++;
    if (iWallHitY < 0) {
        iWallHitY = GEX_POS_TILE_START(obj->gob_checkYpos) + (surfaceY != 0 ? surfaceY - GEX_POS(1) : 0);
    }
}

/* 0x42D7C0
   TILE_PushRight for Gex: stops 1/65536 px earlier and counts iWallHitPoints for the wall crawl */
int TILE_PushPlayerRight(GXObject *obj, M1Block *block)
{
    int surfaceY;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushRight(obj, block);
    }
    if (!TILE_IsSolidAtProbe(obj, block, &surfaceY)) {
        return 0;
    }
    TILE_CountWallHit(obj, surfaceY);
    obj->gob_rightEdge = GEX_POS_TILE_START(obj->gob_checkXpos) + TILE_SIZE - 1;
    obj->gob_xpos += obj->gob_rightEdge - obj->gob_checkXpos;
    TILE_CheckCrushed(obj, obj->gob_leftEdge);
    return 1;
}

/* 0x42D910
   TILE_PushLeft for Gex: stops 1/65536 px earlier and counts iWallHitPoints for the wall crawl */
int TILE_PushPlayerLeft(GXObject *obj, M1Block *block)
{
    int surfaceY;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushLeft(obj, block);
    }
    if (!TILE_IsSolidAtProbe(obj, block, &surfaceY)) {
        return 0;
    }
    TILE_CountWallHit(obj, surfaceY);
    obj->gob_leftEdge = GEX_POS_TILE_START(obj->gob_checkXpos);
    obj->gob_xpos += obj->gob_leftEdge - obj->gob_checkXpos;
    TILE_CheckCrushed(obj, obj->gob_rightEdge);
    return 1;
}

/* 0x42DA40
   TILE_PushDown for Gex: 1/65536 px less */
int TILE_PushPlayerDown(GXObject *obj, M1Block *block)
{
    if (obj != (GXObject *)pPlayer) {
        return TILE_PushDown(obj, block);
    }
    obj->gob_bottomEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + TILE_SIZE - 1;
    obj->gob_ypos += obj->gob_bottomEdge - obj->gob_checkYpos;
    TILE_CheckCrushed(obj, obj->gob_topEdge);
    return 1;
}

/* 0x42DAB0
   TILE_PushUp for Gex */
int TILE_PushPlayerUp(GXObject *obj, M1Block *block)
{
    int surfaceY;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushUp(obj, block);
    }
    if (!TILE_IsSolidAtProbe(obj, block, &surfaceY)) {
        return 0;
    }
    obj->gob_topEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + surfaceY;
    obj->gob_ypos += obj->gob_topEdge - obj->gob_checkYpos;
    if (surfaceY == 0) {
        /* Just above the tile, but gob_topEdge is the tile itself (TILE_PushUp has the same value in both) */
        obj->gob_ypos--;
    }
    TILE_CheckCrushed(obj, obj->gob_bottomEdge);
    return 1;
}

/* 0x42DB90
   Til_groundFunc of walls for Gex; never called on PC */
int TILE_PlayerSolidGround(GXObject *obj, M1Block *block)
{
    if (obj == (GXObject *)pPlayer) {
        return 0;
    }
    return TILE_SolidGround(obj, block);
}

/* 0x42DBB0
   45 degree floors do not push here; the contour test does it */
int TILE_SlopeLeft(GXObject *obj, M1Block *block)
{
    return 0;
}

/* 0x42DBC0
   45 degree floors do not push here; the contour test does it */
int TILE_SlopeRight(GXObject *obj, M1Block *block)
{
    return 0;
}

/* 0x42DBD0
   45 degree ceilings (TIL_CEIL_SOLID_*): pushes the object down to the slope */
int TILE_SlopeCeiling(GXObject *obj, M1Block *block)
{
    int surfaceY;
    int yInTile;

    switch (aTileAttributes[block->blk_attributeID].til_flags &
            (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR)) {
    case TIL_CEIL_SOLID_TL:
        surfaceY = GEX_POS(TILE_PIXELS - 1) - GEX_POS_IN_TILE(obj->gob_checkXpos);
        break;
    case TIL_CEIL_SOLID_TR:
        surfaceY = GEX_POS_IN_TILE(obj->gob_checkXpos);
        break;
    case TIL_SLOPE_UP_L:
    case TIL_SLOPE_UP_R:
        /* Floor slopes are flat from below */
        return TILE_PushDown(obj, block);
    default:
        return 0;
    }
    /* Solid above the slope */
    yInTile = GEX_POS_IN_TILE(obj->gob_checkYpos);
    if (yInTile > surfaceY) {
        return 0;
    }
    obj->gob_ypos += surfaceY - yInTile;
    obj->gob_bottomEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + surfaceY;
    TILE_CheckCrushed(obj, obj->gob_topEdge);
    return 1;
}

/* 0x42DCE0
   45 degree floors do not push here; the contour test does it */
int TILE_SlopeGround(GXObject *obj, M1Block *block)
{
    return 0;
}

/* 0x42DCF0
   Kills Gex, does not push */
int TILE_Deadly(GXObject *obj, M1Block *block)
{
    if (obj == (GXObject *)pPlayer) {
        TILE_KillPlayer(0, obj);
    }
    return 0;
}

/* 0x42DD10
   Kills Gex and pushes the object right */
int TILE_DeadlyLeft(GXObject *obj, M1Block *block)
{
    TILE_Deadly(obj, block);
    return TILE_PushRight(obj, block);
}

/* 0x42DD40
   Kills Gex and pushes the object left */
int TILE_DeadlyRight(GXObject *obj, M1Block *block)
{
    TILE_Deadly(obj, block);
    return TILE_PushLeft(obj, block);
}

/* 0x42DD70
   Kills Gex and pushes the object down */
int TILE_DeadlyUp(GXObject *obj, M1Block *block)
{
    TILE_Deadly(obj, block);
    return TILE_PushDown(obj, block);
}

/* 0x42DDA0
   Kills Gex and pushes the object up */
int TILE_DeadlyDown(GXObject *obj, M1Block *block)
{
    TILE_Deadly(obj, block);
    return TILE_PushUp(obj, block);
}

/* 0x42DDD0
   Til_groundFunc; never called on PC */
int TILE_DeadlyGround(GXObject *obj, M1Block *block)
{
    TILE_Deadly(obj, block);
    return TILE_SolidGround(obj, block);
}

/* 0x42DE00
   Attribute 0x73: kills Gex in the lower half of the tile */
int TILE_DeadlyLowerHalf(GXObject *obj, M1Block *block)
{
    if (GEX_POS_WHOLE_IN_TILE(obj->gob_checkYpos) < GEX_POS(16)) {
        return 0;
    }
    TILE_Deadly(obj, block);
    return 1;
}

/* 0x42DE30
   Hurts Gex, does not push */
int TILE_Hurt(GXObject *obj, M1Block *block)
{
    if ((GXObject *)pPlayer == obj) {
        PlayerTakeHit();
    }
    return 0;
}

/* 0x42DE50
   Hurts Gex and pushes the object right */
int TILE_HurtLeft(GXObject *obj, M1Block *block)
{
    TILE_Hurt(obj, block);
    return TILE_PushRight(obj, block);
}

/* 0x42DE80
   Hurts Gex and pushes the object left */
int TILE_HurtRight(GXObject *obj, M1Block *block)
{
    TILE_Hurt(obj, block);
    return TILE_PushLeft(obj, block);
}

/* 0x42DEB0
   Hurts Gex and pushes the object down */
int TILE_HurtUp(GXObject *obj, M1Block *block)
{
    TILE_Hurt(obj, block);
    return TILE_PushDown(obj, block);
}

/* 0x42DEE0
   Hurts Gex and pushes the object up */
int TILE_HurtDown(GXObject *obj, M1Block *block)
{
    TILE_Hurt(obj, block);
    return TILE_PushUp(obj, block);
}

/* 0x42DF10
   Til_groundFunc; never called on PC */
int TILE_HurtGround(GXObject *obj, M1Block *block)
{
    TILE_Hurt(obj, block);
    return TILE_SolidGround(obj, block);
}

/* 0x42DF40
   Attribute 0x3f: only prints 'Remove this tile'. In no level */
int TILE_ReportRemove(GXObject *obj, M1Block *block)
{
    DEBUG_Printf("Remove this tile!! at (%ld, %ld)\n", GEX_POS_TILE(obj->gob_checkXpos),
                 GEX_POS_TILE(obj->gob_checkYpos));
    return 0;
}

/* Lights up a bumper. An older light on this side ends at once: it swaps the tiles back */
static void TILE_StartBumperFlash(E_BUMPSIDE side, int x, int y)
{
    BumperFlash *flash;

    if (apBumperFlash[side] != NULL) {
        BumperFlashFinish(apBumperFlash[side]);
    }
    flash = (BumperFlash *)GOB_AddObject(OBT_BUMPER_FLASH, x, y, NULL);
    if (flash != NULL) {
        apBumperFlash[side] = flash;
        flash->bfl_side = side;
    }
}

/* Each bounce in a row is stronger, up to the last one of the tables */
static void TILE_NextBounce(void)
{
    if (iBumperChain != _countof(aBumperVertBounce) - 1) {
        iBumperChain++;
    }
}

/* 0x42DF80
   Floor bumper (attributes 0x61, 0x62; in no level): throws Gex up */
int TILE_BounceUp(GXObject *obj, M1Block *block)
{
    if (obj != (GXObject *)pPlayer) {
        return TILE_PushPlayerUp(obj, block);
    }
    TILE_StartBumperFlash(BUMP_UP, obj->gob_xpos, obj->gob_checkYpos);
    TILE_PushPlayerUp(obj, block);
    obj->gob_yVel = -aBumperVertBounce[iBumperChain].bb_yVel;
    iBounceRequest = aBumperVertBounce[iBumperChain].bb_request;
    TILE_NextBounce();
    return 0;
}

/* 0x42E040
   Ceiling bumper (attributes 0x64, 0x65): throws Gex down */
int TILE_BounceDown(GXObject *obj, M1Block *block)
{
    if (obj != (GXObject *)pPlayer) {
        return TILE_PushPlayerDown(obj, block);
    }
    TILE_StartBumperFlash(BUMP_DOWN, obj->gob_xpos, obj->gob_checkYpos);
    TILE_PushPlayerDown(obj, block);
    obj->gob_xVel = aBumperVertBounce[iBumperChain].bb_xVel;
    obj->gob_yVel = aBumperVertBounce[iBumperChain].bb_yVel;
    iBounceRequest = -aBumperVertBounce[iBumperChain].bb_request;
    TILE_NextBounce();
    return 0;
}

/* 0x42E110
   Wall bumper: throws Gex right */
int TILE_BounceRight(GXObject *obj, M1Block *block)
{
    if (obj != (GXObject *)pPlayer) {
        return TILE_PushPlayerRight(obj, block);
    }
    TILE_StartBumperFlash(BUMP_RIGHT, obj->gob_checkXpos, obj->gob_ypos);
    TILE_PushPlayerRight(obj, block);
    obj->gob_xVel = aBumperWallBounce[iBumperChain].bb_xVel;
    obj->gob_yVel = aBumperWallBounce[iBumperChain].bb_yVel;
    iBounceRequest = aBumperWallBounce[iBumperChain].bb_request;
    TILE_NextBounce();
    return 0;
}

/* 0x42E1E0
   Wall bumper: throws Gex left */
int TILE_BounceLeft(GXObject *obj, M1Block *block)
{
    if (obj != (GXObject *)pPlayer) {
        return TILE_PushPlayerLeft(obj, block);
    }
    TILE_StartBumperFlash(BUMP_LEFT, obj->gob_checkXpos, obj->gob_ypos);
    TILE_PushPlayerLeft(obj, block);
    obj->gob_xVel = -aBumperWallBounce[iBumperChain].bb_xVel;
    obj->gob_yVel = aBumperWallBounce[iBumperChain].bb_yVel;
    iBounceRequest = aBumperWallBounce[iBumperChain].bb_request;
    TILE_NextBounce();
    return 0;
}
