#include "gex.h"

/* 0x40F030
   Distance from y down to the contour surface inside the block at (x,y); NO_CONTOUR (-0x7f000000) when the
   block has none */
int M1_GetContourDistAt(M1Level *lev, int x, int y)
{
    RM_Map *map;
    byte value;
    M1Block *block;
    M1Contour *contour;
    ushort contourID;

    if ((x < 0) || (y < 0)) {
        return -0x7f000000;
    }
    map = lev->lvl_map;
    if ((map->rmp_width <= x) || (map->rmp_height <= y)) {
        return -0x7f000000;
    }
    block = RM_GetBlockAt(map,lev->lvl_blocks,x,y);
    contourID = block->blk_contourID;
    contour = lev->lvl_contours[contourID & 0x3fff];
    if (contour == NULL) {
        return -0x7f000000;
    }
    /* 32 bytes, one per column: surface y + 1, 0 = no surface */
    if ((contourID & 0x4000) == 0) {
        value = (*contour)[(x & 0x1f0000U) >> 0x10];
    }
    else {
        value = *(byte *)((int)contour + (0x1f - ((x & 0x1f0000U) >> 0x10)));
    }
    if ((contourID & 0x8000) != 0) {
        if (value == 0) {
            return -0x7f000000;
        }
        value = 0x21 - value;
    }
    if (value == 0) {
        return -0x7f000000;
    }
    return (value - 1) * 0x10000 - (y & 0x1f0000U);
}

/* 0x40F100
   Height (16.16) of contour contourID (bit 0x4000 x-flip, 0x8000 y-flip) at column x of its block */
int M1_GetContourHeight(M1Level *lev, uint contourID, int x)
{
    byte value;
    M1Contour *contour;

    contour = lev->lvl_contours[contourID & 0xffff3fff];
    if (contour == NULL) {
        return 0;
    }
    /* 32 bytes, one per column: surface y + 1, 0 = no surface */
    if ((contourID & 0x4000) == 0) {
        value = (*contour)[(x & 0x1f0000U) >> 0x10];
        if (((contourID & 0x8000) != 0) && (value != 0)) {
            return (uint)(byte)(0x21 - value) << 0x10;
        }
    }
    else {
        value = *(byte *)((int)contour + (0x1f - ((x & 0x1f0000U) >> 0x10)));
        if (((contourID & 0x8000) != 0) && (value != 0)) {
            value = 0x21 - value;
        }
    }
    return (uint)value << 0x10;
}

/* 0x40F170
   Blk_attributeID of the block at (x,y); off the map: 1 left/right, 0 above, 4 below */
int M1_GetAttributeAt(M1Level *lev, int x, int y)
{
    RM_Map *map;
    M1Block *block;

    if (x < 0) {
        return 1;
    }
    if (y < 0) {
        return 0;
    }
    map = lev->lvl_map;
    if (map->rmp_width <= x) {
        return 1;
    }
    if (y < map->rmp_height) {
        block = RM_GetBlockAt(map,lev->lvl_blocks,x,y);
        return (uint)block->blk_attributeID;
    }
    return 4;
}

/* 0x40F1D0
   Contour distance below the object, also trying 32 px above and below; returns the smallest */
int GOB_GetNearestContourDist(M1Level *lev, GXObject *obj)
{
    uint best;
    int dist;
    uint candidate;

    /* Own tile, tile above, tile below: the smallest distance wins */
    best = M1_GetContourDistAt(lev,obj->gob_xpos,obj->gob_ypos);
    dist = M1_GetContourDistAt(lev,obj->gob_xpos,obj->gob_ypos + -0x200000);
    candidate = dist - 0x200000;
    if ((int)((candidate ^ (int)candidate >> 0x1f) - ((int)candidate >> 0x1f)) < (int)((best ^ (int)best >> 0x1f) - ((int)best >> 0x1f))) {
        best = candidate;
    }
    dist = M1_GetContourDistAt(lev,obj->gob_xpos,obj->gob_ypos + 0x200000);
    candidate = dist + 0x200000;
    if ((int)((best ^ (int)best >> 0x1f) - ((int)best >> 0x1f)) <= (int)((candidate ^ (int)candidate >> 0x1f) - ((int)candidate >> 0x1f))) {
        candidate = best;
    }
    return candidate;
}
