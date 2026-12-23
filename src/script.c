#include "gex.h"

/* 0x435D90
   Runs the script of one object until a command ends the tick. Returns where to go on next tick (0 = script
   ended).
   A command is one byte (E_SOP). Below 0x80 it is a MOVE: 7-bit signed x, then 7-bit signed y in pixels; bit 7
   of the
   second byte set = go on in the same tick. Otherwise bits 0-6 are the command and its arguments follow,
   unaligned.
   MOVE, END, WAIT, FRAME and NEXTFRAME end the tick, everything else runs on.
   One accumulator (iScriptAcc) and Z/N/C/V flags like a 68000. They are globals, shared by all objects.
   LD_IMM does not set the flags. Jump offsets count from the first byte of the offset itself.
   After SUB, CMP and CMP_TEMP the C flag is wrong (compares acc with -operand), so BHI/BLS/BCS/BCC would
   misbehave
   No script uses them. */
byte *SCRIPT_Interpret(GXObject *obj, GXAniScript *ctx, byte *script)
{
    GXObject *newObj;
    E_OB testedFlags;
    int oldAcc;
    GXObjectEvent *pEvent;
    uint value;
    uint negated;
    byte *next;
    bool bContinue;
    ushort number;
    short offset;
    byte op;
    int operand;

    bContinue = true;
    /* Still waiting */
    if (ctx->gas_waitCount != 0) {
        ctx->gas_waitCount--;
        return script;
    }
    do {
        oldAcc = iScriptAcc;
        op = *script;
        if ((op & 0x80) == 0) {
            /* MOVE dx, dy */
            next = script + 2;
            obj->gob_xpos += ((int)((uint)op << 0x19) >> 9);
            op = script[1];
            obj->gob_ypos += ((int)((uint)op << 0x19) >> 9);
            if ((op & 0x80) == 0) {
                bContinue = false;
            }
        }
        else {
            next = script + 1;
            switch(op & 0x7f) {
            case 1:
                /* END: the script stops */
                next = NULL;
                bContinue = false;
                break;
            case 2:
                /* WAIT n: go on after n more ticks */
                next = script + 2;
                bContinue = false;
                ctx->gas_waitCount = (uint)script[1];
                break;
            case 3:
                /* FRAME group, index: show it, end of the tick */
                next = script + 3;
                bContinue = false;
                obj->gob_currentFrameGroup = (uint)script[1];
                obj->gob_currentFrameIndex = (uint)script[2];
                break;
            case 4:
                /* FRAME_NOWAIT group, index: set it and go on */
                next = script + 3;
                obj->gob_currentFrameGroup = (uint)script[1];
                obj->gob_currentFrameIndex = (uint)script[2];
                break;
            case 5:
                /* GOTO offset */
                if (((uint)(script + 3) & 1) == 0) {
                    /* Both branches are the same: the 3DO needs its own code for unaligned numbers */
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                next = script + 3 + offset + -2;
                break;
            case 10:
                /* CALL offset: push the return address (no overflow check, 4 levels fit) */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                oldAcc = ctx->gas_stackDepth;
                ctx->gas_stackDepth = oldAcc + 1;
                ctx->gas_stack[oldAcc + 1] = next;
                next = next + offset + -2;
                break;
            case 0xb:
                /* RETURN */
                next = ctx->gas_stack[ctx->gas_stackDepth];
                ctx->gas_stackDepth = ctx->gas_stackDepth + -1;
                break;
            case 0xc:
                /* POP: forget one return address. Unused */
                ctx->gas_stackDepth = ctx->gas_stackDepth + -1;
                break;
            case 0xd:
                /* FUNC number: call a script function (E_SFUNC); its result becomes the accumulator */
                if (((uint)(script + 3) & 1) == 0) {
                    number = *(ushort *)(script + 1);
                }
                else {
                    number = *(ushort *)(script + 1);
                }
                iScriptFuncValue = iScriptAcc;
                next = (*apfnScriptFuncs[number])(script + 3,obj);
                bScriptOverflow = 0;
                iScriptAcc = iScriptFuncValue;
                bScriptNegative = iScriptFuncValue < 0;
                bScriptZero = iScriptFuncValue == 0;
                bScriptCarry = 0;
                break;
            case 0xe:
                /* SPAWN: removed command, stops the game */
                SCRIPT_Error("SPAWN");
                break;
            case 0xf:
                /* SETPOS x, y in pixels. Unused */
                if (((uint)(script + 3) & 1) == 0) {
                    number = *(ushort *)(script + 1);
                }
                else {
                    number = *(ushort *)(script + 1);
                }
                next = script + 5;
                obj->gob_xpos = (uint)number << 0x10;
                if (((uint)next & 1) == 0) {
                    obj->gob_ypos = (uint)*(ushort *)(script + 3) << 0x10;
                }
                else {
                    obj->gob_ypos = (uint)*(ushort *)(script + 3) << 0x10;
                }
                break;
            case 0x10:
                /* The same again. Unused */
                if (((uint)(script + 3) & 1) == 0) {
                    number = *(ushort *)(script + 1);
                }
                else {
                    number = *(ushort *)(script + 1);
                }
                next = script + 5;
                obj->gob_xpos = (uint)number << 0x10;
                if (((uint)next & 1) == 0) {
                    obj->gob_ypos = (uint)*(ushort *)(script + 3) << 0x10;
                }
                else {
                    obj->gob_ypos = (uint)*(ushort *)(script + 3) << 0x10;
                }
                break;
            case 0x11:
                /* CREATE type, field: new object at this position. Field 0 = same graphics, else the field that
                   holds the graphics number. From here on the commands work on the new object, until
                   CREATE_DONE. Z = creation failed (then they work on this object!) */
                if (((uint)(script + 3) & 1) == 0) {
                    number = *(ushort *)(script + 1);
                }
                else {
                    number = *(ushort *)(script + 1);
                }
                op = script[3];
                next = script + 4;
                pScriptCreator = obj;
                if (op == 0) {
                    newObj = GOB_AddObject((uint)number,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
                }
                else {
                    newObj = GOB_AddObjectByIndex ((uint)number,obj->gob_xpos,obj->gob_ypos,(ushort)obj->gob_field[op]) ;
                }
                if (newObj != NULL) {
                    GOB_PutObjectInfrontOfObject(newObj,obj);
                    obj = newObj;
                }
                bScriptZero = newObj == NULL;
                bScriptNegative = (int)newObj < 0;
                bScriptOverflow = 0;
                bScriptCarry = 0;
                break;
            case 0x13:
                /* SKIP16: ignores a 16-bit number. Unused */
                next = script + 3;
                break;
            case 0x14:
                /* LD_GLOBAL n: apScriptGlobals */
                next = script + 2;
                iScriptAcc = *apScriptGlobals[script[1]];
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                bScriptOverflow = 0;
                bScriptCarry = 0;
                break;
            case 0x15:
                /* LD_VAR offset: variable inside the script data. Unused */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    value = (uint)*(short *)(script + 1);
                }
                else {
                    value = (uint)*(ushort *)(script + 1);
                }
                iScriptAcc = *(int *)(next + (value - 4));
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                bScriptOverflow = 0;
                bScriptCarry = 0;
                break;
            case 0x16:
                /* ST_VAR offset. Unused */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    value = (uint)*(short *)(script + 1);
                }
                else {
                    value = (uint)*(ushort *)(script + 1);
                }
                *(int *)(next + (value - 4)) = iScriptAcc;
                break;
            case 0x17:
                /* LD_FIELD n (E_SFIELD) */
                next = script + 2;
                iScriptAcc = obj->gob_field[script[1]];
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                bScriptOverflow = 0;
                bScriptCarry = 0;
                break;
            case 0x18:
                /* LD_IMM value. Leaves the flags alone */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    iScriptAcc = *(int *)(script + 1);
                }
                else {
                    iScriptAcc = *(int *)(script + 1);
                }
                break;
            case 0x19:
                /* AND value */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    value = *(uint *)(script + 1);
                }
                else {
                    value = *(uint *)(script + 1);
                }
                iScriptAcc &= value;
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                break;
            case 0x1a:
                /* OR value */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    value = *(uint *)(script + 1);
                }
                else {
                    value = *(uint *)(script + 1);
                }
                iScriptAcc |= value;
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                break;
            case 0x1b:
                /* ADD value */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    value = *(uint *)(script + 1);
                }
                else {
                    value = *(uint *)(script + 1);
                }
                iScriptAcc += value;
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                if (((uint)iScriptAcc < (uint)oldAcc) || ((uint)iScriptAcc < value)) {
                    bScriptCarry = 1;
                }
                else {
                    bScriptCarry = 0;
                }
                if ((((value ^ oldAcc) & 0x80000000) == 0) && (((oldAcc ^ iScriptAcc) & 0x80000000U) != 0))
                {
                    bScriptOverflow = 1;
                }
                else {
                    bScriptOverflow = 0;
                }
                break;
            case 0x1c:
                /* SUB value */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    operand = *(int *)(script + 1);
                }
                else {
                    operand = *(int *)(script + 1);
                }
                value = -operand;
                iScriptAcc += value;
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                bScriptCarry = (uint)oldAcc <= value && -oldAcc != operand;
                if ((((value ^ oldAcc) & 0x80000000) == 0) && (((iScriptAcc ^ oldAcc) & 0x80000000U) != 0))
                {
                    bScriptOverflow = 1;
                }
                else {
                    bScriptOverflow = 0;
                }
                break;
            case 0x1d:
                /* MUL value */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    oldAcc = *(int *)(script + 1);
                }
                else {
                    oldAcc = *(int *)(script + 1);
                }
                iScriptAcc *= oldAcc;
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                break;
            case 0x1e:
                /* CMP value: flags of acc - value, N = signed less */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    oldAcc = *(int *)(script + 1);
                }
                else {
                    oldAcc = *(int *)(script + 1);
                }
                negated = -oldAcc;
                value = iScriptAcc + negated;
                bScriptZero = value == 0;
                bScriptNegative = SCARRY4(iScriptAcc,negated) != (int)value < 0;
                bScriptCarry = (uint)iScriptAcc < negated;
                if ((((iScriptAcc ^ negated) & 0x80000000) == 0) && (((iScriptAcc ^ value) & 0x80000000) != 0)) {
                    bScriptOverflow = 1;
                }
                else {
                    bScriptOverflow = 0;
                }
                break;
            case 0x1f:
                /* BEQ */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptZero != 0) {
                    next = next + offset + -2;
                }
                break;
            case 0x20:
                /* BNE */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptZero == 0) {
                    next = next + offset + -2;
                }
                break;
            case 0x21:
                /* BPL */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptNegative == 0) {
                    next = next + offset + -2;
                }
                break;
            case 0x22:
                /* BMI */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptNegative != 0) {
                    next = next + offset + -2;
                }
                break;
            case 0x23:
                /* BCS. Unused */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptCarry != 0) {
                    next = next + offset + -2;
                }
                break;
            case 0x24:
                /* BCC. Unused */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptCarry == 0) {
                    next = next + offset + -2;
                }
                break;
            case 0x25:
                /* TEST_FLAGS mask: Z = none of these gob_flags is set */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    testedFlags = *(E_OB *)(script + 1);
                }
                else {
                    testedFlags = *(E_OB *)(script + 1);
                }
                testedFlags = obj->gob_flags & testedFlags;
                bScriptNegative = (int)testedFlags < 0;
                bScriptZero = testedFlags == 0;
                break;
            case 0x26:
                /* ST_GLOBAL n */
                op = *next;
                next = script + 2;
                *apScriptGlobals[op] = iScriptAcc;
                break;
            case 0x27:
                /* ST_FIELD n (E_SFIELD) */
                op = *next;
                next = script + 2;
                obj->gob_field[op] = iScriptAcc;
                break;
            case 0x28:
                /* RSUB value: acc = value - acc */
                next = script + 5;
                value = -iScriptAcc;
                if (((uint)next & 3) == 0) {
                    negated = *(uint *)(script + 1);
                }
                else {
                    negated = *(uint *)(script + 1);
                }
                iScriptAcc = value + negated;
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                bScriptCarry = negated < value;
                if ((((negated ^ value) & 0x80000000) == 0) && (((iScriptAcc ^ negated) & 0x80000000) != 0))
                {
                    bScriptOverflow = 1;
                }
                else {
                    bScriptOverflow = 0;
                }
                break;
            case 0x29:
                /* NEXTFRAME: next index of the group, end of the tick */
                bContinue = false;
                obj->gob_currentFrameIndex++;
                break;
            case 0x2a:
                /* NEXTFRAME_NOWAIT */
                obj->gob_currentFrameIndex++;
                break;
            case 0x2b:
                /* START_SCRIPT n, offset: script 0 or 1 goes on there. Its wait counter and call stack are not
                   reset, so a wait that is still running ends first */
                op = *next;
                next = script + 4;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 2);
                }
                else {
                    offset = *(short *)(script + 2);
                }
                obj->gob_scripts[op].gas_scriptPtr = next + offset + -2;
                break;
            case 0x2c:
                /* SWAP acc and temp. Unused */
                iScriptAcc = iScriptTemp;
                iScriptTemp = oldAcc;
                break;
            case 0x2d:
                /* CMP_TEMP: flags of acc - temp. Unused */
                negated = -iScriptTemp;
                value = iScriptAcc + negated;
                bScriptNegative = (int)value < 0;
                bScriptZero = value == 0;
                bScriptCarry = (uint)iScriptAcc <= negated && -iScriptAcc != iScriptTemp;
                if ((((negated ^ iScriptAcc) & 0x80000000) == 0) && (((iScriptAcc ^ value) & 0x80000000) != 0)) {
                    bScriptOverflow = 1;
                }
                else {
                    bScriptOverflow = 0;
                }
                break;
            case 0x31:
                /* BGT (signed) */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if ((bScriptZero == 0) && (bScriptNegative == bScriptOverflow)) {
                    next = next + offset + -2;
                }
                break;
            case 0x32:
                /* BGE */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptNegative == bScriptOverflow) {
                    next = next + offset + -2;
                }
                break;
            case 0x33:
                /* BLT. Unused */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if (bScriptNegative != bScriptOverflow) {
                    next = next + offset + -2;
                }
                break;
            case 0x34:
                /* BLE */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if ((bScriptZero != 0) || (bScriptNegative != bScriptOverflow)) {
                    next = next + offset + -2;
                }
                break;
            case 0x35:
                /* BHI. Unused */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if ((bScriptZero == 0) && (bScriptCarry != 0)) {
                    next = next + offset + -2;
                }
                break;
            case 0x36:
                /* BLS. Unused */
                next = script + 3;
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 1);
                }
                else {
                    offset = *(short *)(script + 1);
                }
                if ((bScriptZero != 0) || (bScriptCarry == 0)) {
                    next = next + offset + -2;
                }
                break;
            case 0x37:
                /* XOR value */
                next = script + 5;
                if (((uint)next & 3) == 0) {
                    value = *(uint *)(script + 1);
                }
                else {
                    value = *(uint *)(script + 1);
                }
                iScriptAcc ^= value;
                bScriptNegative = iScriptAcc < 0;
                bScriptZero = iScriptAcc == 0;
                break;
            case 0x38:
                /* MESSAGE length, text: debug output only */
                next = script + 2 + script[1];
                if (1 < iDebugLevel) {
                    DEBUG_Printf("SCRIPT MESSAGE : %s\n",script + 2);
                }
                break;
            case 0x39:
                /* CLEAR_EVENTS: all 12 slots. Unused */
                pEvent = obj->gob_events;
                oldAcc = 0xc;
                do {
                    pEvent->goe_eventType = SEV_NONE;
                    pEvent++;
                    oldAcc--;
                } while (oldAcc != 0);
                break;
            case 0x3a:
                /* ON_EVENT slot, event, offset: run the script there when the event (E_SEVENT) happens */
                next = script + 5;
                op = script[1];
                obj->gob_events[op].goe_eventType = (uint)script[2];
                if (((uint)next & 1) == 0) {
                    offset = *(short *)(script + 3);
                }
                else {
                    offset = *(short *)(script + 3);
                }
                obj->gob_events[op].goe_eventScript = next + offset + -2;
                break;
            case 0x3b:
                /* OFF_EVENT slot */
                next = script + 2;
                obj->gob_events[script[1]].goe_eventType = SEV_NONE;
                break;
            case 0x3d:
                /* CREATE_DONE: back to the creating object */
                obj = pScriptCreator;
            }
        }
        script = next;
    } while (bContinue);
    return next;
}

/* 0x436C90
   Prints a script error to the debugger and ends the program */
void SCRIPT_Error(char *message)
{
    DEBUG_PrintToDebugger("SCRIPT ERROR: %s\n",message);
    /* WARNING: Subroutine does not return */
    exit(-1);
}
