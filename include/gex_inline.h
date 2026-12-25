/* Small functions that the original compiler put inline wherever they are used: the exe has no separate copy of them */
#ifndef GEX_INLINE_H
#define GEX_INLINE_H

/* Sine of an angle (256 = 360 degrees) in 16.16, from the table of the first quarter */
static inline int UTL_Sin(int angle)
{
    angle &= 0xff;
    if (angle <= DEGREES(90)) {
        return aiSinQuarter[angle];
    }
    if (angle <= DEGREES(180)) {
        return aiSinQuarter[DEGREES(180) - angle];
    }
    if (angle <= DEGREES(270)) {
        return -aiSinQuarter[angle - DEGREES(180)];
    }
    return -aiSinQuarter[DEGREES(360) - angle];
}

static inline int UTL_Cos(int angle)
{
    return UTL_Sin(angle + DEGREES(90));
}

/* Text of a menu */
static inline MenuItem *MNU_FindItem(int id)
{
    return (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id);
}

/* 1 / iZoom */
static inline int ZOOM_GetInverse(void)
{
    return iZoom <= 16 ? FIXED_INVERSE_MAX : FIXED_INVERSE(iZoom);
}

/* Drawing order of the skulls at the start: skulls 0-3 in front of the wheel, 4 and 5 behind Morphina */
static inline void SKULL_PutInCircle(int i)
{
    if (i < 4) {
        if (apCyanSkulls[i] != NULL && pSkullWheel != NULL) {
            GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[i], pSkullWheel);
        }
    }
    else if (apCyanSkulls[i] != NULL && pMorphina != NULL) {
        GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[i], (GXObject *)pMorphina);
    }
}

/* Clears the picture that is shown next */
static inline void GFX_FillFrameBlack(void)
{
    int y;

    for (y = 0; y < SCREEN_HEIGHT; y++) {
        memset(FRAME_LINE(y), 0, SCREEN_WIDTH * sizeof(ushort));
    }
}

/* Next number of a random generator: shift register with feedback */
static inline uint UTL_NextRandom(uint seed)
{
    return (int)seed > 0 ? seed * 2 : (seed * 2) ^ 0x1d872b41;
}

/* Waiting on a wall: next picture every 4 ticks */
static inline void PlayerAnimateSideWait(GXPlayer *player)
{
    if (player->gob_currentFrameGroup != GXA_SIDE_WAIT) {
        player->gob_currentFrameGroup = GXA_SIDE_WAIT;
        player->gob_currentFrameIndex = 0;
        player->gob_work0 = 0;
    }
    player->gob_work0 += FIXED(0.25);
    if (player->gob_work0 > FIXED(1)) {
        player->gob_work0 -= FIXED(1);
        player->gob_currentFrameIndex++;
    }
}

/* Crawling on a wall: 8 pictures, a step can be heard at the end */
static inline void PlayerAnimateSideCrawl(GXPlayer *player)
{
    if (player->gob_currentFrameGroup != GXA_SIDE_CRAWL) {
        player->gob_currentFrameGroup = GXA_SIDE_CRAWL;
        player->gob_currentFrameIndex = 0;
        player->gob_work0 = 0;
    }
    player->gob_work0 += FIXED(1);
    if (player->gob_work0 > FIXED(1)) {
        player->gob_work0 -= FIXED(1);
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex < 0) {
            iPlayerSoundRequest = SFX_CRAWL_STEP;
            player->gob_currentFrameIndex = 7;
        }
        if (player->gob_currentFrameIndex > 7) {
            iPlayerSoundRequest = SFX_CRAWL_STEP;
        }
    }
}

/* The two scripts of the graphics file; false = it has none */
static inline bool GOB_LoadScripts(GXObject *obj)
{
    byte *script;

    script = GOB_GetScript(obj->gob_objectLoadData, 0);
    if (script == NULL) {
        return false;
    }
    obj->gob_scripts[0].gas_scriptPtr = script;
    script = GOB_GetScript(obj->gob_objectLoadData, 1);
    if (script != NULL) {
        obj->gob_scripts[1].gas_scriptPtr = script;
    }
    return true;
}

/* Before the colours of a palette are changed: it has to be loaded into the VRAM again */
static inline void PLUT_MarkAsNew(ushort *plut, uint kind)
{
    plut[-PLUT_HEADER] = (ushort)(0xff00 | kind);
    plut[-1] = (ushort)NOT_CACHED;
}

/* The palette with 16 colours that every object has for its own changes */
static inline ushort *GOB_StartWorkPlut(GXObject *obj)
{
    ushort *plut;

    plut = &obj->gob_workPLUT[PLUT_HEADER];
    PLUT_MarkAsNew(plut, PLUT_IS_16);
    return plut;
}

/* Room in the primitive buffer. When it is full it starts again at the beginning */
static inline void *DRAW_AllocPrim(size_t size)
{
    byte *prim;

    size = ROUND_UP(size, sizeof(MaxAlign));
    if (size > (size_t)(pPrimBufEnd - pPrimBufCursor)) {
        pPrimBufCursor = pPrimBufStart;
    }
    prim = pPrimBufCursor;
    pPrimBufCursor += size;
    return prim;
}

/* Appends a primitive to the two drawing lists: A = picture of this tick, B = the picture in between */
static inline void DRAW_LinkPrims(P_TAG *primA, P_TAG *primB)
{
    pCelListTailA->next = primA;
    pCelListTailA = primA;
    pCelListTailB->next = primB;
    pCelListTailB = primB;
}

/* Start of a doit function: keeps position, flags and frame of the last tick and forgets the tile edges */
static inline void GOB_SaveOldState(GXObject *obj)
{
    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    obj->gob_flags2 &= ~OB2_WAS_IN_WATER;
    if ((obj->gob_flags2 & OB2_IN_WATER) != 0) {
        obj->gob_flags2 |= OB2_WAS_IN_WATER;
    }
    obj->gob_flags2 &= ~OB2_IN_WATER;
}

/* End of a doit function: without a platform hit since the last tick the object stands on no platform */
static inline void GOB_ResetPlatformHit(GXObject *obj)
{
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* The colours, places and texture corners of polygons */
static inline void DRAW_SetPolyRect(POLY_FT4 *poly, int left, int top, int right, int bottom)
{
    poly->x0 = poly->x2 = left;
    poly->x1 = poly->x3 = right;
    poly->y0 = poly->y1 = top;
    poly->y2 = poly->y3 = bottom;
}

static inline void DRAW_SetPolyTexture(POLY_FT4 *poly, int left, int top, int right, int bottom)
{
    poly->u0 = poly->u2 = left;
    poly->u1 = poly->u3 = right;
    poly->v0 = poly->v1 = top;
    poly->v2 = poly->v3 = bottom;
}

/* poly[1] = copy of poly[0] for the picture in between, moved by dx, dy */
static inline void DRAW_CopyPoly(POLY_FT4 *poly, short dx, short dy)
{
    poly[1] = poly[0];
    poly[1].x0 += dx;
    poly[1].x1 += dx;
    poly[1].x2 += dx;
    poly[1].x3 += dx;
    poly[1].y0 += dy;
    poly[1].y1 += dy;
    poly[1].y2 += dy;
    poly[1].y3 += dy;
}

/* Where the parts of an image are in VRAM: the textures of the level are in a table, all others in the cache */
typedef struct PartTextures {
    DrawTexInfo *table;
    DrawCacheSlot *slot;
} PartTextures;

static inline PartTextures DRAW_FindTextures(CD_UIMAGE *image)
{
    PartTextures textures;

    textures.table = NULL;
    textures.slot = NULL;
    if ((image->cdu_image.cdi_flags & IMG_STATIC_TEXTURE) != 0) {
        textures.table = pObjTexInfo + image->cdu_image.cdi_cacheSlot;
    }
    else if (image->cdu_nParts == 1) {
        textures.slot = DRAW_CacheImage(image);
    }
    else {
        textures.slot = DRAW_CacheImageMulti(image);
    }
    return textures;
}

/* The next part: its texture page and the corner in it */
static inline DrawTexInfo DRAW_NextTexture(PartTextures *textures, uint pixc)
{
    DrawTexInfo info;

    if (textures->table != NULL) {
        info = *textures->table++;
    }
    else {
        info.dti_tpage = textures->slot->dcs_tpage;
        info.dti_u = textures->slot->dcs_u;
        info.dti_v = textures->slot->dcs_v;
        textures->slot = textures->slot->dcs_prev;
    }
    if ((pixc & PIXC_HALF_AND_HALF) == 0) {
        info.dti_tpage |= TPAGE_ADD;
    }
    return info;
}

/* Column of the texel in its texture page. x counts 16 bit pixels */
static inline uchar DRAW_TexelColumn(int x, int depth)
{
    x &= TPAGE_STEP - 1;
    switch (depth) {
    case TEX_16BIT:
        return x;
    case TEX_8BIT:
        return x * 2;
    default:
        return x * 4;
    }
}

/* Where the image starts on the screen (16.16). The image can be mirrored in its frame, and the
   object with all its images. The result has OB_FLIPX / OB_FLIPY when both together mirror the image: then *x / *y is its
   right / lower edge */
static inline E_OB GOB_GetImagePos(E_OB objFlags, GXObImage *img, int objX, int objY, int *x, int *y)
{
    CD_IMAGE *info;

    info = &img->gximg_image->cdu_image;
    *x = (img->gximg_flags & OB_FLIPX) == 0 ? info->cdi_xOffset : info->cdi_width - info->cdi_xOffset;
    *y = (img->gximg_flags & OB_FLIPY) == 0 ? info->cdi_yOffset : info->cdi_height - info->cdi_yOffset;
    *x += GEX_POS(img->gximg_xOffset);
    *y += GEX_POS(img->gximg_yOffset);
    *x = (objFlags & OB_FLIPX) == 0 ? objX + *x : objX - *x;
    *y = (objFlags & OB_FLIPY) == 0 ? objY + *y : objY - *y;
    return objFlags ^ img->gximg_flags;
}

/* Direction of Gex on a wall: bits 0-2 = gob_angle in steps of 45 degrees, bit 3 = flipped */
static inline uint PlayerGetOrientation(GXPlayer *player)
{
    return ((player->gob_flags & OB_FLIPX) >> 28) | GEX_ANGLE_EIGHTH(player->gob_angle);
}

static inline void PlayerSetOrientation(GXPlayer *player, uint orient)
{
    player->gob_angle = ORIENT_ANGLE(orient);
    player->gob_flags &= ~OB_FLIPX;
    if ((orient & ORIENT_FLIPPED) != 0) {
        player->gob_flags |= OB_FLIPX;
    }
}

/* Height of the floor in the tile at this position, 0 = none */
static inline int PlayerFloorHeightAt(int x, int y)
{
    M1Block *block;

    block = M1_GetBlockAt(pLevData, x, y);
    if (block->blk_contourID == 0) {
        return 0;
    }
    return M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_WHOLE_IN_TILE(x));
}

/* Colour of a texel of the current texture page (pTexPage, palette pDrawClut). 0 = transparent */
typedef ushort TexelFunc(int u, int v);

static inline ushort GPU_GetTexel4bpp(int u, int v)
{
    /* Four texels in one pixel of the VRAM, the first one in the lowest bits */
    return pDrawClut[(pTexPage[v * VRAM_WIDTH + u / 4] >> (u & 3) * 4) & 0xf];
}

static inline ushort GPU_GetTexel8bpp(int u, int v)
{
    return pDrawClut[(pTexPage[v * VRAM_WIDTH + u / 2] >> (u & 1) * 8) & 0xff];
}

static inline ushort GPU_GetTexel16bpp(int u, int v)
{
    return pTexPage[v * VRAM_WIDTH + u];
}

/* The colour with another brightness of its parts. aColorModTable has a row of 32 entries for each brightness, the
   parameters are the starts of the rows */
static inline ushort GPU_TintColour(ushort colour, int rowR, int rowG, int rowB)
{
    return (ushort)MAKE_RGB555(aColorModTable[rowR + RGB555_R(colour)], aColorModTable[rowG + RGB555_G(colour)],
                       aColorModTable[rowB + RGB555_B(colour)]);
}

/* Half-transparent drawing: RGB555_TRANSPARENT colours half and half with the background, others opaque */
static inline ushort GPU_Blend(ushort pixel, ushort background)
{
    if ((pixel & RGB555_TRANSPARENT) != 0) {
        return RGB555_HALF(pixel) + RGB555_HALF(background);
    }
    return pixel;
}

#endif
