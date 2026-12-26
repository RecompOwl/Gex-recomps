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

static inline int UTL_Clamp(int value, int low, int high)
{
    if (value < low) {
        return low;
    }
    return value > high ? high : value;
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

/* Is the control pad held in this direction? For a diagonal one of the two buttons is enough */
static inline bool PAD_IsHeldTowards(int x, int y)
{
    return (x < 0 && abPadHeld.left != 0) || (x > 0 && abPadHeld.right != 0) || (y < 0 && abPadHeld.up != 0) ||
           (y > 0 && abPadHeld.down != 0);
}

/* Height of the floor in the tile at this position, 0 = none */
static inline int PlayerFloorHeightAt(int x, int y)
{
    M1Block *block;

    block = GOB_GetBlockAddress(pLevData, x, y);
    if (block->blk_contourID == 0) {
        return 0;
    }
    return M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_WHOLE_IN_TILE(x));
}

#endif
