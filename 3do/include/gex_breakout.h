/* The hidden Breakout game. On the 3DO disc it is a program of its own, gxextra: all addresses in breakout*.c are
   addresses of that program. Its level is in the bigfile of Gex (LV_SECRET6) */
#ifndef GEX_BREAKOUT_H
#define GEX_BREAKOUT_H

#include "gex.h"

#define MAX_EXTRA_OBJECTS 1000
#define MAX_FLYING_OBJECTS 20
/* Colours of the targets */
#define NUM_TARGET_KINDS 12
#define NUM_ORBITERS 2
/* The level is two screens wide */
#define EXTRA_LEVEL_WIDTH GEX_POS(2 * SCREEN_WIDTH)
/* The two characters fly in from the right or from the left */
#define EXTRA_FLY_LEFT GEX_POS(-10)
#define EXTRA_FLY_RIGHT (EXTRA_LEVEL_WIDTH + GEX_POS(20))

/* Object types of the level file (OIN_TYPE). A flying object changes its type */
typedef enum E_EXTRATYPE {
    XT_SCENERY = 0, /* not in the level, like the other types that the game would remove at once */
    XT_PLAYER = 1,
    XT_TARGET = 2,
    XT_BALL = 3,
    XT_BONUS = 4, /* brings the power-up when the ball hits it */
    XT_DROPPER = 5, /* drops new targets */
    XT_DROPPER_WAIT = 6,
    XT_BALL_HELD = 7,
    XT_BONUS_WAIT = 8,
    XT_MESSAGE = 9,
    XT_LIVES = 10,
    XT_SCORE = 11,
    NUM_EXTRA_TYPES = 12
} E_EXTRATYPE;

typedef enum E_EXTRASFX {
    XSFX_TARGET_DROPS = 83,
    XSFX_DIVE = 108,
    XSFX_BALL_CAUGHT = 109,
    XSFX_BALL_THROWN = 110,
    XSFX_POWER_UP = 170,
    XSFX_BALL_LOST = 194,
    XSFX_TARGET_HIT = 235,
    XSFX_DROPPER_HIT = 252,
    XSFX_BONUS_COMES = 291,
    XSFX_BONUS_HIT = 316
} E_EXTRASFX;

typedef enum E_EXTRAPOWERUP {
    XPU_NONE = 0,
    XPU_ACTIVE = 2,
    XPU_STARTS = -1 /* as soon as Gex has the ball */
} E_EXTRAPOWERUP;

typedef struct ExtraObject ExtraObject;
/* One tick of an object. false = remove it */
typedef bool ExtraObjectFunc(ExtraObject *obj);

struct ExtraObject {
    ExtraObjectFunc *xob_update; /* NULL = no object */
    GXLoadObject *xob_graphics;
    int xob_frame;
    E_EXTRATYPE xob_type;
    E_OB xob_flags; /* OB_FLIPX */
    int xob_x;
    int xob_y;
    int xob_xVel;
    int xob_xVelMax;
    int xob_xAcc;
    int xob_yVel;
    int xob_yAcc;
    int xob_scale;
    uint xob_pixc;
    uint xob_savedPixc;
    int xob_targetKind;
    int xob_step; /* targets: place in the movement, on a circle the angle */
    int xob_radius;
    int xob_xStart; /* targets: middle of the circle. 0 = not set yet */
    int xob_yStart;
    int xob_xOld; /* player: before this tick */
    int xob_xVelStart;
    int xob_nHits; /* ball: targets hit since it was thrown. Bonus and dropper: rest of the flash */
    int xob_wingTicks;
    bool xob_bStarted;
    GXHitArea xob_hitArea; /* on the screen, see EXT_UpdateHitArea */
};

/* Everything that changes in a round */
typedef struct ExtraGame {
    ExtraObject xg_aObjects[MAX_EXTRA_OBJECTS]; /* 0x1F5D0: targets, score and lives */
    int xg_nObjects; /* 0x1D468 */
    ExtraObject xg_aFlying[MAX_FLYING_OBJECTS]; /* 0x1D470: Gex, ball, bonus and dropper */
    int xg_nFlying; /* 0x1D46C */
    ExtraObject xg_message; /* 0x1D4C0: box of the messages */
    ExtraObject xg_messageText; /* 0x1F138 */
    ExtraObject xg_livesBall; /* 0x1EFE8 */
    ExtraObject xg_livesDigit; /* 0x1F090 */
    ExtraObject xg_aOrbiters[NUM_ORBITERS]; /* 0x1EE98: two targets circle around Gex during the power-up */
    ExtraObject *xg_pBall; /* 0x1D3E0 */
    GXLoadObject *xg_apTargetGraphics[NUM_TARGET_KINDS]; /* 0x1D3F0 */
    int xg_nTargets; /* 0x1D3D8 */
    int xg_nLives; /* 0x1D3C8 */
    int xg_iScore; /* 0x1D3C4 */
    int xg_nEndTicks; /* 0x1D3E4: a message is shown, then the next round starts. -1 = the game goes on */
    int xg_nDropperTicks; /* 0x1D3DC */
    int xg_nBonusTicks; /* 0x1D3D0 */
    E_EXTRAPOWERUP xg_ePowerUp; /* 0x1D3D4 */
    int xg_nPowerUpTicks; /* 0x1D4D0 */
    bool xg_bBallHeld; /* 0x1D3B8 */
    bool xg_bBallFalling; /* 0x1D3C0 */
    bool xg_bThrowing; /* 0x1D3BC */
    bool xg_bDiving; /* 0x1D3CC */
    bool xg_bFirstTick; /* 0x1D4C8 */
} ExtraGame;

extern ExtraGame oExtraGame;

/* breakout.c */
void GAME_RunBreakout(void);
void EXT_DrawObject(ExtraObject *obj);
bool EXT_GetHotspot(ExtraObject *obj, int index, int *x, int *y);
bool EXT_UpdateHitArea(ExtraObject *obj);
void EXT_PlaySound(E_EXTRASFX snd, int volume, int priority);

/* breakout_flying.c */
ExtraObjectFunc *EXT_ChooseTargetMove(void);
bool EXT_DropperWait(ExtraObject *obj);
bool EXT_BonusWait(ExtraObject *obj);
void EXT_StartFlash(ExtraObject *obj);

/* breakout_player.c */
bool EXT_PlayerUpdate(ExtraObject *player);
bool EXT_BallHeld(ExtraObject *ball);
void EXT_BallCheckHits(ExtraObject *ball);

#endif
