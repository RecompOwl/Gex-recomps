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
    *pCelListTailA = (uint)tagA;
    pCelListTailA = tagA;
    *pCelListTailB = (uint)tagB;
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
    pair = ((byte *)pTexPage)[v * 2048 + (u >> 1)];
    return pDrawClut[(u & 1) == 0 ? pair & 0xf : pair >> 4];
}

static __inline ushort GPU_GetTexel8bpp(int u, int v)
{
    return pDrawClut[((byte *)pTexPage)[v * 2048 + u]];
}

static __inline ushort GPU_GetTexel16bpp(int u, int v)
{
    return pTexPage[v * 1024 + u];
}

/* Half-transparent drawing: with bit 15 set half and half with the background, otherwise opaque */
static __inline ushort GPU_Blend(ushort pixel, ushort background)
{
    if ((pixel & 0x8000) != 0) {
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
