#include "gex.h"

/* 0x43B920
   Heap of skulls that rolls under Gex (type 259, whl_role = 0x100). The placed object only controls; it adds
   the visible one, pSkullWheel */
void SkullWheelInit(SkullWheel *obj, int bRemoved)
{
    if (obj->whl_role == 0x100) {
        if (bRemoved != 0) {
            pSkullWheel = NULL;
            return;
        }
        pSkullWheel = GOB_AddObject(OBT_SKULL_WHEEL,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData) ;
        if (pSkullWheel != NULL) {
            pSkullWheel->gob_currentFrameGroup = 0;
            pSkullWheel->gob_currentFrameIndex = 0;
            pSkullWheel->gob_doitFunc = NULL;
            if ((pSkullWheel != NULL) && (pMorphina != NULL)) {
                GOB_PutObjectInfrontOfObject(pSkullWheel,(GXObject *)pMorphina);
            }
        }
        bParallaxFollowsCamera = 0;
        obj->gob_currentFrameGroup = 0;
        obj->gob_drawFunc = NULL;
        bCameraFollowEnabled = 0;
        iWheelSpin = 1;
        iAutoscrollSpeedX = 1;
        GOB_SetObjectDisplayPriority((GXObject *)obj,0);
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
            else if (0x6400000 < iCameraX) {
                iWheelSpinAccl = -0x8000;
            }
        }
    }
    else {
        if (iWheelSpin < 1) {
            iWheelSpin += 0x8000;
        }
        else {
            iWheelSpin = iWheelSpin + -0x8000;
        }
        if ((-1 < iWheelSpin) && (iWheelSpin < 0x8000)) {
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
            if (iWheelSpin < 1) {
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
            nWheelFrameTicks = 0x1e;
        }
        else {
            nWheelFrameTicks = (int)(0x30000 / (__int64)((iWheelSpin ^ iWheelSpin >> 0x1f) - (iWheelSpin >> 0x1f))) * 2 ;
        }
        if (0x1e < nWheelFrameTicks) {
            nWheelFrameTicks = 0x1e;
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

    if (obj->skl_index == 0x80) {
        obj->gob_currentFrameGroup = 0;
        n = 0;
        angle = 0;
        obj->gob_currentFrameIndex = 0;
        obj->gob_drawFunc = NULL;
        obj->gob_clidFunc = NULL;
        ppSkull = apCyanSkulls;
        do {
            skull = (CyanSkull *) GOB_AddObject(OBT_CYAN_SKULL,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
            if (skull != NULL) {
                skull->skl_index = n;
                *ppSkull = skull;
                skull->skl_angle = angle;
                skull->skl_oldAngle = angle;
                skull->gob_currentFrameGroup = 0;
                skull->gob_currentFrameIndex = 0;
                skull->gob_doitFunc = NULL;
                if (ppSkull < apCyanSkulls + 4) {
                    if ((skull != NULL) && (pSkullWheel != NULL)) {
                        GOB_PutObjectInfrontOfObject((GXObject *)skull,pSkullWheel);
                    }
                }
                else if ((skull != NULL) && (pMorphina != NULL)) {
                    GOB_PutObjectBehindObject((GXObject *)skull,(GXObject *)pMorphina);
                }
            }
            angle += 0x2b;
            ppSkull++;
            n++;
        } while (ppSkull < apCyanSkulls + 6);
        GOB_SetObjectDisplayPriority((GXObject *)obj,0);
    }
}

/* 0x43BC80
   Moves all 6 skulls: rise, circle and tilt, fly outwards, fall. Also sorts them in front of and behind
   Morphina */
void CyanSkullDoit(CyanSkull *obj)
{
    CyanSkull **ppSkull;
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

    /* Order 2: up by 2 pixels per tick */
    if (bSkullsRise != 0) {
        if ((uTimer & 0xf) == 0) {
            SND_PlaySound2D(0x112,0xa0);
        }
        iSkullOffsetY = iSkullOffsetY + -0x20000;
        if (iSkullOffsetY < 1) {
            iSkullOffsetY = 0;
            bSkullsOrbit = 1;
            bSkullsRise = 0;
            bSkullsTilt = 1;
            /* Loops over all 6 skulls: &iWheelSpinMax = end of apCyanSkulls */
            ppSkull = apCyanSkulls;
            bSkullsWaitForAim = 0;
            pMorphina->mor_answer = 0xc9;
            do {
                skull = *ppSkull;
                ppSkull++;
                skull->gob_flashTime = 0;
            } while (ppSkull < apCyanSkulls + 6);
        }
    }
    /* Order 3: fall out of the screen */
    if (bSkullsFall != 0) {
        iSkullFallVel += iSkullFallAccl;
        iSkullOffsetY += iSkullFallVel;
        if (0xdc0000 < iSkullOffsetY) {
            ppSkull = apCyanSkulls;
            do {
                skull = *ppSkull;
                ppSkull++;
                skull->gob_currentFrameIndex = 0;
            } while (ppSkull < apCyanSkulls + 6);
            iSkullOffsetY = 0xdc0000;
            bSkullsFall = 0;
            pMorphina->mor_answer = 0xc9;
        }
    }
    /* The circle tilts back, then forward; at the end the skulls wait for a good angle */
    if (bSkullsTilt != 0) {
        if (bSkullTiltGrows == 0) {
            iSkullTilt--;
            if (iSkullTilt < -0x34) {
                iSkullTilt = -0x34;
                bSkullTiltGrows = 1;
            }
        }
        else {
            iSkullTilt++;
            if (0x34 < iSkullTilt) {
                iSkullTilt = 0x34;
                bSkullsWaitForAim = 1;
            }
        }
    }
    /* They fly outwards; at a radius of 200 the round is over */
    if (bSkullsShoot != 0) {
        iSkullRadiusVel += iSkullRadiusAccl;
        iSkullRadius += iSkullRadiusVel;
        if (0xc80000 < iSkullRadius) {
            ppSkull = apCyanSkulls;
            do {
                skull = *ppSkull;
                ppSkull++;
                skull->gob_currentFrameIndex = 0;
            } while (ppSkull < apCyanSkulls + 6);
            iSkullRadius = 0x180000;
            bSkullsShoot = 0;
            pMorphina->mor_answer = 0xc9;
        }
    }
    bOrbit = bSkullsOrbit;
    spin3 = iWheelSpin * 3;
    /* 4 of 256 angle steps per tick, more when the wheel is fast */
    step = 4;
    if (iWheelSpin < 0) {
        step = -4;
    }
    i = 0;
    do {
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
        flags2 = (flags2 * 2 ^ flags2) & OB2_WAS_IN_WATER ^ flags2;
        skull->gob_flags2 = flags2;
        skull->gob_flags2 = flags2 & ~OB2_IN_WATER;
        skull->skl_oldAngle = skull->skl_angle;
        if (((bOrbit != 0) && (skull->skl_angle = skull->skl_angle + (spin3 / 2 >> 0x10) + step, i == 0) ) && ((uTimer & 0xf) == 0)) {
            SND_PlaySound2D(0x113,0xc0);
        }
        newAngle = skull->skl_angle & 0xff;
        skull->skl_angle = newAngle;
        angle = skull->skl_oldAngle;
        /* A skull passes one of the 2 sides: new drawing order for all 6 */
        if ((angle < 0xc9) || (0x31 < newAngle)) {
            if ((angle < 0x32) && (200 < newAngle)) {
                if (((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 2) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 1) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 3) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 3) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 5) % 6] != NULL) && (pMorphina != NULL)) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 5) % 6],(GXObject *)pMorphina);
                }
                if (((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL) && (pMorphina != NULL)) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 4) % 6],(GXObject *)pMorphina);
                }
                other = (GXObject *)apCyanSkulls[i % 6];
                goto joined_r0x0043c14e;
            }
            if (0x7f < angle) {
LAB_0043c289:
                if (0x7f < newAngle) goto LAB_0043c390;
                if (((GXObject *)apCyanSkulls[(i + 5) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 5) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 4) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[i % 6] != NULL) && (pSkullWheel != NULL) ) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[i % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL) && (pMorphina != NULL)) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 2) % 6],(GXObject *)pMorphina);
                }
                if (((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL) && (pMorphina != NULL)) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 1) % 6],(GXObject *)pMorphina);
                }
                other = (GXObject *)apCyanSkulls[(i + 3) % 6];
joined_r0x0043c37a:
                if (other == NULL) goto LAB_0043c390;
                goto joined_r0x0043c384;
            }
            if (0x7f < newAngle) {
                if (((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 4) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 3) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 3) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 5) % 6] != NULL) && (pSkullWheel != NULL)) {
                    GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 5) % 6],pSkullWheel);
                }
                if (((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL) && (pMorphina != NULL)) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 1) % 6],(GXObject *)pMorphina);
                }
                if (((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL) && (pMorphina != NULL)) {
                    GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 2) % 6],(GXObject *)pMorphina);
                }
                other = (GXObject *)apCyanSkulls[i % 6];
                goto joined_r0x0043c37a;
            }
            if (0x7f < angle) goto LAB_0043c289;
        }
        else {
            if (((GXObject *)apCyanSkulls[(i + 1) % 6] != NULL) && (pSkullWheel != NULL)) {
                GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 1) % 6],pSkullWheel);
            }
            if (((GXObject *)apCyanSkulls[(i + 2) % 6] != NULL) && (pSkullWheel != NULL)) {
                GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[(i + 2) % 6],pSkullWheel);
            }
            if (((GXObject *)apCyanSkulls[i % 6] != NULL) && (pSkullWheel != NULL))
            {
                GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[i % 6],pSkullWheel);
            }
            if (((GXObject *)apCyanSkulls[(i + 4) % 6] != NULL) && (pMorphina != NULL)) {
                GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 4) % 6],(GXObject *)pMorphina);
            }
            if (((GXObject *)apCyanSkulls[(i + 3) % 6] != NULL) && (pMorphina != NULL)) {
                GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[(i + 3) % 6],(GXObject *)pMorphina);
            }
            other = (GXObject *)apCyanSkulls[(i + 5) % 6];
joined_r0x0043c14e:
            if (other != NULL) {
joined_r0x0043c384:
                if ((GXObject *)pMorphina != NULL) {
                    GOB_PutObjectBehindObject(other,(GXObject *)pMorphina);
                }
            }
        }
LAB_0043c390:
        /* A skull is right in front (angle 64): turn all so that it is exact, then shoot */
        if (bSkullsWaitForAim != 0) {
            angle = skull->skl_angle;
            if (angle < 0x40) {
LAB_0043c3c1:
                if ((skull->skl_oldAngle < 0x40) || (99 < skull->skl_oldAngle)) goto LAB_0043c461;
            }
            else if ((99 < angle) || (0x3f < skull->skl_oldAngle)) {
                if (0x3f < angle) goto LAB_0043c461;
                goto LAB_0043c3c1;
            }
            ppSkull = apCyanSkulls;
            bSkullsWaitForAim = 0;
            do {
                (*ppSkull)->skl_angle = (*ppSkull)->skl_angle - (angle + -0x40);
                newAngle2 = ((GXObject *)*ppSkull)->gob_work1;
                if ((-1 < newAngle2) && (newAngle2 < 0x80)) {
                    GOB_SetObjectDisplayPriority((GXObject *)*ppSkull,8);
                }
                ppSkull++;
            } while (ppSkull < apCyanSkulls + 6);
            bSkullTiltGrows = 0;
            bSkullsOrbit = 0;
            bSkullsTilt = 0;
            bSkullsShoot = 1;
            pMorphina->mor_answer = 200;
            iSkullRadiusVel = -0x30000;
            iSkullRadiusAccl = 0x4000;
        }
LAB_0043c461:
        if (skull->gob_platHitType == -1) {
            skull->gob_platform = NULL;
        }
        skull->gob_platHitType = -1;
        i++;
        if (5 < i) {
            return;
        }
    } while (true);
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
    cosine = (iWheelSpin << 3) >> 0x1f;
    if ((int)angle < 0) {
        if ((int)angle < -0x100) {
            sine = (int)-angle >> 0x1f;
            radius = ((-angle ^ sine) - sine & 0xff ^ sine) - sine;
            if (radius < 0x81) {
                if (radius < 0x41) {
                    sine = aiSinQuarter[radius];
                }
                else {
                    sine = aiSinQuarter[128 - radius];
                }
            }
            else if (radius + -0x80 < 0x41) {
                sine = -aiSinQuarter[radius - 128];
            }
            else {
                sine = -aiSinQuarter[256 - radius];
            }
        }
        else if ((int)angle < -0x80) {
            if ((int)(-0x80 - angle) < 0x41) {
                sine = -aiSinQuarter[-128 - angle];
            }
            else {
                sine = -aiSinQuarter[angle + 256];
            }
        }
        else {
            if (-0x41 < (int)angle) {
                table = aiSinQuarter;
                goto LAB_0043c610;
            }
            sine = aiSinQuarter[angle + 128];
        }
LAB_0043c61b:
        sine = -sine;
    }
    else if ((int)angle < 0x101) {
        if (0x80 < (int)angle) {
            if ((int)(angle - 0x80) < 0x41) {
                sine = aiSinQuarter[angle - 128];
            }
            else {
                table = (aiSinQuarter + 256);
LAB_0043c610:
                sine = table[-angle];
            }
            goto LAB_0043c61b;
        }
        if ((int)angle < 0x41) {
            sine = aiSinQuarter[angle];
        }
        else {
            sine = aiSinQuarter[128 - angle];
        }
    }
    else {
        sine = (int)angle >> 0x1f;
        radius = ((angle ^ sine) - sine & 0xff ^ sine) - sine;
        if (0x80 < radius) {
            if (radius + -0x80 < 0x41) {
                sine = aiSinQuarter[radius - 128];
            }
            else {
                sine = aiSinQuarter[256 - radius];
            }
            goto LAB_0043c61b;
        }
        if (radius < 0x41) {
            sine = aiSinQuarter[radius];
        }
        else {
            sine = aiSinQuarter[128 - radius];
        }
    }
    radius = (int)(iSkullRadius + ((iWheelSpin << 3 ^ cosine) - cosine)) >> 8;
    cosine = angle + 0x40;
    if ((int)cosine < 0) {
        if ((int)cosine < -0x100) {
            cosine = (int)(-angle - 0x40) >> 0x1f;
            depth = ((-angle - 0x40 ^ cosine) - cosine & 0xff ^ cosine) - cosine;
            if (depth < 0x81) {
                if (depth < 0x41) {
                    negValue = aiSinQuarter[depth];
                }
                else {
                    depth *= 4;
                    table = (int *)(aiSinQuarter + 128);
LAB_0043c78e:
                    negValue = *(int *)((int)table - depth);
                }
            }
            else if (depth + -0x80 < 0x41) {
                negValue = -aiSinQuarter[depth - 128];
            }
            else {
                negValue = -aiSinQuarter[256 - depth];
            }
        }
        else if ((int)cosine < -0x80) {
            if ((int)(-0xc0 - angle) < 0x41) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negValue = -aiSinQuarter[-192 - angle];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negValue = -aiSinQuarter[angle + 320] ;
            }
        }
        else {
            if (-0x41 < (int)cosine) {
                depth = angle * 4;
                table = (int *)(aiSinQuarter - 64);
                goto LAB_0043c78e;
            }
            negValue = aiSinQuarter[angle + 192];
        }
LAB_0043c792:
        cosine = -(int)negValue;
    }
    else if ((int)cosine < 0x101) {
        if (0x80 < (int)cosine) {
            if ((int)(angle - 0x40) < 0x41) {
                negValue = aiSinQuarter[angle - 64];
            }
            else {
                negValue = aiSinQuarter[192 - angle];
            }
            goto LAB_0043c792;
        }
        if ((int)cosine < 0x41) {
            cosine = aiSinQuarter[angle + 0x40];
        }
        else {
            cosine = aiSinQuarter[0x40 - angle];
        }
    }
    else {
        sinTilt = (int)cosine >> 0x1f;
        depth = ((cosine ^ sinTilt) - sinTilt & 0xff ^ sinTilt) - sinTilt;
        if (0x80 < depth) {
            if (0x40 < depth + -0x80) {
                depth *= 4;
                table = (aiSinQuarter + 256);
                goto LAB_0043c78e;
            }
            negValue = aiSinQuarter[depth - 128];
            goto LAB_0043c792;
        }
        if (depth < 0x41) {
            cosine = aiSinQuarter[depth];
        }
        else {
            cosine = aiSinQuarter[128 - depth];
        }
    }
    if (iSkullTilt < 0) {
        if (iSkullTilt < -0x100) {
            sinTilt = -iSkullTilt >> 0x1f;
            depth = ((-iSkullTilt ^ sinTilt) - sinTilt & 0xff ^ sinTilt) - sinTilt;
            if (depth < 0x81) {
                if (depth < 0x41) {
                    sinTilt = aiSinQuarter[depth];
                }
                else {
                    sinTilt = aiSinQuarter[128 - depth];
                }
            }
            else if (depth + -0x80 < 0x41) {
                sinTilt = -aiSinQuarter[depth - 128];
            }
            else {
                sinTilt = -aiSinQuarter[256 - depth];
            }
        }
        else if (iSkullTilt < -0x80) {
            if (-0x80 - iSkullTilt < 0x41) {
                sinTilt = -aiSinQuarter[-128 - iSkullTilt];
            }
            else {
                sinTilt = -aiSinQuarter[iSkullTilt + 256];
            }
        }
        else {
            if (-0x41 < iSkullTilt) {
                table = aiSinQuarter;
                goto LAB_0043c927;
            }
            sinTilt = aiSinQuarter[iSkullTilt + 128];
        }
LAB_0043c934:
        sinTilt = -sinTilt;
    }
    else if (iSkullTilt < 0x101) {
        if (0x80 < iSkullTilt) {
            if (iSkullTilt + -0x80 < 0x41) {
                sinTilt = aiSinQuarter[iSkullTilt - 128];
            }
            else {
                table = (aiSinQuarter + 256);
LAB_0043c927:
                sinTilt = table[-iSkullTilt];
            }
            goto LAB_0043c934;
        }
        if (iSkullTilt < 0x41) {
            sinTilt = aiSinQuarter[iSkullTilt];
        }
        else {
            sinTilt = aiSinQuarter[128 - iSkullTilt];
        }
    }
    else {
        sinTilt = iSkullTilt >> 0x1f;
        depth = ((iSkullTilt ^ sinTilt) - sinTilt & 0xff ^ sinTilt) - sinTilt;
        if (0x80 < depth) {
            if (depth + -0x80 < 0x41) {
                sinTilt = aiSinQuarter[depth - 128];
            }
            else {
                sinTilt = aiSinQuarter[256 - depth];
            }
            goto LAB_0043c934;
        }
        if (depth < 0x41) {
            sinTilt = aiSinQuarter[depth];
        }
        else {
            sinTilt = aiSinQuarter[128 - depth];
        }
    }
    depth = ((int)sine >> 8) * radius >> 8;
    sine = iSkullTilt + 0x40;
    if ((int)sine < 0) {
        if ((int)sine < -0x100) {
            sine = (int)(-iSkullTilt - 0x40U) >> 0x1f;
            invScale = ((-iSkullTilt - 0x40U ^ sine) - sine & 0xff ^ sine) - sine;
            if (invScale < 0x81) {
                if (invScale < 0x41) {
                    negValue = aiSinQuarter[invScale];
                }
                else {
                    negValue = aiSinQuarter[128 - invScale];
                }
            }
            else if (invScale + -0x80 < 0x41) {
                negValue = -aiSinQuarter[invScale - 128];
            }
            else {
                negValue = -aiSinQuarter[256 - invScale];
            }
        }
        else if ((int)sine < -0x80) {
            if (-0xc0 - iSkullTilt < 0x41) {
                negValue = -aiSinQuarter[-192 - iSkullTilt];
            }
            else {
                negValue = -aiSinQuarter[iSkullTilt + 320];
            }
        }
        else {
            if (-0x41 < (int)sine) {
                table3 = (aiSinQuarter - 64);
                goto LAB_0043cac7;
            }
            negValue = aiSinQuarter[iSkullTilt + 192];
        }
    }
    else if ((int)sine < 0x101) {
        if ((int)sine < 0x81) {
            if ((int)sine < 0x41) {
                sine = aiSinQuarter[iSkullTilt + 0x40];
            }
            else {
                sine = aiSinQuarter[0x40 - iSkullTilt];
            }
            goto LAB_0043cad6;
        }
        if (iSkullTilt + -0x40 < 0x41) {
            negValue = aiSinQuarter[iSkullTilt - 64];
        }
        else {
            table3 = (int *)(aiSinQuarter + 192);
LAB_0043cac7:
            negValue = *(int *)((int)table3 + iSkullTilt * -4);
        }
    }
    else {
        sign = (int)sine >> 0x1f;
        invScale = ((sine ^ sign) - sign & 0xff ^ sign) - sign;
        if (invScale < 0x81) {
            if (invScale < 0x41) {
                sine = aiSinQuarter[invScale];
            }
            else {
                sine = aiSinQuarter[128 - invScale];
            }
            goto LAB_0043cad6;
        }
        if (invScale + -0x80 < 0x41) {
            negValue = aiSinQuarter[invScale - 128];
        }
        else {
            negValue = aiSinQuarter[256 - invScale];
        }
    }
    sine = -(int)negValue;
LAB_0043cad6:
    /* Distance to the viewer from the tilt: size */
    invScale = 0x10000000;
    dist = 0x10000 - (((int)sine >> 8) * depth >> 7);
    if (0xf < dist) {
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
        if ((0x10 < (int)angle) && ((int)angle < 0x70)) {
            angle = obj->gob_pixc;
            /* Skulls in front are drawn twice, so they glow */
            obj->gob_pixc = 0x1f801c80;
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            obj->gob_pixc = angle;
            return;
        }
    }
    else {
        angle = (int)cosine >> 0x1f;
        if (((cosine ^ angle) - angle & 1 ^ angle) != angle) {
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
    if (0 < obj->gob_flashTime) {
        return;
    }
    if (obj->skl_angle < 0x11) {
        return;
    }
    if (0x6f < obj->skl_angle) {
        return;
    }
    ownArea = obj->gob_phaClid->gxha_left & 0xffff;
    otherArea = obj->gob_phaClidWith->gxha_left & 0xffff;
    otherClass = (obj->gob_pgobClidWith->gob_flags & OB_CLDTYPE_MASK) >> 8;
    if (otherClass == 2) {
        if (bInvincibilityPowerUp == 0) {
            if ((otherArea == ownArea) || (ownArea == 1)) {
                PlayerTakeHit();
                return;
            }
            goto LAB_0043cc5c;
        }
LAB_0043cc66:
        if (otherClass == 2) goto LAB_0043cc75;
    }
    else {
LAB_0043cc5c:
        if (bInvincibilityPowerUp != 0) goto LAB_0043cc66;
    }
    if ((ownArea != 2) && (otherArea != 1)) {
        return;
    }
LAB_0043cc75:
    if (otherArea != 3) {
        /* Gex broke it: empty frame */
        GOB_MakeSoundDefault((GXObject *)pMorphina,0x115);
        obj->gob_currentFrameIndex = 0;
    }
}
