#include "gex.h"

/* 0x41B0E0
   Replaces the block at (x,y) by its alternate block (blk_alternateID) */
void M1_SwapToAlternateBlock(int x, int y)
{
    RM_Map *map;
    ushort *cell;
    M1Block *block;

    if ((((-1 < x) && (-1 < y)) && (map = pLevData->lvl_map, x < map->rmp_width)) && (y < map->rmp_height)) {
        cell = RM_GetCellAt(map,x,y);
        if (cell != NULL) {
            block = M1_GetBlockAt(pLevData,x,y);
            if (block != NULL) {
                /* For this level visit only: the map is loaded again with the level */
                *cell = block->blk_alternateID;
            }
        }
    }
}

/* 0x41B140
   Breaks the 3x3 block at (x,y); 0 = nothing breakable there */
int M1_BreakTilesAt(int x, int y)
{
    M1Block *block;
    int idx;
    int xLeft;
    Particle *piece;
    uint attr;
    int x2;
    int y2;
    int offset;
    int nCols;
    int nRows;

    block = M1_GetBlockAt(pLevData,x,y);
    /* Above the contour: missed */
    if (block->blk_contourID != 0) {
        idx = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,x);
        if ((idx != 0) && ((int)(y & 0x1f0000U) < idx + -0x10000)) {
            return 0;
        }
    }
    attr = (uint)block->blk_attributeID;
    /* Only attributes 0x40-0x4b and 0x78-0x7a */
    if ((aTileAttributes[attr].til_flags & TIL_BREAKABLE) == 0) {
        return 0;
    }
    idx = attr - 0x40;
    if (0xb < idx) {
        if ((y & 0x1f0000U) < 0x100000) {
            return 0;
        }
        idx = attr - 0x78;
    }
    /* Top left tile of the 3x3 block */
    xLeft = (x & 0xffe00000U) + aBreakCornerOffset[idx].x;
    y2 = (y & 0xffe00000U) + aBreakCornerOffset[idx].y;
    idx = M1_GetAttributeAt(pLevData,xLeft + 0x200000,y2 + 0x200000);
    /* The centre tile says which graphics the pieces use */
    idx = idx + -0x48;
    if ((idx < 0) || (3 < idx)) {
        DEBUG_PrintToDebugger ("Error: Breakable center not found at (%ld, %ld)\n", ((int)(xLeft + (xLeft >> 0x1f & 0x1fffffU)) >> 0x15) + 1, ((int)(y2 + (y2 >> 0x1f & 0x1fffffU)) >> 0x15) + 1);
        return 1;
    }
    if (apBreakableLoadData[idx] == NULL) {
        DEBUG_PrintToDebugger("Error: no breakable object for break type %ld\n",idx);
        return 1;
    }
    /* offset = number of the piece * 4, byte offset into aiBreakPieceXVel / YVel */
    offset = 0;
    SND_PlaySound2D(0x83,0x80);
    nRows = 3;
    do {
        nCols = 3;
        x2 = xLeft;
        do {
            /* Every tile becomes its alternate block and throws a piece */
            M1_SwapToAlternateBlock(x2,y2);
            piece = (Particle *) GOB_AddObject(OBT_PARTICLE,x2 + 0x100000,y2 + 0x100000,apBreakableLoadData[idx]);
            if (piece != NULL) {
                piece->gob_flags |= (OB_ALLOWYCHANGE|OB_ALLOWXCHANGE);
                piece->gob_maxxVel = 0x7fff0000;
                piece->gob_xVel = *(int *)((int)aiBreakPieceXVel + offset);
                piece->gob_xAccl = 0;
                piece->gob_maxyVel = 0x7fff0000;
                piece->gob_yVel = *(int *)((int)aiBreakPieceYVel + offset);
                piece->gob_yAccl = iBreakPieceYAccl;
                piece->prt_ticksPerFrame = iBreakPieceWork0;
                piece->prt_effects = PTF_REMOVE_AT_END|PTF_ANIMATED;
                GOB_SetObjectDisplayPriority((GXObject *)piece,4);
            }
            offset += 4;
            x2 += 0x200000;
            nCols--;
        } while (nCols != 0);
        y2 += 0x200000;
        nRows--;
    } while (nRows != 0);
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

    switch(obj->sdo_kind) {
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
        DEBUG_Printf("Unknown Data ID %ld\n",obj->sdo_kind);
        GOB_RemoveObject((GXObject *)obj);
        return;
    }
    kind = obj->sdo_index;
    if ((kind < 0) || (3 < kind)) {
        DEBUG_PrintToDebugger("ERROR:SubID %ld for Breakable tile out of range\n",kind);
        GOB_RemoveObject((GXObject *)obj);
        return;
    }
    if (apBreakableLoadData[kind] == NULL) {
        apBreakableLoadData[kind] = obj->gob_objectLoadData;
        GOB_RemoveObject((GXObject *)obj);
        return;
    }
    DEBUG_PrintToDebugger("ERROR:Breakable tile for subID %ld already filled\n",kind);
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
    int value;
    uint bBig;

    side = obj->bfl_side;
    x = obj->gob_xpos;
    y = obj->gob_ypos;
    bBig = (uint)(obj->bfl_bBig != 0);
    if (obj->bfl_step == 0) {
        obj->bfl_step = 1;
        value = M1_GetAttributeAt(pLevData,x,y);
        value = aTileAttributes[value].til_data;
        obj->bfl_bBig = value;
        bBig = (uint)(value != 0);
        BumperFlashSwapBlocks(x,y,side,bBig,0);
    }
    value = obj->bfl_ticks + 1;
    obj->bfl_ticks = value;
    if (nBumperFlashFrames <= value) {
        obj->bfl_ticks = 0;
        value = obj->bfl_step + 1;
        obj->bfl_step = value;
        if (value == 6) {
            BumperFlashSwapBlocks(x,y,side,bBig,2);
            apBumperFlash[obj->bfl_side] = NULL;
            GOB_RemoveObject((GXObject *)obj);
            return;
        }
        BumperFlashSwapBlocks(x,y,side,bBig,1);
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

    nTiles = 4;
    countOther = aiBumperSwapCount + (bBig * 3 + step) * 4;
    tile = aBumperTileOffset + side * 4;
    count = countOther;
    do {
        nSwaps = *count;
        count++;
        BumperSwapBlockTimes(tile->x + x,tile->y + y,nSwaps);
        nTiles--;
        tile++;
    } while (nTiles != 0);
    if (side != 3) {
        nSwaps = aBumperOtherHalf[side].x;
        yOther = aBumperOtherHalf[side].y;
        nLeft = 4;
        tile = aBumperTileOffset + side * 4;
        do {
            n = *countOther;
            countOther++;
            BumperSwapBlockTimes(tile->x + x + nSwaps,tile->y + y + yOther,n);
            nLeft--;
            tile++;
        } while (nLeft != 0);
    }
}

/* 0x41B6D0
   N steps along the chain of alternate blocks */
void BumperSwapBlockTimes(int x, int y, int n)
{
    for (; n != 0; n--) {
        M1_SwapToAlternateBlock(x,y);
    }
}

/* 0x41B700
   Runs the flash to its end at once */
void BumperFlashFinish(BumperFlash *flash)
{
    E_OB flags;

    if (bBumperFlashFinishing == 0) {
        bBumperFlashFinishing = 1;
        flags = flash->gob_flags;
        while ((flags & OB_REMOVED) == 0) {
            BumperFlashDoit(flash);
            flags = flash->gob_flags;
        }
        bBumperFlashFinishing = 0;
    }
}
