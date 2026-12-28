/* Space shooter: hits, explosions and the score */
#include "gex_shooter.h"

#define EXPLOSION_LAST_FRAME 8
#define EXPLOSION_FRAME_TICKS 3
#define EXPLOSION_X_STEP GEX_POS(-0.25)
#define HIT_FLASH_TICKS 30
#define REVIVED_FLASH_TICKS 120
#define PLAYER_START_X GEX_POS(50)
#define PLAYER_START_SPEED GEX_POS(1)

/* The score after a shot enemy (0x1A1BC) */
static const char *const aszScoreTexts[] = {"who cares!",
                                            "really high!",
                                            "who keeps score!",
                                            "are you still counting?",
                                            "90210",
                                            "69 dude!",
                                            "666",
                                            "astronomical",
                                            "infinity",
                                            "i lost count",
                                            "way up there",
                                            "googleplex",
                                            "i don't know",
                                            "watch your butt not the score!",
                                            "score is cool, huh, huh"};

/* The score after an enemy that got away (0x1A1F8) */
static const char *const aszMissTexts[] = {"missed one!",
                                           "DOH!",
                                           "you suck!",
                                           "loser!",
                                           "sucks to be you!",
                                           "not a chance!",
                                           "how bad are you?!",
                                           "could you be any worse?!",
                                           "is your controller plugged in?"};

/* 0x01654
   false when it is over */
static bool SHT_ExplosionUpdate(ShooterObject *obj)
{
    obj->sho_nTicks++;
    if (obj->sho_nTicks >= EXPLOSION_FRAME_TICKS) {
        obj->sho_nTicks = 0;
        if (obj->sho_frame == EXPLOSION_LAST_FRAME) {
            return false;
        }
        obj->sho_frame++;
        obj->sho_x += EXPLOSION_X_STEP;
    }
    SHT_UpdateHitArea(obj);
    return true;
}

/* An object explodes. It keeps its type: the explosion of an enemy can still kill the player */
static void SHT_Explode(ShooterObject *obj)
{
    obj->sho_frame = 0;
    obj->sho_graphics = oShooterGame.shg_pExplosionGraphics;
    obj->sho_update = SHT_ExplosionUpdate;
    SND_PlaySound(SSFX_EXPLOSION, SOUND_SIDE_FULL, SOUND_SIDE_FULL, SFX_FULL_VOLUME, 64, SSFX_EXPLOSION);
}

void SHT_CountMissedEnemy(void)
{
    nMissedEnemies++;
    oShooterGame.shg_szScore = aszMissTexts[UTL_ReallyRandom(COUNT_OF(aszMissTexts))];
}

static bool SHT_Overlap(const ShooterObject *a, const ShooterObject *b)
{
    return a->sho_x + a->sho_hitArea.gxha_left < b->sho_x + b->sho_hitArea.gxha_right &&
           b->sho_x + b->sho_hitArea.gxha_left < a->sho_x + a->sho_hitArea.gxha_right &&
           a->sho_y + a->sho_hitArea.gxha_top < b->sho_y + b->sho_hitArea.gxha_bottom &&
           b->sho_y + b->sho_hitArea.gxha_top < a->sho_y + a->sho_hitArea.gxha_bottom;
}

static void SHT_HitEnemy(ShooterObject *enemy)
{
    enemy->sho_nHitPoints--;
    enemy->sho_nFlashTicks = HIT_FLASH_TICKS;
    enemy->sho_bWhite = true;
    /* An enemy that explodes already has less than 0 now */
    if (enemy->sho_nHitPoints == 0) {
        enemy->sho_bWhite = false;
        enemy->sho_nFlashTicks = 0;
        enemy->sho_nTicks = 0;
        SHT_Explode(enemy);
        oShooterGame.shg_szScore = aszScoreTexts[UTL_ReallyRandom(COUNT_OF(aszScoreTexts))];
    }
}

/* One shot can hit several enemies at once */
static bool SHT_CheckPlayerShot(const ShooterObject *shot)
{
    ShooterObject *obj;
    bool bHit;
    int i;

    bHit = false;
    for (i = 0; i < oShooterGame.shg_nFlying; i++) {
        obj = oShooterGame.shg_apFlying[i];
        if (obj != NULL && SHT_IsEnemy(obj) && SHT_Overlap(obj, shot)) {
            SHT_HitEnemy(obj);
            bHit = true;
        }
    }
    return bHit;
}

/* The second half of 0x02974
   Checks what this object touches. true = it is used up */
bool SHT_CheckHits(ShooterObject *obj)
{
    ShooterObject *player;

    if (obj->sho_type == ST_PLAYER_SHOT) {
        return SHT_CheckPlayerShot(obj);
    }
    player = oShooterGame.shg_apFlying[SHOOTER_PLAYER];
    if (obj->sho_type == ST_PLAYER || obj->sho_type == ST_STAR || player->sho_nFlashTicks >= 0 ||
        !SHT_Overlap(player, obj)) {
        return false;
    }
    switch (obj->sho_type) {
    case ST_SPEED_UP:
        player->sho_xVel *= 2;
        player->sho_yVel *= 2;
        break;
    case ST_TRIPLE_SHOT:
        oShooterGame.shg_eWeapon = SHW_TRIPLE;
        break;
    default:
        SHT_Explode(player);
        break;
    }
    return true;
}

/* The first half of 0x02974
   The explosion of the player is over. false = that was his last life */
bool SHT_RevivePlayer(void)
{
    ShooterObject *player;

    oShooterGame.shg_nLives--;
    if (oShooterGame.shg_nLives < 1) {
        return false;
    }
    player = &oShooterGame.shg_aObjects[SHOOTER_PLAYER];
    *player = oShooterGame.shg_playerStart;
    player->sho_x = PLAYER_START_X;
    player->sho_xVel = PLAYER_START_SPEED;
    player->sho_yVel = PLAYER_START_SPEED;
    player->sho_nFlashTicks = REVIVED_FLASH_TICKS;
    oShooterGame.shg_eWeapon = SHW_SINGLE;
    oShooterGame.shg_apFlying[SHOOTER_PLAYER] = player;
    return true;
}
