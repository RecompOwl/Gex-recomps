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
    byte *args;
    byte *next;
    uint negated;
    int oldAcc;
    int operand;
    int result;
    int n;
    bool bContinue;

    /* Still waiting */
    if (ctx->gas_waitCount != 0) {
        ctx->gas_waitCount--;
        return script;
    }
    bContinue = true;
    do {
        args = script + 1;
        if ((script[0] & 0x80) == 0) {
            /* MOVE dx, dy: the shifts make 16.16 numbers of the 7-bit pixels */
            obj->gob_xpos += (int)((uint)script[0] << 25) >> 9;
            obj->gob_ypos += (int)((uint)script[1] << 25) >> 9;
            if ((script[1] & 0x80) == 0) {
                bContinue = false;
            }
            script += 2;
            continue;
        }
        next = args;
        oldAcc = iScriptAcc;
        switch (script[0] & 0x7f) {
        case SOP_END:
            /* The script stops */
            next = NULL;
            bContinue = false;
            break;
        case SOP_WAIT:
            /* n: go on after n more ticks */
            ctx->gas_waitCount = args[0];
            next = args + 1;
            bContinue = false;
            break;
        case SOP_FRAME:
            /* group, index: show it, end of the tick */
            obj->gob_currentFrameGroup = args[0];
            obj->gob_currentFrameIndex = args[1];
            next = args + 2;
            bContinue = false;
            break;
        case SOP_FRAME_NOWAIT:
            /* group, index: set it and go on */
            obj->gob_currentFrameGroup = args[0];
            obj->gob_currentFrameIndex = args[1];
            next = args + 2;
            break;
        case SOP_GOTO:
            /* offset */
            next = args + *(short *)args;
            break;
        case SOP_CALL:
            /* offset: push the return address (no overflow check, 4 levels fit) */
            ctx->gas_stackDepth++;
            ctx->gas_stack[ctx->gas_stackDepth] = args + 2;
            next = args + *(short *)args;
            break;
        case SOP_RETURN:
            next = ctx->gas_stack[ctx->gas_stackDepth];
            ctx->gas_stackDepth--;
            break;
        case SOP_POP:
            /* Forget one return address. Unused */
            ctx->gas_stackDepth--;
            break;
        case SOP_FUNC:
            /* number: call a script function (E_SFUNC); its result becomes the accumulator */
            iScriptFuncValue = iScriptAcc;
            next = (*apfnScriptFuncs[*(ushort *)args])(args + 2, obj);
            iScriptAcc = iScriptFuncValue;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            bScriptOverflow = 0;
            bScriptCarry = 0;
            break;
        case SOP_SPAWN:
            /* Removed command, stops the game */
            SCRIPT_Error("SPAWN");
            break;
        case SOP_SETPOS:
        case SOP_SETPOS_B:
            /* x, y in pixels. Unused */
            obj->gob_xpos = *(ushort *)args << 16;
            obj->gob_ypos = *(ushort *)(args + 2) << 16;
            next = args + 4;
            break;
        case SOP_CREATE:
            /* type, field: new object at this position. Field 0 = same graphics, else the field that holds the
               graphics number. From here on the commands work on the new object, until CREATE_DONE. Z = creation
               failed (then they work on this object!) */
            pScriptCreator = obj;
            if (args[2] == 0) {
                newObj = GOB_AddObject(*(ushort *)args, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
            }
            else {
                newObj = GOB_AddObjectByIndex(*(ushort *)args, obj->gob_xpos, obj->gob_ypos,
                                              (ushort)obj->gob_field[args[2]]);
            }
            if (newObj != NULL) {
                GOB_PutObjectInfrontOfObject(newObj, obj);
                obj = newObj;
            }
            bScriptNegative = (int)newObj < 0;
            bScriptZero = newObj == NULL;
            bScriptOverflow = 0;
            bScriptCarry = 0;
            next = args + 3;
            break;
        case SOP_SKIP16:
            /* Ignores a 16-bit number. Unused */
            next = args + 2;
            break;
        case SOP_LD_GLOBAL:
            /* n: apScriptGlobals */
            iScriptAcc = *apScriptGlobals[args[0]];
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            bScriptOverflow = 0;
            bScriptCarry = 0;
            next = args + 1;
            break;
        case SOP_LD_VAR:
        case SOP_ST_VAR:
            /* offset: variable inside the script data. BUG: the code for odd addresses forgets the sign of the
               offset. Unused */
            next = args + 2;
            if (((uint)args & 1) == 0) {
                n = *(short *)args;
            }
            else {
                n = *(ushort *)args;
            }
            if ((script[0] & 0x7f) == SOP_ST_VAR) {
                *(int *)(args - 2 + n) = iScriptAcc;
                break;
            }
            iScriptAcc = *(int *)(args - 2 + n);
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            bScriptOverflow = 0;
            bScriptCarry = 0;
            break;
        case SOP_LD_FIELD:
            /* n (E_SFIELD) */
            iScriptAcc = obj->gob_field[args[0]];
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            bScriptOverflow = 0;
            bScriptCarry = 0;
            next = args + 1;
            break;
        case SOP_LD_IMM:
            /* value. Leaves the flags alone */
            iScriptAcc = *(int *)args;
            next = args + 4;
            break;
        case SOP_AND:
            /* value */
            iScriptAcc &= *(int *)args;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            next = args + 4;
            break;
        case SOP_OR:
            /* value */
            iScriptAcc |= *(int *)args;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            next = args + 4;
            break;
        case SOP_XOR:
            /* value */
            iScriptAcc ^= *(int *)args;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            next = args + 4;
            break;
        case SOP_ADD:
            /* value */
            operand = *(int *)args;
            iScriptAcc += operand;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            bScriptCarry = (uint)iScriptAcc < (uint)operand;
            /* Both numbers have the same sign, the result does not */
            bScriptOverflow = (oldAcc ^ operand) >= 0 && (oldAcc ^ iScriptAcc) < 0;
            next = args + 4;
            break;
        case SOP_SUB:
            /* value: adds the negated value */
            negated = -*(int *)args;
            iScriptAcc += negated;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            bScriptCarry = (uint)oldAcc < negated;
            bScriptOverflow = (int)(oldAcc ^ negated) >= 0 && (oldAcc ^ iScriptAcc) < 0;
            next = args + 4;
            break;
        case SOP_RSUB:
            /* value: acc = value - acc */
            operand = *(int *)args;
            negated = -iScriptAcc;
            iScriptAcc = operand + negated;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            bScriptCarry = (uint)operand < negated;
            bScriptOverflow = (int)(operand ^ negated) >= 0 && (operand ^ iScriptAcc) < 0;
            next = args + 4;
            break;
        case SOP_MUL:
            /* value */
            iScriptAcc *= *(int *)args;
            bScriptNegative = iScriptAcc < 0;
            bScriptZero = iScriptAcc == 0;
            next = args + 4;
            break;
        case SOP_CMP:
            /* value: flags of acc - value, N = signed less */
            operand = *(int *)args;
            negated = -operand;
            result = iScriptAcc + negated;
            bScriptNegative = iScriptAcc < operand;
            bScriptZero = result == 0;
            bScriptCarry = (uint)iScriptAcc < negated;
            bScriptOverflow = (int)(iScriptAcc ^ negated) >= 0 && (iScriptAcc ^ result) < 0;
            next = args + 4;
            break;
        case SOP_CMP_TEMP:
            /* Flags of acc - temp. Unused */
            negated = -iScriptTemp;
            result = iScriptAcc + negated;
            bScriptNegative = result < 0;
            bScriptZero = result == 0;
            bScriptCarry = (uint)iScriptAcc < negated;
            bScriptOverflow = (int)(iScriptAcc ^ negated) >= 0 && (iScriptAcc ^ result) < 0;
            break;
        case SOP_TEST_FLAGS:
            /* mask: Z = none of these gob_flags is set */
            result = obj->gob_flags & *(uint *)args;
            bScriptNegative = result < 0;
            bScriptZero = result == 0;
            next = args + 4;
            break;
        case SOP_BEQ:
            next = bScriptZero != 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_BNE:
            next = bScriptZero == 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_BPL:
            next = bScriptNegative == 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_BMI:
            next = bScriptNegative != 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_BCS:
            /* Unused */
            next = bScriptCarry != 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_BCC:
            /* Unused */
            next = bScriptCarry == 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_BGT:
            /* This and the next three: signed */
            next = bScriptZero == 0 && bScriptNegative == bScriptOverflow ? args + *(short *)args : args + 2;
            break;
        case SOP_BGE:
            next = bScriptNegative == bScriptOverflow ? args + *(short *)args : args + 2;
            break;
        case SOP_BLT:
            /* Unused */
            next = bScriptNegative != bScriptOverflow ? args + *(short *)args : args + 2;
            break;
        case SOP_BLE:
            next = bScriptZero != 0 || bScriptNegative != bScriptOverflow ? args + *(short *)args : args + 2;
            break;
        case SOP_BHI:
            /* Unused */
            next = bScriptZero == 0 && bScriptCarry != 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_BLS:
            /* Unused */
            next = bScriptZero != 0 || bScriptCarry == 0 ? args + *(short *)args : args + 2;
            break;
        case SOP_ST_GLOBAL:
            /* n */
            *apScriptGlobals[args[0]] = iScriptAcc;
            next = args + 1;
            break;
        case SOP_ST_FIELD:
            /* n (E_SFIELD) */
            obj->gob_field[args[0]] = iScriptAcc;
            next = args + 1;
            break;
        case SOP_NEXTFRAME:
            /* Next index of the group, end of the tick */
            obj->gob_currentFrameIndex++;
            bContinue = false;
            break;
        case SOP_NEXTFRAME_NOWAIT:
            obj->gob_currentFrameIndex++;
            break;
        case SOP_START_SCRIPT:
            /* n, offset: script 0 or 1 goes on there. Its wait counter and call stack are not reset, so a wait
               that is still running ends first */
            obj->gob_scripts[args[0]].gas_scriptPtr = args + 1 + *(short *)(args + 1);
            next = args + 3;
            break;
        case SOP_SWAP:
            /* acc and temp. Unused */
            iScriptAcc = iScriptTemp;
            iScriptTemp = oldAcc;
            break;
        case SOP_MESSAGE:
            /* length, text: debug output only */
            if (iDebugLevel > 1) {
                DEBUG_Printf("SCRIPT MESSAGE : %s\n", args + 1);
            }
            next = args + 1 + args[0];
            break;
        case SOP_CLEAR_EVENTS:
            /* All 12 slots. Unused */
            for (n = 0; n < 12; n++) {
                obj->gob_events[n].goe_eventType = SEV_NONE;
            }
            break;
        case SOP_ON_EVENT:
            /* slot, event, offset: run the script there when the event (E_SEVENT) happens */
            obj->gob_events[args[0]].goe_eventType = args[1];
            obj->gob_events[args[0]].goe_eventScript = args + 2 + *(short *)(args + 2);
            next = args + 4;
            break;
        case SOP_OFF_EVENT:
            /* slot */
            obj->gob_events[args[0]].goe_eventType = SEV_NONE;
            next = args + 1;
            break;
        case SOP_CREATE_DONE:
            /* Back to the creating object */
            obj = pScriptCreator;
            break;
        }
        script = next;
    } while (bContinue);
    return script;
}

/* 0x436C90
   Prints a script error to the debugger and ends the program */
void SCRIPT_Error(char *message)
{
    DEBUG_PrintToDebugger("SCRIPT ERROR: %s\n", message);
    /* WARNING: Subroutine does not return */
    exit(-1);
}
