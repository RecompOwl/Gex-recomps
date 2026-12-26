/* Recorder for tests: plays one level with a generated input and writes a line per tick, so that two versions of the program
   can be compared. It has its own clock and runs as fast as possible, without window and sound */
#include "gex.h"

#define HASH_START 2166136261u
#define HASH_FACTOR 16777619u
#define NUM_INPUTS 60
#define INPUT_WAIT_TICKS 30 /* The player can move then */

int bTrace;
uint uTraceSoundHash;
static int nTraceTicks;
static int iTraceTick;
static uint uTraceInputSeed;
static int iDumpTick = -1;
static bool bDumpAll;
static bool bNoInput;
static byte abTraceInput[(1 + NUM_INPUTS) * 6 + 1];
static FILE *pTraceFile;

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

/* The input: each entry is a number of ticks with some buttons. The first one has none */
static void TRACE_MakeInput(void)
{
    static const uint auMove[5] = {0, PADBIT_LEFT, PADBIT_RIGHT, PADBIT_RIGHT, PADBIT_LEFT};
    static const uint auLook[5] = {0, 0, 0, PADBIT_UP, PADBIT_DOWN};
    static const uint auButton[6] = {0, 0, PADBIT_A, PADBIT_B, PADBIT_C, PADBIT_A | PADBIT_LEFT_SHIFT};
    byte *out = abTraceInput;
    uint bits;
    int i;

    *out++ = 1;
    *out++ = INPUT_WAIT_TICKS;
    memset(out, 0, sizeof(bits));
    out += sizeof(bits);
    for (i = 0; i < NUM_INPUTS; i++) {
        *out++ = 1;
        *out++ = (byte)(3 + TRACE_Random(23));
        bits = auMove[TRACE_Random(5)];
        bits |= auLook[TRACE_Random(5)];
        bits |= auButton[TRACE_Random(6)];
        *out++ = (byte)(bits >> 24);
        *out++ = (byte)(bits >> 16);
        *out++ = (byte)(bits >> 8);
        *out++ = (byte)bits;
    }
    *out = 3;
}

void TRACE_Start(int seed, int nTicks, const char *fileName)
{
    const char *dumpTick;

    bTrace = 1;
    uTraceInputSeed = (uint)seed;
    nTraceTicks = nTicks;
    pTraceFile = fopen(fileName, "w");
    if (pTraceFile == NULL) {
        ERR_Fatal("%s cannot be written", fileName);
    }
    /* Seed 0: nobody touches the pad */
    bNoInput = seed == 0;
    /* GEX_DUMP = tick: also writes all objects of that tick, and its picture into the file GEX_PICTURE (ppm). GEX_DUMP_ALL:
       the objects of every tick */
    dumpTick = getenv("GEX_DUMP");
    if (dumpTick != NULL) {
        iDumpTick = atoi(dumpTick);
    }
    bDumpAll = getenv("GEX_DUMP_ALL") != NULL;
    TRACE_MakeInput();
    bSfxEnabled = 1;
    bVoiceEnabled = 1;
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
    FILE *file;
    ushort colour;
    int x;
    int y;

    fileName = getenv("GEX_PICTURE");
    file = fileName != NULL ? fopen(fileName, "wb") : NULL;
    if (file == NULL) {
        return;
    }
    fprintf(file, "P6 %d %d 255\n", SCREEN_WIDTH, SCREEN_HEIGHT);
    for (y = 0; y < SCREEN_HEIGHT; y++) {
        for (x = 0; x < SCREEN_WIDTH; x++) {
            colour = GFX_GetFrontScreen()[y * SCREEN_WIDTH + x];
            fputc(RGB555_RED(colour) * 8, file);
            fputc(RGB555_GREEN(colour) * 8, file);
            fputc(RGB555_BLUE(colour) * 8, file);
        }
    }
    fclose(file);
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

static uint TRACE_HashPicture(void)
{
    uint hash;
    int x;
    int y;

    hash = HASH_START;
    for (y = 0; y < SCREEN_HEIGHT; y++) {
        for (x = 0; x < SCREEN_WIDTH; x++) {
            hash = (hash ^ GFX_GetFrontScreen()[y * SCREEN_WIDTH + x]) * HASH_FACTOR;
        }
    }
    return hash;
}

/* Before the first tick of a level: the same random numbers and input for every version */
void TRACE_StartLevel(void)
{
    if (bTrace != 0 && iTraceTick == 0) {
        UTL_SeedAllRandom(1);
        if (!bNoInput) {
            StartInputPlayback(abTraceInput, sizeof(abTraceInput));
        }
    }
}

/* After every drawn tick: tick, level, time, random seed, number of objects, objects, picture, sounds until now, player */
void TRACE_Tick(void)
{
    uint objects;
    int nObjects;

    if (bTrace == 0) {
        return;
    }
    objects = TRACE_HashObjects(&nObjects);
    if (iTraceTick == iDumpTick) {
        TRACE_DumpPicture();
    }
    fprintf(pTraceFile, "%d %d %d %08x %d %08x %08x %08x", iTraceTick, (int)iCurrentLevel, (int)uTimer, uRandomSeed,
            nObjects, objects, TRACE_HashPicture(), uTraceSoundHash);
    if (pPlayer != NULL) {
        fprintf(pTraceFile, " %08x %08x %d %d.%d", pPlayer->gob_xpos, pPlayer->gob_ypos, (int)pPlayer->gob_state,
                pPlayer->gob_currentFrameGroup, pPlayer->gob_currentFrameIndex);
    }
    fprintf(pTraceFile, "\n");
    fflush(pTraceFile);
    iTraceTick++;
    if (iTraceTick >= nTraceTicks) {
        fclose(pTraceFile);
        exit(EXIT_SUCCESS);
    }
}
