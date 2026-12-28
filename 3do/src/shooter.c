/* Space shooter: the rounds, the level and the texts */
#include "gex_shooter.h"

#define SHOOTER_MUSIC_TRACK 239
#define SHOOTER_CREDITS 5
#define FIRST_SCORE "0000000"

/* Start values of the objects, if the level file has no other ones */
#define FIRST_SHOT_DELAY 200
#define BIG_FIRST_FRAME 50
#define BIG_HIT_POINTS 6

/* Where the objects appear */
#define PLAYER_FIRST_X GEX_POS(50)
#define APPEARS_LEFT GEX_POS(-31)
#define APPEARS_RIGHT GEX_POS(354)
/* Outside of this they are gone */
#define GONE_LEFT GEX_POS(-32)
#define GONE_RIGHT GEX_POS(355)
#define GONE_TOP GEX_POS(-32)
#define GONE_BOTTOM GEX_POS(255)
/* Enemies with more hit points do not count as missed: the mines have 200 */
#define MISSED_HIT_POINTS 99

/* Ticks from the start of the round */
#define TICK_MISSED_TEXT 13000
#define TICK_PERCENT_TEXT 13500
#define TICK_HARDER_TEXT 13750
#define TICK_ROUND_END 14000
#define GAME_OVER_TICKS 150

#define PIXC_INVISIBLE 0x9f009f00 /* the background as it is */
#define PIXC_AFTER_FLASH 0x1f001c00

ShooterGame oShooterGame;
int nShooterCredits; /* 0x1A22C */
int iShooterDifficulty; /* 0x1A228: hit points of the small enemies */
int nMissedEnemies; /* 0x1A224: in all rounds */

static ushort auWhitePalette[32]; /* 0x1A17C */

/* A start value from the level file */
static void SHT_SetStartValue(ShooterObject *obj, const StartValue *value)
{
    int number;

    number = (int)value->svl_value;
    switch (GOB_FIELD_NUMBER(value->svl_type)) {
    case SFD_points:
        obj->sho_nHitPoints = number;
        break;
    case SFD_xVel:
        obj->sho_xVel = number;
        break;
    case SFD_xAccl:
        obj->sho_shotKind = (E_SHOTKIND)number;
        break;
    case SFD_yVel:
        obj->sho_yVel = number;
        break;
    case SFD_work1:
        obj->sho_nShotDelay = number;
        break;
    case SFD_work2:
        obj->sho_state = number;
        break;
    case SFD_xold:
        obj->sho_bShootsAtOnce = number != 0;
        break;
    case SFD_yold:
        obj->sho_xStop = number;
        break;
    default:
        DEBUG_Printf("Shooter: start value %d of type %d is unknown\n", GOB_FIELD_NUMBER(value->svl_type),
                     obj->sho_type);
        break;
    }
}

static void SHT_CreateObject(ShooterObject *obj, const ObjectIntro *intro)
{
    GXObjecTableEntry *entry;
    const StartValue *value;

    obj->sho_x = OIN_X(intro->oin_InitPos);
    obj->sho_y = OIN_Y(intro->oin_InitPos);
    obj->sho_yStart = obj->sho_y;
    obj->sho_type = (E_SHOOTERTYPE)OIN_TYPE(intro->oin_IndexByYNType);
    obj->sho_flags = intro->oin_FlagsNLoadID & (OB_FLIPX | OB_FLIPY);
    obj->sho_update = SHT_GetUpdateFunc(obj->sho_type);
    obj->sho_nHitPoints = iShooterDifficulty;
    obj->sho_nShotDelay = FIRST_SHOT_DELAY;
    obj->sho_state = 1;
    obj->sho_shotKind = SHK_LEFT;
    if (obj->sho_type == ST_ENEMY_BIG) {
        /* BUG: the level file has 6 hit points for each of them, so they do not get stronger with the difficulty */
        obj->sho_nHitPoints = iShooterDifficulty * BIG_HIT_POINTS;
        obj->sho_frame = BIG_FIRST_FRAME;
    }
    entry = M1_GetObjectEntry(OIN_LOAD_ID(intro->oin_FlagsNLoadID));
    if (entry == NULL) {
        return;
    }
    obj->sho_graphics = entry->gte_loadData;
    SHT_UpdateHitArea(obj);
    for (value = entry->gte_initData; value->svl_type != 0; value++) {
        SHT_SetStartValue(obj, value);
    }
    for (value = intro->oin_pWired; value->svl_type != 0; value++) {
        if ((value->svl_type & WIRED_CREATE_OBJECT) == 0) {
            SHT_SetStartValue(obj, value);
        }
    }
}

/* 0x007BC */
static void SHT_StartRound(void)
{
    ObjectIntroList *list;
    ShooterObject *obj;
    int i;

    memset(&oShooterGame, 0, sizeof(oShooterGame));
    oShooterGame.shg_nLives = SHOOTER_LIVES;
    oShooterGame.shg_eWeapon = SHW_SINGLE;
    oShooterGame.shg_szScore = FIRST_SCORE;
    oShooterGame.shg_bFirstTick = true;
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    iCameraYFloored = 0;
    GFX_DrawBackground(0);
    if (pObjectMap->rmp_nIntroLists > 0) {
        list = &pObjectMap->rmp_introLists[0];
        oShooterGame.shg_nObjects = min(list->oil_nIntros, MAX_SHOOTER_OBJECTS);
        for (i = 0; i < oShooterGame.shg_nObjects; i++) {
            obj = &oShooterGame.shg_aObjects[i];
            SHT_CreateObject(obj, &list->oil_intros[i]);
            switch (obj->sho_type) {
            case ST_ENEMY_SHOT:
                oShooterGame.shg_pEnemyShotGraphics = obj->sho_graphics;
                break;
            case ST_EXPLOSION:
                oShooterGame.shg_pExplosionGraphics = obj->sho_graphics;
                break;
            case ST_PLAYER_SHOT:
                oShooterGame.shg_pPlayerShotGraphics = obj->sho_graphics;
                break;
            default:
                break;
            }
        }
    }
    oShooterGame.shg_playerStart = oShooterGame.shg_aObjects[SHOOTER_PLAYER];
    GAME_StartHiddenMusic(SHOOTER_MUSIC_TRACK);
}

/* Puts all objects on the screen that begin in this tick */
static void SHT_LaunchObjects(void)
{
    ShooterObject *obj;

    while (oShooterGame.shg_iNextObject < oShooterGame.shg_nObjects) {
        obj = &oShooterGame.shg_aObjects[oShooterGame.shg_iNextObject];
        if (obj->sho_type < NUM_LAUNCHED_TYPES) {
            if (obj->sho_x != GEX_POS(oShooterGame.shg_iScroll)) {
                break;
            }
            if (oShooterGame.shg_iNextObject == SHOOTER_PLAYER) {
                obj->sho_x = PLAYER_FIRST_X;
            }
            else if (obj->sho_type == ST_ENEMY_BIG && obj->sho_state == BES_FROM_LEFT) {
                obj->sho_x = APPEARS_LEFT;
            }
            else {
                obj->sho_x = APPEARS_RIGHT;
            }
            obj->sho_nTicks = obj->sho_nShotDelay;
            SHT_AddFlying(obj);
        }
        oShooterGame.shg_iNextObject++;
    }
}

/* Every second picture of a hit enemy is white. The player disappears instead */
static void SHT_DrawObject(ShooterObject *obj)
{
    GXObject drawn;

    obj->sho_nFlashTicks--;
    if (obj->sho_nFlashTicks >= 0 && obj->sho_nFlashTicks % 2 == 0) {
        if (obj->sho_type == ST_PLAYER) {
            obj->sho_pixc = PIXC_INVISIBLE;
        }
        else {
            obj->sho_bWhite = true;
        }
    }
    memset(&drawn, 0, sizeof(drawn));
    drawn.gob_objectLoadData = obj->sho_graphics;
    drawn.gob_currentFrameIndex = obj->sho_frame;
    drawn.gob_flags = obj->sho_flags;
    drawn.gob_xpos = obj->sho_x;
    drawn.gob_ypos = obj->sho_y;
    drawn.gob_xScale = FIXED(1);
    drawn.gob_yScale = FIXED(1);
    drawn.gob_plut = obj->sho_bWhite ? auWhitePalette : NULL;
    drawn.gob_pixc = obj->sho_pixc;
    GOB_DisplayObjectScaleAndRotate(&drawn);
    /* Behind the last frame it goes back to the first one */
    obj->sho_frame = drawn.gob_currentFrameIndex;
    if (obj->sho_bWhite || obj->sho_pixc == PIXC_INVISIBLE) {
        obj->sho_bWhite = false;
        obj->sho_pixc = PIXC_AFTER_FLASH;
    }
}

/* An object has left the screen. true = it is gone */
static bool SHT_LeaveScreen(ShooterObject *obj)
{
    if (obj->sho_x >= GONE_LEFT && obj->sho_x <= GONE_RIGHT && obj->sho_y >= GONE_TOP && obj->sho_y <= GONE_BOTTOM) {
        return false;
    }
    if (obj->sho_type == ST_STAR) {
        /* The same stars come again and again */
        obj->sho_x = APPEARS_RIGHT;
        return false;
    }
    /* A shot enemy with 0 hit points that leaves during its explosion counts as missed too */
    if (SHT_IsEnemy(obj) && obj->sho_nHitPoints >= 0 && obj->sho_nHitPoints <= MISSED_HIT_POINTS) {
        SHT_CountMissedEnemy();
    }
    return true;
}

/* One tick of all objects, and their pictures. false = the game is over */
static bool SHT_UpdateObjects(void)
{
    ShooterObject *obj;
    int i;

    for (i = 0; i < oShooterGame.shg_nFlying; i++) {
        obj = oShooterGame.shg_apFlying[i];
        if (obj == NULL) {
            continue;
        }
        if (!obj->sho_update(obj) || SHT_LeaveScreen(obj)) {
            obj->sho_update = NULL;
            oShooterGame.shg_apFlying[i] = NULL;
            continue;
        }
        /* The next object that is still there brings the player back */
        if (oShooterGame.shg_apFlying[SHOOTER_PLAYER] == NULL && !SHT_RevivePlayer()) {
            return false;
        }
        if (SHT_CheckHits(obj)) {
            obj->sho_update = NULL;
            oShooterGame.shg_apFlying[i] = NULL;
            continue;
        }
        SHT_DrawObject(obj);
    }
    return true;
}

static void SHT_DrawCredits(void)
{
    TXT_DrawPrintFP(GEX_POS(50), GEX_POS(75), "thank you for playing!");
    TXT_DrawPrintFP(GEX_POS(50), GEX_POS(105), "Programming: Evan Lindsay Wells");
    TXT_DrawPrintFP(GEX_POS(50), GEX_POS(115), "             Gregg Tavares");
    TXT_DrawPrintFP(GEX_POS(50), GEX_POS(125), "Design: Evan Lindsay Wells");
    TXT_DrawPrintFP(GEX_POS(50), GEX_POS(135), "Art: Steve Webb");
    TXT_DrawPrintFP(GEX_POS(50), GEX_POS(145), "Music: Steve Henefin");
}

static void SHT_DrawTexts(void)
{
    int nEnemies;

    if (oShooterGame.shg_bGameOver) {
        TXT_DrawPrintFP(GEX_POS(150), GEX_POS(75), "game over");
        TXT_DrawPrintFP(GEX_POS(100), GEX_POS(100), "credits remaining: %d", nShooterCredits - 1);
    }
    TXT_DrawPrintFP(GEX_POS(32), GEX_POS(22), "score = %s", oShooterGame.shg_szScore);
    TXT_DrawPrintFP(GEX_POS(240), GEX_POS(22), "lives = %d", oShooterGame.shg_nLives);
    /* BUG: these are all objects of the level, also the stars, the power-ups and the player */
    nEnemies = oShooterGame.shg_nObjects;
    if (oShooterGame.shg_iScroll > TICK_MISSED_TEXT) {
        TXT_DrawPrintFP(GEX_POS(50), GEX_POS(75), "you missed %d, out of %d enemies", nMissedEnemies, nEnemies);
    }
    if (oShooterGame.shg_iScroll > TICK_PERCENT_TEXT && nEnemies != 0) {
        TXT_DrawPrintFP(GEX_POS(50), GEX_POS(100), "that's %d percent!",
                        FIXED_INT(FIXED(nEnemies - nMissedEnemies) / nEnemies * 100));
    }
    if (oShooterGame.shg_iScroll > TICK_HARDER_TEXT) {
        TXT_DrawPrintFP(GEX_POS(50), GEX_POS(125), "Now try it twice as hard!");
    }
}

/* Draws the picture and waits for the next one */
static void SHT_ShowPicture(uint startVblank)
{
    CEL_DrawCels();
    PAL_UpdateFade();
    GFX_PresentFrame();
    TRACE_Tick();
    GAME_WaitWhilePaused();
    uTimer++;
    /* Background for the next picture */
    GFX_DrawBackground(0);
    /* The only part of Gex that runs at 60 pictures per second */
    WIN_WaitUntilVblank(startVblank + 1);
    if (oShooterGame.shg_bFirstTick) {
        oShooterGame.shg_bFirstTick = false;
        PAL_StartHiddenGameFade(8);
    }
}

/* 0x01D94
   One tick. false = the round is over */
static bool SHT_PlayTick(void)
{
    uint startVblank;

    startVblank = WIN_GetVblanks();
    oShooterGame.shg_nTripleShotTicks--;
    GXINP_ReadPads();
    SHT_LaunchObjects();
    if (nShooterCredits > 0 && !oShooterGame.shg_bGameOver) {
        oShooterGame.shg_bGameOver = !SHT_UpdateObjects();
    }
    if (oShooterGame.shg_bGameOver) {
        oShooterGame.shg_nEndTicks++;
        if (oShooterGame.shg_nEndTicks >= GAME_OVER_TICKS) {
            return false;
        }
    }
    oShooterGame.shg_iScroll++;
    if (oShooterGame.shg_iScroll > TICK_ROUND_END) {
        /* The original also does this after the screen without credits, again and again */
        if (nShooterCredits > 0) {
            iShooterDifficulty *= 2;
        }
        return false;
    }
    if (nShooterCredits == 0) {
        SHT_DrawCredits();
    }
    SHT_DrawTexts();
    SHT_ShowPicture(startVblank);
    return bQuitGame == 0 && !bNewGameRequested;
}

/* 0x030B4
   Every round costs a credit. After the screen without credits the original goes on with -1, and an empty screen: here
   it comes again */
static void SHT_StartNextRound(void)
{
    if (nShooterCredits > 0) {
        nShooterCredits--;
    }
    SHT_StartRound();
}

/* 0x03780 */
void GAME_RunShooter(void)
{
    static FONTType font;

    TXT_LoadFont(&font, GFILE_FONT);
    memset(auWhitePalette, 0xff, sizeof(auWhitePalette));
    /* The first round takes one */
    nShooterCredits = SHOOTER_CREDITS + 1;
    iShooterDifficulty = 1;
    nMissedEnemies = 0;
    GAME_RunHiddenGame(LV_BONUS_6, SHT_StartNextRound, SHT_PlayTick);
    RIMP_FreeAll();
}
