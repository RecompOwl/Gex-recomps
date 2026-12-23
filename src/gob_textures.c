#include "gex.h"

/* 0x440CB0
   Draws the current frame of one parallax object at (x, y) (screen 16.16), culled to 320x240.
   Widescreen: hard-coded 320x240 screen. */
void PAR_DrawParaObject(ParaObject *obj, int x, int y)
{
    GXObFrame *frame;
    GXObImage *img;
    CD_UIMAGE *image;
    uint flipFlags;
    int width;
    int height;
    int imgX;
    int imgY;
    int left;
    int top;
    int i;

    if (obj->gdo_currentFrameNdx < 0 || obj->gdo_currentFrameGroup < 0) {
        return;
    }
    frame = obj->gdo_objectLoadData->gxlob_anims[obj->gdo_currentFrameGroup][obj->gdo_currentFrameNdx];
    if (frame == NULL) {
        frame = obj->gdo_objectLoadData->gxlob_anims[obj->gdo_currentFrameGroup][0];
        obj->gdo_currentFrameNdx = 0;
    }
    x &= 0xffff0000;
    y &= 0xffff0000;
    for (i = 0; (img = frame->gxfrm_images[i]) != NULL; i++) {
        image = img->gximg_image;
        if (image->cdu_parts[0].cdp_dataOffset == 0) {
            continue;
        }
        width = image->cdu_image.cdi_width;
        height = image->cdu_image.cdi_height;
        /* Place of the picture: gximg_offset = x << 16 | y. 0x80000000 = x flip, 0x40000000 = y flip */
        imgX = image->cdu_image.cdi_xOffset;
        if ((img->gximg_flags & 0x80000000) != 0) {
            imgX = width - imgX;
        }
        imgX += img->gximg_offset & 0xffff0000;
        imgX = (obj->gdo_flags & 0x80000000) != 0 ? x - imgX : x + imgX;
        imgY = image->cdu_image.cdi_yOffset;
        if ((img->gximg_flags & 0x40000000) != 0) {
            imgY = height - imgY;
        }
        imgY += img->gximg_offset << 16;
        imgY = (obj->gdo_flags & 0x40000000) != 0 ? y - imgY : y + imgY;
        /* Skip pictures outside the 320 x 240 screen. A flipped one extends to the left / upwards */
        flipFlags = obj->gdo_flags ^ img->gximg_flags;
        left = (flipFlags & 0x80000000) != 0 ? imgX - width : imgX;
        top = (flipFlags & 0x40000000) != 0 ? imgY - height : imgY;
        if (left + width >= 0 && left < 0x1400000 && top + height >= 0 && top < 0xf00000) {
            DRAW_AddImageCels(image, (short)(imgX >> 16), (short)(imgY >> 16), img->gximg_plut, img->gximg_pixc,
                              flipFlags, i16ParInterpDx, i16ParInterpDy);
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
    CD_IMAGEPART *part;
    DrawTexInfo *info;
    int depth;

    if (image->cdu_image.cdi_cacheSlot >= 0 || (image->cdu_image.cdi_flags & 0x40) == 0) {
        return;
    }
    DEBUG_Printf("GOB_ExtraResolve on %x\n", image);
    /* The slot number is now an index into pObjTexInfo */
    image->cdu_image.cdi_cacheSlot = (short)nObjTexInfo;
    depth = image->cdu_image.cdi_flags & 3;
    for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
        DEBUG_Printf("Setting up ot %d prefix %x, header %x, offset %x\n", nObjTexInfo, image, part,
                     (short)part->cdp_dataOffset);
        /* Crashes here for levels 23-26, 38, 40 and 45: no part 3, so no table */
        info = &pObjTexInfo[nObjTexInfo];
        DEBUG_Printf("At position %d,%d\n", (ushort)info->dti_x, (ushort)info->dti_y);
        /* Texture page: x / 64, y / 256, colour depth */
        info->dti_tpage = ((info->dti_x >> 6) & 0xf) | ((info->dti_y >> 4) & 0x10) | (depth << 7);
        info->dti_v = (uchar)info->dti_y;
        /* u in texels: 8-bit, 16-bit or 4-bit image */
        if (depth == 1) {
            info->dti_u = (info->dti_x & 0x3f) * 2;
        }
        else if (depth == 2) {
            info->dti_u = info->dti_x & 0x3f;
        }
        else {
            info->dti_u = (uchar)(info->dti_x * 4);
        }
        nObjTexInfo++;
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
