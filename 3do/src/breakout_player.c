/* Breakout: Gex, the ball and the power-up */
#include "gex_breakout.h"

/* Frames of Gex. His pictures look to the left */
#define GEX_WALK_LAST 9
#define GEX_TURN 10
#define GEX_TURN_LAST 12
#define GEX_STAND 13
#define GEX_STAND_LAST 20
#define GEX_THROW 21
#define GEX_THROW_BALL 25 /* the ball leaves his mouth. While "up" is held he keeps looking up */
#define GEX_THROW_LAST 27
#define GEX_DIVE 29
#define GEX_DIVE_STRETCHED 35 /* until the button is released or he has the ball */
#define GEX_DIVE_LAST 39

#define GEX_LEFT_END GEX_POS(32)
#define GEX_RIGHT_END (EXTRA_LEVEL_WIDTH - GEX_POS(32))
/* So near to the side of the screen the camera goes with him */
#define CAMERA_BORDER GEX_POS(128)

#define BALL_LAST_FRAME 7
#define BALL_MAX_YVEL GEX_POS(12)
/* It comes back from here, during the power-up from the top of the screen */
#define BALL_HIGHEST_Y GEX_POS(80)
#define BALL_LOST_Y GEX_POS(300)
#define BALL_LEFT_END GEX_POS(10)
/* It breaks 3 targets, then it comes back. During the power-up 8 */
#define BALL_TARGETS 3
#define BALL_TARGETS_POWER_UP 8

#define SCORE_TARGET 25
#define SCORE_CAUGHT 15
#define SCORE_BONUS 50
#define SCORE_DROPPER 75

#define POWER_UP_TICKS 350
#define POWER_UP_SOUND_TICKS 345
/* Two targets go around Gex in an ellipse */
#define ORBIT_SPEED 3
#define ORBIT_FULL_TURN 256
#define ORBIT_HEIGHT 12
#define ORBIT_WIDTH 35
#define ORBIT_WIDTH_WALKING 42

static bool EXT_HasPowerUp(void)
{
    return oExtraGame.xg_ePowerUp == XPU_ACTIVE;
}

/* 0x032F4 */
static void EXT_StartOrbiter(ExtraObject *player, int index)
{
    static const int aiFirstSteps[NUM_ORBITERS] = {25, 153};
    ExtraObject *orbiter;

    orbiter = &oExtraGame.xg_aOrbiters[index];
    memset(orbiter, 0, sizeof(*orbiter));
    orbiter->xob_graphics = oExtraGame.xg_apTargetGraphics[index];
    orbiter->xob_xStart = player->xob_x + GEX_POS(16);
    orbiter->xob_yStart = player->xob_y - GEX_POS(29);
    orbiter->xob_step = aiFirstSteps[index];
}

/* 0x033BC
   One step around Gex, and with him */
static void EXT_MoveOrbiter(ExtraObject *player, ExtraObject *orbiter)
{
    int width;

    width = player->xob_frame <= GEX_WALK_LAST ? ORBIT_WIDTH_WALKING : ORBIT_WIDTH;
    orbiter->xob_x = orbiter->xob_xStart - width * UTL_Cos(orbiter->xob_step);
    orbiter->xob_y = orbiter->xob_yStart + ORBIT_HEIGHT * UTL_Sin(orbiter->xob_step);
    orbiter->xob_xStart += player->xob_x - player->xob_xOld;
    orbiter->xob_step += ORBIT_SPEED;
    if (orbiter->xob_step >= ORBIT_FULL_TURN) {
        orbiter->xob_step = 0;
    }
}

/* Draws those that are in front of Gex, or those behind him. The farther away, the smaller */
static void EXT_DrawOrbiters(bool bInFront)
{
    /* For each tenth of the way. The first half is in front of him */
    static const int aiScales[] = {FIXED(0.546875), FIXED(0.625),   FIXED(0.703125), FIXED(0.625),
                                   FIXED(0.546875), FIXED(0.46875), FIXED(0.390625), FIXED(0.3125),
                                   FIXED(0.390625), FIXED(0.46875), FIXED(0.46875)};
    ExtraObject *orbiter;
    int part;
    int i;

    for (i = 0; i < NUM_ORBITERS; i++) {
        orbiter = &oExtraGame.xg_aOrbiters[i];
        part = orbiter->xob_step / 25;
        if ((part < 5) == bInFront) {
            orbiter->xob_scale = aiScales[part];
            EXT_DrawObject(orbiter);
        }
    }
}

/* 0x045F8
   The power-up begins when Gex has the ball again. While it is active, he is drawn here together with the targets around
   him */
static void EXT_PowerUpUpdate(ExtraObject *player)
{
    /* For the last ticks (0x0454C) */
    static const uint auFadePixc[] = {0x0b810881, 0x0f810c81, 0x13811081, 0x17811481, 0x1b811881};
    int i;

    if (oExtraGame.xg_ePowerUp == XPU_STARTS) {
        if (oExtraGame.xg_bBallHeld) {
            oExtraGame.xg_ePowerUp = XPU_ACTIVE;
            oExtraGame.xg_nPowerUpTicks = POWER_UP_TICKS;
            for (i = 0; i < NUM_ORBITERS; i++) {
                EXT_StartOrbiter(player, i);
            }
            EXT_DrawObject(player);
        }
        return;
    }
    if (oExtraGame.xg_nPowerUpTicks == 0) {
        oExtraGame.xg_ePowerUp = XPU_NONE;
        return;
    }
    if (oExtraGame.xg_nPowerUpTicks == POWER_UP_SOUND_TICKS) {
        EXT_PlaySound(XSFX_POWER_UP, SFX_FULL_VOLUME, 64);
    }
    oExtraGame.xg_nPowerUpTicks--;
    for (i = 0; i < NUM_ORBITERS; i++) {
        EXT_MoveOrbiter(player, &oExtraGame.xg_aOrbiters[i]);
        if (oExtraGame.xg_nPowerUpTicks < COUNT_OF(auFadePixc)) {
            oExtraGame.xg_aOrbiters[i].xob_pixc = auFadePixc[oExtraGame.xg_nPowerUpTicks];
        }
    }
    EXT_DrawOrbiters(false);
    EXT_DrawObject(player);
    EXT_DrawOrbiters(true);
}

/* 0x030E0 */
bool EXT_BallHeld(ExtraObject *ball)
{
    return true;
}

/* Gex has the ball again */
static void EXT_HoldBall(ExtraObject *ball)
{
    oExtraGame.xg_bBallHeld = true;
    ball->xob_type = XT_BALL_HELD;
    ball->xob_update = EXT_BallHeld;
}

/* 0x030FC
   The ball gets faster all the time. It turns at the sides of the level */
static bool EXT_BallFly(ExtraObject *ball)
{
    if (!oExtraGame.xg_bBallFalling) {
        ball->xob_y -= ball->xob_yVel;
        if (ball->xob_y < (EXT_HasPowerUp() ? 0 : BALL_HIGHEST_Y)) {
            oExtraGame.xg_bBallFalling = true;
        }
    }
    else {
        if (ball->xob_y >= BALL_LOST_Y) {
            oExtraGame.xg_nLives--;
            EXT_PlaySound(XSFX_BALL_LOST, SFX_FULL_VOLUME, 64);
            EXT_HoldBall(ball);
            return true;
        }
        ball->xob_y += ball->xob_yVel;
    }
    if (ball->xob_yVel < BALL_MAX_YVEL) {
        ball->xob_yVel += ball->xob_yAcc;
    }
    else {
        ball->xob_yVel = BALL_MAX_YVEL;
    }
    ball->xob_frame = ball->xob_frame < BALL_LAST_FRAME ? ball->xob_frame + 1 : 0;
    if ((ball->xob_flags & OB_FLIPX) == 0) {
        ball->xob_x -= ball->xob_xVel;
        if (ball->xob_x < BALL_LEFT_END) {
            ball->xob_flags = OB_FLIPX;
        }
    }
    else {
        ball->xob_x += ball->xob_xVel;
        if (ball->xob_x > EXTRA_LEVEL_WIDTH) {
            ball->xob_flags = 0;
        }
    }
    return true;
}

/* 0x04B8C
   The ball leaves the mouth of Gex and goes up, a little to the side that he looks to */
static void EXT_ThrowBall(ExtraObject *player)
{
    ExtraObject *ball;
    int x;
    int y;

    ball = oExtraGame.xg_pBall;
    if (ball == NULL || !EXT_GetHotspot(player, 0, &x, &y)) {
        return;
    }
    ball->xob_type = XT_BALL;
    ball->xob_update = EXT_BallFly;
    ball->xob_scale = FIXED(0.625);
    ball->xob_frame = 0;
    ball->xob_flags = player->xob_flags;
    ball->xob_x = x;
    ball->xob_y = y;
    ball->xob_xVel = GEX_POS(1);
    ball->xob_yVel = GEX_POS(4);
    ball->xob_yAcc = EXT_HasPowerUp() ? GEX_POS(0.15625) : GEX_POS(0.625);
    ball->xob_nHits = 0;
    oExtraGame.xg_bBallFalling = false;
    EXT_PlaySound(XSFX_BALL_THROWN, SFX_FULL_VOLUME, 64);
}

/* Do the hit areas overlap? */
static bool EXT_Touches(const ExtraObject *obj, const ExtraObject *other)
{
    const GXHitArea *area;
    const GXHitArea *otherArea;

    area = &obj->xob_hitArea;
    otherArea = &other->xob_hitArea;
    return area->gxha_left < otherArea->gxha_right && otherArea->gxha_left < area->gxha_right &&
           area->gxha_top < otherArea->gxha_bottom && otherArea->gxha_top < area->gxha_bottom;
}

/* Several at once are possible. false = a target has no hit area */
static bool EXT_BallHitTargets(ExtraObject *ball)
{
    ExtraObject *target;
    int i;

    for (i = 0; i < oExtraGame.xg_nObjects; i++) {
        target = &oExtraGame.xg_aObjects[i];
        if (target->xob_update == NULL || target->xob_type != XT_TARGET) {
            continue;
        }
        if (!EXT_UpdateHitArea(target)) {
            return false;
        }
        if (EXT_Touches(ball, target)) {
            EXT_PlaySound(XSFX_TARGET_HIT, SFX_FULL_VOLUME * 3 / 4, 64);
            target->xob_update = NULL;
            oExtraGame.xg_nTargets--;
            oExtraGame.xg_iScore += SCORE_TARGET;
            ball->xob_nHits++;
        }
    }
    return true;
}

/* Gex, the bonus or the dropper. true = nothing else can be hit in this tick */
static bool EXT_BallHitFlying(ExtraObject *ball, ExtraObject *obj)
{
    switch (obj->xob_type) {
    case XT_PLAYER:
        if (!EXT_UpdateHitArea(obj)) {
            return true;
        }
        if (!EXT_Touches(ball, obj) || !oExtraGame.xg_bBallFalling) {
            return false;
        }
        oExtraGame.xg_iScore += SCORE_CAUGHT;
        EXT_PlaySound(XSFX_BALL_CAUGHT, SFX_FULL_VOLUME, 64);
        EXT_HoldBall(ball);
        return true;
    case XT_BONUS:
        if (oExtraGame.xg_ePowerUp != XPU_NONE) {
            return false;
        }
        if (!EXT_UpdateHitArea(obj)) {
            return true;
        }
        if (!EXT_Touches(ball, obj)) {
            return false;
        }
        EXT_StartFlash(obj);
        oExtraGame.xg_ePowerUp = XPU_STARTS;
        oExtraGame.xg_iScore += SCORE_BONUS;
        EXT_PlaySound(XSFX_BONUS_HIT, SFX_FULL_VOLUME, 80);
        return true;
    case XT_DROPPER:
        if (obj->xob_nHits >= 0) {
            /* Already hit */
            return false;
        }
        if (!EXT_UpdateHitArea(obj)) {
            return true;
        }
        if (!EXT_Touches(ball, obj)) {
            return false;
        }
        EXT_StartFlash(obj);
        oExtraGame.xg_iScore += SCORE_DROPPER;
        EXT_PlaySound(XSFX_DROPPER_HIT, SFX_FULL_VOLUME, 80);
        return true;
    default:
        return false;
    }
}

/* 0x05E20 */
void EXT_BallCheckHits(ExtraObject *ball)
{
    int i;

    if (!EXT_UpdateHitArea(ball) || !EXT_BallHitTargets(ball)) {
        return;
    }
    for (i = 0; i < oExtraGame.xg_nFlying; i++) {
        if (EXT_BallHitFlying(ball, &oExtraGame.xg_aFlying[i])) {
            return;
        }
    }
    if (ball->xob_nHits >= (EXT_HasPowerUp() ? BALL_TARGETS_POWER_UP : BALL_TARGETS)) {
        oExtraGame.xg_bBallFalling = true;
        ball->xob_nHits = -1;
    }
}

/* Next frame, or the first one again after the last one */
static void EXT_NextFrame(ExtraObject *player, int first, int last)
{
    player->xob_frame = player->xob_frame >= first && player->xob_frame < last ? player->xob_frame + 1 : first;
}

/* Looks up and throws the ball, if he has it */
static void EXT_PlayerThrow(ExtraObject *player)
{
    if (!oExtraGame.xg_bThrowing) {
        oExtraGame.xg_bThrowing = true;
        player->xob_frame = GEX_THROW;
    }
    else if (player->xob_frame == GEX_THROW_BALL && oExtraGame.xg_bBallHeld) {
        EXT_ThrowBall(player);
        oExtraGame.xg_bBallHeld = false;
    }
    else if (player->xob_frame < GEX_THROW_BALL || oExtraGame.xg_bBallHeld || abPadHeld.up == 0) {
        player->xob_frame++;
        if (player->xob_frame > GEX_THROW_LAST) {
            player->xob_frame = GEX_STAND;
            oExtraGame.xg_bThrowing = false;
        }
    }
    else {
        player->xob_frame = GEX_THROW_BALL;
    }
}

/* Without the ball: he makes himself long to catch it */
static void EXT_PlayerDive(ExtraObject *player, bool bButton)
{
    if (!oExtraGame.xg_bDiving) {
        oExtraGame.xg_bDiving = true;
        player->xob_frame = GEX_DIVE;
        EXT_PlaySound(XSFX_DIVE, SFX_FULL_VOLUME, 96);
    }
    else if (player->xob_frame < GEX_DIVE_STRETCHED || oExtraGame.xg_bBallHeld || !bButton) {
        player->xob_frame++;
        if (player->xob_frame > GEX_DIVE_LAST) {
            player->xob_frame = GEX_STAND;
            oExtraGame.xg_bDiving = false;
        }
    }
    else {
        player->xob_frame = GEX_DIVE_STRETCHED;
    }
}

/* Turns to the other side, then he can walk */
static void EXT_PlayerTurn(ExtraObject *player)
{
    if (player->xob_frame < GEX_TURN || player->xob_frame > GEX_TURN_LAST) {
        player->xob_frame = GEX_TURN;
    }
    else if (player->xob_frame < GEX_TURN_LAST) {
        player->xob_frame++;
    }
    else {
        player->xob_frame = 0;
        player->xob_flags ^= OB_FLIPX;
        player->xob_xVel = player->xob_xVelStart;
    }
}

static void EXT_PlayerWalkLeft(ExtraObject *player)
{
    player->xob_xVel = min(player->xob_xVel + player->xob_xAcc, player->xob_xVelMax);
    player->xob_x -= player->xob_xVel;
    if (iCameraX > player->xob_xVel && player->xob_x - iCameraX < CAMERA_BORDER) {
        iCameraX -= player->xob_xVel;
    }
    if (player->xob_x < GEX_LEFT_END) {
        player->xob_x += player->xob_xVel;
    }
    EXT_NextFrame(player, 0, GEX_WALK_LAST);
}

static void EXT_PlayerWalkRight(ExtraObject *player)
{
    player->xob_xVel = min(player->xob_xVel + player->xob_xAcc, player->xob_xVelMax);
    player->xob_x += player->xob_xVel;
    if (iCameraX < player->xob_xVel + EXTRA_LEVEL_WIDTH - GEX_POS(SCREEN_WIDTH) &&
        player->xob_x - iCameraX > CAMERA_BORDER) {
        iCameraX += player->xob_xVel;
    }
    if (player->xob_x > GEX_RIGHT_END) {
        player->xob_x -= player->xob_xVel;
    }
    EXT_NextFrame(player, 0, GEX_WALK_LAST);
}

/* 0x04DF0 */
bool EXT_PlayerUpdate(ExtraObject *player)
{
    bool bButton;
    bool bLooksRight;

    player->xob_xOld = player->xob_x;
    bButton = abPadHeld.tongue != 0 || abPadHeld.tail != 0 || abPadHeld.jump != 0;
    bLooksRight = (player->xob_flags & OB_FLIPX) != 0;
    if (((bButton && oExtraGame.xg_bBallHeld) || oExtraGame.xg_bThrowing || abPadHeld.up != 0) &&
        !oExtraGame.xg_bDiving) {
        EXT_PlayerThrow(player);
    }
    else if (bButton || oExtraGame.xg_bDiving) {
        EXT_PlayerDive(player, bButton);
    }
    else if (abPadHeld.left != 0 && !bLooksRight) {
        EXT_PlayerWalkLeft(player);
    }
    else if (abPadHeld.left == 0 && abPadHeld.right != 0 && bLooksRight) {
        EXT_PlayerWalkRight(player);
    }
    else if (abPadHeld.left != 0 || abPadHeld.right != 0) {
        EXT_PlayerTurn(player);
    }
    else if (player->xob_frame >= GEX_TURN && player->xob_frame <= GEX_TURN_LAST) {
        /* The buttons have been released, but he goes on turning */
        EXT_PlayerTurn(player);
        if (player->xob_frame == 0) {
            player->xob_frame = GEX_STAND;
        }
    }
    else {
        player->xob_xVel = player->xob_xVelStart;
        EXT_NextFrame(player, GEX_STAND, GEX_STAND_LAST);
    }
    if (oExtraGame.xg_ePowerUp != XPU_NONE) {
        EXT_PowerUpUpdate(player);
    }
    return true;
}
