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
    frame = GOB_GetAnimFrame(obj->gdo_objectLoadData, obj->gdo_currentFrameGroup, obj->gdo_currentFrameNdx);
    if (frame == NULL) {
        frame = GOB_GetAnimFrame(obj->gdo_objectLoadData, obj->gdo_currentFrameGroup, 0);
        obj->gdo_currentFrameNdx = 0;
    }
    for (i = 0; (img = frame->gxfrm_images[i]) != NULL; i++) {
        if (img->gximg_image->cdu_nParts == 0) {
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

/* Uploads a set of texture cells to VRAM and stores the place of each one. A cell: width in VRAM pixels, height, pixels.
   Returns the number of entries in the table */
int DRAW_LoadTexCells(LevelPart *part, uint setPos, DrawTexInfo *table, int nMax, int nCells)
{
    RectT rect;
    uint pos;
    int i;

    for (i = 0; (pos = PART_Follow(part, setPos + i * 4)) != 0; i++) {
        rect.width = PART_GetU16(part, pos);
        rect.height = PART_GetU16(part, pos + 2);
        /* Empty cells get no entry */
        if (rect.width == 0) {
            continue;
        }
        if (nCells >= nMax) {
            ERR_Fatal("Too many textures");
        }
        DRAW_AllocStaticVram(&rect);
        GFX_CopyBlockToVram(&rect, PART_GetBytes(part, pos + 4, rect.width * rect.height * sizeof(ushort)));
        table[nCells].dti_x = rect.x;
        table[nCells].dti_y = rect.y;
        nCells++;
    }
    return nCells;
}

/* 0x440E70
   Uploads the object textures (level part 3) to VRAM and frees the part. Two lists of sets, each ended by 0 */
void GOB_LoadTextures(LevelPart *part)
{
    uint setPos;
    int nCells;
    int nEnds;
    int set;

    DEBUG_Printf("Loaded Object Texture data... Transferring...\n");
    /* The only place that sets the table: without part 3 in the level file it stays null */
    pObjTexInfo = aObjTexInfo;
    nCells = 0;
    nEnds = 0;
    for (set = 0; nEnds < 2; set++) {
        setPos = PART_Follow(part, part->lpt_root + set * 4);
        if (setPos == 0) {
            nEnds++;
            continue;
        }
        nCells = DRAW_LoadTexCells(part, setPos, aObjTexInfo, COUNT_OF(aObjTexInfo), nCells);
    }
    DEBUG_Printf("All texture data transferred. %d object cells.\n", nCells);
    PART_Free(part);
    nObjTexInfo = 0;
}

/* 0x441010
   Gives an object image with IMG_STATIC_TEXTURE its place in VRAM, one entry per image part. false = the level file does
   not have its texture. The original crashes then (levels 23, 24, 26, 38, 40 and 45 have no part 3)
   [OFFICIAL_STRING] function prints its own name in the PC build */
bool GOB_ExtraResolve(CD_UIMAGE *image)
{
    int i;
    DrawTexInfo *info;
    int depth;

    if (image->cdu_image.cdi_cacheSlot >= 0 || (image->cdu_image.cdi_flags & IMG_STATIC_TEXTURE) == 0) {
        return true;
    }
    if (pObjTexInfo == NULL || nObjTexInfo + image->cdu_nParts > COUNT_OF(aObjTexInfo)) {
        return false;
    }
    /* The slot number is now an index into pObjTexInfo */
    image->cdu_image.cdi_cacheSlot = (short)nObjTexInfo;
    depth = image->cdu_image.cdi_flags & IMG_DEPTH_MASK;
    for (i = 0; i < image->cdu_nParts; i++) {
        info = &pObjTexInfo[nObjTexInfo];
        info->dti_tpage = TPAGE(info->dti_x, info->dti_y, depth);
        info->dti_v = (uchar)info->dti_y;
        info->dti_u = DRAW_TexelColumn(info->dti_x, depth);
        nObjTexInfo++;
    }
    return true;
}

/* 0x441110
   Forgets the object DrawTexInfo table */
void GOB_ClearTexInfoTable(void)
{
    if (pObjTexInfo != NULL) {
        pObjTexInfo = NULL;
    }
}
