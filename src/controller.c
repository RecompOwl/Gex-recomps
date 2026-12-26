/* The buttons of the game, from the pad or from the recording of a demo. src/platform/input.c reads keyboard and gamepad.
   The second pad has no recording. The original also has functions for mouse, keyboard and analog pads of the 3DO (they only print that they
   are not supported), for a computer player and for idle players (never used) */
#include "gex.h"

/* Commands of a recording */
#define REC_BUTTONS 1 /* ticks, then 4 bytes with buttons (E_PADBIT), highest byte first */
#define REC_BUTTONS_SIZE 6
#define REC_END 3

typedef struct InputRecording {
    const byte *ir_pos; /* next command, NULL = nothing plays */
    const byte *ir_end;
    int ir_ticks; /* how long ir_bits still holds */
    uint ir_bits;
} InputRecording;

static InputRecording oRecording;
static uint auLastBits[NUM_PADS];

/* Button of each entry of abPadMap and PadButtons (E_PADINDEX) */
static const uint auPadBits[NUM_PAD_BUTTONS] = {
    PADBIT_LEFT,       PADBIT_RIGHT,       PADBIT_UP,    PADBIT_DOWN, PADBIT_A,        PADBIT_B,  PADBIT_C, PADBIT_X,
    PADBIT_LEFT_SHIFT, PADBIT_RIGHT_SHIFT, PADBIT_START, PADBIT_X};

/* 0x40F520
   Next tick of the recording
   [OFFICIAL_ALPHA] name verified against alpha 0x7da0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07DA0
   3DO retail (LaunchMe) address: 0x0934C */
static void PlayRecording(InputRecording *rec)
{
    const byte *command;

    /* The last command still holds */
    if (rec->ir_ticks > 1) {
        rec->ir_ticks--;
        return;
    }
    command = rec->ir_pos;
    if (rec->ir_end - command < REC_BUTTONS_SIZE || command[0] != REC_BUTTONS) {
        /* REC_END */
        rec->ir_pos = NULL;
        return;
    }
    rec->ir_ticks = command[1];
    rec->ir_bits = (uint)command[2] << 24 | (uint)command[3] << 16 | (uint)command[4] << 8 | command[5];
    rec->ir_pos += REC_BUTTONS_SIZE;
}

/* 0x40F4C0
   Buttons of the pad, or of the recording that plays
   [OFFICIAL_ALPHA] name verified against alpha 0x8470 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08470
   3DO retail (LaunchMe) address: 0x09AD4 */
static uint ReadController(void)
{
    if (!IsInputPlaying()) {
        return WIN_PollKeyboardAndJoystick();
    }
    PlayRecording(&oRecording);
    return oRecording.ir_bits;
}

/* 0x40F5E0
   Only the buttons that were not down in the last call
   [OFFICIAL_ALPHA] name verified against alpha 0x8554 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08554
   3DO retail (LaunchMe) address: 0x09B84 */
static uint FilterInputForJustOn(int pad, uint bits)
{
    uint newBits;

    newBits = bits & ~auLastBits[pad];
    auLastBits[pad] = bits;
    return newBits;
}

/* 0x40F700
   Turns button bits into one byte per action: out[map[i]] = bit auPadBits[i]
   [OFFICIAL_ALPHA] name verified against alpha 0x8a9c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08A9C
   3DO retail (LaunchMe) address: 0x0A0CC */
static void RemapInputBits(uint bits, const byte *map, byte *out)
{
    int i;

    for (i = 0; i < NUM_PAD_BUTTONS; i++) {
        out[map[i]] = (bits & auPadBits[i]) != 0;
    }
}

/* 0x40F740
   Plays a recording instead of the pad
   [OFFICIAL_ALPHA] name verified against alpha 0x8d20 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08D20
   3DO retail (LaunchMe) address: 0x0A350 */
void StartInputPlayback(const byte *data, uint size)
{
    oRecording.ir_pos = data;
    oRecording.ir_end = data + size;
    oRecording.ir_ticks = 0;
}

/* 0x40F780
   The pad counts again
   [OFFICIAL_ALPHA] name verified against alpha 0x8e08 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08E08
   3DO retail (LaunchMe) address: 0x0A438 */
void FinishInputPlayback(void)
{
    oRecording.ir_pos = NULL;
}

bool IsInputPlaying(void)
{
    return oRecording.ir_pos != NULL;
}

/* The demos are recordings, each in its own file */
void PAD_LoadDemo(int fileNo)
{
    byte *data;
    uint size;

    data = CDIO_LoadPart(pRootDirectory, fileNo, &size);
    memset(pDemoPlaybackBuffer, 0, DEMO_FILE_SIZE);
    if (data != NULL) {
        memcpy(pDemoPlaybackBuffer, data, min(size, DEMO_FILE_SIZE));
    }
    RIMP_Free(data);
}

/* 0x41FC40
   Reads the buttons of this tick into abPadHeld, abPadPressed and iPadDirection
   [OFFICIAL_ALPHA] name verified against alpha 0x74a8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x074A8
   3DO retail (LaunchMe) address: 0x08930 */
void GXINP_ReadPads(void)
{
    uint uSecondPadState;

    uPadState = ReadController();
    RemapInputBits(uPadState, abPadMap, (byte *)&abPadHeld);
    iPadDirection = abPadDirection[uPadState & PADBIT_DIRECTIONS];
    RemapInputBits(FilterInputForJustOn(0, uPadState), abPadMap, (byte *)&abPadPressed);
    uSecondPadState = WIN_PollSecondPad();
    RemapInputBits(uSecondPadState, abPadMap, (byte *)&abPad2Held);
    RemapInputBits(FilterInputForJustOn(1, uSecondPadState), abPadMap, (byte *)&abPad2Pressed);
    uJumpHeld = (byte)abPadHeld.jump;
}
