#include "gex.h"

/* Commands of an input recording */
#define REC_BUTTONS 1 /* ticks, then 4 bytes of buttons */
#define REC_AXIS 2 /* ticks, then the value of an axis */
#define REC_END 3
#define REC_OWN 0x80 /* set: number of a function in ir_opcodeFuncs */

/* 0x40F300
   Clears the controller blocks. The second loop does nothing new (type = 0 again, from the last to the first)
   [OFFICIAL_ALPHA] name verified against alpha 0x7f7c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07F7C
   3DO retail (LaunchMe) address: 0x09528 */
void InitControllers(int count, Controller *controllers)
{
    int i;

    memset(controllers, 0, count * sizeof(Controller));
    pControllers = controllers;
    for (i = count - 1; i >= 0; i--) {
        pControllers[i].ctl_type = 0;
    }
}

/* 0x40F340
   Buttons of a normal pad as bits
   [OFFICIAL_ALPHA] name verified against alpha 0x816c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0816C
   3DO retail (LaunchMe) address: 0x09734 */
uint ReadBitsFromDigital(int nPad)
{
    uint uBits;

    if (GXINP_GetControlPad(nPad + 1, 0, &uBits) < 0) {
        return 0;
    }
    /* The four directions go down to the lowest bits (E_PADDIR), and the extra buttons are lost */
    return (uBits >> 28) | (uBits & 0xffc000f);
}

/* 0x40F380
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x81dc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x081DC
   3DO retail (LaunchMe) address: 0x097B4 */
uint ReadBitsFromAnalog(int nPad)
{
    DEBUG_Printf("ReadController for Analog Input not supported yet\n");
    return 0;
}

/* 0x40F390
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x825c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0825C
   3DO retail (LaunchMe) address: 0x09834 */
uint ReadBitsFromMouse(int nPad)
{
    DEBUG_Printf("ReadController for Mouse Input not supported yet\n");
    return 0;
}

/* 0x40F3A0
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x82dc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x082DC
   3DO retail (LaunchMe) address: 0x098B4 */
uint ReadBitsFromKeyboard(int nPad)
{
    DEBUG_Printf("ReadController for Keyboard Input not supported yet\n");
    return 0;
}

/* 0x40F3B0
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x8364 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08364
   3DO retail (LaunchMe) address: 0x0993C */
uint ReadBitsFromUnknown(int nPad)
{
    DEBUG_Printf("ReadController from Unknown Input not supported yet\n");
    return 0;
}

/* 0x40F3C0
   Buttons from a program instead of a pad: calls pfnAiInput if it is set
   [OFFICIAL_ALPHA] name verified against alpha 0x83e8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x083E8
   3DO retail (LaunchMe) address: 0x099C0 */
uint ReadBitsFromAI(int nPad)
{
    int bits;

    bits = 0;
    if (pfnAiInput != NULL) {
        pfnAiInput(nPad, 0, 0, (uint *)&bits, NULL, 0, 0);
    }
    return bits;
}

/* 0x40F400
   Buttons of a pad by its type, without a running recording
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x09A48 */
uint ReadControllerNoPlayback(int nPad)
{
    int bits;

    bits = (*apfnReadBits[pControllers[nPad].ctl_type])(nPad);
    CheckIdle((uint)(bits != 0));
    return bits;
}

/* 0x40F440
   Watches how long no button was pressed and calls the idle functions. Never fires: bIdle stays 0
   [OFFICIAL_ALPHA] name verified against alpha 0x805c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0805C
   3DO retail (LaunchMe) address: 0x09624 */
void CheckIdle(int bPressed)
{
    if (bPressed != 0) {
        /* Any button: note the time and wake up */
        uLastInputTime = WIN_GetVblankCount();
        if (bIdle != 0 && pfnOnIdleEnd != NULL) {
            pfnOnIdleEnd();
        }
        bIdle = 0;
        return;
    }
    if (bIdle != 0) {
        /* Too long without a button (never reached, bIdle stays 0) */
        if (nIdleLimit < WIN_GetVblankCount() - uLastInputTime) {
            if (pfnOnIdle != NULL && (bIdleCallbackOnce == 0 || bIdle == 0)) {
                pfnOnIdle();
            }
            bIdle = 1;
        }
    }
}

/* 0x40F4C0
   Buttons of a pad, or of the recording that plays for it
   [OFFICIAL_ALPHA] name verified against alpha 0x8470 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08470
   3DO retail (LaunchMe) address: 0x09AD4 */
uint ReadController(int nPad)
{
    int bits;

    /* A running recording replaces the real controller */
    if (pControllers[nPad].ctl_recording.ir_active == 0) {
        bits = ReadControllerNoPlayback(nPad);
    }
    else {
        bits = GetRecordedBits(&pControllers[nPad].ctl_recording);
    }
    pControllers[nPad].ctl_bits = bits;
    return bits;
}

/* 0x40F500
   Next tick of a recording, returns its buttons
   [OFFICIAL_ALPHA] name verified against alpha 0x7ee4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07EE4
   3DO retail (LaunchMe) address: 0x09490 */
uint GetRecordedBits(InputRecording *rec)
{
    PlayRecording(rec);
    return rec->ir_bits;
}

/* 0x40F520
   Input recording: a list of commands (REC_*)
   [OFFICIAL_ALPHA] name verified against alpha 0x7da0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07DA0
   3DO retail (LaunchMe) address: 0x0934C */
void PlayRecording(InputRecording *rec)
{
    byte *(*func)(byte *);
    byte *args;
    byte opcode;

    /* The last entry still holds */
    if (rec->ir_ticks > 1) {
        rec->ir_ticks--;
        return;
    }
    while (true) {
        opcode = rec->ir_pos[0];
        rec->ir_pos++;
        args = rec->ir_pos;
        if ((opcode & REC_OWN) != 0) {
            /* Own function from the table */
            func = rec->ir_opcodeFuncs[opcode & ~REC_OWN];
            rec->ir_pos = func(args);
        }
        else if (opcode == REC_BUTTONS) {
            rec->ir_ticks = args[0];
            rec->ir_bits = (args[1] << 24) | (args[2] << 16) | (args[3] << 8) | args[4]; /* highest byte first */
            rec->ir_pos += 5;
            return;
        }
        else if (opcode == REC_AXIS) {
            rec->ir_ticks = args[0];
            rec->ir_axis = args[1];
            rec->ir_pos += 2;
            return;
        }
        else if (opcode == REC_END) {
            rec->ir_active = 0;
            return;
        }
    }
}

/* 0x40F5E0
   Only the buttons that were not down in the last call
   [OFFICIAL_ALPHA] name verified against alpha 0x8554 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08554
   3DO retail (LaunchMe) address: 0x09B84 */
uint FilterInputForJustOn(int nPad, uint bits)
{
    uint lastBits;

    lastBits = pControllers[nPad].ctl_lastBits;
    /* Pressed now and not in the last call */
    pControllers[nPad].ctl_lastBits = bits;
    return ~lastBits & bits;
}

/* 0x40F610
   Direction pad as axis: axis 0 = x, 1 = y; values from aiDigitalAxis
   [OFFICIAL_ALPHA] name verified against alpha 0x85fc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x085FC
   3DO retail (LaunchMe) address: 0x09C2C */
int ReadAxisFromDigital(int nPad, int axis)
{
    uint bits;
    int direction;

    if (axis != 0 && axis != 1) {
        return 0;
    }
    bits = pControllers[nPad].ctl_bits;
    direction = 0;
    if ((bits & (axis == 0 ? PADDIR_LEFT : PADDIR_UP)) != 0) {
        direction--;
    }
    if ((bits & (axis == 0 ? PADDIR_RIGHT : PADDIR_DOWN)) != 0) {
        direction++;
    }
    return aiDigitalAxis[direction + 1];
}

/* 0x40F680
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x870c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0870C
   3DO retail (LaunchMe) address: 0x09D3C */
int ReadAxisFromAnalog(void)
{
    DEBUG_Printf("ReadAnalogValue from Analog Input not supported yet\n");
    return 0;
}

/* 0x40F690
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x8794 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08794
   3DO retail (LaunchMe) address: 0x09DC4 */
int ReadAxisFromMouse(void)
{
    DEBUG_Printf("ReadAnalogValue from Mouse Input not supported yet\n");
    return 0;
}

/* 0x40F6A0
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x8818 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08818
   3DO retail (LaunchMe) address: 0x09E48 */
int ReadAxisFromKeyboard(void)
{
    DEBUG_Printf("ReadAnalogValue from Keyboard Input not supported yet\n");
    return 0;
}

/* 0x40F6B0
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x88a4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x088A4
   3DO retail (LaunchMe) address: 0x09ED4 */
int ReadAxisFromUnknown(void)
{
    DEBUG_Printf("ReadAnalogValue from Unknown Input not supported yet\n");
    return 0;
}

/* 0x40F6C0
   Axis from a program instead of a pad: calls pfnAiInput if it is set
   [OFFICIAL_ALPHA] name verified against alpha 0x892c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0892C
   3DO retail (LaunchMe) address: 0x09F5C */
int ReadAxisFromAI(int nPad, int axis)
{
    int value;

    value = 0;
    if (pfnAiInput != NULL) {
        pfnAiInput(nPad, 1, axis, NULL, &value, 0, 0);
    }
    return value;
}

/* 0x40F700
   Turns button bits into one byte per action: out[map[i]] = bit auPadBits[i]
   [OFFICIAL_ALPHA] name verified against alpha 0x8a9c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08A9C
   3DO retail (LaunchMe) address: 0x0A0CC */
void RemapInputBits(uint bits, byte *map, byte *out)
{
    int i;

    for (i = 0; auPadBits[i] != PAD_BITS_END; i++) {
        out[map[i]] = (bits & auPadBits[i]) != 0;
    }
}

/* 0x40F740
   Plays a recording instead of the pad
   [OFFICIAL_ALPHA] name verified against alpha 0x8d20 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08D20
   3DO retail (LaunchMe) address: 0x0A350 */
void StartInputPlayback(int nPad, byte *data, PlaybackFunc **opcodeFuncs)
{
    InputRecording *rec;

    rec = &pControllers[nPad].ctl_recording;
    rec->ir_pos = data;
    rec->ir_opcodeFuncs = opcodeFuncs;
    rec->ir_ticks = 0;
    rec->ir_active = 1;
}

/* 0x40F780
   The pad counts again
   [OFFICIAL_ALPHA] name verified against alpha 0x8e08 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08E08
   3DO retail (LaunchMe) address: 0x0A438 */
void FinishInputPlayback(int nPad)
{
    pControllers[nPad].ctl_recording.ir_active = 0;
}

/* 0x40F7A0
   Stand-in for GetControlPad of the 3DO. Turns the pad bits of WIN_PollKeyboardAndJoystick (order of the
   PlayStation pad) into the 3DO order */
int GXINP_GetControlPad(int nPad, int bWait, uint *pBits)
{
    uint uPad;

    uPad = WIN_PollKeyboardAndJoystick(0);
    uPadBits = 0;
    if ((uPad & PSP_UP) != 0) {
        uPadBits = PAD3DO_UP;
    }
    if ((uPad & PSP_DOWN) != 0) {
        uPadBits |= PAD3DO_DOWN;
    }
    if ((uPad & PSP_LEFT) != 0) {
        uPadBits |= PAD3DO_LEFT;
    }
    if ((uPad & PSP_RIGHT) != 0) {
        uPadBits |= PAD3DO_RIGHT;
    }
    if ((uPad & PSP_SQUARE) != 0) {
        uPadBits |= PAD3DO_A;
    }
    if ((uPad & PSP_CROSS) != 0) {
        uPadBits |= PAD3DO_B;
    }
    if ((uPad & PSP_TRIANGLE) != 0) {
        uPadBits |= PAD3DO_TRIANGLE;
    }
    if ((uPad & PSP_CIRCLE) != 0) {
        uPadBits |= PAD3DO_C;
    }
    if ((uPad & PSP_START) != 0) {
        uPadBits |= PAD3DO_START;
    }
    if ((uPad & PSP_SELECT) != 0) {
        uPadBits |= PAD3DO_X;
    }
    if ((uPad & PSP_R1) != 0) {
        uPadBits |= PAD3DO_RIGHT_SHIFT;
    }
    if ((uPad & PSP_L1) != 0) {
        uPadBits |= PAD3DO_LEFT_SHIFT;
    }
    if ((uPad & PSP_R2) != 0) {
        uPadBits |= PAD3DO_R2;
    }
    if ((uPad & PSP_L2) != 0) {
        uPadBits |= PAD3DO_L2;
    }
    uPadBitsSeen |= uPadBits;
    if (nPad < 2) {
        *pBits = uPadBits;
        return 1;
    }
    *pBits = 0;
    return 1;
}

/* The demos are recordings of the pad, each in its own file */
void PAD_LoadDemo(int fileNo)
{
    CDIO_Directory dir;
    byte *data;
    uint size;

    memset(&dir, 0, sizeof(dir));
    CDIO_OpenDirectory(&dir, fileNo);
    data = CDIO_GetPart(&dir, 0, &size);
    memset(pDemoPlaybackBuffer, 0, DEMO_FILE_SIZE);
    if (data != NULL) {
        memcpy(pDemoPlaybackBuffer, data, min(size, DEMO_FILE_SIZE));
    }
    CDIO_CloseDirectory(&dir);
}
