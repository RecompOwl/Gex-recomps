#include "gex.h"

static void RM_StartCelList(TileCelList *list)
{
    list->tcl_headA.next = NULL;
    list->tcl_tailA = &list->tcl_headA;
    list->tcl_headB.next = NULL;
    list->tcl_tailB = &list->tcl_headB;
}

/* 0x43FB40
   Draws the visible map screens (256 x 256 pixels each), up to 3 x 2 */
void RM_DrawTiles(RM_Map *map, M1Tile *tiles, int camX, int camY)
{
    RM_Screen *screen;
    int marginX;
    int marginY;
    int firstCol;
    int firstRow;
    int nCols;
    int nRows;
    int x;
    int y;
    int row;
    int col;

    /* The picture in between shows the place of the camera before: the whole movement more on each side */
    marginX = min(camX, GEX_POS(abs(i16CamHalfDX) * 2));
    marginY = min(camY, GEX_POS(abs(i16CamHalfDY) * 2));
    RM_StartCelList(&tileLoList);
    RM_StartCelList(&tileHiList);
    firstCol = GEX_POS_SCREEN_INDEX(camX - marginX);
    firstRow = GEX_POS_SCREEN_INDEX(camY - marginY);
    nCols = min(map->rmp_screensAcross - firstCol, 3);
    nRows = GEX_POS_SCREEN_INDEX(camY) == map->rmp_screensDown - 1 ? 1 : 2;
    /* Position of the first screen in the picture */
    x = -GEX_POS_WHOLE_IN_SCREEN(camX);
    y = -GEX_POS_WHOLE_IN_SCREEN(camY);
    if (marginX + x > 0) {
        x -= MAP_SCREEN_SIZE;
    }
    if (marginY + y > 0) {
        y -= MAP_SCREEN_SIZE;
    }
    for (row = 0; row < nRows; row++) {
        for (col = 0; col < nCols; col++) {
            screen = map->rmp_screens[(firstRow + row) * map->rmp_screensAcross + firstCol + col];
            if (screen != NULL) {
                RM_DrawScreen(screen, tiles, x + col * MAP_SCREEN_SIZE, y + row * MAP_SCREEN_SIZE);
            }
        }
    }
}

/* Appends a primitive to both lists */
static void RM_LinkPrims(TileCelList *list, P_TAG *primA, P_TAG *primB)
{
    list->tcl_tailA->next = primA;
    list->tcl_tailA = primA;
    list->tcl_tailB->next = primB;
    list->tcl_tailB = primB;
}

/* 0x43FCE0
   Draws one map screen (8x8 blocks of 32 px, two tiles per block) as far as it is visible. TILE_IN_FRONT tiles go
   to the hi lists, flipped tiles become POLY_FT4 */
void RM_DrawScreen(RM_Screen *screen, M1Tile *tiles, int x, int y)
{
    M1Block *block;
    M1Tile *tile;
    CD_UIMAGE *image;
    CD_IMAGEPART *part;
    DrawTexInfo *texInfo;
    SPRT *sprt;
    DR_MODE *mode;
    POLY_FT4 *poly;
    TileCelList *list;
    ushort *pLastTPage;
    ushort aLastTPage[2]; /* of the low and the high list */
    ushort blockID;
    ushort tileID;
    ushort clut;
    short blockX;
    short blockY;
    short left;
    short right;
    short top;
    short bottom;
    byte w;
    byte h;
    byte transparent;
    int marginX;
    int marginY;
    int firstCol;
    int firstRow;
    int endCol;
    int endRow;
    int overRight;
    int overBottom;
    int row;
    int col;
    int layer;

    aLastTPage[0] = TPAGE_NONE;
    aLastTPage[1] = TPAGE_NONE;
    marginX = GEX_POS(abs(i16CamHalfDX) * 2);
    marginY = GEX_POS(abs(i16CamHalfDY) * 2);
    if (x >= marginX + GEX_POS(SCREEN_WIDTH) || y >= marginY + GEX_POS(SCREEN_HEIGHT)) {
        return;
    }
    /* Only the blocks inside the view */
    firstCol = 0;
    firstRow = 0;
    endCol = SCREEN_TILES;
    endRow = SCREEN_TILES;
    if (x < -marginX) {
        firstCol = -GEX_POS_TILE(marginX + x + GEX_POS(TILE_PIXELS - 1));
    }
    overRight = x + MAP_SCREEN_SIZE - marginX - GEX_POS(SCREEN_WIDTH);
    if (overRight >= 0) {
        endCol -= GEX_POS_TILE(overRight);
    }
    if (y < -marginY) {
        firstRow = -GEX_POS_TILE(marginY + y + GEX_POS(TILE_PIXELS - 1));
    }
    overBottom = y + MAP_SCREEN_SIZE - marginY - GEX_POS(SCREEN_HEIGHT);
    if (overBottom >= 0) {
        endRow -= GEX_POS_TILE(overBottom);
    }
    for (row = firstRow; row < endRow; row++) {
        for (col = firstCol; col < endCol; col++) {
            blockID = screen->rms_Rows[row].rmr_plots[col];
            if (blockID == 0) {
                continue;
            }
            block = BLOCK_AT(pDrawBlockList, blockID);
            blockX = (short)GEX_POS_PIXEL(x + col * TILE_SIZE);
            blockY = (short)GEX_POS_PIXEL(y + row * TILE_SIZE);
            for (layer = 0; layer < 2; layer++) {
                tileID = layer == 0 ? block->blk_tileID : block->blk_tile2ID;
                tile = &tiles[TILE_NUMBER(tileID)];
                image = tile->mt_image;
                if (image == NULL || image->cdu_nParts == 0 || image->cdu_image.cdi_xOffset < 0) {
                    continue;
                }
                part = &image->cdu_parts[0];
                w = part->cdp_width;
                h = part->cdp_height;
                texInfo = &pTileTexInfo[image->cdu_image.cdi_cacheSlot];
                transparent = (tile->mt_pixc & PIXC_TRANSPARENT) != 0 ? PRIM_TRANSPARENT : 0;
                if ((tileID & TILE_IN_FRONT) == 0) {
                    list = &tileLoList;
                    pLastTPage = &aLastTPage[0];
                }
                else {
                    list = &tileHiList;
                    pLastTPage = &aLastTPage[1];
                }
                /* 16-bit pictures have no palette */
                clut = (image->cdu_image.cdi_flags & IMG_DEPTH_MASK) != TEX_16BIT ? DRAW_CacheClut(tile->mt_plut) : 0;
                /* The copy for list B is moved by half of the camera movement */
                if ((tileID & (ID_FLIP_X | ID_FLIP_Y)) == 0) {
                    sprt = DRAW_AllocPrim(2 * sizeof(SPRT));
                    sprt->tag.r0 = u8FadeR;
                    sprt->tag.g0 = u8FadeG;
                    sprt->tag.b0 = u8FadeB;
                    sprt->tag.code = PRIM_SPRT | transparent;
                    sprt->x0 = blockX + part->cdp_x;
                    sprt->y0 = blockY + part->cdp_y;
                    sprt->w = w;
                    sprt->h = h;
                    sprt->u0 = texInfo->dti_u;
                    sprt->v0 = texInfo->dti_v;
                    sprt->clut = clut;
                    sprt[1] = sprt[0];
                    sprt[1].x0 += i16CamHalfDX;
                    sprt[1].y0 += i16CamHalfDY;
                    if (*pLastTPage != texInfo->dti_tpage) {
                        /* Other texture page: a DR_MODE comes first */
                        *pLastTPage = texInfo->dti_tpage;
                        mode = DRAW_AllocPrim(2 * sizeof(DR_MODE));
                        SetDrawMode(mode, 0, 1, texInfo->dti_tpage);
                        mode[1] = mode[0];
                        RM_LinkPrims(list, &mode[0].tag, &mode[1].tag);
                    }
                    RM_LinkPrims(list, &sprt[0].tag, &sprt[1].tag);
                    continue;
                }
                /* Flipped: POLY_FT4 with mirrored corners */
                if ((tileID & ID_FLIP_X) != 0) {
                    left = blockX + TILE_PIXELS - part->cdp_x;
                    right = left - w;
                }
                else {
                    left = blockX + part->cdp_x;
                    right = left + w;
                }
                if ((tileID & ID_FLIP_Y) != 0) {
                    top = blockY + TILE_PIXELS - part->cdp_y;
                    bottom = top - h;
                }
                else {
                    top = blockY + part->cdp_y;
                    bottom = top + h;
                }
                poly = DRAW_AllocPrim(2 * sizeof(POLY_FT4));
                poly->tag.r0 = u8FadeR;
                poly->tag.g0 = u8FadeG;
                poly->tag.b0 = u8FadeB;
                poly->tag.code = PRIM_POLY_FT4 | transparent;
                poly->tpage = texInfo->dti_tpage;
                *pLastTPage = texInfo->dti_tpage;
                poly->clut = clut;
                DRAW_SetPolyRect(poly, left, top, right, bottom);
                DRAW_SetPolyTexture(poly, texInfo->dti_u, texInfo->dti_v, texInfo->dti_u + w - 1,
                                    texInfo->dti_v + h - 1);
                DRAW_CopyPoly(poly, i16CamHalfDX, i16CamHalfDY);
                RM_LinkPrims(list, &poly[0].tag, &poly[1].tag);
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

/* Hangs tiles into the drawing lists */
static void RM_LinkCelList(TileCelList *list)
{
    if (list->tcl_headA.next != NULL) {
        pCelListTailA->next = list->tcl_headA.next;
        pCelListTailA = list->tcl_tailA;
    }
    if (list->tcl_headB.next != NULL) {
        pCelListTailB->next = list->tcl_headB.next;
        pCelListTailB = list->tcl_tailB;
    }
    u16LastTPage = TPAGE_NONE;
}

/* 0x440510
   Hangs the tiles behind the objects into the cel lists
   [OFFICIAL_ALPHA] name verified against alpha 0x11120 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11120
   3DO retail (LaunchMe) address: 0x14C34 */
void RM_LinkLoPriCels(void)
{
    RM_LinkCelList(&tileLoList);
}

/* 0x440560
   Hangs the tiles in front of the objects into the cel lists
   [OFFICIAL_ALPHA] name verified against alpha 0x11240 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11240
   3DO retail (LaunchMe) address: 0x14D54 */
void RM_LinkHiPriCels(void)
{
    RM_LinkCelList(&tileHiList);
}

/* 0x4405B0
   Uploads the tile textures (level part 2) to VRAM and frees the part. List of sets, each a list of TexCell */
void RM_LoadTextures(LevelPart *part)
{
    uint setPos;
    int nCells;
    int set;

    DEBUG_Printf("Loaded Tile Texture data... Transferring...\n");
    pTileTexInfo = aTileTexInfo;
    nCells = 0;
    for (set = 0; (setPos = PART_Follow(part, part->lpt_root + set * 4)) != 0; set++) {
        nCells = DRAW_LoadTexCells(part, setPos, aTileTexInfo, COUNT_OF(aTileTexInfo), nCells);
    }
    DEBUG_Printf("All texture data transferred. %d cells.\n", nCells);
    /* The pixels are in VRAM now */
    PART_Free(part);
    nTileTexInfo = 0;
}

/* 0x440750
   Gives a tile image its place in VRAM. Images take the entries in the order they are resolved
   [OFFICIAL_STRING] function prints its own name in the PC build */
void RM_ExtraResolve(CD_UIMAGE *image)
{
    DrawTexInfo *info;
    int slotNo;
    int depth;

    slotNo = image->cdu_image.cdi_cacheSlot;
    if (slotNo >= 0 || image->cdu_nParts == 0) {
        DEBUG_Printf("Tile already loaded at position %d, with cache_slot %d\n", nTileTexInfo, slotNo);
        return;
    }
    /* The slot number is now an index into pTileTexInfo */
    image->cdu_image.cdi_cacheSlot = (short)nTileTexInfo;
    info = &pTileTexInfo[nTileTexInfo];
    nTileTexInfo++;
    depth = image->cdu_image.cdi_flags & IMG_DEPTH_MASK;
    info->dti_tpage = TPAGE(info->dti_x, info->dti_y, depth);
    info->dti_v = (uchar)info->dti_y;
    info->dti_u = DRAW_TexelColumn(info->dti_x, depth);
}

/* 0x440830
   Forgets the level tile DrawTexInfo table */
void RM_ClearTexInfoTable(void)
{
    if (pTileTexInfo != NULL) {
        pTileTexInfo = NULL;
    }
}
