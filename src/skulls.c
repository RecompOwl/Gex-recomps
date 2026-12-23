#include "gex.h"

/* 0x43B920
   Heap of skulls that rolls under Gex (type 259, whl_role = 0x100). The placed object only controls; it adds
   the visible one, pSkullWheel */
void SkullWheelInit(SkullWheel *obj, int bRemoved)
{
    if (obj->whl_role == 256) {
        if (bRemoved != 0) {
            pSkullWheel = NULL;
            return;
        }
        pSkullWheel = GOB_AddObject(OBT_SKULL_WHEEL, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
        if (pSkullWheel != NULL) {
            pSkullWheel->gob_currentFrameGroup = 0;
            pSkullWheel->gob_currentFrameIndex = 0;
            pSkullWheel->gob_doitFunc = NULL;
            if (pSkullWheel != NULL && pMorphina != NULL) {
                GOB_PutObjectInfrontOfObject(pSkullWheel, (GXObject *)pMorphina);
            }
        }
        bParallaxFollowsCamera = 0;
        obj->gob_currentFrameGroup = 0;
        obj->gob_drawFunc = NULL;
        bCameraFollowEnabled = 0;
        iWheelSpin = 1;
        iAutoscrollSpeedX = 1;
        GOB_SetObjectDisplayPriority((GXObject *)obj, 0);
    }
}

/* 0x43B9E0
   Speed of the wheel = speed of the camera. It turns back at camera x = 320 and 1600 */
void SkullWheelDoit(SkullWheel *obj)
{
    int step;

    /* Speeds up to iWheelSpinMax, changes direction at both ends of the level */
    if (bWheelStopping == 0) {
        if (bWheelSpins != 0) {
            iWheelSpin += iWheelSpinAccl;
            bCameraFollowEnabled = 1;
            if (iWheelSpinMax < iWheelSpin) {
                iWheelSpin = iWheelSpinMax;
            }
            else if (iWheelSpin < -iWheelSpinMax) {
                iWheelSpin = -iWheelSpinMax;
            }
            if (iCameraX < 0x1400000) {
                iWheelSpinAccl = 0x8000;
            }
            else if (iCameraX > 0x6400000) {
                iWheelSpinAccl = -0x8000;
            }
        }
    }
    else {
        if (iWheelSpin <= 0) {
            iWheelSpin += 0x8000;
        }
        else {
            iWheelSpin -= 0x8000;
        }
        if (iWheelSpin >= 0 && iWheelSpin < 0x8000) {
            bCameraFollowEnabled = 0;
            iWheelSpin = 1;
            bWheelStopping = 0;
            bWheelSpins = 0;
        }
    }
    /* Faster animation with more speed */
    nWheelFrameTicks--;
    if (nWheelFrameTicks < 0) {
        if (iWheelSpin != 0) {
            step = 1;
            if (iWheelSpin <= 0) {
                step = -1;
            }
            pSkullWheel->gob_currentFrameIndex += step;
        }
        if (pSkullWheel->gob_currentFrameIndex == -1) {
            pSkullWheel->gob_currentFrameIndex = 9;
        }
        else if (pSkullWheel->gob_currentFrameIndex == 10) {
            pSkullWheel->gob_currentFrameIndex = 0;
        }
        if (iWheelSpin == 0) {
            nWheelFrameTicks = 30;
        }
        else {
            nWheelFrameTicks = (int)(0x30000 / (__int64)abs(iWheelSpin)) * 2;
        }
        if (nWheelFrameTicks > 30) {
            nWheelFrameTicks = 30;
        }
    }
    /* Moves the camera */
    iAutoscrollSpeedX = iWheelSpin;
    iParallaxX += iWheelSpin;
}

/* 0x43BB70
   The wheel stays at the middle of the screen */
void SkullWheelDraw(SkullWheel *obj)
{
    pSkullWheel->gob_xpos = iCameraX + 0xa00000;
    pSkullWheel->gob_ypos = 0xe10000;
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x43BBA0
   Skulls around Morphina (type 261). The placed object (skl_index = 0x80) adds 6 of them.
   skl_angle = angle 0-255 (0-127 in front of her), skl_oldAngle = angle one tick before */
void CyanSkullInit(CyanSkull *obj, int bRemoved)
{
    CyanSkull *skull;
    CyanSkull **ppSkull;
    int angle;
    int n;

    if (obj->skl_index == 128) {
        obj->gob_currentFrameGroup = 0;
        n = 0;
        angle = 0;
        obj->gob_currentFrameIndex = 0;
        obj->gob_drawFunc = NULL;
        obj->gob_clidFunc = NULL;
        for (ppSkull = apCyanSkulls; ppSkull < apCyanSkulls + 6; ppSkull++) {
            skull = (CyanSkull *)GOB_AddObject(OBT_CYAN_SKULL, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
            if (skull != NULL) {
                skull->skl_index = n;
                *ppSkull = skull;
                skull->skl_angle = angle;
                skull->skl_oldAngle = angle;
                skull->gob_currentFrameGroup = 0;
                skull->gob_currentFrameIndex = 0;
                skull->gob_doitFunc = NULL;
                if (ppSkull < apCyanSkulls + 4) {
                    if (skull != NULL && pSkullWheel != NULL) {
                        GOB_PutObjectInfrontOfObject((GXObject *)skull, pSkullWheel);
                    }
                }
                else if (skull != NULL && pMorphina != NULL) {
                    GOB_PutObjectBehindObject((GXObject *)skull, (GXObject *)pMorphina);
                }
            }
            angle += 43;
            n++;
        }
        GOB_SetObjectDisplayPriority((GXObject *)obj, 0);
    }
}

/* 0x43BC80
   Moves all 6 skulls: rise, circle and tilt, fly outwards, fall. Also sorts them in front of and behind
   Morphina */
void CyanSkullDoit(CyanSkull *obj)
{
    E_OB2 flags2;
    int step;
    uint newAngle;
    int i;
    int angle;
    int bOrbit;
    int newAngle2;
    GXObject *other;
    CyanSkull *skull;
    int spin3;
    int j;
    int k;
    int m;
    int idx;

    /* Order 2: up by 2 pixels per tick */
    if (bSkullsRise != 0) {
        if ((uTimer & 0xf) == 0) {
            SND_PlaySound2D(274, 160);
        }
        iSkullOffsetY -= 0x20000;
        if (iSkullOffsetY <= 0) {
            iSkullOffsetY = 0;
            bSkullsOrbit = 1;
            bSkullsRise = 0;
            bSkullsTilt = 1;
            /* Loops over all 6 skulls: &iWheelSpinMax = end of apCyanSkulls */
            bSkullsWaitForAim = 0;
            pMorphina->mor_answer = 201;
            for (j = 0; j < 6; j++) {
                apCyanSkulls[j]->gob_flashTime = 0;
            }
        }
    }
    /* Order 3: fall out of the screen */
    if (bSkullsFall != 0) {
        iSkullFallVel += iSkullFallAccl;
        iSkullOffsetY += iSkullFallVel;
        if (iSkullOffsetY > 0xdc0000) {
            for (k = 0; k < 6; k++) {
                apCyanSkulls[k]->gob_currentFrameIndex = 0;
            }
            iSkullOffsetY = 0xdc0000;
            bSkullsFall = 0;
            pMorphina->mor_answer = 201;
        }
    }
    /* The circle tilts back, then forward; at the end the skulls wait for a good angle */
    if (bSkullsTilt != 0) {
        if (bSkullTiltGrows == 0) {
            iSkullTilt--;
            if (iSkullTilt < -52) {
                iSkullTilt = -52;
                bSkullTiltGrows = 1;
            }
        }
        else {
            iSkullTilt++;
            if (iSkullTilt > 52) {
                iSkullTilt = 52;
                bSkullsWaitForAim = 1;
            }
        }
    }
    /* They fly outwards; at a radius of 200 the round is over */
    if (bSkullsShoot != 0) {
        iSkullRadiusVel += iSkullRadiusAccl;
        iSkullRadius += iSkullRadiusVel;
        if (iSkullRadius > 0xc80000) {
            for (m = 0; m < 6; m++) {
                apCyanSkulls[m]->gob_currentFrameIndex = 0;
            }
            iSkullRadius = 0x180000;
            bSkullsShoot = 0;
            pMorphina->mor_answer = 201;
        }
    }
    bOrbit = bSkullsOrbit;
    spin3 = iWheelSpin * 3;
    /* 4 of 256 angle steps per tick, more when the wheel is fast */
    step = 4;
    if (iWheelSpin < 0) {
        step = -4;
    }
    for (i = 0; i < 6; i++) {
        skull = apCyanSkulls[i];
        skull->gob_xold = skull->gob_xpos;
        skull->gob_yold = skull->gob_ypos;
        skull->gob_oldFlags = skull->gob_flags;
        skull->gob_oldGroup = skull->gob_currentFrameGroup;
        skull->gob_oldIndex = skull->gob_currentFrameIndex;
        skull->gob_leftEdge = 0;
        skull->gob_rightEdge = 0;
        skull->gob_topEdge = 0;
        skull->gob_bottomEdge = 0;
        flags2 = skull->gob_flags2;
        flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
        skull->gob_flags2 = flags2;
        skull->gob_flags2 = flags2 & ~OB2_IN_WATER;
        skull->skl_oldAngle = skull->skl_angle;
        if (bOrbit != 0) {
            skull->skl_angle = skull->skl_angle + ((spin3 / 2) >> 16) + step;
            if (i == 0 && (uTimer & 0xf) == 0) {
                SND_PlaySound2D(275, 192);
            }
        }
        newAngle = skull->skl_angle & 0xff;
        skull->skl_angle = newAngle;
        angle = skull->skl_oldAngle;
        /* A skull passes one of the 2 sides: new drawing order for all 6 */
        if (angle <= 200 || newAngle > 49) {
            if (angle < 50 && newAngle > 200) {
                if ((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 2) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 1) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 3) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 3) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 5) % 6] != NULL && pMorphina != NULL) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 5) % 6], (GXObject *)pMorphina);
                }
                if ((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL && pMorphina != NULL) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 4) % 6], (GXObject *)pMorphina);
                }
                other = (GXObject *)apCyanSkulls[i % 6];
                if (other != NULL) {
                    if ((GXObject *)pMorphina != NULL) {
                        GOB_PutObjectBehindObject(other, (GXObject *)pMorphina);
                    }
                }
                goto LAB_0043c390;
            }
            if (angle >= 0x80) {
            LAB_0043c289:
                if (newAngle >= 0x80) {
                    goto LAB_0043c390;
                }
                if ((GXObject *)apCyanSkulls[(i + 5) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 5) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 4) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[i % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[i % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL && pMorphina != NULL) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 2) % 6], (GXObject *)pMorphina);
                }
                if ((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL && pMorphina != NULL) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 1) % 6], (GXObject *)pMorphina);
                }
                other = (GXObject *)apCyanSkulls[(i + 3) % 6];
                if (other == NULL) {
                    goto LAB_0043c390;
                }
                if ((GXObject *)pMorphina != NULL) {
                    GOB_PutObjectBehindObject(other, (GXObject *)pMorphina);
                }
                goto LAB_0043c390;
            }
            if (newAngle >= 0x80) {
                if ((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 4) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 3) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 3) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 5) % 6] != NULL && pSkullWheel != NULL) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 5) % 6], pSkullWheel);
                }
                if ((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL && pMorphina != NULL) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 1) % 6], (GXObject *)pMorphina);
                }
                if ((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL && pMorphina != NULL) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 2) % 6], (GXObject *)pMorphina);
                }
                other = (GXObject *)apCyanSkulls[i % 6];
                if (other == NULL) {
                    goto LAB_0043c390;
                }
                if ((GXObject *)pMorphina != NULL) {
                    GOB_PutObjectBehindObject(other, (GXObject *)pMorphina);
                }
                goto LAB_0043c390;
            }
            if (angle >= 0x80) {
                goto LAB_0043c289;
            }
        }
        else {
            if ((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL && pSkullWheel != NULL) {
                GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 1) % 6], pSkullWheel);
            }
            if ((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL && pSkullWheel != NULL) {
                GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 2) % 6], pSkullWheel);
            }
            if ((GXObject *)apCyanSkulls[i % 6] != NULL && pSkullWheel != NULL) {
                GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[i % 6], pSkullWheel);
            }
            if ((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL && pMorphina != NULL) {
                GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 4) % 6], (GXObject *)pMorphina);
            }
            if ((GXObject *)apCyanSkulls[(i + 3) % 6] != NULL && pMorphina != NULL) {
                GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 3) % 6], (GXObject *)pMorphina);
            }
            other = (GXObject *)apCyanSkulls[(i + 5) % 6];
            if (other != NULL) {
                if ((GXObject *)pMorphina != NULL) {
                    GOB_PutObjectBehindObject(other, (GXObject *)pMorphina);
                }
            }
        }
    LAB_0043c390:
        /* A skull is right in front (angle 64): turn all so that it is exact, then shoot */
        if (bSkullsWaitForAim != 0) {
            angle = skull->skl_angle;
            if (angle < 64) {
                if (skull->skl_oldAngle < 64 || skull->skl_oldAngle >= 100) {
                    if (skull->gob_platHitType == -1) {
                        skull->gob_platform = NULL;
                    }
                    skull->gob_platHitType = -1;
                    continue;
                }
            }
            else if (angle >= 100 || skull->skl_oldAngle >= 64) {
                if (angle >= 64) {
                    if (skull->gob_platHitType == -1) {
                        skull->gob_platform = NULL;
                    }
                    skull->gob_platHitType = -1;
                    continue;
                }
                if (skull->skl_oldAngle < 64 || skull->skl_oldAngle >= 100) {
                    if (skull->gob_platHitType == -1) {
                        skull->gob_platform = NULL;
                    }
                    skull->gob_platHitType = -1;
                    continue;
                }
            }
            bSkullsWaitForAim = 0;
            for (idx = 0; idx < 6; idx++) {
                apCyanSkulls[idx]->skl_angle -= angle - 64;
                newAngle2 = ((GXObject *)apCyanSkulls[idx])->gob_work1;
                if (newAngle2 >= 0 && newAngle2 < 0x80) {
                    GOB_SetObjectDisplayPriority((GXObject *)apCyanSkulls[idx], 8);
                }
            }
            bSkullTiltGrows = 0;
            bSkullsOrbit = 0;
            bSkullsTilt = 0;
            bSkullsShoot = 1;
            pMorphina->mor_answer = 200;
            iSkullRadiusVel = -0x30000;
            iSkullRadiusAccl = 0x4000;
        }
        if (skull->gob_platHitType == -1) {
            skull->gob_platform = NULL;
        }
        skull->gob_platHitType = -1;
    }
}

/* 0x43C490
   Place and size of a skull on the tilted circle. The long blocks are the inlined sine function */
void CyanSkullDraw(CyanSkull *obj)
{
    int radius;
    int depth;
    int *table;
    int invScale;
    int *table3;
    uint cosine;
    uint sine;
    uint sinTilt;
    uint sign;
    uint angle;
    int negValue;
    int dist;

    angle = obj->skl_angle;
    cosine = (iWheelSpin << 3) >> 31;
    if ((int)angle < 0) {
        if ((int)angle < -0x100) {
            sine = (int)-angle >> 31;
            radius = ((((-angle ^ sine) - sine) & 0xff) ^ sine) - sine;
            if (radius <= 128) {
                if (radius <= 64) {
                    sine = aiSinQuarter[radius];
                }
                else {
                    sine = aiSinQuarter[128 - radius];
                }
            }
            else if (radius - 128 <= 0x40) {
                sine = -aiSinQuarter[radius - 128];
            }
            else {
                sine = -aiSinQuarter[0x100 - radius];
            }
        }
        else if ((int)angle < -0x80) {
            if ((int)(-0x80 - angle) <= 0x40) {
                sine = -aiSinQuarter[-0x80 - angle];
            }
            else {
                sine = -aiSinQuarter[angle + 0x100];
            }
        }
        else {
            if ((int)angle > -65) {
                table = aiSinQuarter;
                goto LAB_0043c610;
            }
            sine = aiSinQuarter[angle + 0x80];
        }
    LAB_0043c61b:
        sine = -sine;
    }
    else if ((int)angle <= 0x100) {
        if ((int)angle > 0x80) {
            if ((int)(angle - 0x80) <= 0x40) {
                sine = aiSinQuarter[angle - 0x80];
            }
            else {
                table = aiSinQuarter + 0x100;
            LAB_0043c610:
                sine = table[-angle];
            }
            goto LAB_0043c61b;
        }
        if ((int)angle <= 64) {
            sine = aiSinQuarter[angle];
        }
        else {
            sine = aiSinQuarter[0x80 - angle];
        }
    }
    else {
        sine = (int)angle >> 31;
        radius = ((((angle ^ sine) - sine) & 0xff) ^ sine) - sine;
        if (radius > 128) {
            if (radius - 128 <= 0x40) {
                sine = aiSinQuarter[radius - 128];
            }
            else {
                sine = aiSinQuarter[0x100 - radius];
            }
            goto LAB_0043c61b;
        }
        if (radius <= 64) {
            sine = aiSinQuarter[radius];
        }
        else {
            sine = aiSinQuarter[128 - radius];
        }
    }
    radius = (int)(iSkullRadius + (((iWheelSpin << 3) ^ cosine) - cosine)) >> 8;
    cosine = angle + 0x40;
    if ((int)cosine < 0) {
        if ((int)cosine < -256) {
            cosine = (int)(-angle - 64) >> 31;
            depth = (((((-angle - 0x40) ^ cosine) - cosine) & 0xff) ^ cosine) - cosine;
            if (depth <= 128) {
                if (depth <= 64) {
                    negValue = aiSinQuarter[depth];
                }
                else {
                    depth *= 4;
                    negValue = *(int *)((int)(aiSinQuarter + 128) - depth);
                }
            }
            else if (depth - 128 <= 0x40) {
                negValue = -aiSinQuarter[depth - 128];
            }
            else {
                negValue = -aiSinQuarter[0x100 - depth];
            }
        }
        else if ((int)cosine < -128) {
            if ((int)(-0xc0 - angle) <= 0x40) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negValue = -aiSinQuarter[-0xc0 - angle];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negValue = -aiSinQuarter[angle + 0x140];
            }
        }
        else {
            if ((int)cosine > -65) {
                depth = angle * 4;
                negValue = *(int *)((int)(aiSinQuarter - 64) - depth);
                goto LAB_0043c792;
            }
            negValue = aiSinQuarter[angle + 0xc0];
        }
    LAB_0043c792:
        cosine = -negValue;
    }
    else if ((int)cosine <= 256) {
        if ((int)cosine > 128) {
            if ((int)(angle - 0x40) <= 0x40) {
                negValue = aiSinQuarter[angle - 0x40];
            }
            else {
                negValue = aiSinQuarter[0xc0 - angle];
            }
            goto LAB_0043c792;
        }
        if ((int)cosine <= 64) {
            cosine = aiSinQuarter[angle + 0x40];
        }
        else {
            cosine = aiSinQuarter[0x40 - angle];
        }
    }
    else {
        sinTilt = (int)cosine >> 31;
        depth = ((((cosine ^ sinTilt) - sinTilt) & 0xff) ^ sinTilt) - sinTilt;
        if (depth > 128) {
            if (depth - 128 > 0x40) {
                depth *= 4;
                negValue = *(int *)((int)(aiSinQuarter + 0x100) - depth);
                goto LAB_0043c792;
            }
            negValue = aiSinQuarter[depth - 128];
            goto LAB_0043c792;
        }
        if (depth <= 64) {
            cosine = aiSinQuarter[depth];
        }
        else {
            cosine = aiSinQuarter[128 - depth];
        }
    }
    if (iSkullTilt < 0) {
        if (iSkullTilt < -256) {
            depth = -iSkullTilt % 256;
            if (depth <= 128) {
                if (depth <= 64) {
                    sinTilt = aiSinQuarter[depth];
                }
                else {
                    sinTilt = aiSinQuarter[128 - depth];
                }
            }
            else if (depth - 128 <= 0x40) {
                sinTilt = -aiSinQuarter[depth - 128];
            }
            else {
                sinTilt = -aiSinQuarter[0x100 - depth];
            }
        }
        else if (iSkullTilt < -128) {
            if (-128 - iSkullTilt <= 0x40) {
                sinTilt = -aiSinQuarter[-128 - iSkullTilt];
            }
            else {
                sinTilt = -aiSinQuarter[iSkullTilt + 0x100];
            }
        }
        else {
            if (iSkullTilt > -65) {
                table = aiSinQuarter;
                goto LAB_0043c927;
            }
            sinTilt = aiSinQuarter[iSkullTilt + 128];
        }
    LAB_0043c934:
        sinTilt = -sinTilt;
    }
    else if (iSkullTilt <= 256) {
        if (iSkullTilt > 128) {
            if (iSkullTilt - 128 <= 0x40) {
                sinTilt = aiSinQuarter[iSkullTilt - 128];
            }
            else {
                table = aiSinQuarter + 0x100;
            LAB_0043c927:
                sinTilt = table[-iSkullTilt];
            }
            goto LAB_0043c934;
        }
        if (iSkullTilt <= 64) {
            sinTilt = aiSinQuarter[iSkullTilt];
        }
        else {
            sinTilt = aiSinQuarter[128 - iSkullTilt];
        }
    }
    else {
        depth = iSkullTilt % 256;
        if (depth > 128) {
            if (depth - 128 <= 0x40) {
                sinTilt = aiSinQuarter[depth - 128];
            }
            else {
                sinTilt = aiSinQuarter[0x100 - depth];
            }
            goto LAB_0043c934;
        }
        if (depth <= 64) {
            sinTilt = aiSinQuarter[depth];
        }
        else {
            sinTilt = aiSinQuarter[128 - depth];
        }
    }
    depth = (((int)sine >> 8) * radius) >> 8;
    sine = iSkullTilt + 64;
    if ((int)sine < 0) {
        if ((int)sine < -256) {
            sine = (int)(-iSkullTilt - 64U) >> 31;
            invScale = (((((-iSkullTilt - 0x40U) ^ sine) - sine) & 0xff) ^ sine) - sine;
            if (invScale <= 0x80) {
                if (invScale <= 64) {
                    negValue = aiSinQuarter[invScale];
                }
                else {
                    negValue = aiSinQuarter[0x80 - invScale];
                }
            }
            else if (invScale - 0x80 <= 0x40) {
                negValue = -aiSinQuarter[invScale - 0x80];
            }
            else {
                negValue = -aiSinQuarter[0x100 - invScale];
            }
        }
        else if ((int)sine < -128) {
            if (-192 - iSkullTilt <= 0x40) {
                negValue = -aiSinQuarter[-192 - iSkullTilt];
            }
            else {
                negValue = -aiSinQuarter[iSkullTilt + 320];
            }
        }
        else {
            if ((int)sine > -65) {
                table3 = aiSinQuarter - 64;
                goto LAB_0043cac7;
            }
            negValue = aiSinQuarter[iSkullTilt + 192];
        }
    }
    else if ((int)sine <= 256) {
        if ((int)sine <= 128) {
            if ((int)sine <= 64) {
                sine = aiSinQuarter[iSkullTilt + 64];
            }
            else {
                sine = aiSinQuarter[64 - iSkullTilt];
            }
            goto LAB_0043cad6;
        }
        if (iSkullTilt - 64 <= 0x40) {
            negValue = aiSinQuarter[iSkullTilt - 64];
        }
        else {
            table3 = aiSinQuarter + 192;
        LAB_0043cac7:
            negValue = table3[-iSkullTilt];
        }
    }
    else {
        sign = (int)sine >> 31;
        invScale = ((((sine ^ sign) - sign) & 0xff) ^ sign) - sign;
        if (invScale <= 0x80) {
            if (invScale <= 64) {
                sine = aiSinQuarter[invScale];
            }
            else {
                sine = aiSinQuarter[0x80 - invScale];
            }
            goto LAB_0043cad6;
        }
        if (invScale - 0x80 <= 0x40) {
            negValue = aiSinQuarter[invScale - 0x80];
        }
        else {
            negValue = aiSinQuarter[0x100 - invScale];
        }
    }
    sine = -negValue;
LAB_0043cad6:
    /* Distance to the viewer from the tilt: size */
    invScale = 0x10000000;
    dist = 0x10000 - ((((int)sine >> 8) * depth) >> 7);
    if (dist >= 16) {
        invScale = (int)(0x10000000 / (__int64)(dist >> 4));
    }
    obj->gob_xScale = invScale;
    obj->gob_yScale = invScale;
    obj->gob_xpos = pMorphina->gob_xpos + ((int)cosine >> 8) * radius;
    obj->gob_ypos = pMorphina->gob_ypos + ((int)sinTilt >> 8) * depth + iSkullOffsetY;
    cosine = obj->gob_flashTime - 1;
    obj->gob_flashTime = cosine;
    if ((int)cosine < 0) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        if ((int)angle > 16 && (int)angle < 112) {
            angle = obj->gob_pixc;
            /* Skulls in front are drawn twice, so they glow */
            obj->gob_pixc = 0x1f801c80;
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            obj->gob_pixc = angle;
        }
    }
    else {
        angle = (int)cosine >> 31;
        if (((((cosine ^ angle) - angle) & 1) ^ angle) != angle) {
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            return;
        }
        angle = obj->gob_pixc;
        obj->gob_pixc = 0x1d001d00;
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_pixc = angle;
    }
}

/* 0x43CBD0
   Only the skulls in front hurt Gex; a hit makes one vanish until the next round */
void CyanSkullClid(CyanSkull *obj, CollideInfo *clid)
{
    uint otherClass;
    uint otherArea;
    uint ownArea;

    if (clid->cld_small == 0) {
        return;
    }
    if (obj->gob_flashTime > 0) {
        return;
    }
    if (obj->skl_angle <= 16) {
        return;
    }
    if (obj->skl_angle >= 112) {
        return;
    }
    ownArea = obj->gob_phaClid->gxha_left & 0xffff;
    otherArea = obj->gob_phaClidWith->gxha_left & 0xffff;
    otherClass = (obj->gob_pgobClidWith->gob_flags & OB_CLDTYPE_MASK) >> 8;
    if (otherClass == 2) {
        if (bInvincibilityPowerUp == 0) {
            if (otherArea == ownArea || ownArea == 1) {
                PlayerTakeHit();
                return;
            }
            goto LAB_0043cc5c;
        }
        if (otherClass == 2) {
            if (otherArea != 3) {
                /* Gex broke it: empty frame */
                GOB_MakeSoundDefault((GXObject *)pMorphina, 277);
                obj->gob_currentFrameIndex = 0;
            }
            return;
        }
    }
    else {
    LAB_0043cc5c:
        if (bInvincibilityPowerUp != 0) {
            if (otherClass == 2) {
                if (otherArea != 3) {
                    /* Gex broke it: empty frame */
                    GOB_MakeSoundDefault((GXObject *)pMorphina, 277);
                    obj->gob_currentFrameIndex = 0;
                }
                return;
            }
        }
    }
    if (ownArea != 2 && otherArea != 1) {
        return;
    }
    if (otherArea != 3) {
        /* Gex broke it: empty frame */
        GOB_MakeSoundDefault((GXObject *)pMorphina, 277);
        obj->gob_currentFrameIndex = 0;
    }
}
