#include "gex.h"

/* 0x440CB0
   Draws the current frame of one parallax object at (x, y) (screen 16.16) if it is on the screen */
void PAR_DrawParaObject(ParaObject *obj, int x, int y)
{
    GXObFrame *frame;
    GXObImage *img;
    CD_IMAGE *info;
    E_OB flip;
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
    for (i = 0; (img = frame->gxfrm_images[i]) != NULL; i++) {
        if (img->gximg_image->cdu_parts[0].cdp_dataOffset == 0) {
            continue;
        }
        info = &img->gximg_image->cdu_image;
        flip = GOB_GetImagePos(obj->gdo_flags, img, GEX_POS_WHOLE(x), GEX_POS_WHOLE(y), &imgX, &imgY);
        left = (flip & OB_FLIPX) == 0 ? imgX : imgX - info->cdi_width;
        top = (flip & OB_FLIPY) == 0 ? imgY : imgY - info->cdi_height;
        if (left + info->cdi_width >= 0 && left < GEX_POS(SCREEN_WIDTH) && top + info->cdi_height >= 0 &&
            top < GEX_POS(SCREEN_HEIGHT)) {
            DRAW_AddImageCels(img->gximg_image, (short)GEX_POS_PIXEL(imgX), (short)GEX_POS_PIXEL(imgY), img->gximg_plut,
                              img->gximg_pixc, flip, i16ParInterpDx, i16ParInterpDy);
        }
    }
}

/* 0x440E70
   Uploads the object textures (level part 3) to VRAM and frees the part. Two lists of sets, each ended by 0 */
void GOB_LoadTextures(void *PTR32 *blockList, uint rootPtr)
{
    TexCell *PTR32 *PTR32 *sets;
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
   Gives an object image with IMG_STATIC_TEXTURE its place in VRAM, one entry per image part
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
        info->dti_tpage = TPAGE(info->dti_x, info->dti_y, depth);
        info->dti_v = (uchar)info->dti_y;
        info->dti_u = DRAW_TexelColumn(info->dti_x, depth);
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
