/* Recorder for the comparison of the port with the reference program: plays one level with a generated input and writes a
   line per tick */
#include "gex.h"

int bTrace;
uint uTraceSoundHash;
static int iTraceLevel;
static int nTraceTicks;
static int iTraceTick;
static uint uTraceInputSeed;
static byte abTraceInput[60 * 6 + 1];
static FILE *pTraceFile;

static uint TRACE_Hash(uint hash, uint value)
{
    int i;

    for (i = 0; i < 4; i++) {
        hash = (hash ^ (value & 0xff)) * 16777619u;
        value >>= 8;
    }
    return hash;
}

static uint TRACE_Random(uint range)
{
    uTraceInputSeed = uTraceInputSeed * 1103515245u + 12345u;
    return (uTraceInputSeed >> 16) % range;
}

/* The input: 60 entries, each some ticks with some buttons */
static void TRACE_MakeInput(void)
{
    static const uint auMove[5] = {0, PADDIR_LEFT, PADDIR_RIGHT, PADDIR_RIGHT, PADDIR_LEFT};
    static const uint auLook[5] = {0, 0, 0, PADDIR_UP, PADDIR_DOWN};
    static const uint auButton[6] = {0, 0, PAD3DO_A, PAD3DO_B, PAD3DO_C, PAD3DO_A | PAD3DO_LEFT_SHIFT};
    byte *out = abTraceInput;
    uint bits;
    int i;

    for (i = 0; i < 60; i++) {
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

/* arguments: level, seed of the input, ticks, file */
void TRACE_Start(int level, int seed, int ticks, const char *fileName)
{
    bTrace = 1;
    iTraceLevel = level;
    uTraceInputSeed = (uint)seed;
    nTraceTicks = ticks;
    pTraceFile = fopen(fileName, "w");
    if (pTraceFile == NULL) {
        exit(2);
    }
    TRACE_MakeInput();
    bSfxEnabled = 1;
    bVoiceEnabled = 1;
    bMusicEnabled = 1;
}

int TRACE_StartLevel(int level)
{
    return bTrace != 0 && iTraceTick == 0 ? iTraceLevel : level;
}

uint TRACE_GetVblankCount(void)
{
    return iTraceTick * 2;
}

void TRACE_Sound(int snd, int pan, int volume)
{
    uTraceSoundHash = TRACE_Hash(TRACE_Hash(TRACE_Hash(uTraceSoundHash, snd), pan), volume);
}

static uint TRACE_HashObject(uint hash, GXObject *obj)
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
    if (obj->gob_type != OBT_HINT_BOX) {
        /* Message boxes keep their font there */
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

/* After every drawn tick */
void TRACE_Tick(void)
{
    GXObject *obj;
    uint objects;
    uint picture;
    int nObjects;
    int layer;
    int x;
    int y;

    if (bTrace == 0) {
        return;
    }
    objects = 2166136261u;
    nObjects = 0;
    for (layer = 0; layer < COUNT_OF(alstActiveObjs); layer++) {
        for (obj = (GXObject *)alstActiveObjs[layer].lst_head; obj->gob_node.nd_next != NULL;
             obj = (GXObject *)obj->gob_node.nd_next) {
            objects = TRACE_HashObject(TRACE_Hash(objects, layer), obj);
            nObjects++;
            /* GEX_DUMP = tick: all objects of that tick */
            if (getenv("GEX_DUMP") != NULL && atoi(getenv("GEX_DUMP")) == iTraceTick) {
                fprintf(pTraceFile, "  L%d type %d gr %d.%d fl %08x st %d pos %08x %08x vel %x %x acc %x %x ft %d pixc %x ang %x sc %x %x fl2 %08x plat %d prio %d\n",
                        layer, (int)obj->gob_type, obj->gob_currentFrameGroup, obj->gob_currentFrameIndex, (uint)obj->gob_flags,
                        (int)obj->gob_state, (uint)obj->gob_xpos, (uint)obj->gob_ypos, (uint)obj->gob_xVel, (uint)obj->gob_yVel,
                        (uint)obj->gob_xAccl, (uint)obj->gob_yAccl, obj->gob_flashTime, (uint)obj->gob_pixc, (uint)obj->gob_angle,
                        (uint)obj->gob_xScale, (uint)obj->gob_yScale, (uint)obj->gob_flags2, (int)obj->gob_platHitType,
                        (int)obj->gob_ClidPriority);
            }
        }
    }
    picture = 2166136261u;
    if (getenv("GEX_DUMP") != NULL && atoi(getenv("GEX_DUMP")) == iTraceTick) {
        /* and its picture */
        FILE *file = fopen(getenv("GEX_PICTURE"), "wb");
        fprintf(file, "P6 %d %d 255\n", SCREEN_WIDTH, SCREEN_HEIGHT);
        for (y = 0; y < SCREEN_HEIGHT; y++) {
            for (x = 0; x < SCREEN_WIDTH; x++) {
                uint c = FRAME_LINE(y)[x];
                fputc((c >> 10 & 31) * 8, file); fputc((c >> 5 & 31) * 8, file); fputc((c & 31) * 8, file);
            }
        }
        fclose(file);
    }
    for (y = 0; y < SCREEN_HEIGHT; y++) {
        for (x = 0; x < SCREEN_WIDTH; x++) {
            picture = (picture ^ FRAME_LINE(y)[x]) * 16777619u;
        }
    }
    fprintf(pTraceFile, "%d %d %d %08x %d %08x %08x %08x", iTraceTick, (int)iCurrentLevel, (int)uTimer, uRandomSeed, nObjects, objects,
            picture, uTraceSoundHash);
    if (pPlayer != NULL) {
        fprintf(pTraceFile, " %08x %08x %d %d.%d", pPlayer->gob_xpos, pPlayer->gob_ypos, (int)pPlayer->gob_state,
                pPlayer->gob_currentFrameGroup, pPlayer->gob_currentFrameIndex);
    }
    fprintf(pTraceFile, "\n");
    fflush(pTraceFile);
    iTraceTick++;
    if (iTraceTick == 30) {
        StartInputPlayback(0, abTraceInput, NULL);
    }
    if (iTraceTick >= nTraceTicks) {
        fclose(pTraceFile);
        exit(0);
    }
}
