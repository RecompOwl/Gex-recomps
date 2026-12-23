#include "gex.h"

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

    marginX = min(camX, abs(i16CamHalfDX) * 0x20000);
    marginY = min(camY, abs(i16CamHalfDY) * 0x20000);
    pTileLoTailA = &u32TileLoListA;
    pTileHiTailA = &u32TileHiListA;
    u32TileLoListA = 0xffffff;
    u32TileHiListA = 0xffffff;
    pTileLoTailB = &u32TileLoListB;
    pTileHiTailB = &u32TileHiListB;
    u32TileLoListB = 0xffffff;
    u32TileHiListB = 0xffffff;
    firstCol = GEX_POS_SCREEN_INDEX(camX - marginX);
    firstRow = GEX_POS_SCREEN_INDEX(camY - marginY);
    nCols = min(map->rmp_screensAcross - firstCol, 3);
    nRows = map->rmp_screensDown - GEX_POS_SCREEN_INDEX(camY) == 1 ? 1 : 2;
    /* Position of the first screen in the picture */
    x = -(camX & 0xff0000);
    y = -(camY & 0xff0000);
    if (marginX + x > 0) {
        x -= GEX_POS(256);
    }
    if (marginY + y > 0) {
        y -= GEX_POS(256);
    }
    for (row = 0; row < nRows; row++) {
        for (col = 0; col < nCols; col++) {
            screen = map->rmp_screens[(firstRow + row) * map->rmp_screensAcross + firstCol + col];
            if (screen != NULL) {
                RM_DrawScreen(screen, tiles, x + col * 0x1000000, y + row * 0x1000000);
            }
        }
    }
}

/* Appends a primitive to tile lists A and B */
static void RM_LinkPrims(uint **ppTailA, uint **ppTailB, uint *tagA, uint *tagB)
{
    **ppTailA = (uint)tagA;
    *ppTailA = tagA;
    **ppTailB = (uint)tagB;
    *ppTailB = tagB;
}

/* 0x43FCE0
   Draws one 256x256 map screen (8x8 blocks of 32 px, two tile layers per block) culled to the 320x240 view;
   high-priority tiles (0x2000) go to the hi lists, flipped tiles (0x4000/0x8000) become POLY_FT4 */
void RM_DrawScreen(RM_Screen *screen, M1Tile *tiles, int x, int y)
{
    M1Block *block;
    M1Tile *tile;
    CD_UIMAGE *image;
    CD_IMAGEPART *part;
    DrawTexInfo *texInfo;
    SPRT *sprt;
    SPRT *sprtB;
    DR_MODE *mode;
    DR_MODE *modeB;
    POLY_FT4 *poly;
    POLY_FT4 *polyB;
    uint **ppTailA;
    uint **ppTailB;
    ushort *pLastTPage;
    ushort aLastTPage[2]; /* of the low and the high list */
    ushort blockRef;
    ushort tileRef;
    ushort clut;
    short sx;
    short sy;
    short left;
    short right;
    short top;
    short bottom;
    byte w;
    byte h;
    int marginX;
    int marginY;
    int firstCol;
    int firstRow;
    int endCol;
    int endRow;
    int row;
    int col;
    int layer;
    bool bHalfTransparent;

    aLastTPage[0] = 0xffff;
    aLastTPage[1] = 0xffff;
    marginX = abs(i16CamHalfDX) * 0x20000;
    marginY = abs(i16CamHalfDY) * 0x20000;
    /* Screen visible? 320x240 view, hard-coded */
    if (x >= marginX + GEX_POS(SCREEN_WIDTH) || y >= marginY + GEX_POS(SCREEN_HEIGHT)) {
        return;
    }
    /* Only the blocks inside the view */
    firstCol = 0;
    firstRow = 0;
    endCol = 8;
    endRow = 8;
    if (x < -marginX) {
        firstCol = -GEX_POS_TILE(marginX + x + GEX_POS(31));
    }
    if (x >= marginX + GEX_POS(64)) {
        endCol -= GEX_POS_TILE(x - marginX - GEX_POS(64));
    }
    if (y < -marginY) {
        firstRow = -GEX_POS_TILE(marginY + y + GEX_POS(31));
    }
    if (y >= marginY - GEX_POS(16)) {
        endRow -= GEX_POS_TILE(y - marginY + GEX_POS(16));
    }
    for (row = firstRow; row < endRow; row++) {
        for (col = firstCol; col < endCol; col++) {
            /* Block number: bits 5-15 = block list, bits 0-4 = entry */
            blockRef = screen->rms_Rows[row].rmr_plots[col];
            if (blockRef == 0) {
                continue;
            }
            block = &pDrawBlockList[blockRef >> 5][blockRef & 0x1f];
            sx = (short)GEX_POS_PIXEL(x + col * 0x200000);
            sy = (short)GEX_POS_PIXEL(y + row * 0x200000);
            for (layer = 0; layer < 2; layer++) {
                /* Tile number in the low 12 bits, 0x2000 = high list, 0x4000 = flipped in x, 0x8000 = in y */
                tileRef = layer == 0 ? block->blk_tileID : block->blk_tile2ID;
                tile = &tiles[tileRef & 0xfff];
                image = tile->mt_image;
                if (image == NULL || image->cdu_parts[0].cdp_dataOffset == 0 || image->cdu_image.cdi_xOffset < 0) {
                    continue;
                }
                part = &image->cdu_parts[0];
                w = part->cdp_width;
                h = part->cdp_height;
                texInfo = &pTileTexInfo[image->cdu_image.cdi_cacheSlot];
                bHalfTransparent = (tile->mt_pixc & PIXC_TRANSPARENT) != 0;
                if ((tileRef & 0x2000) == 0) {
                    ppTailA = &pTileLoTailA;
                    ppTailB = &pTileLoTailB;
                    pLastTPage = &aLastTPage[0];
                }
                else {
                    ppTailA = &pTileHiTailA;
                    ppTailB = &pTileHiTailB;
                    pLastTPage = &aLastTPage[1];
                }
                if ((image->cdu_image.cdi_flags & IMG_DEPTH_MASK) != TEX_16BIT) {
                    clut = DRAW_CacheClut(tile->mt_plut);
                }
                /* The copy for list B is moved by half of the camera movement */
                if ((tileRef & 0xc000) == 0) {
                    sprt = DRAW_AllocPrim(10);
                    sprtB = sprt + 1;
                    sprt->r0 = u8FadeR;
                    sprt->g0 = u8FadeG;
                    sprt->b0 = u8FadeB;
                    sprt->code = bHalfTransparent ? PRIM_SPRT | PRIM_TRANSPARENT : PRIM_SPRT;
                    sprt->x0 = sx + part->cdp_x;
                    sprt->y0 = sy + part->cdp_y;
                    sprt->w = w;
                    sprt->h = h;
                    sprt->u0 = texInfo->dti_u;
                    sprt->v0 = texInfo->dti_v;
                    sprt->clut = clut;
                    *sprtB = *sprt;
                    sprtB->x0 += i16CamHalfDX;
                    sprtB->y0 += i16CamHalfDY;
                    if (*pLastTPage != texInfo->dti_tpage) {
                        /* Other texture page: a DR_MODE comes first */
                        *pLastTPage = texInfo->dti_tpage;
                        mode = DRAW_AllocPrim(6);
                        modeB = mode + 1;
                        SetDrawMode(mode, 0, 1, texInfo->dti_tpage);
                        *modeB = *mode;
                        RM_LinkPrims(ppTailA, ppTailB, &mode->tag, &modeB->tag);
                    }
                    RM_LinkPrims(ppTailA, ppTailB, &sprt->tag, &sprtB->tag);
                    continue;
                }
                /* Flipped: POLY_FT4 with mirrored corners */
                if ((tileRef & 0x4000) != 0) {
                    left = sx + 32 - part->cdp_x;
                    right = left - w;
                }
                else {
                    left = sx + part->cdp_x;
                    right = left + w;
                }
                if ((tileRef & 0x8000) != 0) {
                    top = sy + 32 - part->cdp_y;
                    bottom = top - h;
                }
                else {
                    top = sy + part->cdp_y;
                    bottom = top + h;
                }
                poly = DRAW_AllocPrim(20);
                polyB = poly + 1;
                poly->r0 = u8FadeR;
                poly->g0 = u8FadeG;
                poly->b0 = u8FadeB;
                poly->code = bHalfTransparent ? PRIM_POLY_FT4 | PRIM_TRANSPARENT : PRIM_POLY_FT4;
                poly->tpage = texInfo->dti_tpage;
                *pLastTPage = texInfo->dti_tpage;
                poly->clut = clut;
                poly->x0 = left;
                poly->y0 = top;
                poly->u0 = texInfo->dti_u;
                poly->v0 = texInfo->dti_v;
                poly->x1 = right;
                poly->y1 = top;
                poly->u1 = texInfo->dti_u + w - 1;
                poly->v1 = texInfo->dti_v;
                poly->x2 = left;
                poly->y2 = bottom;
                poly->u2 = texInfo->dti_u;
                poly->v2 = texInfo->dti_v + h - 1;
                poly->x3 = right;
                poly->y3 = bottom;
                poly->u3 = texInfo->dti_u + w - 1;
                poly->v3 = texInfo->dti_v + h - 1;
                *polyB = *poly;
                polyB->x0 += i16CamHalfDX;
                polyB->x1 += i16CamHalfDX;
                polyB->x2 += i16CamHalfDX;
                polyB->x3 += i16CamHalfDX;
                polyB->y0 += i16CamHalfDY;
                polyB->y1 += i16CamHalfDY;
                polyB->y2 += i16CamHalfDY;
                polyB->y3 += i16CamHalfDY;
                RM_LinkPrims(ppTailA, ppTailB, &poly->tag, &polyB->tag);
            }
        }
    }
}

/* 0x440430
   M1Block of map cell (x,y), no bounds check; empty cells return blocks[0] */
M1Block *RM_GetBlockAt(RM_Map *map, M1Block **blocks, int x, int y)
{
    RM_Screen *screen;
    ushort blockRef;

    /* Screens of 256 x 256 pixels, 8 x 8 blocks each */
    screen = map->rmp_screens[GEX_POS_SCREEN_INDEX(y) * map->rmp_screensAcross + GEX_POS_SCREEN_INDEX(x)];
    if (screen == NULL) {
        return blocks[0];
    }
    /* Block number: bits 5-15 = block list, bits 0-4 = entry */
    blockRef = screen->rms_Rows[GEX_POS_SCREEN_ROW_INDEX(y)].rmr_plots[GEX_POS_SCREEN_ROW_INDEX(x)];
    return &blocks[blockRef >> 5][blockRef & 0x1f];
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

/* 0x440510
   Hangs the tiles behind the objects into the cel lists
   [OFFICIAL_ALPHA] name verified against alpha 0x11120 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11120
   3DO retail (LaunchMe) address: 0x14C34 */
void RM_LinkLoPriCels(void)
{
    if (u32TileLoListA != 0xffffff) {
        /* Hangs the tiles drawn behind objects into the drawing list */
        *pCelListTailA = u32TileLoListA;
        pCelListTailA = pTileLoTailA;
    }
    if (u32TileLoListB != 0xffffff) {
        *pCelListTailB = u32TileLoListB;
        pCelListTailB = pTileLoTailB;
    }
    u16LastTPage = 0xffff;
}

/* 0x440560
   Hangs the tiles in front of the objects into the cel lists
   [OFFICIAL_ALPHA] name verified against alpha 0x11240 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11240
   3DO retail (LaunchMe) address: 0x14D54 */
void RM_LinkHiPriCels(void)
{
    if (u32TileHiListA != 0xffffff) {
        /* Hangs the tiles drawn in front of objects into the drawing list */
        *pCelListTailA = u32TileHiListA;
        pCelListTailA = pTileHiTailA;
    }
    if (u32TileHiListB != 0xffffff) {
        *pCelListTailB = u32TileHiListB;
        pCelListTailB = pTileHiTailB;
    }
    u16LastTPage = 0xffff;
}

/* 0x4405B0
   Uploads the tile textures (level part 2) to VRAM and frees the part. List of sets, each a list of TexCell */
void RM_LoadTextures(void **blockList, uint rootPtr)
{
    TexCell ***sets;
    TexCell *cell;
    RectT rect;
    int nCells;
    int nUploaded;
    int set;
    int i;

    nCells = 0;
    DEBUG_Printf("Loaded Tile Texture data... Transferring...\n");
    /* Turn all block pointers into addresses */
    sets = BLOC_ResolvePtr(blockList, rootPtr);
    for (set = 0; sets[set] != NULL; set++) {
        DEBUG_Printf("Resolving tl %x to", sets[set]);
        sets[set] = BLOC_ResolvePtr(blockList, (uint)sets[set]);
        DEBUG_Printf(szFmtResolvedTo, sets[set]);
        for (i = 0; sets[set][i] != NULL; i++) {
            DEBUG_Printf("Resolving tile image %x to", sets[set][i]);
            sets[set][i] = BLOC_ResolvePtr(blockList, (uint)sets[set][i]);
            DEBUG_Printf(szFmtResolvedTo, sets[set][i]);
            if (sets[set][i]->txc_width != 0) {
                nCells++;
            }
        }
    }
    /* Upload each cell and store its place; empty cells (width 0) get no entry */
    nUploaded = 0;
    pTileTexInfo = aTileTexInfo;
    for (set = 0; sets[set] != NULL; set++) {
        for (i = 0; (cell = sets[set][i]) != NULL; i++) {
            if (cell->txc_width != 0) {
                rect.width = cell->txc_width;
                rect.height = cell->txc_height;
                DRAW_AllocStaticVram(&rect);
                DEBUG_Printf("Transferring cell %x to %d,%d\n", cell, rect.x, rect.y);
                GFX_CopyBlockToVram(&rect, cell->txc_pixels);
                aTileTexInfo[nUploaded].dti_x = rect.x;
                aTileTexInfo[nUploaded].dti_y = rect.y;
                nUploaded++;
            }
        }
    }
    DEBUG_Printf("All texture data transferred. %d cells.\n", nCells);
    /* The pixels are in VRAM now */
    BLOC_FreeBlocks(blockList);
    DEBUG_Printf("After RM_LoadTextures, freeblocks = %ld\n", nFreeBlocks);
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
    if (slotNo >= 0 || image->cdu_parts[0].cdp_dataOffset == 0) {
        DEBUG_Printf("Tile already loaded at position %d, with cache_slot %d\n", nTileTexInfo, slotNo);
        return;
    }
    DEBUG_Printf("RM_ExtraResolve on %x, (tile %d)\n", image, nTileTexInfo);
    /* The slot number is now an index into pTileTexInfo */
    image->cdu_image.cdi_cacheSlot = (short)nTileTexInfo;
    info = &pTileTexInfo[nTileTexInfo];
    nTileTexInfo++;
    depth = image->cdu_image.cdi_flags & IMG_DEPTH_MASK;
    /* Texture page: x / 64, y / 256, colour depth */
    info->dti_tpage = ((info->dti_x >> 6) & 0xf) | ((info->dti_y >> 4) & 0x10) | (depth << 7);
    info->dti_v = (uchar)info->dti_y;
    /* u in texels: 8-bit, 16-bit or 4-bit image */
    if (depth == TEX_8BIT) {
        info->dti_u = (info->dti_x & 0x3f) * 2;
    }
    else if (depth == TEX_16BIT) {
        info->dti_u = info->dti_x & 0x3f;
    }
    else {
        info->dti_u = (uchar)(info->dti_x * 4);
    }
}

/* 0x440830
   Forgets the level tile DrawTexInfo table */
void RM_ClearTexInfoTable(void)
{
    if (pTileTexInfo != NULL) {
        pTileTexInfo = NULL;
    }
}
