#include "gex.h"

/* 0x43FB40
   Draws the visible 3x2 window of map screens (rmp_screens) per frame */
void RM_DrawTiles(RM_Map *map, M1Tile *tiles, int camX, int camY)
{
    int marginY;
    uint sign;
    int x;
    int y;
    RM_Screen **cell;
    uint cols;
    int rows;
    int marginX;

    sign = (int)i16CamHalfDX >> 0x1f;
    marginX = (((int)i16CamHalfDX ^ sign) - sign) * 0x20000;
    sign = (int)i16CamHalfDY >> 0x1f;
    marginY = (((int)i16CamHalfDY ^ sign) - sign) * 0x20000;
    if (camY < marginY) {
        marginY = camY;
    }
    if (camX < marginX) {
        marginX = camX;
    }
    pTileLoTailA = &u32TileLoListA;
    pTileHiTailA = &u32TileHiListA;
    u32TileLoListA = 0xffffff;
    u32TileHiListA = 0xffffff;
    pTileLoTailB = &u32TileLoListB;
    pTileHiTailB = &u32TileHiListB;
    u32TileLoListB = 0xffffff;
    u32TileHiListB = 0xffffff;
    /* (v & 0xff3fffff) >> 0x16 = screen number (v >> 24) * 4 = byte offset into rmp_screens */
    cell = (RM_Screen **) ((int)map->rmp_screens + ((int)(camY - marginY & 0xff3fffffU) >> 0x16) * map->rmp_screensAcross + ((int)(camX - marginX & 0xff3fffffU) >> 0x16));
    cols = (uint)(map->rmp_screensDown - (camY >> 0x18) != 1);
    rows = cols + 1;
    cols = map->rmp_screensAcross - (camX - marginX >> 0x18);
    if (3 < (int)cols) {
        cols = 3;
    }
    camX = -(camX & 0xff0000U);
    y = -(camY & 0xff0000U);
    if (0 < marginX + camX) {
        camX = camX + -0x1000000;
    }
    if (0 < marginY + y) {
        y = y + -0x1000000;
    }
    marginY = map->rmp_screensAcross;
    do {
        x = camX;
        sign = cols;
        do {
            if (*cell != NULL) {
                RM_DrawScreen((ushort *)*cell,tiles,x,y);
            }
            cell++;
            x += 0x1000000;
            sign--;
        } while (sign != 0);
        y += 0x1000000;
        rows--;
        cell += (marginY - cols);
    } while (rows != 0);
}

/* 0x43FCE0
   Draws one 256x256 map screen (8x8 blocks of 32 px, two tile layers per block) culled to the 320x240 view;
   high-priority tiles (0x2000) go to the hi lists, flipped tiles (0x4000/0x8000) become POLY_FT4 */
void RM_DrawScreen(ushort *screen, M1Tile *tiles, int x, int y)
{
    int shakeX;
    int marginX;
    int shakeY;
    int marginY;
    uint sign;
    int skip;
    ushort width;
    ushort tileRef;
    SPRT *sprt;
    uint *src;
    DR_MODE *mode;
    POLY_FT4 *poly;
    uint *src2;
    SPRT *dstWord;
    uint *dst2;
    ushort tpageState [4];
    DrawTexInfo *texInfo;
    ushort *cell;
    SPRT *sprtB;
    uint **ppTailA;
    uint **ppTailB;
    int cellX;
    int cols;
    int rows;
    M1Tile *tile;
    uint h;
    ushort *pLastTPage;
    uint rgb;
    void **blockList;
    int col;
    int rowSkip;
    POLY_FT4 *polyB;
    ushort clut;
    CD_UIMAGE *image;
    DR_MODE *modeB;
    short sx;
    short sy;
    DrawTexInfo *tex;
    uchar texV;
    byte w;

    blockList = pDrawBlockList;
    sign = (int)i16CamHalfDX >> 0x1f;
    shakeX = ((int)i16CamHalfDX ^ sign) - sign;
    marginX = shakeX * 0x20000;
    sign = (int)i16CamHalfDY >> 0x1f;
    shakeY = ((int)i16CamHalfDY ^ sign) - sign;
    marginY = shakeY * 0x20000;
    rgb = (uint)CONCAT21(CONCAT11(u8FadeB,u8FadeG),u8FadeR);
    /* Screen visible? 320x240 view, hard-coded */
    tpageState[0] = 0xffff;
    tpageState[1] = 0xffff;
    if ((x < marginX + 0x1400000) && (y < marginY + 0xf00000)) {
        /* Behind an 8 byte header: 8 x 8 block numbers */
        cell = screen + 4;
        cols = 8;
        rows = 8;
        if (x < shakeX * -0x20000) {
            skip = marginX + x + 0x1f0000 >> 0x15;
            cell = cell + -skip;
            cols = skip + 8;
            x = x + skip * -0x200000;
        }
        if (marginX + 0x400000 <= x) {
            cols -= (x + shakeX * -0x20000 + -0x400000 >> 0x15);
        }
        if (y < shakeY * -0x20000) {
            shakeX = y + marginY + 0x1f0000 >> 0x15;
            cell = cell + shakeX * -8;
            rows = shakeX + 8;
            y = y + shakeX * -0x200000;
        }
        if (marginY + -0x100000 <= y) {
            rows -= (y + shakeY * -0x20000 + 0x100000 >> 0x15);
        }
        rowSkip = 8 - cols;
        do {
            col = cols;
            cellX = x;
            do {
                tileRef = *cell;
                if (tileRef != 0) {
                    /* tpageState[2] = tile layers left of this block */
                    tpageState[2] = 2;
                    /* Block = blockList[number >> 5] + (number & 0x1f); its first word = tile of layer 1 */
                    tileRef = *(ushort *) (*(int *)((tileRef >> 3 & 0xfffc) + (int)blockList) + (tileRef & 0x1f) * 0x10);
                    do {
                        tile = tiles + (tileRef & 0xfff);
                        image = tile->mt_image;
                        if (((image != NULL) && (image->cdu_parts[0].cdp_dataOffset != 0)) && (-1 < (image->cdu_image).cdi_xOffset)) {
                            w = image->cdu_parts[0].cdp_width;
                            h = (uint)image->cdu_parts[0].cdp_height;
                            texInfo = pTileTexInfo + (image->cdu_image).cdi_cacheSlot;
                            if ((tileRef & 0x2000) == 0) {
                                ppTailA = &pTileLoTailA;
                                ppTailB = &pTileLoTailB;
                                pLastTPage = tpageState + 1;
                            }
                            else {
                                ppTailA = &pTileHiTailA;
                                ppTailB = &pTileHiTailB;
                                pLastTPage = tpageState;
                            }
                            if (((image->cdu_image).cdi_flags & 3) != 2) {
                                /* tpageState[3] = palette of the tile; [0], [1] = last texture page of the high
                                   and the low list */
                                tpageState[3] = DRAW_CacheClut(tile->mt_plut);
                            }
                            tex = texInfo;
                            clut = tpageState[3];
                            sy = (short)((uint)y >> 0x10);
                            sx = (short)((uint)cellX >> 0x10);
                            if ((tileRef & 0xc000) == 0) {
                                if (pPrimBufEnd < pPrimBufCursor + 10) {
                                    sprt = (SPRT *)pPrimBufStart;
                                    pPrimBufCursor = pPrimBufStart + 10;
                                }
                                else {
                                    sprt = (SPRT *)pPrimBufCursor;
                                    pPrimBufCursor += 10;
                                }
                                sprtB = sprt + 1;
                                sign = (-(uint)((tile->mt_pixc & 0x8080) == 0) & 0xfe000000) + 0x66000000 | rgb;
                                sprt->r0 = (char)sign;
                                sprt->g0 = (char)(sign >> 8);
                                sprt->b0 = (char)(sign >> 0x10);
                                sprt->code = (char)(sign >> 0x18);
                                sprt->x0 = sx + image->cdu_parts[0].cdp_x;
                                sprt->y0 = sy + image->cdu_parts[0].cdp_y;
                                sprt->w = (ushort)w;
                                sprt->h = (short)h;
                                texV = texInfo->dti_v;
                                sprt->u0 = texInfo->dti_u;
                                sprt->v0 = texV;
                                sprt->clut = tpageState[3];
                                shakeX = 5;
                                src = &sprt->tag;
                                dstWord = sprtB;
                                for (; shakeX != 0; shakeX--) {
                                    dstWord->tag = *src;
                                    src++;
                                    dstWord = (SPRT *)&dstWord->r0;
                                }
                                sprt[1].x0 = sprt[1].x0 + i16CamHalfDX;
                                sprt[1].y0 = sprt[1].y0 + i16CamHalfDY;
                                if (*pLastTPage == texInfo->dti_tpage) {
                                    **ppTailA = (uint)sprt;
                                    *ppTailA = &sprt->tag;
                                    **ppTailB = (uint)sprtB;
                                    *ppTailB = &sprtB->tag;
                                }
                                else {
                                    if (pPrimBufEnd < pPrimBufCursor + 6) {
                                        mode = (DR_MODE *)pPrimBufStart;
                                        pPrimBufCursor = pPrimBufStart + 6;
                                    }
                                    else {
                                        mode = (DR_MODE *)pPrimBufCursor;
                                        pPrimBufCursor += 6;
                                    }
                                    *pLastTPage = texInfo->dti_tpage;
                                    SetDrawMode(mode,0,1,(uint)tex->dti_tpage);
                                    mode->tag = (uint)sprt;
                                    **ppTailA = (uint)mode;
                                    modeB = mode + 1;
                                    *ppTailA = &sprt->tag;
                                    modeB->tag = mode->tag;
                                    mode[1].code[0] = mode->code[0];
                                    mode[1].code[1] = mode->code[1];
                                    modeB->tag = (uint)sprtB;
                                    **ppTailB = (uint)modeB;
                                    *ppTailB = &sprtB->tag;
                                }
                            }
                            else {
                                if (pPrimBufEnd < pPrimBufCursor + 0x14) {
                                    poly = (POLY_FT4 *)pPrimBufStart;
                                    pPrimBufCursor = pPrimBufStart + 0x14;
                                }
                                else {
                                    poly = (POLY_FT4 *)pPrimBufCursor;
                                    pPrimBufCursor += 0x14;
                                }
                                sign = (-(uint)((tile->mt_pixc & 0x8080) == 0) & 0xfe000000) + 0x2e000000 | rgb;
                                poly->r0 = (char)sign;
                                poly->g0 = (char)(sign >> 8);
                                poly->b0 = (char)(sign >> 0x10);
                                poly->code = (char)(sign >> 0x18);
                                if ((tileRef & 0x4000) == 0) {
                                    poly->x0 = image->cdu_parts[0].cdp_x + sx;
                                    poly->y0 = (sy - image->cdu_parts[0].cdp_y) + 0x20;
                                    poly->x1 = image->cdu_parts[0].cdp_x + sx + (ushort)w;
                                    poly->y1 = (sy - image->cdu_parts[0].cdp_y) + 0x20;
                                    poly->x2 = image->cdu_parts[0].cdp_x + sx;
                                    poly->y2 = ((sy - image->cdu_parts[0].cdp_y) - (short)h) + 0x20;
                                    poly->x3 = image->cdu_parts[0].cdp_x + sx + (ushort)w;
LAB_004402b3:
                                    poly->y3 = ((sy - image->cdu_parts[0].cdp_y) - (short)h) + 0x20;
                                }
                                else {
                                    width = (ushort)w;
                                    if ((tileRef & 0x8000) != 0) {
                                        poly->x0 = (sx - image->cdu_parts[0].cdp_x) + 0x20;
                                        poly->y0 = (sy - image->cdu_parts[0].cdp_y) + 0x20;
                                        poly->x1 = ((sx - image->cdu_parts[0].cdp_x) - width) + 0x20;
                                        poly->y1 = (sy - image->cdu_parts[0].cdp_y) + 0x20;
                                        poly->x2 = (sx - image->cdu_parts[0].cdp_x) + 0x20;
                                        poly->y2 = ((sy - image->cdu_parts[0].cdp_y) - (short)h) + 0x20;
                                        poly->x3 = ((sx - image->cdu_parts[0].cdp_x) - width) + 0x20;
                                        goto LAB_004402b3;
                                    }
                                    poly->x0 = (sx - image->cdu_parts[0].cdp_x) + 0x20;
                                    poly->y0 = image->cdu_parts[0].cdp_y + sy;
                                    poly->x1 = ((sx - image->cdu_parts[0].cdp_x) - width) + 0x20;
                                    poly->y1 = image->cdu_parts[0].cdp_y + sy;
                                    poly->x2 = (sx - image->cdu_parts[0].cdp_x) + 0x20;
                                    poly->y2 = image->cdu_parts[0].cdp_y + sy + (short)h;
                                    poly->x3 = ((sx - image->cdu_parts[0].cdp_x) - width) + 0x20;
                                    poly->y3 = image->cdu_parts[0].cdp_y + sy + (short)h;
                                }
                                tileRef = texInfo->dti_tpage;
                                poly->tpage = tileRef;
                                *pLastTPage = tileRef;
                                poly->clut = clut;
                                poly->u0 = texInfo->dti_u;
                                poly->v0 = texInfo->dti_v;
                                poly->u1 = texInfo->dti_u + w + 0xff;
                                poly->v1 = texInfo->dti_v;
                                poly->u2 = texInfo->dti_u;
                                poly->v2 = texInfo->dti_v + (char)h + 0xff;
                                poly->u3 = texInfo->dti_u + w + 0xff;
                                poly->v3 = texInfo->dti_v + (char)h + 0xff;
                                **ppTailA = (uint)poly;
                                polyB = poly + 1;
                                *ppTailA = &poly->tag;
                                shakeX = 10;
                                src2 = &poly->tag;
                                dst2 = &polyB->tag;
                                for (; shakeX != 0; shakeX--) {
                                    *dst2 = *src2;
                                    src2++;
                                    dst2++;
                                }
                                if (i16CamHalfDX != 0) {
                                    poly[1].x0 = poly[1].x0 + i16CamHalfDX;
                                    poly[1].x1 = poly[1].x1 + i16CamHalfDX;
                                    poly[1].x2 = poly[1].x2 + i16CamHalfDX;
                                    poly[1].x3 = poly[1].x3 + i16CamHalfDX;
                                }
                                if (i16CamHalfDY != 0) {
                                    poly[1].y0 = poly[1].y0 + i16CamHalfDY;
                                    poly[1].y1 = poly[1].y1 + i16CamHalfDY;
                                    poly[1].y2 = poly[1].y2 + i16CamHalfDY;
                                    poly[1].y3 = poly[1].y3 + i16CamHalfDY;
                                }
                                **ppTailB = (uint)polyB;
                                *ppTailB = &polyB->tag;
                            }
                        }
                        tpageState[2] = tpageState[2] + -1;
                        tileRef = *(ushort *) (*(int *)((*cell >> 3 & 0xfffc) + (int)blockList) + 8 + (*cell & 0x1f) * 0x10 );
                    } while (tpageState[2] != 0);
                }
                cellX += 0x200000;
                cell++;
                col--;
            } while (col != 0);
            y += 0x200000;
            cell += rowSkip;
            rows--;
        } while (rows != 0);
    }
}

/* 0x440430
   M1Block of map cell (x,y), no bounds check; empty cells return blocks[0] */
M1Block *RM_GetBlockAt(RM_Map *map, M1Block **blocks, int x, int y)
{
    ushort cell;
    RM_Screen *pScreen;

    /* Screens of 256 x 256 pixels, 8 x 8 blocks each */
    pScreen = *(RM_Screen **) ((int)map->rmp_screens + ((int)(y & 0xff3fffffU) >> 0x16) * map->rmp_screensAcross + ((int)(x & 0xff3fffffU) >> 0x16));
    if (pScreen == NULL) {
        return *blocks;
    }
    /* Cell: bits 5-15 block list, bits 0-4 entry */
    cell = *(ushort *) ((int)pScreen->rms_Rows[0].rmr_plots + ((x & 0xe00000U) >> 0x14) + ((y & 0xe00000U) >> 0x11));
    return (M1Block *)(*(int *)((cell >> 3 & 0xfffc) + (int)blocks) + (cell & 0x1f) * 0x10);
}

/* 0x4404B0
   Map cell pointer at (x, y) in 16.16 world units, 0 when the screen is empty */
ushort *RM_GetCellAt(RM_Map *map, uint x, uint y)
{
    RM_Screen *pScreen;

    pScreen = *(RM_Screen **) ((int)map->rmp_screens + ((int)(y & 0xff3fffff) >> 0x16) * map->rmp_screensAcross + ((int)(x & 0xff3fffff) >> 0x16));
    if (pScreen == NULL) {
        return NULL;
    }
    return (ushort *) ((int)pScreen->rms_Rows[0].rmr_plots + ((x & 0xe00000) >> 0x14) + ((y & 0xe00000) >> 0x11)) ;
}

/* 0x440510
   Hangs the tiles behind the objects into the cel lists
   [OFFICIAL_ALPHA] name verified against alpha 0x11120 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11120
   3DO retail (LaunchMe) address: 0x14C34 */
void RM_LinkLoPriCels(void)
{
    uint listB;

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
    uint listB;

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
    uint *ppCell;
    void *ptr;
    DrawTexInfo *texInfo;
    DrawTexInfo *nextInfo;
    uint *ppSet;
    TexCell **pCells;
    uint *ppFirstSet;
    int nCells;
    RectT rect;
    TexCell *cell;
    uint *pNext;
    uint value;

    nCells = 0;
    DEBUG_Printf("Loaded Tile Texture data... Transferring...\n");
    /* Resolve all pointers */
    ppFirstSet = BLOC_ResolvePtr(blockList,rootPtr);
    value = *ppFirstSet;
    ppSet = ppFirstSet;
    while (value != 0) {
        DEBUG_Printf("Resolving tl %x to",*ppSet);
        ppCell = BLOC_ResolvePtr(blockList,*ppSet);
        *ppSet = (uint)ppCell;
        DEBUG_Printf(szFmtResolvedTo,ppCell);
        value = *ppCell;
        while (value != 0) {
            DEBUG_Printf("Resolving tile image %x to",*ppCell);
            ptr = BLOC_ResolvePtr(blockList,*ppCell);
            *ppCell = (uint)ptr;
            DEBUG_Printf(szFmtResolvedTo,ptr);
            if (*(short *)*ppCell != 0) {
                nCells++;
            }
            pNext = ppCell + 1;
            ppCell++;
            value = *pNext;
        }
        ppCell = ppSet + 1;
        ppSet++;
        value = *ppCell;
    }
    /* Upload each cell and store its place; empty cells (width 0) get no entry */
    texInfo = aTileTexInfo;
    pTileTexInfo = aTileTexInfo;
    pCells = (TexCell **)*ppFirstSet;
    while (pCells != NULL) {
        ppFirstSet++;
        cell = *pCells;
        while (cell != NULL) {
            pCells++;
            nextInfo = texInfo;
            if (cell->txc_width != 0) {
                rect.width = cell->txc_width;
                rect.height = cell->txc_height;
                nextInfo = texInfo + 1;
                DRAW_AllocStaticVram(&rect);
                DEBUG_Printf("Transferring cell %x to %d,%d\n",cell,(int)rect.x,(int)rect.y);
                GFX_CopyBlockToVram(&rect,cell->txc_pixels);
                texInfo->dti_x = rect.x;
                texInfo->dti_y = rect.y;
            }
            texInfo = nextInfo;
            cell = *pCells;
        }
        pCells = (TexCell **)*ppFirstSet;
    }
    DEBUG_Printf("All texture data transferred. %d cells.\n",nCells);
    /* The pixels are in VRAM now */
    BLOC_FreeBlocks(blockList);
    DEBUG_Printf("After RM_LoadTextures, freeblocks = %ld\n",nFreeBlocks);
    nTileTexInfo = 0;
}

/* 0x440750
   Gives a tile image its place in VRAM. Images take the entries in the order they are resolved
   [OFFICIAL_STRING] function prints its own name in the PC build */
void RM_ExtraResolve(CD_UIMAGE *image)
{
    ushort depth;
    byte u;
    int index;
    DrawTexInfo *info;
    short slotNo;

    slotNo = (image->cdu_image).cdi_cacheSlot;
    if ((-1 < slotNo) || (image->cdu_parts[0].cdp_dataOffset == 0)) {
        DEBUG_Printf("Tile already loaded at position %d, with cache_slot %d\n",nTileTexInfo,(int)slotNo);
        return;
    }
    DEBUG_Printf("RM_ExtraResolve on %x, (tile %d)\n",image,nTileTexInfo);
    index = nTileTexInfo;
    info = pTileTexInfo;
    /* The slot number is now an index into pTileTexInfo */
    (image->cdu_image).cdi_cacheSlot = (short)nTileTexInfo;
    info += index;
    nTileTexInfo++;
    depth = (image->cdu_image).cdi_flags & 3;
    info->dti_tpage = (short)((info->dti_x & 0x3c0U) >> 2 | info->dti_y & 0x100U) >> 4 | depth << 7;
    info->dti_v = (uchar)info->dti_y;
    u = (byte)info->dti_x;
    if (depth == 1) {
        info->dti_u = (u & 0x3f) * '\x02';
        return;
    }
    if (depth == 2) {
        info->dti_u = u & 0x3f;
        return;
    }
    info->dti_u = u << 2;
}

/* 0x440830
   Forgets the level tile DrawTexInfo table */
void RM_ClearTexInfoTable(void)
{
    if (pTileTexInfo != NULL) {
        pTileTexInfo = NULL;
    }
}
