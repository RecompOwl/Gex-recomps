#include "gex.h"

/* The tiles of a frame that are drawn behind the objects or in front of them */
typedef struct TileCelList {
    int tcl_nCels;
    GexCel tcl_cels[MAX_TILE_CELS];
} TileCelList;

static TileCelList oLowTiles;
static TileCelList oHighTiles;

static void RM_DrawTile(uint tileID, M1Tile *tiles, int x, int y)
{
    TileCelList *list;
    M1Tile *tile;
    CD_IMAGE *info;
    GexCel *cel;

    tile = &tiles[TILE_NUMBER(tileID)];
    if (tile->mt_image == NULL || tile->mt_image->cdu_image.cdi_xOffset < 0) {
        return;
    }
    list = (tileID & TILE_IN_FRONT) == 0 ? &oLowTiles : &oHighTiles;
    if (list->tcl_nCels >= COUNT_OF(list->tcl_cels)) {
        return;
    }
    cel = &list->tcl_cels[list->tcl_nCels];
    list->tcl_nCels++;
    memset(cel, 0, sizeof(*cel));
    info = &tile->mt_image->cdu_image;
    cel->source = &tile->mt_image->cdu_source;
    cel->plut = tile->mt_plut;
    cel->pixc = tile->mt_pixc;
    if ((tileID & ID_FLIP_X) == 0) {
        cel->x = x + info->cdi_xOffset;
        cel->hdx = CEL_ONE;
    }
    else {
        cel->x = x + TILE_SIZE - info->cdi_xOffset;
        cel->hdx = -CEL_ONE;
    }
    if ((tileID & ID_FLIP_Y) == 0) {
        cel->y = y + info->cdi_yOffset;
        cel->vdy = FIXED(1);
    }
    else {
        cel->y = y + TILE_SIZE - info->cdi_yOffset;
        cel->vdy = FIXED(-1);
    }
}

/* 0x0F440
   Draws one map screen (8x8 blocks of 32 pixels, two tiles per block) as far as it is visible */
static void RM_DrawScreen(RM_Screen *screen, M1Tile *tiles, int x, int y)
{
    M1Block *block;
    ushort blockID;
    int blockX;
    int blockY;
    int row;
    int col;

    for (row = 0; row < SCREEN_TILES; row++) {
        blockY = y + row * TILE_SIZE;
        if (blockY <= -TILE_SIZE || blockY >= GEX_POS(SCREEN_HEIGHT)) {
            continue;
        }
        for (col = 0; col < SCREEN_TILES; col++) {
            blockX = x + col * TILE_SIZE;
            blockID = screen->rms_Rows[row].rmr_plots[col];
            if (blockID == 0 || blockX <= -TILE_SIZE || blockX >= GEX_POS(SCREEN_WIDTH)) {
                continue;
            }
            block = BLOCK_AT(pLevData->lvl_blocks, blockID);
            RM_DrawTile(block->blk_tileID, tiles, blockX, blockY);
            RM_DrawTile(block->blk_tile2ID, tiles, blockX, blockY);
        }
    }
}

/* 0x0F8EC
   Draws the visible map screens (256 x 256 pixels each), up to 3 x 2 */
void RM_DrawVisibleScreens(RM_Map *map, M1Tile *tiles, int camX, int camY)
{
    RM_Screen *screen;
    int firstCol;
    int firstRow;
    int nCols;
    int nRows;
    int row;
    int col;

    oLowTiles.tcl_nCels = 0;
    oHighTiles.tcl_nCels = 0;
    firstCol = GEX_POS_SCREEN_INDEX(camX);
    firstRow = GEX_POS_SCREEN_INDEX(camY);
    nCols = min(map->rmp_screensAcross - firstCol, 3);
    nRows = firstRow == map->rmp_screensDown - 1 ? 1 : 2;
    for (row = 0; row < nRows; row++) {
        for (col = 0; col < nCols; col++) {
            screen = map->rmp_screens[(firstRow + row) * map->rmp_screensAcross + firstCol + col];
            if (screen != NULL) {
                RM_DrawScreen(screen, tiles, col * MAP_SCREEN_SIZE - GEX_POS_WHOLE_IN_SCREEN(camX),
                              row * MAP_SCREEN_SIZE - GEX_POS_WHOLE_IN_SCREEN(camY));
            }
        }
    }
}

/* 0x440430
   M1Block of map cell (x,y), no bounds check; empty cells return blocks[0] */
M1Block *RM_GetBlockAt(RM_Map *map, M1Block **blocks, int x, int y)
{
    RM_Screen *screen;
    ushort blockID;

    screen = map->rmp_screens[GEX_POS_SCREEN_INDEX(y) * map->rmp_screensAcross + GEX_POS_SCREEN_INDEX(x)];
    if (screen == NULL) {
        return blocks[0];
    }
    blockID = screen->rms_Rows[GEX_POS_SCREEN_ROW_INDEX(y)].rmr_plots[GEX_POS_SCREEN_ROW_INDEX(x)];
    return BLOCK_AT(blocks, blockID);
}

/* 0x4404B0
   Map cell pointer at (x, y) in 16.16 world units, 0 when the screen is empty */
ushort *RM_GetCellAt(RM_Map *map, uint x, uint y)
{
    RM_Screen *screen;

    screen = map->rmp_screens[GEX_POS_SCREEN_INDEX((int)y) * map->rmp_screensAcross + GEX_POS_SCREEN_INDEX((int)x)];
    if (screen == NULL) {
        return NULL;
    }
    return &screen->rms_Rows[GEX_POS_SCREEN_ROW_INDEX(y)].rmr_plots[GEX_POS_SCREEN_ROW_INDEX(x)];
}

/* Hangs tiles into the cel list */
static void RM_LinkCels(TileCelList *list)
{
    int i;

    for (i = 0; i < list->tcl_nCels; i++) {
        *CEL_Add(0, 0) = list->tcl_cels[i];
    }
}

/* 0x14C34
   Hangs the tiles behind the objects into the cel list
   [OFFICIAL_ALPHA] name verified against alpha 0x11120 (also a retail tracer name) */
void RM_LinkLoPriCels(void)
{
    RM_LinkCels(&oLowTiles);
}

/* 0x14D54
   Hangs the tiles in front of the objects into the cel list
   [OFFICIAL_ALPHA] name verified against alpha 0x11240 (also a retail tracer name) */
void RM_LinkHiPriCels(void)
{
    RM_LinkCels(&oHighTiles);
}
