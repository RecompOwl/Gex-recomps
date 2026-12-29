/* Recorder for tests: plays one level with a generated input and writes a line per tick, so that two versions of the
   program can be compared. It has its own clock and runs as fast as possible, without window and sound */
#include "gex_breakout.h"
#include "gex_shooter.h"

#define HASH_START 2166136261u
#define HASH_FACTOR 16777619u
#define NUM_INPUTS 60 /* generated input */
#define MAX_INPUTS 4000 /* GEX_BUTTONS */
#define INPUT_WAIT_TICKS 30 /* The player can move then */

int bTrace;
uint uTraceSoundHash;
static int nTraceTicks;
static int iTraceTick;
static uint uTraceInputSeed;
static int iDumpTick = -1;
static bool bDumpAll;
static bool bInputWaits; /* not started yet */
static byte abTraceInput[MAX_INPUTS * 6 + 1];
static FILE *pTraceFile;
static FILE *pFilmFile;
static uint auHeldButtons[NUM_PADS]; /* GEX_PADS */

static uint TRACE_Hash(uint hash, uint value)
{
    int i;

    for (i = 0; i < 4; i++) {
        hash = (hash ^ (value & 0xff)) * HASH_FACTOR;
        value >>= 8;
    }
    return hash;
}

static uint TRACE_Random(uint range)
{
    uTraceInputSeed = uTraceInputSeed * 1103515245u + 12345u;
    return (uTraceInputSeed >> 16) % range;
}

static byte *TRACE_AddButtons(byte *out, uint bits, int nTicks)
{
    *out++ = 1;
    *out++ = (byte)nTicks;
    *out++ = (byte)(bits >> 24);
    *out++ = (byte)(bits >> 16);
    *out++ = (byte)(bits >> 8);
    *out++ = (byte)bits;
    return out;
}

/* The input: each entry is a number of ticks with some buttons */
static void TRACE_MakeInput(void)
{
    static const uint auMove[5] = {0, PADBIT_LEFT, PADBIT_RIGHT, PADBIT_RIGHT, PADBIT_LEFT};
    static const uint auLook[5] = {0, 0, 0, PADBIT_UP, PADBIT_DOWN};
    static const uint auButton[6] = {0, 0, PADBIT_A, PADBIT_B, PADBIT_C, PADBIT_A | PADBIT_LEFT_SHIFT};
    byte *out = abTraceInput;
    uint bits;
    int nTicks;
    int i;

    for (i = 0; i < NUM_INPUTS; i++) {
        nTicks = 3 + (int)TRACE_Random(23);
        bits = auMove[TRACE_Random(5)];
        bits |= auLook[TRACE_Random(5)];
        bits |= auButton[TRACE_Random(6)];
        out = TRACE_AddButtons(out, bits, nTicks);
    }
    *out = 3;
}

/* GEX_PADS = buttons of pad 1,buttons of pad 2 (hexadecimal): they are held all the time, with the functions of the
   developers. GEX_DEBUG_LEVEL = first debug level */
static void TRACE_StartDeveloperTest(const char *buttons)
{
    const char *level;

    if (sscanf(buttons, "%x,%x", &auHeldButtons[0], &auHeldButtons[1]) != NUM_PADS) {
        ERR_Fatal("GEX_PADS: buttons of pad 1,buttons of pad 2");
    }
    bInputWaits = false;
    DEV_Enable();
    level = getenv("GEX_DEBUG_LEVEL");
    if (level != NULL) {
        iDebugLevel = atoi(level);
    }
}

/* GEX_BUTTONS = buttons:ticks,buttons:ticks,... instead of the generated input */
static void TRACE_ReadButtons(const char *text)
{
    byte *out = abTraceInput;
    uint bits;
    int nTicks;
    int length;

    while (out < abTraceInput + sizeof(abTraceInput) - 1 && sscanf(text, "%x:%d%n", &bits, &nTicks, &length) == 2) {
        out = TRACE_AddButtons(out, bits, nTicks);
        text += length;
        if (*text == ',') {
            text++;
        }
    }
    *out = 3;
}

uint TRACE_GetPad(int pad)
{
    return uTimer + 1 >= INPUT_WAIT_TICKS ? auHeldButtons[pad] : 0;
}

void TRACE_Start(int seed, int nTicks, const char *fileName)
{
    const char *dumpTick;
    const char *filmName;
    const char *buttons;
    const char *pads;

    bTrace = 1;
    /* The screens show the pad of the 3DO, for the comparison with the original */
    oSettings.set_eButtonLayout = LAYOUT_3DO;
    PAD_SetGamepadUsed(true);
    /* GEX_LOOK_AHEAD = 1: with a secret tick before each tick, which must not change the recording */
    oSettings.set_b60FpsRendering = getenv("GEX_LOOK_AHEAD") != NULL;
    uTraceInputSeed = (uint)seed;
    nTraceTicks = nTicks;
    pTraceFile = fopen(fileName, "w");
    if (pTraceFile == NULL) {
        ERR_Fatal("%s cannot be written", fileName);
    }
    /* Seed 0: nobody touches the pad */
    bInputWaits = seed != 0;
    /* GEX_DUMP = tick: also writes all objects of that tick, and its picture into the file GEX_PICTURE (ppm).
       GEX_DUMP_ALL: the objects of every tick */
    dumpTick = getenv("GEX_DUMP");
    if (dumpTick != NULL) {
        iDumpTick = atoi(dumpTick);
    }
    bDumpAll = getenv("GEX_DUMP_ALL") != NULL;
    filmName = getenv("GEX_FILM");
    pFilmFile = filmName != NULL ? fopen(filmName, "wb") : NULL;
    TRACE_MakeInput();
    buttons = getenv("GEX_BUTTONS");
    if (buttons != NULL) {
        TRACE_ReadButtons(buttons);
    }
    pads = getenv("GEX_PADS");
    if (pads != NULL) {
        TRACE_StartDeveloperTest(pads);
    }
    bSfxEnabled = 1;
    /* Speech runs in real time, a test does not */
    bVoiceEnabled = 0;
    bMusicEnabled = 1;
}

void TRACE_Sound(int snd, int pan, int volume)
{
    uTraceSoundHash = TRACE_Hash(TRACE_Hash(TRACE_Hash(uTraceSoundHash, snd), pan), volume);
}

static uint TRACE_HashObject(uint hash, const GXObject *obj)
{
    hash = TRACE_Hash(hash, obj->gob_type);
    hash = TRACE_Hash(hash, obj->gob_currentFrameGroup);
    hash = TRACE_Hash(hash, obj->gob_currentFrameIndex);
    hash = TRACE_Hash(hash, obj->gob_flags);
    hash = TRACE_Hash(hash, obj->gob_state);
    hash = TRACE_Hash(hash, obj->gob_xpos);
    hash = TRACE_Hash(hash, obj->gob_ypos);
    hash = TRACE_Hash(hash, obj->gob_xVel);
    hash = TRACE_Hash(hash, obj->gob_yVel);
    hash = TRACE_Hash(hash, obj->gob_xAccl);
    hash = TRACE_Hash(hash, obj->gob_yAccl);
    /* Message boxes keep their font there */
    if (obj->gob_type != OBT_HINT_BOX) {
        hash = TRACE_Hash(hash, obj->gob_flashTime);
    }
    hash = TRACE_Hash(hash, obj->gob_pixc);
    hash = TRACE_Hash(hash, obj->gob_angle);
    hash = TRACE_Hash(hash, obj->gob_xScale);
    hash = TRACE_Hash(hash, obj->gob_yScale);
    hash = TRACE_Hash(hash, obj->gob_flags2);
    hash = TRACE_Hash(hash, obj->gob_platHitType);
    hash = TRACE_Hash(hash, obj->gob_ClidPriority);
    return hash;
}

static void TRACE_DumpObject(int layer, const GXObject *obj)
{
    fprintf(pTraceFile, "  L%d type %d gr %d.%d fl %08x st %d pos %08x %08x vel %x %x acc %x %x ft %d", layer,
            (int)obj->gob_type, obj->gob_currentFrameGroup, obj->gob_currentFrameIndex, (uint)obj->gob_flags,
            (int)obj->gob_state, (uint)obj->gob_xpos, (uint)obj->gob_ypos, (uint)obj->gob_xVel, (uint)obj->gob_yVel,
            (uint)obj->gob_xAccl, (uint)obj->gob_yAccl, obj->gob_flashTime);
    fprintf(pTraceFile, " pixc %x ang %x sc %x %x fl2 %08x plat %d prio %d\n", (uint)obj->gob_pixc,
            (uint)obj->gob_angle, (uint)obj->gob_xScale, (uint)obj->gob_yScale, (uint)obj->gob_flags2,
            (int)obj->gob_platHitType, (int)obj->gob_ClidPriority);
}

static void TRACE_DumpPicture(void)
{
    const char *fileName;
    const uint *picture;
    FILE *file;
    int i;

    fileName = getenv("GEX_PICTURE");
    file = fileName != NULL ? fopen(fileName, "wb") : NULL;
    if (file == NULL) {
        return;
    }
    fprintf(file, "P6 %d %d 255\n", SCREEN_WIDTH, SCREEN_HEIGHT);
    picture = GFX_GetPicture();
    for (i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        fputc((int)(picture[i] >> 16 & 0xff), file);
        fputc((int)(picture[i] >> 8 & 0xff), file);
        fputc((int)(picture[i] & 0xff), file);
    }
    fclose(file);
}

/* GEX_FILM = file: the pictures of all ticks one after the other, 4 bytes per pixel */
static void TRACE_AddToFilm(void)
{
    if (pFilmFile != NULL) {
        fwrite(GFX_GetPicture(), sizeof(uint), SCREEN_WIDTH * SCREEN_HEIGHT, pFilmFile);
        fflush(pFilmFile);
    }
}

static uint TRACE_HashExtraObject(uint hash, char *list, int index, const ExtraObject *obj)
{
    hash = TRACE_Hash(hash, (uint)index);
    hash = TRACE_Hash(hash, obj->xob_type);
    hash = TRACE_Hash(hash, obj->xob_frame);
    hash = TRACE_Hash(hash, obj->xob_flags);
    hash = TRACE_Hash(hash, obj->xob_x);
    hash = TRACE_Hash(hash, obj->xob_y);
    hash = TRACE_Hash(hash, obj->xob_xVel);
    hash = TRACE_Hash(hash, obj->xob_yVel);
    hash = TRACE_Hash(hash, obj->xob_step);
    hash = TRACE_Hash(hash, obj->xob_nHits);
    hash = TRACE_Hash(hash, obj->xob_scale);
    hash = TRACE_Hash(hash, obj->xob_pixc);
    if (iTraceTick == iDumpTick || bDumpAll) {
        fprintf(pTraceFile, "  %s%d type %d fr %d fl %08x pos %08x %08x vel %x %x step %d hits %d sc %x pixc %x\n",
                list, index, (int)obj->xob_type, obj->xob_frame, (uint)obj->xob_flags, (uint)obj->xob_x,
                (uint)obj->xob_y, (uint)obj->xob_xVel, (uint)obj->xob_yVel, obj->xob_step, obj->xob_nHits,
                (uint)obj->xob_scale, (uint)obj->xob_pixc);
    }
    return hash;
}

/* The same for the Breakout game */
static uint TRACE_HashExtraObjects(int *pnObjects)
{
    uint hash;
    int i;

    hash = HASH_START;
    *pnObjects = 0;
    for (i = 0; i < oExtraGame.xg_nObjects; i++) {
        if (oExtraGame.xg_aObjects[i].xob_update != NULL) {
            hash = TRACE_HashExtraObject(hash, "O", i, &oExtraGame.xg_aObjects[i]);
            (*pnObjects)++;
        }
    }
    for (i = 0; i < oExtraGame.xg_nFlying; i++) {
        hash = TRACE_HashExtraObject(hash, "F", i, &oExtraGame.xg_aFlying[i]);
        (*pnObjects)++;
    }
    if (oExtraGame.xg_ePowerUp == XPU_ACTIVE) {
        for (i = 0; i < NUM_ORBITERS; i++) {
            hash = TRACE_HashExtraObject(hash, "P", i, &oExtraGame.xg_aOrbiters[i]);
        }
    }
    if (iTraceTick == iDumpTick || bDumpAll) {
        fprintf(pTraceFile, "  game score %d lives %d targets %d camera %x power-up %d %d end %d\n",
                oExtraGame.xg_iScore, oExtraGame.xg_nLives, oExtraGame.xg_nTargets, (uint)iCameraX,
                (int)oExtraGame.xg_ePowerUp, oExtraGame.xg_nPowerUpTicks, oExtraGame.xg_nEndTicks);
    }
    hash = TRACE_Hash(hash, oExtraGame.xg_nLives);
    hash = TRACE_Hash(hash, oExtraGame.xg_iScore);
    return TRACE_Hash(hash, iCameraX);
}

/* The same for the space shooter */
static uint TRACE_HashShooterObjects(int *pnObjects)
{
    const ShooterObject *obj;
    uint hash;
    int i;

    hash = HASH_START;
    *pnObjects = 0;
    for (i = 0; i < oShooterGame.shg_nFlying; i++) {
        obj = oShooterGame.shg_apFlying[i];
        if (obj == NULL) {
            continue;
        }
        (*pnObjects)++;
        hash = TRACE_Hash(hash, (uint)i);
        hash = TRACE_Hash(hash, obj->sho_type);
        hash = TRACE_Hash(hash, obj->sho_frame);
        hash = TRACE_Hash(hash, obj->sho_flags);
        hash = TRACE_Hash(hash, obj->sho_x);
        hash = TRACE_Hash(hash, obj->sho_y);
        hash = TRACE_Hash(hash, obj->sho_xVel);
        hash = TRACE_Hash(hash, obj->sho_yVel);
        hash = TRACE_Hash(hash, obj->sho_nHitPoints);
        hash = TRACE_Hash(hash, obj->sho_nTicks);
        hash = TRACE_Hash(hash, obj->sho_nFlashTicks);
        if (iTraceTick == iDumpTick || bDumpAll) {
            fprintf(pTraceFile, "  F%d type %d fr %d fl %08x pos %08x %08x vel %x %x hp %d ticks %d flash %d\n", i,
                    (int)obj->sho_type, obj->sho_frame, (uint)obj->sho_flags, (uint)obj->sho_x, (uint)obj->sho_y,
                    (uint)obj->sho_xVel, (uint)obj->sho_yVel, obj->sho_nHitPoints, obj->sho_nTicks,
                    obj->sho_nFlashTicks);
        }
    }
    if (iTraceTick == iDumpTick || bDumpAll) {
        fprintf(pTraceFile, "  game scroll %d lives %d credits %d missed %d weapon %d difficulty %d score %s\n",
                oShooterGame.shg_iScroll, oShooterGame.shg_nLives, nShooterCredits, nMissedEnemies,
                (int)oShooterGame.shg_eWeapon, iShooterDifficulty, oShooterGame.shg_szScore);
    }
    hash = TRACE_Hash(hash, oShooterGame.shg_nLives);
    hash = TRACE_Hash(hash, nMissedEnemies);
    return TRACE_Hash(hash, nShooterCredits);
}

/* All objects as one number, layer by layer */
static uint TRACE_HashObjects(int *pnObjects)
{
    GXObject *obj;
    uint hash;
    int layer;

    hash = HASH_START;
    *pnObjects = 0;
    for (layer = 0; layer < COUNT_OF(alstActiveObjs); layer++) {
        for (obj = (GXObject *)alstActiveObjs[layer].lst_head; obj->gob_node.nd_next != NULL;
             obj = (GXObject *)obj->gob_node.nd_next) {
            hash = TRACE_HashObject(TRACE_Hash(hash, (uint)layer), obj);
            (*pnObjects)++;
            if (iTraceTick == iDumpTick || bDumpAll) {
                TRACE_DumpObject(layer, obj);
            }
        }
    }
    return hash;
}

/* The objects of what is running now */
static uint TRACE_HashAllObjects(int *pnObjects)
{
    switch (iAppState) {
    case APP_BREAKOUT:
        return TRACE_HashExtraObjects(pnObjects);
    case APP_SHOOTER:
        return TRACE_HashShooterObjects(pnObjects);
    default:
        return TRACE_HashObjects(pnObjects);
    }
}

static uint TRACE_HashPicture(void)
{
    const uint *picture;
    uint hash;
    int i;

    hash = HASH_START;
    picture = GFX_GetPicture();
    for (i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        hash = (hash ^ picture[i]) * HASH_FACTOR;
    }
    return hash;
}

/* GEX_LOAD_SCENE = 1: the recording begins with the load scene of the level. Gex is in some of them, so his graphics
   must be there before, as after the level select */
E_GAMEMODE TRACE_GetStartMode(void)
{
    if (bTrace == 0 || getenv("GEX_LOAD_SCENE") == NULL) {
        return GM_PLAY_LEVEL;
    }
    GOB_LoadGXData();
    while (GOB_ResolveLoadObject() == 0) {
    }
    return GM_LOAD_SCENE;
}

/* Before the first tick of a level: the same random numbers for every version */
void TRACE_StartLevel(void)
{
    if (bTrace != 0 && iTraceTick == 0) {
        UTL_SeedAllRandom(1);
        SND_VoiceClearPool();
    }
}

/* After every drawn tick: tick, level, time, random seed, number of objects, objects, picture, sounds until now,
   player */
void TRACE_Tick(void)
{
    uint objects;
    int nObjects;

    if (bTrace == 0) {
        return;
    }
    objects = TRACE_HashAllObjects(&nObjects);
    if (iTraceTick == iDumpTick) {
        TRACE_DumpPicture();
    }
    TRACE_AddToFilm();
    fprintf(pTraceFile, "%d %d %d %08x %d %08x %08x %08x", iTraceTick, (int)iCurrentLevel, (int)uTimer, uRandomSeed,
            nObjects, objects, TRACE_HashPicture(), uTraceSoundHash);
    if (pPlayer != NULL) {
        fprintf(pTraceFile, " %08x %08x %d %d.%d", pPlayer->gob_xpos, pPlayer->gob_ypos, (int)pPlayer->gob_state,
                pPlayer->gob_currentFrameGroup, pPlayer->gob_currentFrameIndex);
    }
    fprintf(pTraceFile, "\n");
    fflush(pTraceFile);
    if (bInputWaits && uTimer + 1 >= INPUT_WAIT_TICKS) {
        bInputWaits = false;
        StartInputPlayback(abTraceInput, sizeof(abTraceInput));
    }
    iTraceTick++;
    if (iTraceTick >= nTraceTicks) {
        fclose(pTraceFile);
        exit(EXIT_SUCCESS);
    }
}
