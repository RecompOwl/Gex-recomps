/* Space shooter: how the player, the enemies and the shots move */
#include "gex_shooter.h"

/* The player stays inside of this */
#define PLAYER_LEFT_END GEX_POS(30)
#define PLAYER_RIGHT_END GEX_POS(288)
#define PLAYER_TOP_END GEX_POS(15)
#define PLAYER_BOTTOM_END GEX_POS(208)
/* Frames of his ship: 0 = leans downwards, 10 = upwards */
#define PLAYER_FRAME_STRAIGHT 5
#define PLAYER_FRAME_UP 10

/* BUG: 32 pixels to the right and 16 upwards are meant, but the positions are 16.16. So the shots start in the middle of
   the ship */
#define SHOT_X_OFFSET 32
#define SHOT_Y_OFFSET (-16)
#define TRIPLE_SHOT_PAUSE 5

#define WAVE_HEIGHT GEX_POS(30)
#define WAVE_LAST_FRAME 30

/* Frames of the big enemy: 0 to 29 = it spins during its attack, from 50 down to 30 = it turns */
#define BIG_SPIN_LAST 29
#define BIG_TURNED 30
#define BIG_TURN_FIRST 50
#define BIG_TURN_TICKS 20
#define BIG_TOP_START GEX_POS(7)
#define BIG_BOTTOM_START GEX_POS(201)
#define BIG_TOP_END GEX_POS(32)
#define BIG_BOTTOM_END GEX_POS(200)

#define STAR_SPEED_FACTOR (-2)

static void SHT_PlaySound(E_SHOOTERSFX snd)
{
    SND_PlaySound(snd, SOUND_SIDE_FULL, SOUND_SIDE_FULL, SFX_FULL_VOLUME, 64, snd);
}

bool SHT_IsEnemy(const ShooterObject *obj)
{
    return obj->sho_type == ST_ENEMY || obj->sho_type == ST_ENEMY_WAVE || obj->sho_type == ST_ENEMY_BIG;
}

/* 0x00F9C
   Hit area of the current frame */
void SHT_UpdateHitArea(ShooterObject *obj)
{
    GXObFrame *frame;

    if (obj->sho_frame < 0) {
        return;
    }
    frame = GAME_GetHiddenFrame(obj->sho_graphics, obj->sho_frame);
    if (frame == NULL) {
        return;
    }
    obj->sho_hitArea.gxha_left = frame->gxfrm_left;
    obj->sho_hitArea.gxha_right = frame->gxfrm_right;
    obj->sho_hitArea.gxha_top = frame->gxfrm_top;
    obj->sho_hitArea.gxha_bottom = frame->gxfrm_bottom;
}

/* 0x016D4
   Puts an object on the screen: into the first free place, but never into that of the player, or behind the others. The
   original writes behind the list when it is full */
void SHT_AddFlying(ShooterObject *obj)
{
    int i;

    for (i = SHOOTER_PLAYER + 1; i < oShooterGame.shg_nFlying; i++) {
        if (oShooterGame.shg_apFlying[i] == NULL) {
            oShooterGame.shg_apFlying[i] = obj;
            return;
        }
    }
    if (oShooterGame.shg_nFlying < MAX_FLYING) {
        oShooterGame.shg_apFlying[oShooterGame.shg_nFlying++] = obj;
    }
    else {
        obj->sho_update = NULL;
    }
}

/* A new shot of the player or of an enemy, not on the screen yet. NULL = too many. The original takes the next of 199
   places in turn, even if that shot is still flying */
static ShooterObject *SHT_NewShot(const ShooterObject *owner, E_SHOOTERTYPE type, GXLoadObject *graphics)
{
    ShooterObject *shot;
    int i;

    for (i = 0; i < MAX_SHOTS; i++) {
        shot = &oShooterGame.shg_aShots[i];
        if (shot->sho_update == NULL) {
            memset(shot, 0, sizeof(*shot));
            shot->sho_type = type;
            shot->sho_graphics = graphics;
            shot->sho_update = SHT_GetUpdateFunc(type);
            shot->sho_x = owner->sho_x;
            shot->sho_y = owner->sho_y + SHOT_Y_OFFSET;
            shot->sho_nHitPoints = -1;
            SHT_UpdateHitArea(shot);
            return shot;
        }
    }
    return NULL;
}

static int SHT_Sign(int number)
{
    return (number > 0) - (number < 0);
}

/* 0x00DC8
   Prepares the line from an enemy to the player */
static void SHT_AimShot(ShotLine *line, const ShooterObject *from, const ShooterObject *to)
{
    int dx;
    int dy;

    dx = GEX_POS_PIXEL(to->sho_x) - GEX_POS_PIXEL(from->sho_x);
    dy = GEX_POS_PIXEL(to->sho_y) - GEX_POS_PIXEL(from->sho_y);
    line->sln_xStep = SHT_Sign(dx) * GEX_POS(1);
    line->sln_yStep = SHT_Sign(dy) * GEX_POS(1);
    line->sln_dx = abs(dx);
    line->sln_dy = abs(dy);
    line->sln_length = max(line->sln_dx, line->sln_dy);
    /* The original first gives the shorter side half of the length, as it should be, but then sets both to 0 */
    line->sln_xRest = 0;
    line->sln_yRest = 0;
}

/* 0x00EC4 */
static bool SHT_AimedShotUpdate(ShooterObject *obj)
{
    ShotLine *line;

    line = &obj->sho_line;
    line->sln_yRest += line->sln_dy;
    if (line->sln_yRest >= line->sln_length) {
        line->sln_yRest -= line->sln_length;
        obj->sho_y += line->sln_yStep;
    }
    line->sln_xRest += line->sln_dx;
    if (line->sln_xRest >= line->sln_length) {
        line->sln_xRest -= line->sln_length;
        obj->sho_x += line->sln_xStep;
    }
    obj->sho_frame++;
    return true;
}

/* 0x0102C
   Counts down, then shoots */
static void SHT_EnemyShoot(ShooterObject *enemy)
{
    ShooterObject *shot;

    if (enemy->sho_nTicks != 1) {
        enemy->sho_nTicks--;
        return;
    }
    enemy->sho_nTicks = enemy->sho_nShotDelay;
    shot = SHT_NewShot(enemy, ST_ENEMY_SHOT, oShooterGame.shg_pEnemyShotGraphics);
    if (shot == NULL) {
        return;
    }
    switch (enemy->sho_shotKind) {
    case SHK_RIGHT:
        shot->sho_xVel = GEX_POS(2);
        break;
    case SHK_LEFT:
        shot->sho_xVel = GEX_POS(-2);
        break;
    case SHK_AIMED:
        SHT_AimShot(&shot->sho_line, enemy, &oShooterGame.shg_aObjects[SHOOTER_PLAYER]);
        shot->sho_update = SHT_AimedShotUpdate;
        break;
    }
    SHT_AddFlying(shot);
    SHT_PlaySound(SSFX_ENEMY_SHOT);
}

/* 0x01258
   Straight flight: enemies, shots, stars and power-ups */
static bool SHT_FlyUpdate(ShooterObject *obj)
{
    obj->sho_x += obj->sho_type == ST_STAR ? obj->sho_xVel * STAR_SPEED_FACTOR : obj->sho_xVel;
    obj->sho_y += obj->sho_yVel;
    obj->sho_frame++;
    if (obj->sho_type == ST_ENEMY) {
        SHT_EnemyShoot(obj);
    }
    return true;
}

/* 0x012E8 */
static bool SHT_WaveUpdate(ShooterObject *obj)
{
    if (obj->sho_y > obj->sho_yStart + WAVE_HEIGHT || obj->sho_y < obj->sho_yStart - WAVE_HEIGHT) {
        obj->sho_state = obj->sho_state == 0;
    }
    if (obj->sho_state == 0) {
        obj->sho_y -= obj->sho_yVel;
        if (obj->sho_frame < WAVE_LAST_FRAME) {
            obj->sho_frame++;
        }
    }
    else {
        obj->sho_y += obj->sho_yVel;
        if (obj->sho_frame > 0) {
            obj->sho_frame--;
        }
    }
    obj->sho_x += obj->sho_xVel;
    SHT_EnemyShoot(obj);
    SHT_UpdateHitArea(obj);
    return true;
}

/* The big enemy flies to the place of its attack. direction: 1 = from the left, -1 = from the right */
static void SHT_BigFlyIn(ShooterObject *obj, int direction)
{
    if ((obj->sho_xStop - obj->sho_x) * direction <= 0) {
        return;
    }
    /* It begins to turn 20 ticks before it is there */
    if ((obj->sho_xStop - (obj->sho_x + obj->sho_xVel * BIG_TURN_TICKS)) * direction > 0) {
        obj->sho_frame = BIG_TURN_FIRST;
    }
    else {
        obj->sho_frame--;
    }
    obj->sho_x += obj->sho_xVel;
    /* The original only looks at this for those from the left */
    if (obj->sho_bShootsAtOnce && obj->sho_state == BES_FROM_LEFT) {
        SHT_EnemyShoot(obj);
    }
    if (obj->sho_state == BES_FROM_LEFT ? obj->sho_x > obj->sho_xStop : obj->sho_x < obj->sho_xStop + GEX_POS(1)) {
        obj->sho_state = BES_ATTACK;
        obj->sho_frame = BIG_SPIN_LAST;
    }
}

/* It shoots while it moves up or down */
static void SHT_BigAttack(ShooterObject *obj)
{
    bool bUp;

    bUp = obj->sho_yVel < 0;
    if (obj->sho_yVel == 0 || obj->sho_y == (bUp ? BIG_TOP_START : BIG_BOTTOM_START)) {
        return;
    }
    obj->sho_frame = obj->sho_frame < 1 ? BIG_SPIN_LAST : obj->sho_frame - 1;
    obj->sho_y += obj->sho_yVel;
    SHT_EnemyShoot(obj);
    if (bUp ? obj->sho_y < BIG_TOP_END : obj->sho_y > BIG_BOTTOM_END) {
        obj->sho_state = BES_LEAVE;
    }
}

/* It spins on until it can turn round, then it flies back to where it came from */
static void SHT_BigLeave(ShooterObject *obj)
{
    if (obj->sho_frame < 1) {
        obj->sho_flags |= OB_FLIPX;
        obj->sho_frame = BIG_TURN_FIRST;
    }
    else if (obj->sho_frame != BIG_TURNED) {
        obj->sho_frame--;
    }
    obj->sho_x -= obj->sho_xVel;
}

/* 0x013E8 */
static bool SHT_BigUpdate(ShooterObject *obj)
{
    switch (obj->sho_state) {
    case BES_FROM_LEFT:
        SHT_BigFlyIn(obj, 1);
        break;
    case BES_FROM_RIGHT:
        SHT_BigFlyIn(obj, -1);
        break;
    case BES_ATTACK:
        SHT_BigAttack(obj);
        break;
    case BES_LEAVE:
        SHT_BigLeave(obj);
        break;
    }
    SHT_UpdateHitArea(obj);
    return true;
}

/* 0x018B8 */
static void SHT_PlayerShoot(ShooterObject *player)
{
    static const int aiTripleYVel[] = {0, GEX_POS(2), GEX_POS(-2)};
    ShooterObject *shot;
    bool bTriple;
    int i;

    bTriple = oShooterGame.shg_eWeapon == SHW_TRIPLE;
    if (bTriple && oShooterGame.shg_nTripleShotTicks > 0) {
        return;
    }
    for (i = 0; i < (bTriple ? COUNT_OF(aiTripleYVel) : 1); i++) {
        shot = SHT_NewShot(player, ST_PLAYER_SHOT, oShooterGame.shg_pPlayerShotGraphics);
        if (shot != NULL) {
            shot->sho_x += SHOT_X_OFFSET;
            shot->sho_xVel = bTriple ? GEX_POS(8) : GEX_POS(5);
            shot->sho_yVel = aiTripleYVel[i];
            SHT_AddFlying(shot);
        }
    }
    if (bTriple) {
        oShooterGame.shg_nTripleShotTicks = TRIPLE_SHOT_PAUSE;
    }
    SHT_PlaySound(bTriple ? SSFX_TRIPLE_SHOT : SSFX_SHOT);
}

/* 0x01720, 0x0174C */
static bool SHT_PlayerUpdate(ShooterObject *player)
{
    if (abPadHeld.up != 0) {
        if (player->sho_y > PLAYER_TOP_END) {
            player->sho_y -= player->sho_yVel;
        }
        if (player->sho_frame < PLAYER_FRAME_UP) {
            player->sho_frame++;
        }
    }
    if (abPadHeld.down != 0) {
        if (player->sho_y < PLAYER_BOTTOM_END) {
            player->sho_y += player->sho_yVel;
        }
        if (player->sho_frame > 0) {
            player->sho_frame--;
        }
    }
    if (abPadHeld.left != 0 && player->sho_x > PLAYER_LEFT_END) {
        player->sho_x -= player->sho_xVel;
    }
    if (abPadHeld.right != 0 && player->sho_x < PLAYER_RIGHT_END) {
        player->sho_x += player->sho_xVel;
    }
    if (abPadPressed.tongue != 0) {
        SHT_PlayerShoot(player);
    }
    if (abPadHeld.up == 0 && abPadHeld.down == 0) {
        player->sho_frame += SHT_Sign(PLAYER_FRAME_STRAIGHT - player->sho_frame);
    }
    return true;
}

/* How an object of this type moves (0x1A150) */
ShooterObjectFunc *SHT_GetUpdateFunc(E_SHOOTERTYPE type)
{
    static ShooterObjectFunc *const apfnUpdate[NUM_LAUNCHED_TYPES] = {
        [ST_PLAYER] = SHT_PlayerUpdate,  [ST_ENEMY] = SHT_FlyUpdate, [ST_ENEMY_WAVE] = SHT_WaveUpdate,
        [ST_ENEMY_BIG] = SHT_BigUpdate,  [ST_STAR] = SHT_FlyUpdate,  [ST_SPEED_UP] = SHT_FlyUpdate,
        [ST_TRIPLE_SHOT] = SHT_FlyUpdate};

    return type < NUM_LAUNCHED_TYPES ? apfnUpdate[type] : SHT_FlyUpdate;
}
