/* Small functions that the original compiler put inline wherever they are used: the exe has no separate copy of them */
#ifndef GEX_INLINE_H
#define GEX_INLINE_H

/* Sine of an angle (256 = 360 degrees) in 16.16, from the table of the first quarter */
static __inline int UTL_Sin(int angle)
{
    angle &= 0xff;
    if (angle <= 0x40) {
        return aiSinQuarter[angle];
    }
    if (angle <= 0x80) {
        return aiSinQuarter[0x80 - angle];
    }
    if (angle <= 0xc0) {
        return -aiSinQuarter[angle - 0x80];
    }
    return -aiSinQuarter[0x100 - angle];
}

static __inline int UTL_Cos(int angle)
{
    return UTL_Sin(angle + 0x40);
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

#endif
