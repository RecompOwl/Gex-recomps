#include "gex.h"

/* 0x42CC70
   Crushed or touched a deadly tile: PlayerKill if obj is Gex */
void TILE_KillPlayer(int unused, GXObject *obj)
{
    if (obj == (GXObject *)pPlayer) {
        PlayerKill();
    }
}

/* 0x42CC90
   Autoscroll: keeps the object inside the screen, crushing Gex between the edge and a wall
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x15984 */
int TILES_CheckHorizForcedScroll(GXObject *obj, TileHitFunc *pfnHit)
{
    FrameInfo fi;

    /* Only in vertical autoscroll levels: the screen edges are walls */
    if (iAutoscrollSpeedX != 0) {
        if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
            return 0;
        }
        /* Right edge, 304 px */
        if (fi.fi_right - iCameraX >= GEX_POS(304)) {
            bTileHitInFront = 1;
            obj->gob_xpos += GEX_POS(303) - (fi.fi_right - iCameraX);
            if (pfnHit != NULL) {
                pfnHit(obj, NULL);
            }
            obj->gob_leftEdge = iCameraX + GEX_POS(303);
            if (obj->gob_rightEdge != 0) {
                TILE_KillPlayer(0, obj);
            }
        }
        /* Left edge, 16 px */
        if (fi.fi_left - iCameraX < GEX_POS(16)) {
            bTileHitInFront = 1;
            obj->gob_xpos += GEX_POS(17) - (fi.fi_left - iCameraX);
            if (pfnHit != NULL) {
                pfnHit(obj, NULL);
            }
            obj->gob_rightEdge = iCameraX + GEX_POS(17);
            if (obj->gob_leftEdge != 0) {
                TILE_KillPlayer(0, obj);
            }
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

    /* Only in horizontal autoscroll levels: the screen edges are walls */
    if (iAutoscrollSpeedY != 0) {
        if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
            return 0;
        }
        /* BUG (tested): should subtract, this pushes the object further down */
        if (fi.fi_bottom - iCameraY >= GEX_POS(SCREEN_HEIGHT)) {
            obj->gob_ypos = obj->gob_ypos + (fi.fi_bottom - iCameraY) - 0xf00001;
            if (pfnHit != NULL) {
                pfnHit(obj, NULL);
            }
            /* BUG (tested): should be iCameraY */
            obj->gob_topEdge = iCameraX + GEX_POS(SCREEN_HEIGHT);
            if (obj->gob_bottomEdge != 0) {
                TILE_KillPlayer(0, obj);
            }
        }
        /* Top edge */
        if (fi.fi_top - iCameraY < 0) {
            obj->gob_ypos -= fi.fi_top - iCameraY;
            if (pfnHit != NULL) {
                pfnHit(obj, NULL);
            }
            obj->gob_bottomEdge = iCameraY;
            if (obj->gob_topEdge != 0) {
                TILE_KillPlayer(0, obj);
            }
        }
    }
    return 0;
}

/* 0x42CE70
   Block at a world position. Off the map: wall left and right, nothing above, deadly below
   [OFFICIAL_ALPHA] name verified against alpha 0x11e18 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11E18
   3DO retail (LaunchMe) address: 0x15C68 */
M1Block *TILES_GetBlockAddress(RM_Map *map, M1Block **blocks, int x, int y)
{
    if (x < 0) {
        return &blkOffMapLeft;
    }
    if (map->rmp_width <= x) {
        return &blkOffMapRight;
    }
    if (y < 0) {
        return &blkOffMapAbove;
    }
    if (y < map->rmp_height) {
        return RM_GetBlockAt(map, blocks, x, y);
    }
    return &blkOffMapBelow;
}

/* 0x42CEC0
   Like TILES_CheckXTileClid, but with one probe at gob_ypos + yOffset
   [OFFICIAL_ALPHA] name verified against alpha 0x11ee8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11EE8
   3DO retail (LaunchMe) address: 0x15D34 */
int TILES_CheckOneXPoint(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit, int yOffset)
{
    int y;
    M1Block *block;
    TileHitFunc *handler;
    int bPushed;
    int edgeX;
    bool movingLeft;
    FrameInfo fi;
    int checkX;
    ushort attr;

    if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
        return 0;
    }
    /* One probe at the front edge */
    bTileHitInFront = 0;
    movingLeft = obj->gob_xpos - obj->gob_xold < 0;
    if (movingLeft) {
        checkX = fi.fi_left;
    }
    else {
        checkX = fi.fi_right;
    }
    y = yOffset + obj->gob_ypos;
    block = TILES_GetBlockAddress(pLevData->lvl_map, pLevData->lvl_blocks, checkX, y);
    if (block != NULL) {
        obj->gob_checkXpos = checkX;
        obj->gob_checkYpos = y;
        attr = block->blk_attributeID;
        /* Run the push handler of the tile, then the callback */
        if (attr < 126) {
            if (movingLeft) {
                handler = aTileAttributes[attr].til_leftFunc;
            }
            else {
                handler = aTileAttributes[attr].til_rightFunc;
            }
            if (handler != NULL && (bPushed = handler(obj, block)) != 0) {
                bTileHitInFront = 1;
                if (pfnHit != NULL) {
                    pfnHit(obj, block);
                }
            }
        }
    }
    bTileHitInFront = 0;
    /* Screen edge as a wall */
    if (iAutoscrollSpeedX != 0) {
        if (CLD_ComputeAngleEdges(obj, &fi) == 0) {
            return 0;
        }
        if (movingLeft) {
            edgeX = fi.fi_left;
        }
        else {
            edgeX = fi.fi_right;
        }
        edgeX -= iCameraX;
        if (movingLeft) {
            if (edgeX < GEX_POS(16)) {
                obj->gob_xpos += GEX_POS(17) - edgeX;
                bTileHitInFront = 1;
                if (pfnHit != NULL) {
                    pfnHit(obj, NULL);
                }
            }
        }
        else if (edgeX >= GEX_POS(304)) {
            obj->gob_xpos += GEX_POS(303) - edgeX;
            bTileHitInFront = 1;
            if (pfnHit != NULL) {
                pfnHit(obj, NULL);
                return 0;
            }
        }
    }
    return 0;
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
    if (block->blk_attributeID >= 126) {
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
    /* Probes every 32 px, from 8 px below the top to 8 px above the bottom */
    yLast = fi.fi_bottom - GEX_POS(8);
    /* 1. Front edge */
    y = fi.fi_top + GEX_POS(8);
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
        y = min(y + 0x200000, yLast);
    }
    /* 2. Back edge */
    y = fi.fi_top + GEX_POS(8);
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
        y = min(y + 0x200000, yLast);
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
    /* Probes every 32 px, 8 px inside the box */
    xLast = fi.fi_right - GEX_POS(8);
    /* 1. Back edge, 2. front edge (opposite order of TILES_CheckXTileClid) */
    for (pass = 1; pass <= 2; pass++) {
        x = fi.fi_left + GEX_POS(8);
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
            x = min(x + 0x200000, xLast);
        }
    }
    /* 3. Screen edges in autoscroll levels */
    CLD_ComputeAngleEdges(obj, &fi);
    obj->gob_checkYpos = movingUp ? fi.fi_top : fi.fi_bottom;
    TILES_CheckVertForcedScroll(obj, pfnHit);
    return 0;
}

/* 0x42D4E0
   Wall touched with the left edge: pushes the object right; 1 = pushed */
int TILE_PushRight(GXObject *obj, M1Block *block)
{
    int contourY;
    uint xInTile;

    /* Contour: solid below the surface only */
    xInTile = GEX_POS_IN_TILE(obj->gob_checkXpos);
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed left and right in one frame: crushed */
        obj->gob_xpos += GEX_POS(32) - xInTile;
        obj->gob_rightEdge = GEX_POS_TILE_START(obj->gob_checkXpos) + GEX_POS(32);
        if (obj->gob_leftEdge != 0) {
            TILE_KillPlayer(0, obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, xInTile);
    if (contourY == 0 || (int)GEX_POS_IN_TILE(obj->gob_checkYpos) < contourY - GEX_POS(1)) {
        return 0;
    }
    obj->gob_xpos += GEX_POS(32) - xInTile;
    obj->gob_rightEdge = GEX_POS_TILE_START(obj->gob_checkXpos) + GEX_POS(32);
    if (obj->gob_leftEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
    return 1;
}

/* 0x42D5C0
   Wall touched with the right edge: pushes the object left; 1 = pushed */
int TILE_PushLeft(GXObject *obj, M1Block *block)
{
    int contourY;
    uint xInTile;

    /* Contour: solid below the surface only */
    xInTile = GEX_POS_IN_TILE(obj->gob_checkXpos);
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed left and right in one frame: crushed */
        obj->gob_xpos -= xInTile + 1;
        obj->gob_leftEdge = GEX_POS_TILE_START(obj->gob_checkXpos) - 1;
        if (obj->gob_rightEdge != 0) {
            TILE_KillPlayer(0, obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, xInTile);
    if (contourY == 0 || (int)GEX_POS_IN_TILE(obj->gob_checkYpos) < contourY - GEX_POS(1)) {
        return 0;
    }
    obj->gob_xpos -= xInTile + 1;
    obj->gob_leftEdge = GEX_POS_TILE_START(obj->gob_checkXpos) - 1;
    if (obj->gob_rightEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
    return 1;
}

/* 0x42D680
   Ceiling touched with the top edge: pushes the object down */
int TILE_PushDown(GXObject *obj, M1Block *block)
{
    obj->gob_bottomEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + GEX_POS(32);
    /* Pushed up and down in one frame: crushed */
    obj->gob_ypos += GEX_POS(32) - GEX_POS_IN_TILE(obj->gob_checkYpos);
    if (obj->gob_topEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
    return 1;
}

/* 0x42D6E0
   Floor touched with the bottom edge: pushes the object up; 1 = pushed */
int TILE_PushUp(GXObject *obj, M1Block *block)
{
    int contourY;
    int yInTile;

    /* Contour: onto its surface */
    yInTile = GEX_POS_IN_TILE(obj->gob_checkYpos);
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed up and down in one frame: crushed */
        obj->gob_ypos -= yInTile + 1;
        obj->gob_topEdge = GEX_POS_TILE_START(obj->gob_checkYpos) - 1;
        if (obj->gob_bottomEdge != 0) {
            TILE_KillPlayer(0, obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, GEX_POS_IN_TILE(obj->gob_checkXpos));
    if (contourY == 0 || yInTile < contourY - GEX_POS(1)) {
        return 0;
    }
    obj->gob_ypos += contourY - yInTile;
    obj->gob_topEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + contourY;
    if (obj->gob_bottomEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
    return 1;
}

/* 0x42D7B0
   Til_groundFunc of solid tiles; never called on PC */
int TILE_SolidGround(GXObject *obj, M1Block *block)
{
    return 0;
}

/* 0x42D7C0
   TILE_PushRight for Gex: stops 1 px earlier and counts iWallHitPoints for the wall crawl */
int TILE_PushPlayerRight(GXObject *obj, M1Block *block)
{
    int contourY;
    uint xInTile;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushRight(obj, block);
    }
    xInTile = GEX_POS_IN_TILE(obj->gob_checkXpos);
    if ((block->blk_contourID & 0xfff) == 0) {
        iWallHitPoints++;
        if (iWallHitY < 0) {
            iWallHitY = GEX_POS_TILE_START(obj->gob_checkYpos);
        }
        obj->gob_xpos += 0x1fffff - xInTile;
        obj->gob_rightEdge = GEX_POS_TILE_START(obj->gob_checkXpos) + 0x1fffff;
        if (obj->gob_leftEdge != 0) {
            TILE_KillPlayer(0, obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, xInTile);
    if (contourY == 0 || (int)GEX_POS_IN_TILE(obj->gob_checkYpos) < contourY - GEX_POS(1)) {
        return 0;
    }
    iWallHitPoints++;
    if (iWallHitY < 0) {
        iWallHitY = GEX_POS_TILE_START(obj->gob_checkYpos) + contourY - GEX_POS(1);
    }
    obj->gob_xpos += 0x1fffff - xInTile;
    obj->gob_rightEdge = GEX_POS_TILE_START(obj->gob_checkXpos) + 0x1fffff;
    if (obj->gob_leftEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
    return 1;
}

/* 0x42D910
   TILE_PushLeft for Gex: stops 1 px earlier and counts iWallHitPoints for the wall crawl */
int TILE_PushPlayerLeft(GXObject *obj, M1Block *block)
{
    int contourY;
    uint xInTile;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushLeft(obj, block);
    }
    xInTile = GEX_POS_IN_TILE(obj->gob_checkXpos);
    if ((block->blk_contourID & 0xfff) == 0) {
        iWallHitPoints++;
        if (iWallHitY < 0) {
            iWallHitY = GEX_POS_TILE_START(obj->gob_checkYpos);
        }
        obj->gob_xpos -= xInTile;
        obj->gob_leftEdge = GEX_POS_TILE_START(obj->gob_checkXpos);
        if (obj->gob_rightEdge != 0) {
            TILE_KillPlayer(0, obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, xInTile);
    if (contourY == 0 || (int)GEX_POS_IN_TILE(obj->gob_checkYpos) < contourY - GEX_POS(1)) {
        return 0;
    }
    iWallHitPoints++;
    if (iWallHitY < 0) {
        iWallHitY = GEX_POS_TILE_START(obj->gob_checkYpos) + contourY - GEX_POS(1);
    }
    obj->gob_xpos -= xInTile;
    obj->gob_leftEdge = GEX_POS_TILE_START(obj->gob_checkXpos);
    if (obj->gob_rightEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
    return 1;
}

/* 0x42DA40
   TILE_PushDown for Gex: 1 px less */
int TILE_PushPlayerDown(GXObject *obj, M1Block *block)
{
    if (obj != (GXObject *)pPlayer) {
        return TILE_PushDown(obj, block);
    }
    obj->gob_bottomEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + 0x1fffff;
    obj->gob_ypos += 0x1fffff - GEX_POS_IN_TILE(obj->gob_checkYpos);
    if (obj->gob_topEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
    return 1;
}

/* 0x42DAB0
   TILE_PushUp for Gex */
int TILE_PushPlayerUp(GXObject *obj, M1Block *block)
{
    int contourY;
    int yInTile;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushUp(obj, block);
    }
    /* Contour: onto its surface */
    yInTile = GEX_POS_IN_TILE(obj->gob_checkYpos);
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed up and down in one frame: crushed */
        obj->gob_ypos -= yInTile + 1;
        obj->gob_topEdge = GEX_POS_TILE_START(obj->gob_checkYpos);
        if (obj->gob_bottomEdge != 0) {
            TILE_KillPlayer(0, obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData, (uint)block->blk_contourID, GEX_POS_IN_TILE(obj->gob_checkXpos));
    if (contourY == 0 || yInTile < contourY - GEX_POS(1)) {
        return 0;
    }
    obj->gob_ypos += contourY - yInTile;
    obj->gob_topEdge = GEX_POS_TILE_START(obj->gob_checkYpos) + contourY;
    if (obj->gob_bottomEdge != 0) {
        TILE_KillPlayer(0, obj);
    }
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
   45 degree ceilings (attributes 0x16, 0x17): pushes the object down to the slope */
int TILE_SlopeCeiling(GXObject *obj, M1Block *block)
{
    E_TILE slope;
    int surfaceY;
    int yInTile;
    uint xInTile;
    uint probeY;

    xInTile = GEX_POS_IN_TILE(obj->gob_checkXpos);
    probeY = obj->gob_checkYpos;
    yInTile = GEX_POS_IN_TILE(probeY);
    slope = aTileAttributes[block->blk_attributeID].til_flags &
            (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR);
    /* Compares as numbers: slope is one of the two ceiling flags here */
    if (slope < (TIL_CEIL_SOLID_TL | TIL_WATER)) {
        if (slope == TIL_CEIL_SOLID_TL) {
            surfaceY = GEX_POS(31) - xInTile;
            if (yInTile <= surfaceY) {
                obj->gob_ypos += surfaceY - yInTile;
                obj->gob_bottomEdge = GEX_POS_TILE_START(probeY) + surfaceY;
                if (obj->gob_topEdge != 0) {
                    TILE_KillPlayer(0, obj);
                }
                return 1;
            }
        }
        else {
            /* Solid above the line y = x */
            if (slope == TIL_CEIL_SOLID_TR && yInTile <= xInTile) {
                obj->gob_ypos += xInTile - yInTile;
                obj->gob_bottomEdge = GEX_POS_TILE_START(probeY) + xInTile;
                if (obj->gob_topEdge != 0) {
                    TILE_KillPlayer(0, obj);
                }
                return 1;
            }
        }
        return 0;
    }
    /* Floor slopes are flat from below */
    if (slope == TIL_SLOPE_UP_R) {
        return TILE_PushDown(obj, block);
    }
    if (slope == TIL_SLOPE_UP_L) {
        return TILE_PushDown(obj, block);
    }
    return 0;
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
    DEBUG_Printf("Remove this tile!! at (%ld, %ld)\n", obj->gob_checkXpos / 0x200000, obj->gob_checkYpos / 0x200000);
    return 0;
}

/* 0x42DF80
   Floor bumper (attributes 0x61, 0x62; in no level): throws Gex up */
int TILE_BounceUp(GXObject *obj, M1Block *block)
{
    BumperFlash *flash;
    int nextChain;

    if ((GXObject *)pPlayer != obj) {
        return TILE_PushPlayerUp(obj, block);
    }
    if (apBumperFlash[3] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[3]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *)GOB_AddObject(OBT_BUMPER_FLASH, obj->gob_xpos, obj->gob_checkYpos, NULL);
    if (flash != NULL) {
        apBumperFlash[3] = flash;
        flash->bfl_side = 3;
    }
    TILE_PushPlayerUp(obj, block);
    obj->gob_yVel = -aBumperVertBounce[iBumperChain].bb_yVel;
    /* Each bounce in a row is stronger, up to 4 */
    iBounceRequest = aBumperVertBounce[iBumperChain].bb_request;
    nextChain = iBumperChain + 1;
    if (iBumperChain + 1 == 4) {
        nextChain = iBumperChain;
    }
    iBumperChain = nextChain;
    return 0;
}

/* 0x42E040
   Ceiling bumper (attributes 0x64, 0x65): throws Gex down */
int TILE_BounceDown(GXObject *obj, M1Block *block)
{
    BumperFlash *flash;
    int value;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushPlayerDown(obj, block);
    }
    if (apBumperFlash[2] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[2]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *)GOB_AddObject(OBT_BUMPER_FLASH, obj->gob_xpos, obj->gob_checkYpos, NULL);
    if (flash != NULL) {
        apBumperFlash[2] = flash;
        flash->bfl_side = 2;
    }
    TILE_PushPlayerDown(obj, block);
    obj->gob_xVel = aBumperVertBounce[iBumperChain].bb_xVel;
    obj->gob_yVel = aBumperVertBounce[iBumperChain].bb_yVel;
    /* Each bounce in a row is stronger, up to 4 */
    iBounceRequest = -aBumperVertBounce[iBumperChain].bb_request;
    value = iBumperChain + 1;
    if (iBumperChain + 1 == 4) {
        value = iBumperChain;
    }
    iBumperChain = value;
    return 0;
}

/* 0x42E110
   Wall bumper: throws Gex right */
int TILE_BounceRight(GXObject *obj, M1Block *block)
{
    BumperFlash *flash;
    int nextChain;

    if ((GXObject *)pPlayer != obj) {
        return TILE_PushPlayerRight(obj, block);
    }
    if (apBumperFlash[0] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[0]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *)GOB_AddObject(OBT_BUMPER_FLASH, obj->gob_checkXpos, obj->gob_ypos, NULL);
    if (flash != NULL) {
        apBumperFlash[0] = flash;
        flash->bfl_side = 0;
    }
    TILE_PushPlayerRight(obj, block);
    obj->gob_xVel = aBumperWallBounce[iBumperChain].bb_xVel;
    obj->gob_yVel = aBumperWallBounce[iBumperChain].bb_yVel;
    /* Each bounce in a row is stronger, up to 4 */
    iBounceRequest = aBumperWallBounce[iBumperChain].bb_request;
    nextChain = iBumperChain + 1;
    if (iBumperChain + 1 == 4) {
        nextChain = iBumperChain;
    }
    iBumperChain = nextChain;
    return 0;
}

/* 0x42E1E0
   Wall bumper: throws Gex left */
int TILE_BounceLeft(GXObject *obj, M1Block *block)
{
    BumperFlash *flash;
    int nextChain;

    if (obj != (GXObject *)pPlayer) {
        return TILE_PushPlayerLeft(obj, block);
    }
    if (apBumperFlash[1] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[1]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *)GOB_AddObject(OBT_BUMPER_FLASH, obj->gob_checkXpos, obj->gob_ypos, NULL);
    if (flash != NULL) {
        apBumperFlash[1] = flash;
        flash->bfl_side = 1;
    }
    TILE_PushPlayerLeft(obj, block);
    obj->gob_xVel = -aBumperWallBounce[iBumperChain].bb_xVel;
    obj->gob_yVel = aBumperWallBounce[iBumperChain].bb_yVel;
    /* Each bounce in a row is stronger, up to 4 */
    iBounceRequest = aBumperWallBounce[iBumperChain].bb_request;
    nextChain = iBumperChain + 1;
    if (iBumperChain + 1 == 4) {
        nextChain = iBumperChain;
    }
    iBumperChain = nextChain;
    return 0;
}
