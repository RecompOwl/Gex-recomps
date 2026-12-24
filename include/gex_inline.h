/* Small functions that the original compiler put inline wherever they are used: the exe has no separate copy of them */
#ifndef GEX_INLINE_H
#define GEX_INLINE_H

/* Sine of an angle (256 = 360 degrees) in 16.16, from the table of the first quarter */
static __inline int UTL_Sin(int angle)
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

static __inline int UTL_Cos(int angle)
{
    return UTL_Sin(angle + DEGREES(90));
}

/* Text of a menu */
static __inline MenuItem *MNU_FindItem(int id)
{
    return (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id);
}

/* 1 / iZoom */
static __inline int ZOOM_GetInverse(void)
{
    return iZoom <= 16 ? FIXED_INVERSE_MAX : FIXED_INVERSE(iZoom);
}

/* Drawing order of the skulls at the start: skulls 0-3 in front of the wheel, 4 and 5 behind Morphina */
static __inline void SKULL_PutInCircle(int i)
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
static __inline void GFX_FillFrameBlack(void)
{
    int y;

    for (y = 0; y < SCREEN_HEIGHT; y++) {
        memset(FRAME_LINE(y), 0, SCREEN_WIDTH * sizeof(ushort));
    }
}

/* Picture of the dialog that is closed */
static __inline void WIN_FreeDlgLogo(void)
{
    if (hDlgLogoBitmap != NULL) {
        DeleteObject(hDlgLogoBitmap);
        hDlgLogoBitmap = NULL;
    }
    if (hDlgLogoPalette != NULL) {
        DeleteObject(hDlgLogoPalette);
        hDlgLogoPalette = NULL;
    }
}

/* Middle and size of the joystick */
static __inline void WIN_SetJoystickRange(JOYCAPSA *joyCaps)
{
    nJoyCenterX = (joyCaps->wXmax - joyCaps->wXmin) >> 1;
    nJoyDeadZoneX = (joyCaps->wXmax - joyCaps->wXmin) / 5;
    nJoyCenterY = (joyCaps->wYmax - joyCaps->wYmin) >> 1;
    /* (Bug: subtracts the minimum of X, not of Y) */
    nJoyDeadZoneY = (joyCaps->wYmax - joyCaps->wXmin) / 5;
}

/* Looks for the first joystick: sets bJoystickPresent */
static __inline void WIN_FindJoystick(void)
{
    JOYINFO joyPos;
    JOYCAPSA joyCaps;

    bJoystickPresent = 0;
    if (joyGetNumDevs() != 0 && joyGetDevCapsA(JOYSTICKID1, &joyCaps, sizeof(joyCaps)) == JOYERR_NOERROR &&
        joyGetPos(JOYSTICKID1, &joyPos) == JOYERR_NOERROR) {
        bJoystickPresent = 1;
        WIN_SetJoystickRange(&joyCaps);
    }
}

/* Next number of a random generator: shift register with feedback */
static __inline uint UTL_NextRandom(uint seed)
{
    return (int)seed > 0 ? seed * 2 : (seed * 2) ^ 0x1d872b41;
}

/* Waiting on a wall: next picture every 4 ticks */
static __inline void PlayerAnimateSideWait(GXPlayer *player)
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
static __inline void PlayerAnimateSideCrawl(GXPlayer *player)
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
static __inline bool GOB_LoadScripts(GXObject *obj)
{
    byte *PTR32 *PTR32 *scripts;

    scripts = obj->gob_objectLoadData->gxlob_scripts;
    if (scripts == NULL || scripts[0] == NULL || scripts[0][0] == NULL) {
        return false;
    }
    obj->gob_scripts[0].gas_scriptPtr = scripts[0][0];
    if (scripts[0][1] != NULL) {
        obj->gob_scripts[1].gas_scriptPtr = scripts[0][1];
    }
    return true;
}

/* Room for nWords in the primitive buffer. When it is full it starts again at the beginning */
static __inline void *DRAW_AllocPrim(int nWords)
{
    uint *prim;

    if (pPrimBufCursor + nWords > pPrimBufEnd) {
        pPrimBufCursor = pPrimBufStart;
    }
    prim = pPrimBufCursor;
    pPrimBufCursor += nWords;
    return prim;
}

/* Appends a primitive to the two drawing lists: A = picture of this tick, B = the picture in between */
static __inline void DRAW_LinkPrims(uint *tagA, uint *tagB)
{
    *pCelListTailA = PtrToUint(tagA);
    pCelListTailA = tagA;
    *pCelListTailB = PtrToUint(tagB);
    pCelListTailB = tagB;
}

/* Start of a doit function: keeps position, flags and frame of the last tick and forgets the tile edges */
static __inline void GOB_SaveOldState(GXObject *obj)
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
static __inline void GOB_ResetPlatformHit(GXObject *obj)
{
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* The colours, places and texture corners of polygons */
static __inline void DRAW_SetPolyRect(POLY_FT4 *poly, int left, int top, int right, int bottom)
{
    poly->x0 = poly->x2 = left;
    poly->x1 = poly->x3 = right;
    poly->y0 = poly->y1 = top;
    poly->y2 = poly->y3 = bottom;
}

static __inline void DRAW_SetPolyTexture(POLY_FT4 *poly, int left, int top, int right, int bottom)
{
    poly->u0 = poly->u2 = left;
    poly->u1 = poly->u3 = right;
    poly->v0 = poly->v1 = top;
    poly->v2 = poly->v3 = bottom;
}

/* poly[1] = copy of poly[0] for the picture in between, moved by dx, dy */
static __inline void DRAW_CopyPoly(POLY_FT4 *poly, short dx, short dy)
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

static __inline PartTextures DRAW_FindTextures(CD_UIMAGE *image)
{
    PartTextures textures;

    textures.table = NULL;
    textures.slot = NULL;
    if ((image->cdu_image.cdi_flags & IMG_STATIC_TEXTURE) != 0) {
        textures.table = pObjTexInfo + image->cdu_image.cdi_cacheSlot;
    }
    else if (image->cdu_parts[1].cdp_dataOffset == 0) {
        textures.slot = DRAW_CacheImage(image);
    }
    else {
        textures.slot = DRAW_CacheImageMulti(image);
    }
    return textures;
}

/* The next part: its texture page and the corner in it */
static __inline DrawTexInfo DRAW_NextTexture(PartTextures *textures, uint pixc)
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
static __inline uchar DRAW_TexelColumn(int x, int depth)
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
static __inline E_OB GOB_GetImagePos(E_OB objFlags, GXObImage *img, int objX, int objY, int *x, int *y)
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
static __inline uint PlayerGetOrientation(GXPlayer *player)
{
    return ((player->gob_flags & OB_FLIPX) >> 28) | GEX_ANGLE_EIGHTH(player->gob_angle);
}

static __inline void PlayerSetOrientation(GXPlayer *player, uint orient)
{
    player->gob_angle = ORIENT_ANGLE(orient);
    player->gob_flags &= ~OB_FLIPX;
    if ((orient & ORIENT_FLIPPED) != 0) {
        player->gob_flags |= OB_FLIPX;
    }
}

/* Height of the floor in the tile at this position, 0 = none */
static __inline int PlayerFloorHeightAt(int x, int y)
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

static __inline ushort GPU_GetTexel4bpp(int u, int v)
{
    byte pair;

    /* Even u: lower half of the byte, odd u: upper half */
    pair = ((byte *)pTexPage)[v * VRAM_WIDTH * 2 + u / 2];
    return pDrawClut[(u & 1) == 0 ? pair & 0xf : pair >> 4];
}

static __inline ushort GPU_GetTexel8bpp(int u, int v)
{
    return pDrawClut[((byte *)pTexPage)[v * VRAM_WIDTH * 2 + u]];
}

static __inline ushort GPU_GetTexel16bpp(int u, int v)
{
    return pTexPage[v * VRAM_WIDTH + u];
}

/* The colour with another brightness of its parts. aColorModTable has a row of 32 entries for each brightness, the
   parameters are the starts of the rows */
static __inline ushort GPU_TintColour(ushort colour, int rowR, int rowG, int rowB)
{
    return MAKE_RGB555(aColorModTable[rowR + RGB555_R(colour)], aColorModTable[rowG + RGB555_G(colour)],
                       aColorModTable[rowB + RGB555_B(colour)]);
}

/* Half-transparent drawing: RGB555_TRANSPARENT colours half and half with the background, others opaque */
static __inline ushort GPU_Blend(ushort pixel, ushort background)
{
    if ((pixel & RGB555_TRANSPARENT) != 0) {
        return RGB555_HALF(pixel) + RGB555_HALF(background);
    }
    return pixel;
}

static __inline void SND_ReleaseBuffer(IDirectSoundBuffer **ppBuffer)
{
    if (*ppBuffer != NULL) {
        (*ppBuffer)->lpVtbl->Release(*ppBuffer);
        *ppBuffer = NULL;
    }
}

#endif
