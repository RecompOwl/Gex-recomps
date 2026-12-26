#include "gex.h"

/* 0x52920
   Heap of skulls that rolls under Gex (type 259). The placed object (WHEEL_CONTROLLER) only controls; it adds
   the visible one, pSkullWheel */
void SkullWheelInit(SkullWheel *obj, int bRemoved)
{
    if (obj->whl_role != WHEEL_CONTROLLER) {
        return;
    }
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
    iWheelSpin = WHEEL_STANDS;
    iAutoscrollSpeedX = WHEEL_STANDS;
    GOB_SetObjectDisplayPriority((GXObject *)obj, 0);
}

/* The next picture of the wheel, sooner with more speed */
static void SkullWheelAnimate(void)
{
    nWheelFrameTicks--;
    if (nWheelFrameTicks >= 0) {
        return;
    }
    if (iWheelSpin != 0) {
        pSkullWheel->gob_currentFrameIndex += iWheelSpin > 0 ? 1 : -1;
    }
    if (pSkullWheel->gob_currentFrameIndex == -1) {
        pSkullWheel->gob_currentFrameIndex = NUM_WHEEL_FRAMES - 1;
    }
    else if (pSkullWheel->gob_currentFrameIndex == NUM_WHEEL_FRAMES) {
        pSkullWheel->gob_currentFrameIndex = 0;
    }
    if (iWheelSpin == 0) {
        nWheelFrameTicks = TICKS_PER_SECOND;
    }
    else {
        /* Two ticks for each time that the speed fits into 3 pixels */
        nWheelFrameTicks = min(GEX_POS(3) / abs(iWheelSpin) * 2, TICKS_PER_SECOND);
    }
}

/* 0x52A58
   Speed of the wheel = speed of the camera. It turns back at camera x = 320 and 1600 */
void SkullWheelDoit(SkullWheel *obj)
{
    if (bWheelStopping != 0) {
        iWheelSpin += iWheelSpin > 0 ? GEX_POS(-0.5) : GEX_POS(0.5);
        if (iWheelSpin >= 0 && iWheelSpin < GEX_POS(0.5)) {
            bCameraFollowEnabled = 0;
            iWheelSpin = WHEEL_STANDS;
            bWheelStopping = 0;
            bWheelSpins = 0;
        }
    }
    else if (bWheelSpins != 0) {
        iWheelSpin += iWheelSpinAccl;
        bCameraFollowEnabled = 1;
        if (iWheelSpin > iWheelSpinMax) {
            iWheelSpin = iWheelSpinMax;
        }
        else if (iWheelSpin < -iWheelSpinMax) {
            iWheelSpin = -iWheelSpinMax;
        }
        if (iCameraX < GEX_POS(320)) {
            iWheelSpinAccl = GEX_POS(0.5);
        }
        else if (iCameraX > GEX_POS(1600)) {
            iWheelSpinAccl = GEX_POS(-0.5);
        }
    }
    SkullWheelAnimate();
    /* Moves the camera */
    iAutoscrollSpeedX = iWheelSpin;
    iParallaxX += iWheelSpin;
}

/* 0x52D34
   The wheel stays at the middle of the screen */
void SkullWheelDraw(SkullWheel *obj)
{
    pSkullWheel->gob_xpos = iCameraX + SCREEN_MIDDLE_X;
    pSkullWheel->gob_ypos = GEX_POS(225);
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x52D80
   Skulls around Morphina (type 261). The placed object (SKULL_CONTROLLER) adds them.
   skl_angle = angle 0-255 (0-127 in front of her), skl_oldAngle = angle one tick before */
void CyanSkullInit(CyanSkull *obj, int bRemoved)
{
    CyanSkull *skull;
    int i;

    if (obj->skl_index != SKULL_CONTROLLER) {
        return;
    }
    obj->gob_currentFrameGroup = 0;
    obj->gob_currentFrameIndex = 0;
    obj->gob_drawFunc = NULL;
    obj->gob_clidFunc = NULL;
    for (i = 0; i < NUM_SKULLS; i++) {
        skull = (CyanSkull *)GOB_AddObject(OBT_CYAN_SKULL, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
        if (skull != NULL) {
            skull->skl_index = i;
            apCyanSkulls[i] = skull;
            skull->skl_angle = i * SKULL_ANGLE_STEP;
            skull->skl_oldAngle = i * SKULL_ANGLE_STEP;
            skull->gob_currentFrameGroup = 0;
            skull->gob_currentFrameIndex = SKULL_FRAME_EMPTY;
            skull->gob_doitFunc = NULL;
            SKULL_PutInCircle(i);
        }
    }
    GOB_SetObjectDisplayPriority((GXObject *)obj, 0);
}

/* Draws skull n (modulo 6) in front of the wheel */
static void PutSkullInFront(int n)
{
    if (apCyanSkulls[n % 6] != NULL && pSkullWheel != NULL) {
        GOB_PutObjectInfrontOfObject((GXObject *)apCyanSkulls[n % 6], pSkullWheel);
    }
}

/* Draws skull n (modulo 6) behind Morphina */
static void PutSkullBehind(int n)
{
    if (apCyanSkulls[n % 6] != NULL && pMorphina != NULL) {
        GOB_PutObjectBehindObject((GXObject *)apCyanSkulls[n % 6], (GXObject *)pMorphina);
    }
}

/* Order 2 of Morphina: up by 2 pixels per tick */
static void SkullsRise(void)
{
    int i;

    SND_PlaySound2D(SFX_SKULLS_RISE, 160);
    iSkullOffsetY -= GEX_POS(2);
    if (iSkullOffsetY <= 0) {
        iSkullOffsetY = 0;
        bSkullsOrbit = 1;
        bSkullsRise = 0;
        bSkullsTilt = 1;
        bSkullsWaitForAim = 0;
        pMorphina->mor_answer = MOA_DONE;
        for (i = 0; i < NUM_SKULLS; i++) {
            apCyanSkulls[i]->gob_flashTime = 0;
        }
    }
}

static void SkullsHide(void)
{
    int i;

    for (i = 0; i < NUM_SKULLS; i++) {
        apCyanSkulls[i]->gob_currentFrameIndex = SKULL_FRAME_EMPTY;
    }
}

/* Order 3: fall out of the screen */
static void SkullsFall(void)
{
    iSkullFallVel += iSkullFallAccl;
    iSkullOffsetY += iSkullFallVel;
    if (iSkullOffsetY > SKULLS_BELOW_SCREEN) {
        SkullsHide();
        iSkullOffsetY = SKULLS_BELOW_SCREEN;
        bSkullsFall = 0;
        pMorphina->mor_answer = MOA_DONE;
    }
}

/* The circle tilts back, then forward; at the end the skulls wait for a good angle */
static void SkullsTilt(void)
{
    if (bSkullTiltGrows == 0) {
        iSkullTilt--;
        if (iSkullTilt < -SKULL_MAX_TILT) {
            iSkullTilt = -SKULL_MAX_TILT;
            bSkullTiltGrows = 1;
        }
    }
    else {
        iSkullTilt++;
        if (iSkullTilt > SKULL_MAX_TILT) {
            iSkullTilt = SKULL_MAX_TILT;
            bSkullsWaitForAim = 1;
        }
    }
}

/* They fly outwards; at a radius of 200 the round is over */
static void SkullsShoot(void)
{
    iSkullRadiusVel += iSkullRadiusAccl;
    iSkullRadius += iSkullRadiusVel;
    if (iSkullRadius > GEX_POS(200)) {
        SkullsHide();
        iSkullRadius = SKULL_START_RADIUS;
        bSkullsShoot = 0;
        pMorphina->mor_answer = MOA_DONE;
    }
}

/* Drawing order of the 6 skulls, counted from the one that passes a side: 3 in front of the wheel, 3 behind Morphina */
typedef struct SkullOrder {
    byte sko_front[3];
    byte sko_behind[3];
} SkullOrder;

static const SkullOrder oSkullsForwardAtZero = {{1, 2, 0}, {4, 3, 5}};
static const SkullOrder oSkullsBackAtZero = {{2, 1, 3}, {5, 4, 0}};
static const SkullOrder oSkullsForwardAtHalf = {{4, 3, 5}, {1, 2, 0}};
static const SkullOrder oSkullsBackAtHalf = {{5, 4, 0}, {2, 1, 3}};

/* Skull i passes one of the 2 sides, or turns back there: new drawing order for all */
static void SkullsSort(int i, int oldAngle, int angle)
{
    const SkullOrder *order;
    int n;

    if (oldAngle > 200 && angle < 50) {
        order = &oSkullsForwardAtZero;
    }
    else if (oldAngle < 50 && angle > 200) {
        order = &oSkullsBackAtZero;
    }
    else if (oldAngle < DEGREES(180) && angle >= DEGREES(180)) {
        order = &oSkullsForwardAtHalf;
    }
    else if (oldAngle >= DEGREES(180) && angle < DEGREES(180)) {
        order = &oSkullsBackAtHalf;
    }
    else {
        return;
    }
    for (n = 0; n < 3; n++) {
        PutSkullInFront(i + order->sko_front[n]);
    }
    for (n = 0; n < 3; n++) {
        PutSkullBehind(i + order->sko_behind[n]);
    }
}

/* 1 = a skull passes the front of the circle, in one of the two directions */
static int SkullPassesFront(int oldAngle, int angle)
{
    return (angle < DEGREES(90) && oldAngle >= DEGREES(90) && oldAngle < 100) ||
           (angle >= DEGREES(90) && angle < 100 && oldAngle < DEGREES(90));
}

/* Turns all skulls back by the angle error, so that one is exactly in front, and lets them fly */
static void SkullsStartShooting(int error)
{
    int i;

    bSkullsWaitForAim = 0;
    for (i = 0; i < NUM_SKULLS; i++) {
        apCyanSkulls[i]->skl_angle -= error;
        if (apCyanSkulls[i]->skl_angle >= 0 && apCyanSkulls[i]->skl_angle < DEGREES(180)) {
            GOB_SetObjectDisplayPriority((GXObject *)apCyanSkulls[i], LAYER_FRONT - 1);
        }
    }
    bSkullTiltGrows = 0;
    bSkullsOrbit = 0;
    bSkullsTilt = 0;
    bSkullsShoot = 1;
    pMorphina->mor_answer = MOA_SKULLS_FLY;
    /* A little inwards first */
    iSkullRadiusVel = GEX_POS(-3);
    iSkullRadiusAccl = GEX_POS(0.25);
}

/* 0x52EB4
   Moves all skulls: rise, circle and tilt, fly outwards, fall. Also sorts them in front of and behind Morphina */
void CyanSkullDoit(CyanSkull *obj)
{
    CyanSkull *skull;
    int step;
    int bOrbit;
    int i;

    if (pMorphina == NULL) {
        /* They circle around her. The original crashes without her */
        return;
    }
    if (bSkullsRise != 0) {
        SkullsRise();
    }
    if (bSkullsFall != 0) {
        SkullsFall();
    }
    if (bSkullsTilt != 0) {
        SkullsTilt();
    }
    if (bSkullsShoot != 0) {
        SkullsShoot();
    }
    bOrbit = bSkullsOrbit;
    /* 4 of 256 angle steps per tick, more when the wheel is fast */
    step = iWheelSpin < 0 ? -4 : 4;
    step += GEX_POS_PIXEL(iWheelSpin * 3 / 2);
    for (i = 0; i < NUM_SKULLS; i++) {
        skull = apCyanSkulls[i];
        GOB_SaveOldState((GXObject *)skull);
        skull->skl_oldAngle = skull->skl_angle;
        if (bOrbit != 0) {
            skull->skl_angle += step;
            if (i == 0) {
                SND_PlaySound2D(SFX_SKULLS_CIRCLE, 192);
            }
        }
        skull->skl_angle &= DEGREES(360) - 1;
        SkullsSort(i, skull->skl_oldAngle, skull->skl_angle);
        if (bSkullsWaitForAim != 0 && SkullPassesFront(skull->skl_oldAngle, skull->skl_angle)) {
            SkullsStartShooting(skull->skl_angle - DEGREES(90));
        }
        GOB_ResetPlatformHit((GXObject *)skull);
    }
}

/* 0x53B78
   Place and size of a skull on the tilted circle */
void CyanSkullDraw(CyanSkull *obj)
{
    int angle;
    int radius;
    int depth;
    int dist;
    int scale;
    uint savedPixc;

    if (pMorphina == NULL) {
        return;
    }
    angle = obj->skl_angle;
    /* A larger circle when the wheel is fast */
    radius = iSkullRadius + abs(iWheelSpin << 3);
    depth = FIXED_MUL(UTL_Sin(angle), radius);
    /* The nearer to the viewer, the larger */
    dist = FIXED(1) - (FIXED_MUL(UTL_Cos(iSkullTilt), depth) >> 7);
    scale = dist < 16 ? FIXED_INVERSE_MAX : FIXED_INVERSE(dist);
    obj->gob_xScale = scale;
    obj->gob_yScale = scale;
    obj->gob_xpos = pMorphina->gob_xpos + FIXED_MUL(UTL_Cos(angle), radius);
    obj->gob_ypos = pMorphina->gob_ypos + FIXED_MUL(UTL_Sin(iSkullTilt), depth) + iSkullOffsetY;
    obj->gob_flashTime--;
    if (obj->gob_flashTime < 0) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        if (SKULL_IS_IN_FRONT(angle)) {
            /* Drawn twice, so it glows */
            savedPixc = obj->gob_pixc;
            obj->gob_pixc = PIXC_GLOW_HALF;
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            obj->gob_pixc = savedPixc;
        }
    }
    else if (obj->gob_flashTime % 2 != 0) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
    else {
        /* Hit: flashes every second frame */
        savedPixc = obj->gob_pixc;
        obj->gob_pixc = PIXC_DOUBLE_BRIGHT;
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_pixc = savedPixc;
    }
}

/* 0x54D4C
   Only the skulls in front hurt Gex; a hit makes one vanish until the next round */
void CyanSkullClid(CyanSkull *obj, CollideInfo *clid)
{
    int ownArea;
    int otherArea;
    bool bPlayer;

    if (clid->cld_small == 0 || obj->gob_flashTime > 0 || !SKULL_IS_IN_FRONT(obj->skl_angle)) {
        return;
    }
    ownArea = HIT_AREA_TYPE(obj->gob_phaClid);
    otherArea = HIT_AREA_TYPE(obj->gob_phaClidWith);
    bPlayer = CLD_TYPE(obj->gob_pgobClidWith->gob_flags) == CLD_TYPE(OB_CLD_PLAYER);
    if (bPlayer && bInvincibilityPowerUp == 0 && (otherArea == ownArea || ownArea == HA_ATTACK)) {
        PlayerTakeHit();
        return;
    }
    if ((bPlayer && bInvincibilityPowerUp != 0) || ownArea == HA_VULNERABLE || otherArea == HA_ATTACK) {
        if (otherArea != HA_MOUTH) {
            /* Gex broke it */
            GOB_MakeSoundDefault((GXObject *)pMorphina, SFX_SKULL_BREAKS);
            obj->gob_currentFrameIndex = SKULL_FRAME_EMPTY;
        }
    }
}
