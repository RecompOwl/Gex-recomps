/* Breakout: the rounds, the score and the messages.

   A portal in "The Project" (LV_SCIFI_SL68) leads here. The original has no way back to Gex: after each round it starts
   again. Here "New game" (F2) leads to the title */
#include "gex_breakout.h"

/* The original wants 30 ticks per second with 140 targets and more, else 20. But a 3DO is too slow for that: it manages
   about 17 with all 224 targets and 24 with 150. So 20 is its normal speed */
#define VBLANKS_PER_EXTRA_TICK 3
#define EXTRA_MUSIC_TRACK 24
#define FIRST_LIVES 5
#define BALL_START_Y GEX_POS(200)
/* The ball only hits something when it is this near to the screen */
#define BALL_NEAR_LEFT GEX_POS(-10)
#define BALL_NEAR_RIGHT GEX_POS(SCREEN_WIDTH + 50)

#define MAX_TARGETS 300 /* with more of them he has lost */
#define MAX_EXTRA_SCORE 99999
#define NUM_SCORE_DIGITS 5
#define LIVES_BALL_FRAMES 8
#define MESSAGE_TICKS 100
/* Frames of the messages, one of them is chosen */
#define MSG_NO_TARGETS 1
#define NUM_MSG_NO_TARGETS 5
#define MSG_NO_LIVES 6
#define NUM_MSG_NO_LIVES 3
#define MSG_TOO_MANY_TARGETS 9
#define NUM_MSG_TOO_MANY_TARGETS 2
#define MSG_MAX_SCORE 11
#define NUM_MSG_MAX_SCORE 2

ExtraGame oExtraGame;

/* 0x0AF58
   Like GOB_DisplayObjectScaleAndRotate of Gex.
   BUG: the original gives the two targets of the power-up an angle of 45, but as a fraction of a step, so they are not
   turned */
void EXT_DrawObject(ExtraObject *obj)
{
    GXObject drawn;

    memset(&drawn, 0, sizeof(drawn));
    drawn.gob_objectLoadData = obj->xob_graphics;
    drawn.gob_currentFrameIndex = obj->xob_frame;
    drawn.gob_flags = obj->xob_flags;
    drawn.gob_xpos = obj->xob_x;
    drawn.gob_ypos = obj->xob_y;
    drawn.gob_xScale = obj->xob_scale;
    drawn.gob_yScale = obj->xob_scale;
    drawn.gob_pixc = obj->xob_pixc;
    GOB_DisplayObjectScaleAndRotate(&drawn);
    /* Behind the last frame it goes back to the first one */
    obj->xob_frame = drawn.gob_currentFrameIndex;
}

static GXObFrame *EXT_GetFrame(ExtraObject *obj)
{
    GXObFrame *frame;

    frame = GOB_GetAnimFrame(obj->xob_graphics, 0, obj->xob_frame);
    return frame != NULL ? frame : GOB_GetAnimFrame(obj->xob_graphics, 0, 0);
}

/* A point of the current frame in the level: where the ball or a target comes out, or the place of a digit */
bool EXT_GetHotspot(ExtraObject *obj, int index, int *x, int *y)
{
    GXObFrame *frame;
    const int *spots;

    frame = EXT_GetFrame(obj);
    if (frame == NULL || frame->gxfrm_hotspots == NULL || frame->gxfrm_hotspots->gxhtb_numTables == 0) {
        return false;
    }
    /* The number of points, then x and y of each */
    spots = frame->gxfrm_hotspots->gxhtb_tables[0];
    if (spots == NULL || index >= spots[0]) {
        return false;
    }
    spots += 1 + index * 2;
    *x = (obj->xob_flags & OB_FLIPX) == 0 ? obj->xob_x + spots[0] : obj->xob_x - spots[0];
    *y = obj->xob_y + spots[1];
    return true;
}

/* 0x00F3C
   Puts the hit area of the current frame to the place of the object. false = it has none */
bool EXT_UpdateHitArea(ExtraObject *obj)
{
    GXObFrame *frame;
    const GXHitArea *area;

    frame = EXT_GetFrame(obj);
    if (frame == NULL || frame->gxfrm_hitAreas == NULL || frame->gxfrm_hitAreas[0].gxha_left == HIT_AREA_END) {
        return false;
    }
    area = &frame->gxfrm_hitAreas[0];
    if ((obj->xob_flags & OB_FLIPX) == 0) {
        obj->xob_hitArea.gxha_left = obj->xob_x + area->gxha_left;
        obj->xob_hitArea.gxha_right = obj->xob_x + area->gxha_right;
    }
    else {
        obj->xob_hitArea.gxha_left = obj->xob_x - area->gxha_right;
        obj->xob_hitArea.gxha_right = obj->xob_x - area->gxha_left;
    }
    obj->xob_hitArea.gxha_top = obj->xob_y + area->gxha_top;
    obj->xob_hitArea.gxha_bottom = obj->xob_y + area->gxha_bottom;
    return true;
}

/* 0x11A84 */
void EXT_PlaySound(E_EXTRASFX snd, int volume, int priority)
{
    SND_PlaySound(snd, SOUND_SIDE_FULL, SOUND_SIDE_FULL, volume, priority, snd);
}

/* 0x02CE4
   The digits are frames 1 to 10 of the graphics, frame 0 is the box with a point for each digit, the last one first */
static bool EXT_ScoreUpdate(ExtraObject *obj)
{
    ExtraObject digit;
    int rest;
    int i;

    obj->xob_x = iCameraX + GEX_POS(54);
    obj->xob_y = GEX_POS(227);
    obj->xob_frame = 0;
    EXT_DrawObject(obj);
    memset(&digit, 0, sizeof(digit));
    digit.xob_graphics = obj->xob_graphics;
    digit.xob_scale = FIXED(0.6875);
    rest = oExtraGame.xg_iScore;
    for (i = 0; i < NUM_SCORE_DIGITS && (rest != 0 || i == 0); i++) {
        if (EXT_GetHotspot(obj, i, &digit.xob_x, &digit.xob_y)) {
            digit.xob_frame = 1 + rest % 10;
            EXT_DrawObject(&digit);
        }
        rest /= 10;
    }
    return true;
}

/* 0x02ED8
   A turning ball, an x and the number of balls without the one in the game */
static bool EXT_LivesUpdate(ExtraObject *obj)
{
    ExtraObject *ball;
    ExtraObject *digit;

    ball = &oExtraGame.xg_livesBall;
    digit = &oExtraGame.xg_livesDigit;
    obj->xob_x = iCameraX + GEX_POS(277);
    ball->xob_x = iCameraX + GEX_POS(262);
    digit->xob_x = iCameraX + GEX_POS(297);
    ball->xob_frame--;
    if (ball->xob_frame < 0) {
        ball->xob_frame = LIVES_BALL_FRAMES - 1;
    }
    if (oExtraGame.xg_nLives > 0) {
        /* Frame 1 is the 0 */
        digit->xob_frame = oExtraGame.xg_nLives;
    }
    EXT_DrawObject(obj);
    EXT_DrawObject(ball);
    EXT_DrawObject(digit);
    return true;
}

/* 0x02FA4 */
static bool EXT_LivesStart(ExtraObject *obj)
{
    ExtraObject *ball;
    ExtraObject *digit;

    obj->xob_y = GEX_POS(230);
    obj->xob_update = EXT_LivesUpdate;
    ball = &oExtraGame.xg_livesBall;
    ball->xob_graphics = oExtraGame.xg_pBall != NULL ? oExtraGame.xg_pBall->xob_graphics : NULL;
    ball->xob_scale = FIXED(0.4375);
    ball->xob_y = GEX_POS(220);
    digit = &oExtraGame.xg_livesDigit;
    digit->xob_graphics = obj->xob_graphics;
    digit->xob_scale = FIXED(0.75);
    digit->xob_y = GEX_POS(223);
    return true;
}

/* Start values of an object. The level file has more fields, but no other ones for these types */
static void EXT_SetStartValue(ExtraObject *obj, const StartValue *value)
{
    switch (GOB_FIELD_NUMBER(value->svl_type)) {
    case SFD_xVel:
        obj->xob_xVel = (int)value->svl_value;
        break;
    case SFD_maxxVel:
        obj->xob_xVelMax = (int)value->svl_value;
        break;
    case SFD_xAccl:
        obj->xob_xAcc = (int)value->svl_value;
        break;
    case SFD_work2:
        obj->xob_targetKind = UTL_Clamp((int)value->svl_value, 0, NUM_TARGET_KINDS - 1);
        break;
    default:
        DEBUG_Printf("Breakout: start value %d of type %d is unknown\n", GOB_FIELD_NUMBER(value->svl_type),
                     obj->xob_type);
        break;
    }
}

/* Where an object of this type belongs. NULL = the list is full */
static ExtraObject *EXT_AddObject(const ExtraObject *obj)
{
    ExtraObject *added;

    switch (obj->xob_type) {
    case XT_MESSAGE:
        added = &oExtraGame.xg_message;
        break;
    case XT_PLAYER:
    case XT_BONUS_WAIT:
    case XT_DROPPER_WAIT:
    case XT_BALL_HELD:
        if (oExtraGame.xg_nFlying >= MAX_FLYING_OBJECTS) {
            return NULL;
        }
        added = &oExtraGame.xg_aFlying[oExtraGame.xg_nFlying++];
        break;
    default:
        if (oExtraGame.xg_nObjects >= MAX_EXTRA_OBJECTS) {
            return NULL;
        }
        added = &oExtraGame.xg_aObjects[oExtraGame.xg_nObjects++];
        break;
    }
    *added = *obj;
    return added;
}

/* Creates one object of the level */
static void EXT_CreateObject(const ObjectIntro *intro)
{
    static ExtraObjectFunc *const apfnUpdate[NUM_EXTRA_TYPES] = {
        [XT_PLAYER] = EXT_PlayerUpdate, [XT_DROPPER_WAIT] = EXT_DropperWait,
        [XT_BALL_HELD] = EXT_BallHeld,  [XT_BONUS_WAIT] = EXT_BonusWait,
        [XT_LIVES] = EXT_LivesStart,    [XT_SCORE] = EXT_ScoreUpdate}; /* 0x1D420 */
    ExtraObject obj;
    ExtraObject *added;
    GXObjecTableEntry *entry;
    const StartValue *value;
    int type;

    type = OIN_TYPE(intro->oin_IndexByYNType);
    entry = M1_GetObjectEntry(OIN_LOAD_ID(intro->oin_FlagsNLoadID));
    if (type >= NUM_EXTRA_TYPES || entry == NULL) {
        DEBUG_Printf("Breakout: object of type %d without graphics\n", type);
        return;
    }
    memset(&obj, 0, sizeof(obj));
    obj.xob_type = (E_EXTRATYPE)type;
    obj.xob_graphics = entry->gte_loadData;
    obj.xob_flags = intro->oin_FlagsNLoadID & (OB_FLIPX | OB_FLIPY);
    obj.xob_x = OIN_X(intro->oin_InitPos);
    obj.xob_y = type == XT_BALL_HELD ? BALL_START_Y : OIN_Y(intro->oin_InitPos);
    obj.xob_scale = FIXED(1);
    for (value = entry->gte_initData; value->svl_type != 0; value++) {
        EXT_SetStartValue(&obj, value);
    }
    if (type == XT_TARGET) {
        oExtraGame.xg_nTargets++;
        obj.xob_update = EXT_ChooseTargetMove();
        obj.xob_step = UTL_ReallyRandom(5);
    }
    else {
        obj.xob_update = apfnUpdate[type];
    }
    for (value = intro->oin_pWired; value->svl_type != 0; value++) {
        if ((value->svl_type & WIRED_CREATE_OBJECT) == 0) {
            EXT_SetStartValue(&obj, value);
        }
    }
    obj.xob_xVelStart = obj.xob_xVel;
    added = EXT_AddObject(&obj);
    if (type == XT_BALL_HELD) {
        oExtraGame.xg_pBall = added;
    }
    else if (type == XT_TARGET && oExtraGame.xg_apTargetGraphics[obj.xob_targetKind] == NULL) {
        oExtraGame.xg_apTargetGraphics[obj.xob_targetKind] = obj.xob_graphics;
    }
}

/* 0x00628 */
static void EXT_StartRound(void)
{
    ObjectIntroList *list;
    int i;

    memset(&oExtraGame, 0, sizeof(oExtraGame));
    oExtraGame.xg_nLives = FIRST_LIVES;
    oExtraGame.xg_bBallHeld = true;
    oExtraGame.xg_nEndTicks = -1;
    oExtraGame.xg_bFirstTick = true;
    iCameraX = 0;
    iCameraY = 0;
    GFX_DrawBackground(0);
    if (pObjectMap->rmp_nIntroLists > 0) {
        list = &pObjectMap->rmp_introLists[0];
        for (i = 0; i < list->oil_nIntros; i++) {
            EXT_CreateObject(&list->oil_intros[i]);
        }
    }
    /* The same file once, then again and again. Louder than in Gex */
    iMusicPlaying = EXTRA_MUSIC_TRACK;
    iLevelRespawnMusic = EXTRA_MUSIC_TRACK;
    iMusicVolume = MUSIC_FULL_VOLUME;
    SND_SetMusicTrack(EXTRA_MUSIC_TRACK);
    SND_SetMusicTrack(EXTRA_MUSIC_TRACK);
    SND_ResumeMusic();
}

/* One tick of all objects. During a message only the score and the lives go on. These two are also drawn here */
static void EXT_UpdateObjects(void)
{
    ExtraObject *obj;
    int i;

    for (i = 0; i < oExtraGame.xg_nObjects; i++) {
        obj = &oExtraGame.xg_aObjects[i];
        if (obj->xob_update == NULL) {
            continue;
        }
        if ((oExtraGame.xg_nEndTicks < 0 || obj->xob_type == XT_SCORE || obj->xob_type == XT_LIVES) &&
            !obj->xob_update(obj)) {
            obj->xob_update = NULL;
        }
    }
    if (oExtraGame.xg_nEndTicks >= 0) {
        return;
    }
    for (i = 0; i < oExtraGame.xg_nFlying; i++) {
        obj = &oExtraGame.xg_aFlying[i];
        obj->xob_update(obj);
        if (obj->xob_type == XT_BALL && obj->xob_x > iCameraX + BALL_NEAR_LEFT &&
            obj->xob_x < iCameraX + BALL_NEAR_RIGHT) {
            EXT_BallCheckHits(obj);
        }
    }
}

static void EXT_DrawObjects(void)
{
    ExtraObject *obj;
    int i;

    for (i = 0; i < oExtraGame.xg_nObjects; i++) {
        obj = &oExtraGame.xg_aObjects[i];
        if (obj->xob_update != NULL && obj->xob_type != XT_LIVES && obj->xob_type != XT_SCORE) {
            EXT_DrawObject(obj);
        }
    }
    for (i = 0; i < oExtraGame.xg_nFlying; i++) {
        obj = &oExtraGame.xg_aFlying[i];
        switch (obj->xob_type) {
        case XT_BALL_HELD:
        case XT_BONUS_WAIT:
        case XT_DROPPER_WAIT:
            break;
        case XT_PLAYER:
            /* Else he has been drawn with the targets around him */
            if (oExtraGame.xg_ePowerUp != XPU_ACTIVE) {
                EXT_DrawObject(obj);
            }
            break;
        default:
            EXT_DrawObject(obj);
            break;
        }
    }
}

/* The round is over if bOver: shows one of the texts from firstText on */
static void EXT_CheckEnd(bool bOver, int firstText, int nTexts, int scale)
{
    ExtraObject *box;
    ExtraObject *text;

    if (!bOver) {
        return;
    }
    box = &oExtraGame.xg_message;
    text = &oExtraGame.xg_messageText;
    if (oExtraGame.xg_nEndTicks < 0) {
        oExtraGame.xg_nEndTicks = MESSAGE_TICKS;
        box->xob_frame = 0;
        box->xob_x = iCameraX + GEX_POS(130);
        box->xob_y = GEX_POS(110);
        text->xob_graphics = box->xob_graphics;
        text->xob_frame = firstText + UTL_ReallyRandom(nTexts);
        text->xob_x = iCameraX + GEX_POS(130);
        text->xob_y = GEX_POS(100);
        text->xob_scale = scale;
    }
    EXT_DrawObject(box);
    EXT_DrawObject(text);
}

/* 0x054AC
   One tick. false = the round is over */
static bool EXT_PlayTick(void)
{
    uint startVblank;

    startVblank = WIN_GetVblanks();
    GXINP_ReadPads();
    iCameraXFloored = iCameraX;
    iCameraYFloored = iCameraY;
    EXT_UpdateObjects();
    EXT_DrawObjects();
    EXT_CheckEnd(oExtraGame.xg_nTargets == 0, MSG_NO_TARGETS, NUM_MSG_NO_TARGETS, FIXED(0.8125));
    EXT_CheckEnd(oExtraGame.xg_iScore > MAX_EXTRA_SCORE, MSG_MAX_SCORE, NUM_MSG_MAX_SCORE, FIXED(0.8125));
    EXT_CheckEnd(oExtraGame.xg_nTargets > MAX_TARGETS, MSG_TOO_MANY_TARGETS, NUM_MSG_TOO_MANY_TARGETS, FIXED(0.6875));
    EXT_CheckEnd(oExtraGame.xg_nLives == 0, MSG_NO_LIVES, NUM_MSG_NO_LIVES, FIXED(0.8125));
    CEL_DrawCels();
    PAL_UpdateFade();
    GFX_PresentFrame();
    TRACE_Tick();
    GAME_WaitWhilePaused();
    uTimer++;
    /* Background for the next picture */
    GFX_DrawBackground(0);
    WIN_WaitUntilVblank(startVblank + VBLANKS_PER_EXTRA_TICK);
    if (oExtraGame.xg_bFirstTick) {
        oExtraGame.xg_bFirstTick = false;
        PAL_StartBreakoutFade(8);
    }
    if (oExtraGame.xg_nEndTicks == 0) {
        return false;
    }
    if (oExtraGame.xg_nEndTicks > 0) {
        oExtraGame.xg_nEndTicks--;
    }
    return abPadPressed.stop == 0 && bQuitGame == 0 && !bNewGameRequested;
}

/* 0x0639C */
static void EXT_EndRound(void)
{
    SND_StopMusic();
    iMusicPlaying = 0;
    if (bQuitGame == 0) {
        GFX_FadeToBlack(15);
    }
    PAL_StartFade(0, FADE_TO_BLACK);
    GFX_DrawBackground(1);
}

/* 0x0657C
   false = it is not on this disc */
static bool EXT_LoadLevel(void)
{
    iCurrentLevel = LV_SECRET6;
    M1_BeginLoadingLevel();
    bLevelLoaded = 1;
    if (iCurrentLevel != LV_SECRET6 || pLevelBuffer->lvl_part == NULL) {
        M1_EndOfLevel();
        return false;
    }
    M1_RelocateLevel(pLevelBuffer);
    iPlayingLevel = iCurrentLevel;
    return true;
}

/* 0x067A4 */
void GAME_RunBreakout(void)
{
    int savedVolume;

    savedVolume = iMusicVolume;
    GFX_OpenGraphics();
    pPlayer = NULL;
    /* The original gets its random numbers from the hardware */
    UTL_SeedAllRandom(SYS_GetMicroseconds());
    TRACE_StartLevel();
    while (bQuitGame == 0 && !bNewGameRequested && EXT_LoadLevel()) {
        EXT_StartRound();
        while (EXT_PlayTick()) {
            /* Until the message at the end, or the stop button */
        }
        EXT_EndRound();
        M1_EndOfLevel();
    }
    iMusicVolume = savedVolume;
    iAppState = APP_GAME;
}
