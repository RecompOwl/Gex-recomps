#include "gex.h"

/* Breakable tiles: 8 around the centre and 4 kinds of centre */
#define NUM_BREAKABLE_TILES 12

/* 0x41B0E0
   Replaces the block at (x,y) by its alternate block (blk_alternateID). For this level visit only: the map is loaded
   again with the level */
void M1_SwapToAlternateBlock(int x, int y)
{
    RM_Map *map;
    ushort *cell;
    M1Block *block;

    if (x < 0 || y < 0) {
        return;
    }
    map = pLevData->lvl_map;
    if (x >= map->rmp_width || y >= map->rmp_height) {
        return;
    }
    cell = RM_GetCellAt(map, x, y);
    if (cell == NULL) {
        return;
    }
    block = M1_GetBlockAt(pLevData, x, y);
    if (block != NULL) {
        *cell = block->blk_alternateID;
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

    if ((aTileAttributes[block->blk_attributeID].til_flags & TIL_BREAKABLE) == 0) {
        return 0;
    }
    /* Which of the tiles was hit */
    corner = block->blk_attributeID - TA_BREAKABLE;
    if (corner >= NUM_BREAKABLE_TILES) {
        /* TA_BREAKABLE_LOW */
        if (GEX_POS_WHOLE_IN_TILE(y) < TILE_SIZE / 2) {
            return 0;
        }
        corner = block->blk_attributeID - TA_BREAKABLE_LOW;
    }
    /* Top left tile of the 3x3 block */
    left = GEX_POS_TILE_START(x) + aBreakCornerOffset[corner].x;
    top = GEX_POS_TILE_START(y) + aBreakCornerOffset[corner].y;
    /* The centre tile says which graphics the pieces use */
    kind = M1_GetAttributeAt(pLevData, left + TILE_SIZE, top + TILE_SIZE) - TA_BREAKABLE_CENTRE;
    if (kind < 0 || kind >= NUM_BREAKABLE_KINDS) {
        DEBUG_PrintToDebugger("Error: Breakable center not found at (%ld, %ld)\n", left / TILE_SIZE + 1,
                              top / TILE_SIZE + 1);
        return 1;
    }
    if (apBreakableLoadData[kind] == NULL) {
        DEBUG_PrintToDebugger("Error: no breakable object for break type %ld\n", kind);
        return 1;
    }
    SND_PlaySound2D(SFX_BLOCK_BREAKS, 128);
    i = 0;
    for (row = 0; row < 3; row++) {
        y = top + row * TILE_SIZE;
        for (col = 0; col < 3; col++) {
            x = left + col * TILE_SIZE;
            /* Every tile becomes its alternate block and throws a piece */
            M1_SwapToAlternateBlock(x, y);
            piece = (Particle *)GOB_AddObject(OBT_PARTICLE, x + TILE_SIZE / 2, y + TILE_SIZE / 2,
                                              apBreakableLoadData[kind]);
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
                GOB_SetObjectDisplayPriority((GXObject *)piece, LAYER_PLAYER);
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
    int i;

    for (i = 0; i < NUM_BREAKABLE_KINDS; i++) {
        apBreakableLoadData[i] = NULL;
    }
    for (i = 0; i < 3; i++) {
        apMsgBoxLoadData[i] = NULL;
    }
    pSplashLoadData = NULL;
    pSandLoadData = NULL;
}

/* 0x41B3E0
   Object init: registers its graphics for splash, sand, message boxes or breakable tiles, then removes itself */
void SharedLoadDataInit(SharedDataObj *obj)
{
    switch (obj->sdo_kind) {
    case SDK_BREAKABLE:
        if (obj->sdo_index < 0 || obj->sdo_index >= NUM_BREAKABLE_KINDS) {
            DEBUG_PrintToDebugger("ERROR:SubID %ld for Breakable tile out of range\n", obj->sdo_index);
        }
        else if (apBreakableLoadData[obj->sdo_index] == NULL) {
            apBreakableLoadData[obj->sdo_index] = obj->gob_objectLoadData;
        }
        else {
            DEBUG_PrintToDebugger("ERROR:Breakable tile for subID %ld already filled\n", obj->sdo_index);
        }
        break;
    case SDK_SPLASH:
        pSplashLoadData = obj->gob_objectLoadData;
        break;
    case SDK_SAND:
        pSandLoadData = obj->gob_objectLoadData;
        break;
    case SDK_MESSAGE_BOX:
        apMsgBoxLoadData[obj->sdo_index] = obj->gob_objectLoadData;
        break;
    default:
        DEBUG_Printf("Unknown Data ID %ld\n", obj->sdo_kind);
    }
    GOB_RemoveObject((GXObject *)obj);
}

/* 0x41B4D0
   Puts the flash on the tile corner */
void BumperFlashInit(BumperFlash *obj, int bRemove)
{
    if (bRemove == 0) {
        obj->gob_xpos = GEX_POS_TILE_START(obj->gob_xpos);
        obj->gob_ypos = GEX_POS_TILE_START(obj->gob_ypos);
    }
}

/* 0x41B500
   Bumper flash (type 284): swaps the tiles of the bumper to their lit blocks and back */
void BumperFlashDoit(BumperFlash *obj)
{
    int x;
    int y;

    x = obj->gob_xpos;
    y = obj->gob_ypos;
    if (obj->bfl_step == 0) {
        obj->bfl_step = 1;
        obj->bfl_bBig = aTileAttributes[M1_GetAttributeAt(pLevData, x, y)].til_data;
        BumperFlashSwapBlocks(x, y, obj->bfl_side, obj->bfl_bBig != 0, BFS_FIRST);
    }
    obj->bfl_ticks++;
    if (obj->bfl_ticks >= nBumperFlashFrames) {
        obj->bfl_ticks = 0;
        obj->bfl_step++;
        if (obj->bfl_step == 6) {
            BumperFlashSwapBlocks(x, y, obj->bfl_side, obj->bfl_bBig != 0, BFS_LAST);
            apBumperFlash[obj->bfl_side] = NULL;
            GOB_RemoveObject((GXObject *)obj);
            return;
        }
        BumperFlashSwapBlocks(x, y, obj->bfl_side, obj->bfl_bBig != 0, BFS_BLINK);
    }
}

/* 0x41B600
   Swaps the 4 or 8 tiles of a bumper */
void BumperFlashSwapBlocks(int x, int y, int side, int bBig, int step)
{
    IntPoint *offset;
    int *counts;
    int i;

    /* How often each tile goes to its next block */
    counts = &aiBumperSwapCount[(bBig * 3 + step) * 4];
    offset = &aBumperTileOffset[side * 4];
    for (i = 0; i < 4; i++) {
        BumperSwapBlockTimes(x + offset[i].x, y + offset[i].y, counts[i]);
    }
    /* A wall or ceiling bumper has two rows */
    if (side != BUMP_UP) {
        x += aBumperOtherHalf[side].x;
        y += aBumperOtherHalf[side].y;
        for (i = 0; i < 4; i++) {
            BumperSwapBlockTimes(x + offset[i].x, y + offset[i].y, counts[i]);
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
    if (bBumperFlashFinishing == 0) {
        bBumperFlashFinishing = 1;
        while ((flash->gob_flags & OB_REMOVED) == 0) {
            BumperFlashDoit(flash);
        }
        bBumperFlashFinishing = 0;
    }
}
