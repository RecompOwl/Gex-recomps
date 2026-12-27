/* Breakout: the targets, and the two characters that fly over the screen now and then */
#include "gex_breakout.h"

#define TARGET_SPEED GEX_POS(3)
#define TARGET_SWING_STEPS 5
#define TARGET_ANGLE_SPEED 3
#define FULL_CIRCLE 256
/* A target that moves at random stays inside of this */
#define TARGET_LEFT GEX_POS(10)
#define TARGET_RIGHT GEX_POS(310)
#define TARGET_TOP GEX_POS(20)
#define TARGET_BOTTOM GEX_POS(160)

#define DROPPER_WAIT_TICKS 150
#define DROPPER_LONGEST_WAIT 800
#define DROPPER_FIRST_Y 40
#define DROPPER_Y_RANGE 110
/* Ticks on the screen until the arm moves, and until the target falls */
#define DROPPER_ARM_TICK 25
#define DROPPER_DROP_TICK 26
/* Frames 0 to 2: flies. 3 to 5: drops a target */
#define DROPPER_FLY_FRAMES 3
#define DROPPER_FRAME_DROP 3
#define DROPPER_FRAMES 6

#define BONUS_WAIT_TICKS 400
#define BONUS_LONGEST_WAIT 2400
#define BONUS_FRAMES 4

/* A flash after a hit, from the last entry to the first one */
static const uint auHitFlashPixc[] = {0x0b810881, 0x0f810c81, 0x13811081, 0x0f810c81, 0x13811081, 0x17811481,
                                      0x1b811881, 0x17811481, 0x1f811c81, 0x1b811881, 0x1f811c81};

/* Way of this tick: 5 ticks in one direction, then 5 in the other one */
static int EXT_NextSwing(ExtraObject *obj)
{
    if (obj->xob_step >= TARGET_SWING_STEPS) {
        obj->xob_step = -TARGET_SWING_STEPS;
    }
    return obj->xob_step++ < 0 ? -TARGET_SPEED : TARGET_SPEED;
}

/* 0x01014 */
static bool EXT_TargetMoveSideways(ExtraObject *obj)
{
    obj->xob_x += EXT_NextSwing(obj);
    return true;
}

/* 0x01074 */
static bool EXT_TargetMoveUpDown(ExtraObject *obj)
{
    obj->xob_y += EXT_NextSwing(obj);
    return true;
}

/* direction: 1 = clockwise, -1 = counterclockwise */
static void EXT_TargetMoveInCircle(ExtraObject *obj, int direction)
{
    if (obj->xob_xStart == 0) {
        obj->xob_xStart = obj->xob_x;
        obj->xob_yStart = obj->xob_y;
        obj->xob_step = UTL_ReallyRandom(FULL_CIRCLE);
        obj->xob_radius = 10 + UTL_ReallyRandom(8);
    }
    obj->xob_x = obj->xob_xStart + direction * obj->xob_radius * UTL_Cos(obj->xob_step);
    obj->xob_y = obj->xob_yStart + obj->xob_radius * UTL_Sin(obj->xob_step);
    obj->xob_step += TARGET_ANGLE_SPEED;
    if (obj->xob_step >= FULL_CIRCLE) {
        obj->xob_step = 0;
    }
}

/* 0x010D4 */
static bool EXT_TargetMoveClockwise(ExtraObject *obj)
{
    EXT_TargetMoveInCircle(obj, 1);
    return true;
}

/* 0x01984 */
static bool EXT_TargetMoveCounterclockwise(ExtraObject *obj)
{
    EXT_TargetMoveInCircle(obj, -1);
    return true;
}

/* 0x02234 */
static bool EXT_TargetMoveRandom(ExtraObject *obj)
{
    static const int aiSteps[8] = {0, GEX_POS(1), GEX_POS(2), GEX_POS(3), 0, GEX_POS(-1), GEX_POS(-2), GEX_POS(-3)};

    obj->xob_x += aiSteps[UTL_ReallyRandom(COUNT_OF(aiSteps))];
    obj->xob_y += aiSteps[UTL_ReallyRandom(COUNT_OF(aiSteps))];
    if (obj->xob_y > TARGET_BOTTOM) {
        obj->xob_y -= GEX_POS(4);
    }
    if (obj->xob_y < TARGET_TOP) {
        obj->xob_y += GEX_POS(4);
    }
    /* This is still the first screen: a target of the second one wanders there */
    if (obj->xob_x > TARGET_RIGHT) {
        obj->xob_x -= GEX_POS(4);
    }
    if (obj->xob_x < TARGET_LEFT) {
        obj->xob_x += GEX_POS(4);
    }
    return true;
}

/* Each target gets one of the five movements (0x1D450) */
ExtraObjectFunc *EXT_ChooseTargetMove(void)
{
    static ExtraObjectFunc *const apfnMoves[] = {EXT_TargetMoveSideways, EXT_TargetMoveUpDown, EXT_TargetMoveClockwise,
                                                 EXT_TargetMoveCounterclockwise, EXT_TargetMoveRandom};

    return apfnMoves[UTL_ReallyRandom(COUNT_OF(apfnMoves))];
}

/* 0x00EF0
   A place for a new target: that of one that was hit, but never place 0, or a new one. NULL = the list is full */
static ExtraObject *EXT_FindFreeObject(void)
{
    int i;

    for (i = 1; i < oExtraGame.xg_nObjects; i++) {
        if (oExtraGame.xg_aObjects[i].xob_update == NULL) {
            return &oExtraGame.xg_aObjects[i];
        }
    }
    if (oExtraGame.xg_nObjects >= MAX_EXTRA_OBJECTS) {
        return NULL;
    }
    return &oExtraGame.xg_aObjects[oExtraGame.xg_nObjects++];
}

/* 0x02410
   A new target falls out of the hand of the dropper. The original never uses the memory of the old ones again and
   writes behind its list after 1000 */
static void EXT_DropTarget(ExtraObject *dropper)
{
    ExtraObject *target;
    int x;
    int y;

    if (!EXT_GetHotspot(dropper, 0, &x, &y)) {
        return;
    }
    target = EXT_FindFreeObject();
    if (target == NULL) {
        return;
    }
    memset(target, 0, sizeof(*target));
    oExtraGame.xg_nTargets++;
    target->xob_update = EXT_ChooseTargetMove();
    target->xob_step = UTL_ReallyRandom(TARGET_SWING_STEPS);
    target->xob_graphics = oExtraGame.xg_apTargetGraphics[UTL_ReallyRandom(NUM_TARGET_KINDS)];
    target->xob_type = XT_TARGET;
    target->xob_scale = FIXED(1);
    target->xob_x = x;
    target->xob_y = y;
    EXT_PlaySound(XSFX_TARGET_DROPS, SFX_FULL_VOLUME, 64);
}

static void EXT_DropperStart(ExtraObject *obj)
{
    obj->xob_bStarted = true;
    obj->xob_x = UTL_ReallyRandom(2) == 0 ? EXTRA_FLY_RIGHT : EXTRA_FLY_LEFT;
    obj->xob_y = GEX_POS(DROPPER_FIRST_Y + UTL_ReallyRandom(DROPPER_Y_RANGE));
    obj->xob_xVel = GEX_POS(4);
    obj->xob_xAcc = GEX_POS(0.25);
    obj->xob_xVelMax = GEX_POS(2);
    obj->xob_frame = 0;
    obj->xob_flags = obj->xob_x == EXTRA_FLY_RIGHT ? OB_FLIPX : 0;
    obj->xob_type = XT_DROPPER;
    obj->xob_nHits = -1;
}

/* He moves up a little, drops the target and goes on flying */
static void EXT_DropperDrop(ExtraObject *obj)
{
    switch (oExtraGame.xg_nDropperTicks) {
    case DROPPER_ARM_TICK:
        obj->xob_y -= GEX_POS(4);
        obj->xob_wingTicks = 9;
        obj->xob_frame = DROPPER_FRAME_DROP;
        oExtraGame.xg_nDropperTicks++;
        break;
    case DROPPER_DROP_TICK:
        obj->xob_y -= GEX_POS(2);
        obj->xob_wingTicks = 8;
        obj->xob_frame = DROPPER_FRAME_DROP;
        EXT_DropTarget(obj);
        oExtraGame.xg_nDropperTicks++;
        break;
    default:
        obj->xob_y += obj->xob_frame < 2 ? GEX_POS(-2) : GEX_POS(2);
        obj->xob_wingTicks--;
        /* Next frame every other tick */
        if (obj->xob_wingTicks % 2 != 0) {
            obj->xob_frame++;
            if (obj->xob_frame >= DROPPER_FRAMES) {
                obj->xob_frame = 0;
                obj->xob_wingTicks = 0;
                oExtraGame.xg_nDropperTicks = 0;
            }
        }
    }
}

/* 0x02628 */
static bool EXT_DropperFly(ExtraObject *obj)
{
    bool bOnScreen;

    if (!obj->xob_bStarted) {
        EXT_DropperStart(obj);
        return true;
    }
    bOnScreen = obj->xob_x < EXTRA_FLY_RIGHT && obj->xob_x > GEX_POS(10);
    if (bOnScreen && oExtraGame.xg_nDropperTicks >= DROPPER_ARM_TICK) {
        EXT_DropperDrop(obj);
    }
    else {
        if (bOnScreen) {
            oExtraGame.xg_nDropperTicks++;
        }
        obj->xob_frame++;
        if (obj->xob_frame >= DROPPER_FLY_FRAMES) {
            obj->xob_frame = 0;
        }
    }
    /* BUG: he is faster than his highest speed from the start, so he never gets faster */
    if (obj->xob_xVel + obj->xob_xAcc < obj->xob_xVelMax) {
        obj->xob_xVel += obj->xob_xAcc;
    }
    obj->xob_x += (obj->xob_flags & OB_FLIPX) == 0 ? obj->xob_xVel : -obj->xob_xVel;
    if (obj->xob_x < EXTRA_FLY_LEFT || obj->xob_x > EXTRA_FLY_RIGHT) {
        obj->xob_type = XT_DROPPER_WAIT;
        obj->xob_update = EXT_DropperWait;
        obj->xob_bStarted = false;
        oExtraGame.xg_nDropperTicks = 0;
    }
    return true;
}

/* 0x02918
   Comes every 150 ticks with a chance of 1 in 3, at the latest after 900 */
bool EXT_DropperWait(ExtraObject *obj)
{
    oExtraGame.xg_nDropperTicks++;
    if (oExtraGame.xg_nDropperTicks % DROPPER_WAIT_TICKS == 0 &&
        (UTL_ReallyRandom(3) == 1 || oExtraGame.xg_nDropperTicks >= DROPPER_LONGEST_WAIT)) {
        obj->xob_savedPixc = obj->xob_pixc;
        obj->xob_bStarted = false;
        obj->xob_update = EXT_DropperFly;
        oExtraGame.xg_nDropperTicks = 0;
    }
    return true;
}

/* 0x02B20 */
static bool EXT_BonusFly(ExtraObject *obj)
{
    if (!obj->xob_bStarted) {
        obj->xob_bStarted = true;
        obj->xob_x = EXTRA_FLY_RIGHT;
        obj->xob_y = GEX_POS(90);
        obj->xob_xVel = GEX_POS(3);
        obj->xob_xAcc = GEX_POS(0.125);
        obj->xob_xVelMax = GEX_POS(5.5);
        obj->xob_frame = 0;
        obj->xob_flags |= OB_FLIPX;
        obj->xob_type = XT_BONUS;
        EXT_PlaySound(XSFX_BONUS_COMES, SFX_FULL_VOLUME, 64);
        return true;
    }
    obj->xob_frame++;
    if (obj->xob_frame >= BONUS_FRAMES) {
        obj->xob_frame = 0;
    }
    /* BUG: the comparison is the wrong way round, so the speed never changes */
    if (obj->xob_xVel + obj->xob_xAcc > obj->xob_xVelMax) {
        obj->xob_xVel += obj->xob_xAcc;
    }
    obj->xob_x -= obj->xob_xVel;
    if (obj->xob_x < EXTRA_FLY_LEFT) {
        obj->xob_type = XT_BONUS_WAIT;
        obj->xob_update = EXT_BonusWait;
        obj->xob_bStarted = false;
    }
    return true;
}

/* 0x02C44
   Comes every 400 ticks with a chance of 1 in 3, at the latest after 2400. Not during the power-up */
bool EXT_BonusWait(ExtraObject *obj)
{
    if (oExtraGame.xg_ePowerUp != XPU_NONE) {
        return true;
    }
    oExtraGame.xg_nBonusTicks++;
    if (oExtraGame.xg_nBonusTicks % BONUS_WAIT_TICKS == 0 &&
        (UTL_ReallyRandom(3) == 1 || oExtraGame.xg_nBonusTicks >= BONUS_LONGEST_WAIT)) {
        obj->xob_savedPixc = obj->xob_pixc;
        obj->xob_bStarted = false;
        obj->xob_update = EXT_BonusFly;
        oExtraGame.xg_nBonusTicks = 0;
    }
    return true;
}

/* 0x029A8
   He flashes, then he is gone */
static bool EXT_Flash(ExtraObject *obj)
{
    if (obj->xob_nHits >= 0) {
        obj->xob_pixc = auHitFlashPixc[obj->xob_nHits];
        obj->xob_nHits--;
        return true;
    }
    obj->xob_nHits--;
    obj->xob_pixc = obj->xob_savedPixc;
    obj->xob_bStarted = false;
    if (obj->xob_type == XT_BONUS) {
        obj->xob_type = XT_BONUS_WAIT;
        obj->xob_update = EXT_BonusWait;
    }
    else {
        obj->xob_type = XT_DROPPER_WAIT;
        obj->xob_update = EXT_DropperWait;
        oExtraGame.xg_nDropperTicks = 0;
    }
    return true;
}

/* The ball has hit one of the two */
void EXT_StartFlash(ExtraObject *obj)
{
    obj->xob_nHits = COUNT_OF(auHitFlashPixc) - 1;
    obj->xob_update = EXT_Flash;
}
