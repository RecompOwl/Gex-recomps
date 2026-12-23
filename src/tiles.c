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
    int ok;
    FrameInfo fi;

    /* Only in vertical autoscroll levels: the screen edges are walls */
    if (iAutoscrollSpeedX != 0) {
        ok = CLD_ComputeAngleEdges(obj,&fi);
        if (ok == 0) {
            return 0;
        }
        /* Right edge, 304 px */
        if (0x12fffff < fi.fi_right - iCameraX) {
            bTileHitInFront = 1;
            obj->gob_xpos += (0x12f0000 - (fi.fi_right - iCameraX));
            if (pfnHit != NULL) {
                (*pfnHit)(obj,NULL);
            }
            obj->gob_leftEdge = iCameraX + 0x12f0000;
            if (obj->gob_rightEdge != 0) {
                TILE_KillPlayer(0,obj);
            }
        }
        /* Left edge, 16 px */
        if (fi.fi_left - iCameraX < 0x100000) {
            bTileHitInFront = 1;
            obj->gob_xpos += (0x110000 - (fi.fi_left - iCameraX));
            if (pfnHit != NULL) {
                (*pfnHit)(obj,NULL);
            }
            obj->gob_rightEdge = iCameraX + 0x110000;
            if (obj->gob_leftEdge != 0) {
                TILE_KillPlayer(0,obj);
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
    int ok;
    FrameInfo fi;

    /* Only in horizontal autoscroll levels: the screen edges are walls */
    if (iAutoscrollSpeedY != 0) {
        ok = CLD_ComputeAngleEdges(obj,&fi);
        if (ok == 0) {
            return 0;
        }
        /* BUG (tested): should subtract, this pushes the object further down */
        if (0xefffff < fi.fi_bottom - iCameraY) {
            obj->gob_ypos = obj->gob_ypos + (fi.fi_bottom - iCameraY) + -0xf00001;
            if (pfnHit != NULL) {
                (*pfnHit)(obj,NULL);
            }
            /* BUG (tested): should be iCameraY */
            obj->gob_topEdge = iCameraX + 0xf00000;
            if (obj->gob_bottomEdge != 0) {
                TILE_KillPlayer(0,obj);
            }
        }
        /* Top edge */
        if (fi.fi_top - iCameraY < 0) {
            obj->gob_ypos -= (fi.fi_top - iCameraY);
            if (pfnHit != NULL) {
                (*pfnHit)(obj,NULL);
            }
            obj->gob_bottomEdge = iCameraY;
            if (obj->gob_topEdge != 0) {
                TILE_KillPlayer(0,obj);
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
    M1Block *block;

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
        block = RM_GetBlockAt(map,blocks,x,y);
        return block;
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
    int ok;
    int y;
    M1Block *block;
    TileHitFunc *handler;
    int bPushed;
    int ok2;
    int edgeX;
    bool movingLeft;
    FrameInfo fi;
    int checkX;
    ushort attr;

    ok = CLD_ComputeAngleEdges(obj,&fi);
    if (ok == 0) {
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
    block = TILES_GetBlockAddress(pLevData->lvl_map,pLevData->lvl_blocks,checkX,y);
    if (block != NULL) {
        obj->gob_checkXpos = checkX;
        obj->gob_checkYpos = y;
        attr = block->blk_attributeID;
        /* Run the push handler of the tile, then the callback */
        if (attr < 0x7e) {
            if (movingLeft) {
                handler = aTileAttributes[attr].til_leftFunc;
            }
            else {
                handler = aTileAttributes[attr].til_rightFunc;
            }
            if (((handler != NULL) && (bPushed = (*handler)(obj,block), bPushed != 0)) && (bTileHitInFront = 1, pfnHit != NULL)) {
                (*pfnHit)(obj,block);
            }
        }
    }
    bTileHitInFront = 0;
    /* Screen edge as a wall */
    if (iAutoscrollSpeedX != 0) {
        ok2 = CLD_ComputeAngleEdges(obj,&fi);
        if (ok2 == 0) {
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
            if (edgeX < 0x100000) {
                obj->gob_xpos += (0x110000 - edgeX);
                bTileHitInFront = 1;
                if (pfnHit != NULL) {
                    (*pfnHit)(obj,NULL);
                }
            }
        }
        else if (0x12fffff < edgeX) {
            obj->gob_xpos += (0x12f0000 - edgeX);
            bTileHitInFront = 1;
            if (pfnHit != NULL) {
                (*pfnHit)(obj,NULL);
                return 0;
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
    int ok;
    int yLast;
    M1Block *block;
    int bPushed2;
    int result;
    TileHitFunc *handler;
    int bPushed;
    bool movingLeft;
    FrameInfo fi;
    int checkX;
    int checkX2;
    int y;
    int y2;
    ushort attr;

    iWallProbePoints = 0;
    bWallFirstProbeMissed = 0;
    bTileHitInFront = 0;
    iWallHitY = -1;
    ok = CLD_ComputeAngleEdges(obj,&fi);
    if (ok == 0) {
        return 0;
    }
    /* Side of the last movement */
    movingLeft = obj->gob_xpos - obj->gob_xold < 0;
    /* Probes every 32 px, from 8 px below the top to 8 px above the bottom */
    yLast = fi.fi_bottom + -0x80000;
    y = fi.fi_top + 0x80000;
    do {
        /* 1. Front edge */
        iWallProbePoints++;
        CLD_ComputeAngleEdges(obj,&fi);
        if (movingLeft) {
            checkX = fi.fi_left;
        }
        else {
            checkX = fi.fi_right;
        }
        block = TILES_GetBlockAddress(pLevData->lvl_map,pLevData->lvl_blocks,checkX,y);
        if (block != NULL) {
            obj->gob_checkXpos = checkX;
            obj->gob_checkYpos = y;
            attr = block->blk_attributeID;
            if (attr < 0x7e) {
                if (movingLeft) {
                    handler = aTileAttributes[attr].til_leftFunc;
                }
                else {
                    handler = aTileAttributes[attr].til_rightFunc;
                }
                if (((handler != NULL) && (bPushed2 = (*handler)(obj,block), bPushed2 != 0)) && (pfnHit != NULL)) {
                    bTileHitInFront = 1;
                    /* The callback returns 0 to stop */
                    result = (*pfnHit)(obj,block);
                    if (result == 0) {
LAB_0042d1b1:
                        /* 2. Back edge */
                        y2 = fi.fi_top + 0x80000;
                        while (true) {
                            CLD_ComputeAngleEdges(obj,&fi);
                            if (movingLeft) {
                                checkX2 = fi.fi_right;
                            }
                            else {
                                checkX2 = fi.fi_left;
                            }
                            block = TILES_GetBlockAddress(pLevData->lvl_map,pLevData->lvl_blocks,checkX2,y2);
                            if (block != NULL) {
                                obj->gob_checkXpos = checkX2;
                                obj->gob_checkYpos = y2;
                                attr = block->blk_attributeID;
                                if (attr < 0x7e) {
                                    if (movingLeft) {
                                        handler = aTileAttributes[attr].til_rightFunc;
                                    }
                                    else {
                                        handler = aTileAttributes[attr].til_leftFunc;
                                    }
                                    if (((handler != NULL) && (bPushed = (*handler)(obj,block), bPushed != 0)) && (pfnHit != NULL)) {
                                        (*pfnHit)(obj,block);
                                    }
                                }
                            }
                            if (yLast == y2) break;
                            y2 += 0x200000;
                            if (yLast < y2) {
                                y2 = yLast;
                            }
                        }
                        /* 3. Screen edges in autoscroll levels */
                        bTileHitInFront = 0;
                        CLD_ComputeAngleEdges(obj,&fi);
                        if (movingLeft) {
                            fi.fi_right = fi.fi_left;
                        }
                        obj->gob_checkXpos = fi.fi_right;
                        TILES_CheckHorizForcedScroll(obj,pfnHit);
                        return 0;
                    }
                }
            }
        }
        /* For the crawl code: the wall starts below the first probe */
        if ((iWallProbePoints == 1) && (iWallHitPoints == 0)) {
            bWallFirstProbeMissed = 1;
        }
        if (yLast == y) goto LAB_0042d1b1;
        y += 0x200000;
        if (yLast < y) {
            y = yLast;
        }
    } while (true);
}

/* 0x42D2C0
   Pushes obj out of tiles in y: calls the handler of each tile it touches, then pfnHit
   [OFFICIAL_ALPHA] name verified against alpha 0x1253c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1253C
   3DO retail (LaunchMe) address: 0x16450 */
int TILES_CheckYTileClid(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit)
{
    int ok;
    int xLast;
    M1Block *block;
    int bPushed2;
    int result;
    TileHitFunc *handler;
    int bPushed;
    int result2;
    bool movingUp;
    FrameInfo fi;
    int x;
    int x2;
    int checkY;
    int checkY2;
    ushort attr;

    iWallProbePoints = 0;
    ok = CLD_ComputeAngleEdges(obj,&fi);
    if (ok == 0) {
        return 0;
    }
    /* Side of the last movement */
    movingUp = obj->gob_ypos - obj->gob_yold < 0;
    /* Probes every 32 px, 8 px inside the box */
    xLast = fi.fi_right + -0x80000;
    x = fi.fi_left + 0x80000;
LAB_0042d31c:
    /* 1. Back edge (opposite order of TILES_CheckXTileClid) */
    iWallProbePoints++;
    CLD_ComputeAngleEdges(obj,&fi);
    if (movingUp) {
        checkY = fi.fi_bottom;
    }
    else {
        checkY = fi.fi_top;
    }
    block = TILES_GetBlockAddress(pLevData->lvl_map,pLevData->lvl_blocks,x,checkY);
    if (block != NULL) {
        obj->gob_checkXpos = x;
        obj->gob_checkYpos = checkY;
        attr = block->blk_attributeID;
        if (attr < 0x7e) {
            if (movingUp) {
                handler = aTileAttributes[attr].til_downFunc;
            }
            else {
                handler = aTileAttributes[attr].til_upFunc;
            }
            if ((((handler != NULL) && (bPushed2 = (*handler)(obj,block), bPushed2 != 0)) && (pfnHit != NULL)) && (result = (*pfnHit)(obj,block), result == 0))
            goto LAB_0042d3d9;
        }
    }
    if (xLast == x) goto LAB_0042d3d9;
    x += 0x200000;
    if (xLast < x) {
        x = xLast;
    }
    goto LAB_0042d31c;
LAB_0042d3d9:
    /* 2. Front edge */
    x2 = fi.fi_left + 0x80000;
    do {
        iWallProbePoints++;
        CLD_ComputeAngleEdges(obj,&fi);
        if (movingUp) {
            checkY2 = fi.fi_top;
        }
        else {
            checkY2 = fi.fi_bottom;
        }
        block = TILES_GetBlockAddress(pLevData->lvl_map,pLevData->lvl_blocks,x2,checkY2);
        if (block != NULL) {
            obj->gob_checkXpos = x2;
            obj->gob_checkYpos = checkY2;
            attr = block->blk_attributeID;
            if (attr < 0x7e) {
                if (movingUp) {
                    handler = aTileAttributes[attr].til_upFunc;
                }
                else {
                    handler = aTileAttributes[attr].til_downFunc;
                }
                if (((handler != NULL) && (bPushed = (*handler)(obj,block), bPushed != 0)) && ((pfnHit != NULL && (result2 = (*pfnHit)(obj,block), result2 == 0)))) {
LAB_0042d4a0:
                    CLD_ComputeAngleEdges(obj,&fi);
                    if (movingUp) {
                        fi.fi_bottom = fi.fi_top;
                    }
                    obj->gob_checkYpos = fi.fi_bottom;
                    /* 3. Screen edges in autoscroll levels */
                    TILES_CheckVertForcedScroll(obj,pfnHit);
                    return 0;
                }
            }
        }
        if (xLast == x2) goto LAB_0042d4a0;
        x2 += 0x200000;
        if (xLast < x2) {
            x2 = xLast;
        }
    } while (true);
}

/* 0x42D4E0
   Wall touched with the left edge: pushes the object right; 1 = pushed */
int TILE_PushRight(GXObject *obj, M1Block *block)
{
    int contourY;
    uint xInTile;

    /* Contour: solid below the surface only */
    xInTile = obj->gob_checkXpos & 0x1fffff;
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed left and right in one frame: crushed */
        obj->gob_xpos += (0x200000 - xInTile);
        obj->gob_rightEdge = (obj->gob_checkXpos & 0xffe00000U) + 0x200000;
        if (obj->gob_leftEdge != 0) {
            TILE_KillPlayer(0,obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,xInTile);
    if ((contourY == 0) || ((int)(obj->gob_checkYpos & 0x1fffffU) < contourY + -0x10000)) {
        return 0;
    }
    obj->gob_xpos += (0x200000 - xInTile);
    obj->gob_rightEdge = (obj->gob_checkXpos & 0xffe00000U) + 0x200000;
    if (obj->gob_leftEdge != 0) {
        TILE_KillPlayer(0,obj);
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
    xInTile = obj->gob_checkXpos & 0x1fffff;
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed left and right in one frame: crushed */
        obj->gob_xpos -= (xInTile + 1);
        obj->gob_leftEdge = (obj->gob_checkXpos & 0xffe00000U) - 1;
        if (obj->gob_rightEdge != 0) {
            TILE_KillPlayer(0,obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,xInTile);
    if ((contourY == 0) || ((int)(obj->gob_checkYpos & 0x1fffffU) < contourY + -0x10000)) {
        return 0;
    }
    obj->gob_xpos -= (xInTile + 1);
    obj->gob_leftEdge = (obj->gob_checkXpos & 0xffe00000U) - 1;
    if (obj->gob_rightEdge != 0) {
        TILE_KillPlayer(0,obj);
    }
    return 1;
}

/* 0x42D680
   Ceiling touched with the top edge: pushes the object down */
int TILE_PushDown(GXObject *obj, M1Block *block)
{
    obj->gob_bottomEdge = (obj->gob_checkYpos & 0xffe00000U) + 0x200000;
    /* Pushed up and down in one frame: crushed */
    obj->gob_ypos += (0x200000 - (obj->gob_checkYpos & 0x1fffffU));
    if (obj->gob_topEdge != 0) {
        TILE_KillPlayer(0,obj);
    }
    return 1;
}

/* 0x42D6E0
   Floor touched with the bottom edge: pushes the object up; 1 = pushed */
int TILE_PushUp(GXObject *obj, M1Block *block)
{
    int contourY;
    uint yInTile;

    /* Contour: onto its surface */
    yInTile = obj->gob_checkYpos & 0x1fffff;
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed up and down in one frame: crushed */
        obj->gob_ypos -= (yInTile + 1);
        obj->gob_topEdge = (obj->gob_checkYpos & 0xffe00000U) - 1;
        if (obj->gob_bottomEdge != 0) {
            TILE_KillPlayer(0,obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,obj->gob_checkXpos & 0x1fffff);
    if ((contourY == 0) || ((int)yInTile < contourY + -0x10000)) {
        return 0;
    }
    obj->gob_ypos += (contourY - yInTile);
    obj->gob_topEdge = (obj->gob_checkYpos & 0xffe00000U) + contourY;
    if (obj->gob_bottomEdge != 0) {
        TILE_KillPlayer(0,obj);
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
        contourY = TILE_PushRight(obj,block);
        return contourY;
    }
    xInTile = obj->gob_checkXpos & 0x1fffff;
    if ((block->blk_contourID & 0xfff) == 0) {
        iWallHitPoints++;
        if (iWallHitY < 0) {
            iWallHitY = obj->gob_checkYpos & 0xffe00000;
        }
        obj->gob_xpos += (0x1fffff - xInTile);
        obj->gob_rightEdge = (obj->gob_checkXpos & 0xffe00000U) + 0x1fffff;
        if (obj->gob_leftEdge != 0) {
            TILE_KillPlayer(0,obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,xInTile);
    if ((contourY == 0) || ((int)(obj->gob_checkYpos & 0x1fffffU) < contourY + -0x10000)) {
        return 0;
    }
    iWallHitPoints++;
    if (iWallHitY < 0) {
        iWallHitY = (obj->gob_checkYpos & 0xffe00000U) + contourY + -0x10000;
    }
    obj->gob_xpos += (0x1fffff - xInTile);
    obj->gob_rightEdge = (obj->gob_checkXpos & 0xffe00000U) + 0x1fffff;
    if (obj->gob_leftEdge != 0) {
        TILE_KillPlayer(0,obj);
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
        contourY = TILE_PushLeft(obj,block);
        return contourY;
    }
    xInTile = obj->gob_checkXpos & 0x1fffff;
    if ((block->blk_contourID & 0xfff) == 0) {
        iWallHitPoints++;
        if (iWallHitY < 0) {
            iWallHitY = obj->gob_checkYpos & 0xffe00000;
        }
        obj->gob_xpos -= xInTile;
        obj->gob_leftEdge = obj->gob_checkXpos & 0xffe00000;
        if (obj->gob_rightEdge != 0) {
            TILE_KillPlayer(0,obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,xInTile);
    if ((contourY == 0) || ((int)(obj->gob_checkYpos & 0x1fffffU) < contourY + -0x10000)) {
        return 0;
    }
    iWallHitPoints++;
    if (iWallHitY < 0) {
        iWallHitY = (obj->gob_checkYpos & 0xffe00000U) + contourY + -0x10000;
    }
    obj->gob_xpos -= xInTile;
    obj->gob_leftEdge = obj->gob_checkXpos & 0xffe00000;
    if (obj->gob_rightEdge != 0) {
        TILE_KillPlayer(0,obj);
    }
    return 1;
}

/* 0x42DA40
   TILE_PushDown for Gex: 1 px less */
int TILE_PushPlayerDown(GXObject *obj, M1Block *block)
{
    int pushed;

    if (obj != (GXObject *)pPlayer) {
        pushed = TILE_PushDown(obj,block);
        return pushed;
    }
    obj->gob_bottomEdge = (obj->gob_checkYpos & 0xffe00000U) + 0x1fffff;
    obj->gob_ypos += (0x1fffff - (obj->gob_checkYpos & 0x1fffffU));
    if (obj->gob_topEdge != 0) {
        TILE_KillPlayer(0,obj);
    }
    return 1;
}

/* 0x42DAB0
   TILE_PushUp for Gex */
int TILE_PushPlayerUp(GXObject *obj, M1Block *block)
{
    int contourY;
    uint yInTile;

    if (obj != (GXObject *)pPlayer) {
        contourY = TILE_PushUp(obj,block);
        return contourY;
    }
    /* Contour: onto its surface */
    yInTile = obj->gob_checkYpos & 0x1fffff;
    if ((block->blk_contourID & 0xfff) == 0) {
        /* Pushed up and down in one frame: crushed */
        obj->gob_ypos -= (yInTile + 1);
        obj->gob_topEdge = obj->gob_checkYpos & 0xffe00000;
        if (obj->gob_bottomEdge != 0) {
            TILE_KillPlayer(0,obj);
        }
        return 1;
    }
    contourY = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,obj->gob_checkXpos & 0x1fffff);
    if ((contourY == 0) || ((int)yInTile < contourY + -0x10000)) {
        return 0;
    }
    obj->gob_ypos += (contourY - yInTile);
    obj->gob_topEdge = (obj->gob_checkYpos & 0xffe00000U) + contourY;
    if (obj->gob_bottomEdge != 0) {
        TILE_KillPlayer(0,obj);
    }
    return 1;
}

/* 0x42DB90
   Til_groundFunc of walls for Gex; never called on PC */
int TILE_PlayerSolidGround(GXObject *obj, M1Block *block)
{
    int pushed;

    if (obj == (GXObject *)pPlayer) {
        return 0;
    }
    pushed = TILE_SolidGround(obj,block);
    return pushed;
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
    uint yInTile;
    uint xInTile;
    uint probeY;

    xInTile = obj->gob_checkXpos & 0x1fffff;
    probeY = obj->gob_checkYpos;
    yInTile = probeY & 0x1fffff;
    slope = aTileAttributes[block->blk_attributeID].til_flags & (TIL_SLOPE_UP_L|TIL_SLOPE_UP_R|TIL_CEIL_SOLID_TL|TIL_CEIL_SOLID_TR);
    /* Compares as numbers: slope is one of the two ceiling flags here */
    if (slope < (TIL_CEIL_SOLID_TL|TIL_WATER)) {
        if (slope == TIL_CEIL_SOLID_TL) {
            surfaceY = 0x1f0000 - xInTile;
            if ((int)yInTile <= surfaceY) {
                obj->gob_ypos += (surfaceY - yInTile);
                obj->gob_bottomEdge = (probeY & 0xffe00000) + surfaceY;
                if (obj->gob_topEdge != 0) {
                    TILE_KillPlayer(0,obj);
                }
                return 1;
            }
        }
        else {
            /* Solid above the line y = x */
            if ((slope == TIL_CEIL_SOLID_TR) && (yInTile <= xInTile)) {
                obj->gob_ypos += (xInTile - yInTile);
                obj->gob_bottomEdge = (probeY & 0xffe00000) + xInTile;
                if (obj->gob_topEdge != 0) {
                    TILE_KillPlayer(0,obj);
                }
                return 1;
            }
        }
        return 0;
    }
    /* Floor slopes are flat from below */
    if (slope == TIL_SLOPE_UP_R) {
        surfaceY = TILE_PushDown(obj,block);
        return surfaceY;
    }
    if (slope == TIL_SLOPE_UP_L) {
        surfaceY = TILE_PushDown(obj,block);
        return surfaceY;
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
        TILE_KillPlayer(0,obj);
    }
    return 0;
}

/* 0x42DD10
   Kills Gex and pushes the object right */
int TILE_DeadlyLeft(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Deadly(obj,block);
    pushed = TILE_PushRight(obj,block);
    return pushed;
}

/* 0x42DD40
   Kills Gex and pushes the object left */
int TILE_DeadlyRight(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Deadly(obj,block);
    pushed = TILE_PushLeft(obj,block);
    return pushed;
}

/* 0x42DD70
   Kills Gex and pushes the object down */
int TILE_DeadlyUp(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Deadly(obj,block);
    pushed = TILE_PushDown(obj,block);
    return pushed;
}

/* 0x42DDA0
   Kills Gex and pushes the object up */
int TILE_DeadlyDown(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Deadly(obj,block);
    pushed = TILE_PushUp(obj,block);
    return pushed;
}

/* 0x42DDD0
   Til_groundFunc; never called on PC */
int TILE_DeadlyGround(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Deadly(obj,block);
    pushed = TILE_SolidGround(obj,block);
    return pushed;
}

/* 0x42DE00
   Attribute 0x73: kills Gex in the lower half of the tile */
int TILE_DeadlyLowerHalf(GXObject *obj, M1Block *block)
{
    if ((obj->gob_checkYpos & 0x1f0000U) < 0x100000) {
        return 0;
    }
    TILE_Deadly(obj,block);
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
    int pushed;

    TILE_Hurt(obj,block);
    pushed = TILE_PushRight(obj,block);
    return pushed;
}

/* 0x42DE80
   Hurts Gex and pushes the object left */
int TILE_HurtRight(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Hurt(obj,block);
    pushed = TILE_PushLeft(obj,block);
    return pushed;
}

/* 0x42DEB0
   Hurts Gex and pushes the object down */
int TILE_HurtUp(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Hurt(obj,block);
    pushed = TILE_PushDown(obj,block);
    return pushed;
}

/* 0x42DEE0
   Hurts Gex and pushes the object up */
int TILE_HurtDown(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Hurt(obj,block);
    pushed = TILE_PushUp(obj,block);
    return pushed;
}

/* 0x42DF10
   Til_groundFunc; never called on PC */
int TILE_HurtGround(GXObject *obj, M1Block *block)
{
    int pushed;

    TILE_Hurt(obj,block);
    pushed = TILE_SolidGround(obj,block);
    return pushed;
}

/* 0x42DF40
   Attribute 0x3f: only prints 'Remove this tile'. In no level */
int TILE_ReportRemove(GXObject *obj, M1Block *block)
{
    DEBUG_Printf("Remove this tile!! at (%ld, %ld)\n", (int)(obj->gob_checkXpos + (obj->gob_checkXpos >> 0x1f & 0x1fffffU)) >> 0x15, (int)(obj->gob_checkYpos + (obj->gob_checkYpos >> 0x1f & 0x1fffffU)) >> 0x15);
    return 0;
}

/* 0x42DF80
   Floor bumper (attributes 0x61, 0x62; in no level): throws Gex up */
int TILE_BounceUp(GXObject *obj, M1Block *block)
{
    BumperFlash *flash;
    int hit;
    int nextChain;

    if ((GXObject *)pPlayer != obj) {
        hit = TILE_PushPlayerUp(obj,block);
        return hit;
    }
    if (apBumperFlash[3] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[3]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *) GOB_AddObject(OBT_BUMPER_FLASH,obj->gob_xpos,obj->gob_checkYpos,NULL);
    if (flash != NULL) {
        apBumperFlash[3] = flash;
        flash->bfl_side = 3;
    }
    TILE_PushPlayerUp(obj,block);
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
        value = TILE_PushPlayerDown(obj,block);
        return value;
    }
    if (apBumperFlash[2] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[2]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *) GOB_AddObject(OBT_BUMPER_FLASH,obj->gob_xpos,obj->gob_checkYpos,NULL);
    if (flash != NULL) {
        apBumperFlash[2] = flash;
        flash->bfl_side = 2;
    }
    TILE_PushPlayerDown(obj,block);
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
    int hit;
    int nextChain;

    if ((GXObject *)pPlayer != obj) {
        hit = TILE_PushPlayerRight(obj,block);
        return hit;
    }
    if (apBumperFlash[0] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[0]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *) GOB_AddObject(OBT_BUMPER_FLASH,obj->gob_checkXpos,obj->gob_ypos,NULL);
    if (flash != NULL) {
        apBumperFlash[0] = flash;
        flash->bfl_side = 0;
    }
    TILE_PushPlayerRight(obj,block);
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
    int hit;
    int nextChain;

    if (obj != (GXObject *)pPlayer) {
        hit = TILE_PushPlayerLeft(obj,block);
        return hit;
    }
    if (apBumperFlash[1] != NULL) {
        /* End the last flash of this side at once: it swaps the tiles back */
        BumperFlashFinish(apBumperFlash[1]);
    }
    /* New flash (type 284) */
    flash = (BumperFlash *) GOB_AddObject(OBT_BUMPER_FLASH,obj->gob_checkXpos,obj->gob_ypos,NULL);
    if (flash != NULL) {
        apBumperFlash[1] = flash;
        flash->bfl_side = 1;
    }
    TILE_PushPlayerLeft(obj,block);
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
