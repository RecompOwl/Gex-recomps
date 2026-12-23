#include "gex.h"

/* Surface of a contour at column x of its block: 1 = top, 0 = no surface */
static byte M1_GetContourColumn(M1Contour *contour, uint contourID, int x)
{
    int column;
    byte surface;

    column = GEX_POS_PIXEL(x) & (TILE_PIXELS - 1);
    if ((contourID & ID_FLIP_X) != 0) {
        column = TILE_PIXELS - 1 - column;
    }
    surface = (*contour)[column];
    if ((contourID & ID_FLIP_Y) != 0 && surface != 0) {
        surface = TILE_PIXELS + 1 - surface;
    }
    return surface;
}

/* 0x40F030
   Distance from y down to the contour surface inside the block at (x,y); NO_CONTOUR when the block has none */
int M1_GetContourDistAt(M1Level *lev, int x, int y)
{
    M1Contour *contour;
    uint contourID;
    int surface;

    if (x < 0 || y < 0 || x >= lev->lvl_map->rmp_width || y >= lev->lvl_map->rmp_height) {
        return NO_CONTOUR;
    }
    contourID = RM_GetBlockAt(lev->lvl_map, lev->lvl_blocks, x, y)->blk_contourID;
    contour = lev->lvl_contours[CONTOUR_NUMBER(contourID)];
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
   Height (16.16) of contour contourID (with ID_FLIP_*) at column x of its block */
int M1_GetContourHeight(M1Level *lev, uint contourID, int x)
{
    M1Contour *contour;

    contour = lev->lvl_contours[contourID & ~(ID_FLIP_X | ID_FLIP_Y)];
    if (contour == NULL) {
        return 0;
    }
    return GEX_POS(M1_GetContourColumn(contour, contourID, x));
}

/* 0x40F170
   Attribute of the block at (x,y). Off the map: wall left and right, nothing above, deadly below */
int M1_GetAttributeAt(M1Level *lev, int x, int y)
{
    RM_Map *map;

    map = lev->lvl_map;
    if (x < 0) {
        return TA_SOLID;
    }
    if (y < 0) {
        return TA_EMPTY;
    }
    if (x >= map->rmp_width) {
        return TA_SOLID;
    }
    if (y >= map->rmp_height) {
        return TA_DEADLY;
    }
    return RM_GetBlockAt(map, lev->lvl_blocks, x, y)->blk_attributeID;
}

/* 0x40F1D0
   Contour distance below the object, also trying the tiles above and below; returns the smallest */
int GOB_GetNearestContourDist(M1Level *lev, GXObject *obj)
{
    int best;
    int dist;

    best = M1_GetContourDistAt(lev, obj->gob_xpos, obj->gob_ypos);
    dist = M1_GetContourDistAt(lev, obj->gob_xpos, obj->gob_ypos - TILE_SIZE) - TILE_SIZE;
    if (abs(dist) < abs(best)) {
        best = dist;
    }
    dist = M1_GetContourDistAt(lev, obj->gob_xpos, obj->gob_ypos + TILE_SIZE) + TILE_SIZE;
    if (abs(dist) < abs(best)) {
        best = dist;
    }
    return best;
}
