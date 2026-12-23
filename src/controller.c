#include "gex.h"

/* 0x40F300
   Clears the controller blocks. The second loop does nothing new (type = 0 again, from the last to the first)
   [OFFICIAL_ALPHA] name verified against alpha 0x7f7c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07F7C
   3DO retail (LaunchMe) address: 0x09528 */
void InitControllers(int count, Controller *controllers)
{
    uint n;
    int rest;
    uint offset;
    int dst;

    dst = (int)controllers;
    for (n = (uint)(count * 0x24) >> 2; n != 0; n--) {
        ((Controller *)dst)->ctl_type = 0;
        dst = (int)&((Controller *)dst)->ctl_bits;
    }
    for (rest = 0; rest != 0; rest--) {
        *(byte *)dst = 0;
        dst++;
    }
    pControllers = controllers;
    offset = count * 0x24;
    do {
        offset -= 0x24;
        *(uint *)((int)&pControllers[-1].ctl_type + offset) = 0;
        offset = offset;
    } while (offset != 0);
}

/* 0x40F340
   Buttons of a normal pad as bits
   [OFFICIAL_ALPHA] name verified against alpha 0x816c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0816C
   3DO retail (LaunchMe) address: 0x09734 */
uint ReadBitsFromDigital(int nPad)
{
    int result;
    uint uBits;

    result = GXINP_GetControlPad(nPad + 1,0,&uBits);
    if (result < 0) {
        return 0;
    }
    return uBits >> 0x1c | uBits & 0xffc000f;
}

/* 0x40F380
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x81dc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x081DC
   3DO retail (LaunchMe) address: 0x097B4 */
uint ReadBitsFromAnalog(void)
{
    DEBUG_Printf("ReadController for Analog Input not supported yet\n");
    return 0;
}

/* 0x40F390
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x825c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0825C
   3DO retail (LaunchMe) address: 0x09834 */
uint ReadBitsFromMouse(void)
{
    DEBUG_Printf("ReadController for Mouse Input not supported yet\n");
    return 0;
}

/* 0x40F3A0
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x82dc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x082DC
   3DO retail (LaunchMe) address: 0x098B4 */
uint ReadBitsFromKeyboard(void)
{
    DEBUG_Printf("ReadController for Keyboard Input not supported yet\n");
    return 0;
}

/* 0x40F3B0
   Left over from the 3DO: only a debug message
   [OFFICIAL_ALPHA] name verified against alpha 0x8364 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08364
   3DO retail (LaunchMe) address: 0x0993C */
uint ReadBitsFromUnknown(void)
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
        (*pfnAiInput)(nPad,0,0,(uint *)&bits,NULL,0,0);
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
    uint now;

    if (bPressed != 0) {
        /* Any button: note the time and wake up */
        uLastInputTime = WIN_GetVblankCount();
        if ((bIdle != 0) && (pfnOnIdleEnd != NULL)) {
            (*pfnOnIdleEnd)();
        }
        bIdle = 0;
        return;
    }
    if (bIdle != 0) {
        now = WIN_GetVblankCount();
        /* Too long without a button (never reached, bIdle stays 0) */
        if (nIdleLimit < now - uLastInputTime) {
            if ((pfnOnIdle != NULL) && ((bIdleCallbackOnce == 0 || (bIdle == 0)))) {
                (*pfnOnIdle)();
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
    int offset;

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
   Input recording: a list of commands. 1 = buttons for a number of ticks, 0x80 and up = own functions
   [OFFICIAL_ALPHA] name verified against alpha 0x7da0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07DA0
   3DO retail (LaunchMe) address: 0x0934C */
void PlayRecording(InputRecording *rec)
{
    byte *args;
    int newPos;
    byte *frame;
    byte *frame2;
    byte byte0;
    byte byte1;
    byte byte2;
    byte byte3;
    byte opcode;

    /* The last entry still holds */
    if (1 < rec->ir_ticks) {
        rec->ir_ticks = rec->ir_ticks + -1;
        return;
    }
    do {
        while (true) {
            opcode = *rec->ir_pos;
            args = rec->ir_pos + 1;
            /* 0x80 and up: own function from the table */
            rec->ir_pos = args;
            if ((opcode & 0x80) == 0) break;
            newPos = ((int (*)(byte *))rec->ir_opcodeFuncs[opcode & 0x7f])(args);
            rec->ir_pos = (byte *)newPos;
        }
        /* 1: ticks, then 4 bytes of buttons */
        if (opcode == 1) {
            frame = rec->ir_pos;
            rec->ir_ticks = (uint)*frame;
            rec->ir_pos = frame + 1;
            byte3 = frame[1];
            rec->ir_pos = frame + 2;
            byte2 = frame[2];
            rec->ir_pos = frame + 3;
            byte1 = frame[3];
            rec->ir_pos = frame + 4;
            byte0 = frame[4];
            rec->ir_pos = frame + 5;
            rec->ir_bits = ((uint)byte3 << 0x10 | (uint)byte1) << 8 | (uint)byte2 << 0x10 | (uint)byte0;
            return;
        }
        /* 2: ticks, then an axis value */
        if (opcode == 2) {
            frame2 = rec->ir_pos;
            rec->ir_ticks = (uint)*frame2;
            rec->ir_pos = frame2 + 1;
            rec->ir_axis = (uint)frame2[1];
            rec->ir_pos = frame2 + 2;
            return;
        }
    } while (opcode != 3);
    /* 3: end */
    rec->ir_active = 0;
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
    uint bitsX;
    uint bitsY;

    if (axis == 0) {
        bitsX = pControllers[nPad].ctl_bits;
        return aiDigitalAxis[((bitsX & 2) >> 1) + ((int)(bitsX << 0x1f) >> 0x1f) + 1];
    }
    if (axis == 1) {
        bitsY = pControllers[nPad].ctl_bits;
        return aiDigitalAxis[((int)(bitsY << 0x1d) >> 0x1f) + ((bitsY & 8) >> 3) + 1];
    }
    return 0;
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
        (*pfnAiInput)(nPad,1,axis,NULL,&value,0,0);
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
    uint *pBit;
    int i;
    uint bit;
    byte *pIndex;

    i = 0;
    if (auPadBits[0] != 0xffffffff) {
        pBit = auPadBits;
        do {
            bit = *pBit;
            pBit++;
            pIndex = map + i;
            i++;
            out[*pIndex] = (bit & bits) != 0;
        } while (*pBit != 0xffffffff);
    }
}

/* 0x40F740
   Plays a recording instead of the pad
   [OFFICIAL_ALPHA] name verified against alpha 0x8d20 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x08D20
   3DO retail (LaunchMe) address: 0x0A350 */
void StartInputPlayback(int nPad, byte *data, void **opcodeFuncs)
{
    InputRecording *rec;
    Controller *controllers;

    controllers = pControllers;
    pControllers[nPad].ctl_recording.ir_pos = data;
    rec = &controllers[nPad].ctl_recording;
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
    /* From PlayStation pad bits to 3DO pad bits */
    uPadBits = 0;
    if ((uPad & 0x1000) != 0) {
        uPadBits = 0x40000000;
    }
    if ((uPad & 0x4000) != 0) {
        uPadBits |= 0x80000000;
    }
    if ((uPad & 0x8000) != 0) {
        uPadBits |= 0x10000000;
    }
    if ((uPad & 0x2000) != 0) {
        uPadBits |= 0x20000000;
    }
    if ((uPad & 0x80) != 0) {
        uPadBits |= 0x8000000;
    }
    if ((uPad & 0x40) != 0) {
        uPadBits |= 0x4000000;
    }
    if ((uPad & 0x10) != 0) {
        uPadBits |= 0x100000;
    }
    if ((uPad & 0x20) != 0) {
        uPadBits |= 0x2000000;
    }
    if ((uPad & 0x800) != 0) {
        uPadBits |= 0x1000000;
    }
    if ((uPad & 0x100) != 0) {
        uPadBits |= 0x800000;
    }
    if ((uPad & 8) != 0) {
        uPadBits |= 0x400000;
    }
    if ((uPad & 4) != 0) {
        uPadBits |= 0x200000;
    }
    if ((uPad & 2) != 0) {
        uPadBits |= 0x80000;
    }
    if ((uPad & 1) != 0) {
        uPadBits |= 0x40000;
    }
    uPadBitsSeen |= uPadBits;
    if (nPad < 2) {
        *pBits = uPadBits;
        return 1;
    }
    *pBits = 0;
    return 1;
}
