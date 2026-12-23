#include "gex.h"

/* 0x41B0E0
   Replaces the block at (x,y) by its alternate block (blk_alternateID) */
void M1_SwapToAlternateBlock(int x, int y)
{
    RM_Map *map;
    ushort *cell;
    M1Block *block;

    if (x >= 0 && y >= 0) {
        map = pLevData->lvl_map;
        if (x < map->rmp_width && y < map->rmp_height) {
            cell = RM_GetCellAt(map, x, y);
            if (cell != NULL) {
                block = M1_GetBlockAt(pLevData, x, y);
                if (block != NULL) {
                    /* For this level visit only: the map is loaded again with the level */
                    *cell = block->blk_alternateID;
                }
            }
        }
    }
}

/* 0x41B140
   Breaks the 3x3 block at (x,y); 0 = nothing breakable there */
int M1_BreakTilesAt(int x, int y)
{
    M1Block *block;
    Particle *piece;
    int surface;
    int corner;
    int left;
    int top;
    int kind;
    int row;
    int col;
    int i;

    block = M1_GetBlockAt(pLevData, x, y);
    /* Above the contour: missed */
    if (block->blk_contourID != 0) {
        surface = M1_GetContourHeight(pLevData, block->blk_contourID, x);
        if (surface != 0 && GEX_POS_WHOLE_IN_TILE(y) < surface - GEX_POS(1)) {
            return 0;
        }
    }
    /* Only attributes 0x40-0x4b and 0x78-0x7a */
    if ((aTileAttributes[block->blk_attributeID].til_flags & TIL_BREAKABLE) == 0) {
        return 0;
    }
    corner = block->blk_attributeID - 0x40;
    if (corner > 11) {
        /* 0x78-0x7a: only the lower half can be hit */
        if (GEX_POS_WHOLE_IN_TILE(y) < GEX_POS(16)) {
            return 0;
        }
        corner = block->blk_attributeID - 0x78;
    }
    /* Top left tile of the 3x3 block */
    left = GEX_POS_TILE_START(x) + aBreakCornerOffset[corner].x;
    top = GEX_POS_TILE_START(y) + aBreakCornerOffset[corner].y;
    /* The centre tile (0x48-0x4b) says which graphics the pieces use */
    kind = M1_GetAttributeAt(pLevData, left + GEX_POS(32), top + GEX_POS(32)) - TA_BREAKABLE_CENTRE;
    if (kind < 0 || kind > 3) {
        DEBUG_PrintToDebugger("Error: Breakable center not found at (%ld, %ld)\n", left / 0x200000 + 1,
                              top / 0x200000 + 1);
        return 1;
    }
    if (apBreakableLoadData[kind] == NULL) {
        DEBUG_PrintToDebugger("Error: no breakable object for break type %ld\n", kind);
        return 1;
    }
    SND_PlaySound2D(SFX_BLOCK_BREAKS, 128);
    i = 0;
    for (row = 0; row < 3; row++) {
        y = top + row * 0x200000;
        for (col = 0; col < 3; col++) {
            x = left + col * 0x200000;
            /* Every tile becomes its alternate block and throws a piece */
            M1_SwapToAlternateBlock(x, y);
            piece =
                (Particle *)GOB_AddObject(OBT_PARTICLE, x + GEX_POS(16), y + GEX_POS(16), apBreakableLoadData[kind]);
            if (piece != NULL) {
                piece->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
                piece->gob_maxxVel = SPEED_NO_LIMIT;
                piece->gob_xVel = aiBreakPieceXVel[i];
                piece->gob_xAccl = 0;
                piece->gob_maxyVel = SPEED_NO_LIMIT;
                piece->gob_yVel = aiBreakPieceYVel[i];
                piece->gob_yAccl = iBreakPieceYAccl;
                piece->prt_ticksPerFrame = iBreakPieceWork0;
                piece->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                GOB_SetObjectDisplayPriority((GXObject *)piece, 4);
            }
            i++;
        }
    }
    return 1;
}

/* 0x41B3B0
   Forgets the graphics registered by SharedLoadDataInit */
void GOB_ClearSharedLoadData(void)
{
    apBreakableLoadData[0] = NULL;
    apBreakableLoadData[1] = NULL;
    apBreakableLoadData[2] = NULL;
    apBreakableLoadData[3] = NULL;
    apMsgBoxLoadData[0] = NULL;
    apMsgBoxLoadData[1] = NULL;
    apMsgBoxLoadData[2] = NULL;
    pSplashLoadData = NULL;
    pSandLoadData = NULL;
}

/* 0x41B3E0
   Object init: registers its graphics for splash, sand or breakable tiles, then removes itself */
void SharedLoadDataInit(SharedDataObj *obj)
{
    int kind;

    switch (obj->sdo_kind) {
    case 1:
        break;
    case 2:
        pSplashLoadData = obj->gob_objectLoadData;
        GOB_RemoveObject((GXObject *)obj);
        return;
    case 3:
        pSandLoadData = obj->gob_objectLoadData;
        GOB_RemoveObject((GXObject *)obj);
        return;
    case 4:
        apMsgBoxLoadData[obj->sdo_index] = obj->gob_objectLoadData;
        GOB_RemoveObject((GXObject *)obj);
        return;
    default:
        DEBUG_Printf("Unknown Data ID %ld\n", obj->sdo_kind);
        GOB_RemoveObject((GXObject *)obj);
        return;
    }
    kind = obj->sdo_index;
    if (kind < 0 || kind > 3) {
        DEBUG_PrintToDebugger("ERROR:SubID %ld for Breakable tile out of range\n", kind);
        GOB_RemoveObject((GXObject *)obj);
        return;
    }
    if (apBreakableLoadData[kind] == NULL) {
        apBreakableLoadData[kind] = obj->gob_objectLoadData;
        GOB_RemoveObject((GXObject *)obj);
        return;
    }
    DEBUG_PrintToDebugger("ERROR:Breakable tile for subID %ld already filled\n", kind);
    GOB_RemoveObject((GXObject *)obj);
}

/* 0x41B4D0
   Puts the flash on the tile corner */
void BumperFlashInit(BumperFlash *obj, int bRemove)
{
    if (bRemove == 0) {
        obj->gob_xpos &= 0xffe00000;
        obj->gob_ypos &= 0xffe00000;
    }
}

/* 0x41B500
   Bumper flash (type 284): swaps the tiles of the bumper to their lit blocks and back */
void BumperFlashDoit(BumperFlash *obj)
{
    int side;
    int x;
    int y;
    uint bBig;

    side = obj->bfl_side;
    x = obj->gob_xpos;
    y = obj->gob_ypos;
    bBig = obj->bfl_bBig != 0;
    if (obj->bfl_step == 0) {
        obj->bfl_step = 1;
        obj->bfl_bBig = aTileAttributes[M1_GetAttributeAt(pLevData, x, y)].til_data;
        bBig = obj->bfl_bBig != 0;
        BumperFlashSwapBlocks(x, y, side, bBig, 0);
    }
    obj->bfl_ticks++;
    if (nBumperFlashFrames <= obj->bfl_ticks) {
        obj->bfl_ticks = 0;
        obj->bfl_step++;
        if (obj->bfl_step == 6) {
            BumperFlashSwapBlocks(x, y, side, bBig, 2);
            apBumperFlash[obj->bfl_side] = NULL;
            GOB_RemoveObject((GXObject *)obj);
            return;
        }
        BumperFlashSwapBlocks(x, y, side, bBig, 1);
    }
}

/* 0x41B600
   Swaps the 4 or 8 tiles of a bumper */
void BumperFlashSwapBlocks(int x, int y, int side, int bBig, int step)
{
    int n;
    IntPoint *tile;
    int nLeft;
    int *count;
    int *countOther;
    int nTiles;
    int nSwaps;
    int yOther;

    countOther = aiBumperSwapCount + (bBig * 3 + step) * 4;
    tile = aBumperTileOffset + side * 4;
    count = countOther;
    for (nTiles = 0; nTiles < 4; nTiles++) {
        nSwaps = *count;
        count++;
        BumperSwapBlockTimes(tile[nTiles].x + x, tile[nTiles].y + y, nSwaps);
    }
    if (side != 3) {
        nSwaps = aBumperOtherHalf[side].x;
        yOther = aBumperOtherHalf[side].y;
        tile = aBumperTileOffset + side * 4;
        for (nLeft = 0; nLeft < 4; nLeft++) {
            n = *countOther;
            countOther++;
            BumperSwapBlockTimes(tile[nLeft].x + x + nSwaps, tile[nLeft].y + y + yOther, n);
        }
    }
}

/* 0x41B6D0
   N steps along the chain of alternate blocks */
void BumperSwapBlockTimes(int x, int y, int n)
{
    for (; n != 0; n--) {
        M1_SwapToAlternateBlock(x, y);
    }
}

/* 0x41B700
   Runs the flash to its end at once */
void BumperFlashFinish(BumperFlash *flash)
{
    E_OB flags;

    if (bBumperFlashFinishing == 0) {
        bBumperFlashFinishing = 1;
        for (flags = flash->gob_flags; (flags & OB_REMOVED) == 0; flags = flash->gob_flags) {
            BumperFlashDoit(flash);
        }
        bBumperFlashFinishing = 0;
    }
}
