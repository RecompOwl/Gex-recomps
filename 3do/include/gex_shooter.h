/* The hidden space shooter. On the 3DO disc it is a program of its own, gxsupprt: all addresses in shooter*.c are
   addresses of that program. Its level is in the bigfile of Gex (LV_BONUS_6) */
#ifndef GEX_SHOOTER_H
#define GEX_SHOOTER_H

#include "gex_hidden.h"

#define MAX_SHOOTER_OBJECTS 400
#define MAX_SHOTS 200
#define MAX_FLYING 200
/* Place of the player in the lists */
#define SHOOTER_PLAYER 0
#define SHOOTER_LIVES 3

/* Object types of the level file (OIN_TYPE) */
typedef enum E_SHOOTERTYPE {
    ST_PLAYER = 0,
    ST_ENEMY = 1, /* flies straight on */
    ST_ENEMY_WAVE = 2, /* flies up and down */
    ST_ENEMY_BIG = 3, /* flies in, attacks, turns round and leaves */
    ST_STAR = 4,
    ST_SPEED_UP = 5,
    ST_TRIPLE_SHOT = 6,
    NUM_LAUNCHED_TYPES = 7,
    /* The level only has one of each of these, for the graphics */
    ST_ENEMY_SHOT = 20,
    ST_EXPLOSION = 21,
    ST_PLAYER_SHOT = 22
} E_SHOOTERTYPE;

/* Where an enemy shoots */
typedef enum E_SHOTKIND { SHK_RIGHT = 0, SHK_LEFT = 1, SHK_AIMED = 2 } E_SHOTKIND;

typedef enum E_SHOOTERWEAPON { SHW_SINGLE = 1, SHW_TRIPLE = 2 } E_SHOOTERWEAPON;

/* sho_state of a big enemy. The level file has the first two */
typedef enum E_BIGENEMYSTATE { BES_FROM_LEFT = 1, BES_FROM_RIGHT = -1, BES_ATTACK = 2, BES_LEAVE = 3 } E_BIGENEMYSTATE;

typedef enum E_SHOOTERSFX {
    SSFX_SHOT = 113,
    SSFX_EXPLOSION = 150,
    SSFX_ENEMY_SHOT = 239,
    SSFX_TRIPLE_SHOT = 338
} E_SHOOTERSFX;

typedef struct ShooterObject ShooterObject;
/* One tick of an object. false = remove it */
typedef bool ShooterObjectFunc(ShooterObject *obj);

/* An aimed shot moves one pixel per tick along a straight line to the place where the player was (Bresenham) */
typedef struct ShotLine {
    int sln_length; /* the longer one of the two distances */
    int sln_dx; /* distances in pixels */
    int sln_dy;
    int sln_xStep; /* one pixel to the left or to the right */
    int sln_yStep;
    int sln_xRest;
    int sln_yRest;
} ShotLine;

struct ShooterObject {
    ShooterObjectFunc *sho_update; /* NULL = not in use */
    GXLoadObject *sho_graphics;
    int sho_frame;
    E_SHOOTERTYPE sho_type;
    E_OB sho_flags; /* OB_FLIPX, OB_FLIPY */
    int sho_x; /* before its start: how far the level must have scrolled */
    int sho_y;
    int sho_xVel;
    int sho_yVel;
    int sho_nHitPoints;
    int sho_yStart; /* wave: middle of its way */
    int sho_xStop; /* big enemy: attacks from here */
    int sho_state; /* big enemy: E_BIGENEMYSTATE. Wave: 0 = up, 1 = down */
    E_SHOTKIND sho_shotKind;
    int sho_nShotDelay;
    int sho_nTicks; /* until the next shot. Explosion: since the last frame */
    bool sho_bShootsAtOnce; /* big enemy: also while it flies in */
    int sho_nFlashTicks; /* after a hit. The player cannot be hit while he flashes */
    bool sho_bWhite; /* for one picture */
    uint sho_pixc; /* 0 = as in the graphics */
    ShotLine sho_line;
    GXHitArea sho_hitArea; /* around the object */
};

/* Everything that starts afresh in every round */
typedef struct ShooterGame {
    ShooterObject
        shg_aObjects[MAX_SHOOTER_OBJECTS]; /* 0x1BF2C: all objects of the level, by the time when they start */
    int shg_nObjects;
    int shg_iNextObject; /* 0x1A140 */
    ShooterObject shg_aShots[MAX_SHOTS]; /* 0x2B92C */
    ShooterObject *shg_apFlying[MAX_FLYING]; /* 0x1BC0C: the objects on the screen, NULL = free place */
    int shg_nFlying; /* 0x1A144: with the free places */
    ShooterObject shg_playerStart; /* 0x3362C */
    GXLoadObject *shg_pEnemyShotGraphics; /* 0x336D8 */
    GXLoadObject *shg_pExplosionGraphics; /* 0x336DC */
    GXLoadObject *shg_pPlayerShotGraphics; /* 0x336D4 */
    int shg_iScroll; /* 0x1A13C: ticks, and pixels of the level */
    int shg_nLives; /* 0x1A220 */
    int shg_nEndTicks; /* 0x1A230 */
    bool shg_bGameOver; /* 0x1A234 */
    bool shg_bFirstTick;
    E_SHOOTERWEAPON shg_eWeapon; /* 0x1A148 */
    int shg_nTripleShotTicks; /* until the next triple shot */
    const char *shg_szScore; /* 0x1A21C: the score is a text */
} ShooterGame;

extern ShooterGame oShooterGame;
extern int nShooterCredits;
extern int iShooterDifficulty;
extern int nMissedEnemies;

/* shooter_objects.c */
ShooterObjectFunc *SHT_GetUpdateFunc(E_SHOOTERTYPE type);
void SHT_UpdateHitArea(ShooterObject *obj);
void SHT_AddFlying(ShooterObject *obj);
bool SHT_IsEnemy(const ShooterObject *obj);

/* shooter_hits.c */
bool SHT_RevivePlayer(void);
bool SHT_CheckHits(ShooterObject *obj);
void SHT_CountMissedEnemy(void);

#endif
