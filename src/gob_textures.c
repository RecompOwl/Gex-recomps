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
        imgX += GEX_POS_WHOLE(img->gximg_offset);
        imgX = (obj->gdo_flags & 0x80000000) != 0 ? x - imgX : x + imgX;
        imgY = image->cdu_image.cdi_yOffset;
        if ((img->gximg_flags & 0x40000000) != 0) {
            imgY = height - imgY;
        }
        imgY += GEX_POS(img->gximg_offset);
        imgY = (obj->gdo_flags & 0x40000000) != 0 ? y - imgY : y + imgY;
        /* Skip pictures outside the 320 x 240 screen. A flipped one extends to the left / upwards */
        flipFlags = obj->gdo_flags ^ img->gximg_flags;
        left = (flipFlags & 0x80000000) != 0 ? imgX - width : imgX;
        top = (flipFlags & 0x40000000) != 0 ? imgY - height : imgY;
        if (left + width >= 0 && left < GEX_POS(SCREEN_WIDTH) && top + height >= 0 && top < GEX_POS(SCREEN_HEIGHT)) {
            DRAW_AddImageCels(image, (short)GEX_POS_PIXEL(imgX), (short)GEX_POS_PIXEL(imgY), img->gximg_plut,
                              img->gximg_pixc, flipFlags, i16ParInterpDx, i16ParInterpDy);
        }
    }
}

/* 0x440E70
   Uploads the object textures (level part 3) to VRAM and frees the part. Two lists of sets, each ended by 0 */
void GOB_LoadTextures(void **blockList, uint rootPtr)
{
    TexCell ***sets;
    TexCell *cell;
    RectT rect;
    int nCells;
    int nUploaded;
    int nEnds;
    int set;
    int i;

    nCells = 0;
    DEBUG_Printf("Loaded Object Texture data... Transferring...\n");
    /* Turn all block pointers into addresses; the sets end after two zeros */
    sets = BLOC_ResolvePtr(blockList, rootPtr);
    nEnds = 0;
    for (set = 0; nEnds < 2; set++) {
        if (sets[set] == NULL) {
            nEnds++;
            continue;
        }
        sets[set] = BLOC_ResolvePtr(blockList, (uint)sets[set]);
        for (i = 0; sets[set][i] != NULL; i++) {
            sets[set][i] = BLOC_ResolvePtr(blockList, (uint)sets[set][i]);
            if (sets[set][i]->txc_width != 0) {
                nCells++;
            }
        }
    }
    /* The only place that sets the table: without part 3 in the level file it stays null */
    pObjTexInfo = aObjTexInfo;
    /* Upload each cell and store its place; empty cells (width 0) get no entry */
    nUploaded = 0;
    nEnds = 0;
    for (set = 0; nEnds < 2; set++) {
        if (sets[set] == NULL) {
            nEnds++;
            continue;
        }
        for (i = 0; (cell = sets[set][i]) != NULL; i++) {
            if (cell->txc_width != 0) {
                rect.width = cell->txc_width;
                rect.height = cell->txc_height;
                DRAW_AllocStaticVram(&rect);
                DEBUG_Printf("Transferring object cell %x (%d) to %d,%d\n", cell, nUploaded, rect.x, rect.y);
                DEBUG_Printf("\tw = %d, h = %d\n", (ushort)cell->txc_width, (ushort)cell->txc_height);
                GFX_CopyBlockToVram(&rect, cell->txc_pixels);
                aObjTexInfo[nUploaded].dti_x = rect.x;
                aObjTexInfo[nUploaded].dti_y = rect.y;
                nUploaded++;
            }
        }
    }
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

    if (image->cdu_image.cdi_cacheSlot >= 0 || (image->cdu_image.cdi_flags & IMG_STATIC_TEXTURE) == 0) {
        return;
    }
    DEBUG_Printf("GOB_ExtraResolve on %x\n", image);
    /* The slot number is now an index into pObjTexInfo */
    image->cdu_image.cdi_cacheSlot = (short)nObjTexInfo;
    depth = image->cdu_image.cdi_flags & IMG_DEPTH_MASK;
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
        if (depth == TEX_8BIT) {
            info->dti_u = (info->dti_x & 0x3f) * 2;
        }
        else if (depth == TEX_16BIT) {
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
