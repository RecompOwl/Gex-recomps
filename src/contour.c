#include "gex.h"

/* Surface of a contour at column x of its block: 1 = top, 0 = no surface. contourID bit 0x4000 = x flip, 0x8000 = y
   flip */
static byte M1_GetContourColumn(M1Contour *contour, uint contourID, int x)
{
    int column;
    byte surface;

    column = GEX_POS_PIXEL(x) & 0x1f;
    if ((contourID & 0x4000) != 0) {
        column = 31 - column;
    }
    surface = (*contour)[column];
    if ((contourID & 0x8000) != 0 && surface != 0) {
        surface = 33 - surface;
    }
    return surface;
}

/* 0x40F030
   Distance from y down to the contour surface inside the block at (x,y); NO_CONTOUR (-0x7f000000) when the
   block has none */
int M1_GetContourDistAt(M1Level *lev, int x, int y)
{
    M1Contour *contour;
    uint contourID;
    int surface;

    if (x < 0 || y < 0 || x >= lev->lvl_map->rmp_width || y >= lev->lvl_map->rmp_height) {
        return NO_CONTOUR;
    }
    contourID = RM_GetBlockAt(lev->lvl_map, lev->lvl_blocks, x, y)->blk_contourID;
    contour = lev->lvl_contours[contourID & 0x3fff];
    if (contour == NULL) {
        return NO_CONTOUR;
    }
    surface = M1_GetContourColumn(contour, contourID, x);
    if (surface == 0) {
        return NO_CONTOUR;
    }
    return GEX_POS(surface - 1) - GEX_POS_WHOLE_IN_TILE(y);
}

/* 0x40F100
   Height (16.16) of contour contourID (bit 0x4000 x-flip, 0x8000 y-flip) at column x of its block */
int M1_GetContourHeight(M1Level *lev, uint contourID, int x)
{
    M1Contour *contour;

    contour = lev->lvl_contours[contourID & 0xffff3fff];
    if (contour == NULL) {
        return 0;
    }
    return GEX_POS(M1_GetContourColumn(contour, contourID, x));
}

/* 0x40F170
   Blk_attributeID of the block at (x,y); off the map: 1 left/right, 0 above, 4 below */
int M1_GetAttributeAt(M1Level *lev, int x, int y)
{
    RM_Map *map;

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
        return (uint)RM_GetBlockAt(map, lev->lvl_blocks, x, y)->blk_attributeID;
    }
    return 4;
}

/* 0x40F1D0
   Contour distance below the object, also trying 32 px above and below; returns the smallest */
int GOB_GetNearestContourDist(M1Level *lev, GXObject *obj)
{
    int best;
    int dist;

    /* Own tile, tile above, tile below: the smallest distance wins */
    best = M1_GetContourDistAt(lev, obj->gob_xpos, obj->gob_ypos);
    dist = M1_GetContourDistAt(lev, obj->gob_xpos, obj->gob_ypos - GEX_POS(32)) - GEX_POS(32);
    if (abs(dist) < abs(best)) {
        best = dist;
    }
    dist = M1_GetContourDistAt(lev, obj->gob_xpos, obj->gob_ypos + GEX_POS(32)) + GEX_POS(32);
    if (abs(dist) < abs(best)) {
        best = dist;
    }
    return best;
}
