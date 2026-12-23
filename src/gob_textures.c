#include "gex.h"

/* 0x440CB0
   Draws the current frame of one parallax object at (x, y) (screen 16.16), culled to 320x240.
   Widescreen: hard-coded 320x240 screen. */
void PAR_DrawParaObject(ParaObject *obj, int x, int y)
{
    CD_UIMAGE *image;
    uint flipFlags;
    GXObFrame *frame;
    int val;
    int sx;
    GXObImage **ppImage;
    GXObImage *img;
    GXObFrame **frames;
    int edge;
    int h;
    uint imgFlags;
    uint imgOffset;
    uint objFlags;

    if (((obj->gdo_currentFrameNdx | obj->gdo_currentFrameGroup) & 0x80000000) == 0) {
        frames = obj->gdo_objectLoadData->gxlob_anims[obj->gdo_currentFrameGroup];
        frame = frames[obj->gdo_currentFrameNdx];
        if (frame == NULL) {
            frame = *frames;
            obj->gdo_currentFrameNdx = 0;
        }
        ppImage = frame->gxfrm_images;
        while ((img = *ppImage) != NULL) {
            ppImage++;
            image = img->gximg_image;
            imgFlags = img->gximg_flags;
            val = image->cdu_image.cdi_width;
            objFlags = obj->gdo_flags;
            h = image->cdu_image.cdi_height;
            if (image->cdu_parts[0].cdp_dataOffset != 0) {
                imgOffset = img->gximg_offset;
                if ((imgFlags & 0x80000000) == 0) {
                    sx = image->cdu_image.cdi_xOffset;
                }
                else {
                    sx = val - image->cdu_image.cdi_xOffset;
                }
                if ((objFlags & 0x80000000) == 0) {
                    sx = sx + (imgOffset & 0xffff0000) + (x & 0xffff0000U);
                }
                else {
                    sx = (x & 0xffff0000U) - sx - (imgOffset & 0xffff0000);
                }
                flipFlags = objFlags ^ imgFlags;
                if ((flipFlags & 0x80000000) == 0) {
                    edge = sx;
                    if (val + sx >= 0) {
                        goto joined_r0x00440dc4;
                    }
                }
                else if (sx >= 0) {
                    edge = sx - val;
                joined_r0x00440dc4:
                    /* Skip pictures outside the 320 x 240 screen */
                    if (edge < 0x1400000) {
                        if ((imgFlags & 0x40000000) == 0) {
                            val = image->cdu_image.cdi_yOffset;
                        }
                        else {
                            val = h - image->cdu_image.cdi_yOffset;
                        }
                        if ((objFlags & 0x40000000) == 0) {
                            val = val + imgOffset * 0x10000 + (y & 0xffff0000U);
                        }
                        else {
                            val = (y & 0xffff0000U) - val + imgOffset * -0x10000;
                        }
                        if ((flipFlags & 0x40000000) == 0) {
                            edge = val;
                            if (h + val >= 0) {
                                if (edge < 0xf00000) {
                                    DRAW_AddImageCels(image, (short)((uint)sx >> 16), (short)((uint)val >> 16),
                                                      img->gximg_plut, img->gximg_pixc, flipFlags, i16ParInterpDx,
                                                      i16ParInterpDy);
                                }
                            }
                        }
                        else if (val >= 0) {
                            if (val - h < 0xf00000) {
                                DRAW_AddImageCels(image, (short)((uint)sx >> 16), (short)((uint)val >> 16),
                                                  img->gximg_plut, img->gximg_pixc, flipFlags, i16ParInterpDx,
                                                  i16ParInterpDy);
                            }
                        }
                    }
                }
            }
        }
    }
}

/* 0x440E70
   Uploads the object textures (level part 3) to VRAM and frees the part. Two lists of sets, each ended by 0 */
void GOB_LoadTextures(void **blockList, uint rootPtr)
{
    uint *ppCell;
    short *ptr;
    uint *ppSet;
    TexCell **pCells;
    int nEnds;
    DrawTexInfo *texInfo;
    DrawTexInfo *nextInfo;
    uint *ppFirstSet;
    int nEnds2;
    int nCells;
    RectT rect;
    TexCell *cell;

    nEnds = 0;
    nCells = 0;
    DEBUG_Printf("Loaded Object Texture data... Transferring...\n");
    /* Resolve all pointers; the sets end after two zeros */
    ppFirstSet = BLOC_ResolvePtr(blockList, rootPtr);
    ppSet = ppFirstSet;
    do {
        if (*ppSet == 0) {
            nEnds++;
        }
        else {
            ppCell = BLOC_ResolvePtr(blockList, *ppSet);
            *ppSet = (uint)ppCell;
            for (; *ppCell != 0; ppCell++) {
                ptr = BLOC_ResolvePtr(blockList, *ppCell);
                *ppCell = (uint)ptr;
                if (*ptr != 0) {
                    nCells++;
                }
            }
        }
        ppSet++;
    } while (nEnds < 2);
    texInfo = aObjTexInfo;
    /* The only place that sets the table: without part 3 in the level file it stays null */
    pObjTexInfo = aObjTexInfo;
    /* Upload each cell and store its place; empty cells (width 0) get no entry */
    nEnds2 = 0;
    do {
        pCells = (TexCell **)*ppFirstSet;
        if (pCells == NULL) {
            nEnds2++;
        }
        else {
            while ((cell = *pCells) != NULL) {
                pCells++;
                nextInfo = texInfo;
                if (cell->txc_width != 0) {
                    rect.width = cell->txc_width;
                    rect.height = cell->txc_height;
                    DRAW_AllocStaticVram(&rect);
                    nextInfo = texInfo + 1;
                    DEBUG_Printf("Transferring object cell %x (%d) to %d,%d\n", cell,
                                 ((int)texInfo - (int)pObjTexInfo) >> 3, (int)rect.x, (int)rect.y);
                    DEBUG_Printf("\tw = %d, h = %d\n", (uint)(ushort)cell->txc_width, (uint)(ushort)cell->txc_height);
                    GFX_CopyBlockToVram(&rect, cell->txc_pixels);
                    texInfo->dti_x = rect.x;
                    texInfo->dti_y = rect.y;
                }
                texInfo = nextInfo;
            }
        }
        ppFirstSet++;
    } while (nEnds2 < 2);
    DEBUG_Printf("All texture data transferred. %d object cells.\n", nCells);
    BLOC_FreeBlocks(blockList);
    DEBUG_Printf("After GOB_LoadTextures, freeblocks = %ld\n", nFreeBlocks);
    nObjTexInfo = 0;
}

/* 0x441010
   Gives an object image with flag 0x40 its place in VRAM, one entry per image part
   [OFFICIAL_STRING] function prints its own name in the PC build */
void GOB_ExtraResolve(CD_UIMAGE *image)
{
    ushort depth;
    byte u;
    CD_IMAGEPART *part;
    uchar v;
    DrawTexInfo *info;
    ushort x;
    uint xy;
    ushort y;

    if (image->cdu_image.cdi_cacheSlot < 0 && (image->cdu_image.cdi_flags & 0x40) != 0) {
        DEBUG_Printf("GOB_ExtraResolve on %x\n", image);
        /* The slot number is now an index into pObjTexInfo */
        image->cdu_image.cdi_cacheSlot = (short)nObjTexInfo;
        part = image->cdu_parts;
        depth = image->cdu_image.cdi_flags & 3;
        for (; part->cdp_dataOffset != 0; part++) {
            DEBUG_Printf("Setting up ot %d prefix %x, header %x, offset %x\n", nObjTexInfo, image, part,
                         (int)(short)part->cdp_dataOffset);
            /* Crashes here for levels 23-26, 38, 40 and 45: no part 3, so no table */
            x = pObjTexInfo[nObjTexInfo].dti_x;
            info = pObjTexInfo + nObjTexInfo;
            y = info->dti_y;
            DEBUG_Printf("At position %d,%d\n", (uint)x, (uint)y);
            WORD_AT(xy, 0) = info->dti_x;
            WORD_AT(xy, 2) = info->dti_y;
            v = (uchar)y;
            info->dti_tpage = (((ushort)WORD_AT(xy, 2) >> 4) & 0x10) | ((ushort)(xy >> 6) & 0xf) | (depth << 7);
            info->dti_v = v;
            /* u in texels: 8-bit, 16-bit or 4-bit image */
            u = (byte)x;
            if (depth == 1) {
                u = (u & 0x3f) * 2;
            }
            else if (depth == 2) {
                u &= 0x3f;
            }
            else {
                u <<= 2;
            }
            info->dti_u = u;
            nObjTexInfo++;
        }
    }
}

/* 0x441110
   Forgets the object DrawTexInfo table */
void GOB_ClearTexInfoTable(void)
{
    if (pObjTexInfo != NULL) {
        pObjTexInfo = NULL;
    }
}
