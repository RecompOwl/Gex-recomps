#include "gex.h"

/* Jump offsets are signed and count from their own first byte */
#define JUMP_TARGET(offset) ((offset) + *(short *)(offset))

/* Sets N and Z for a result */
static void SCRIPT_SetSignFlags(int result)
{
    bScriptNegative = result < 0;
    bScriptZero = result == 0;
}

/* Sets all four flags after loading a value */
static void SCRIPT_SetFlags(int value)
{
    SCRIPT_SetSignFlags(value);
    bScriptOverflow = 0;
    bScriptCarry = 0;
}

/* The jump target when the condition is true, else the command behind the offset */
static byte *SCRIPT_Branch(byte *args, int condition)
{
    return condition ? JUMP_TARGET(args) : args + 2;
}

/* 0x435D90
   Runs the script of one object until a command ends the tick. Returns where to go on next tick (0 = script
   ended).
   A command is one byte (E_SOP). Without SOP_COMMAND it is a MOVE: 7-bit signed x, then 7-bit signed y in pixels; bit 7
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
        if ((script[0] & SOP_COMMAND) == 0) {
            /* MOVE dx, dy */
            obj->gob_xpos += SOP_MOVE_DISTANCE(script[0]);
            obj->gob_ypos += SOP_MOVE_DISTANCE(script[1]);
            if ((script[1] & SOP_MOVE_GOES_ON) == 0) {
                bContinue = false;
            }
            script += 2;
            continue;
        }
        next = args;
        oldAcc = iScriptAcc;
        switch (script[0] & ~SOP_COMMAND) {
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
            next = JUMP_TARGET(args);
            break;
        case SOP_CALL:
            /* offset: push the return address (no overflow check, 4 levels fit) */
            ctx->gas_stackDepth++;
            ctx->gas_stack[ctx->gas_stackDepth] = args + 2;
            next = JUMP_TARGET(args);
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
            next = apfnScriptFuncs[*(ushort *)args](args + 2, obj);
            iScriptAcc = iScriptFuncValue;
            SCRIPT_SetFlags(iScriptAcc);
            break;
        case SOP_SPAWN:
            /* Removed command, stops the game */
            SCRIPT_Error("SPAWN");
            break;
        case SOP_SETPOS:
        case SOP_SETPOS_B:
            /* x, y in pixels. Unused */
            obj->gob_xpos = GEX_POS(*(ushort *)args);
            obj->gob_ypos = GEX_POS(*(ushort *)(args + 2));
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
            SCRIPT_SetFlags(PtrToInt(newObj));
            next = args + 3;
            break;
        case SOP_SKIP16:
            /* Ignores a 16-bit number. Unused */
            next = args + 2;
            break;
        case SOP_LD_GLOBAL:
            /* n: apScriptGlobals */
            iScriptAcc = *apScriptGlobals[args[0]];
            SCRIPT_SetFlags(iScriptAcc);
            next = args + 1;
            break;
        case SOP_LD_VAR:
        case SOP_ST_VAR:
            /* offset: variable inside the script data. BUG: the code for odd addresses forgets the sign of the
               offset. Unused */
            next = args + 2;
            n = ((UINT_PTR)args & 1) == 0 ? *(short *)args : *(ushort *)args;
            if ((script[0] & ~SOP_COMMAND) == SOP_ST_VAR) {
                *(int *)(args - 2 + n) = iScriptAcc;
                break;
            }
            iScriptAcc = *(int *)(args - 2 + n);
            SCRIPT_SetFlags(iScriptAcc);
            break;
        case SOP_LD_FIELD:
            /* n (E_SFIELD) */
            iScriptAcc = obj->gob_field[args[0]];
            SCRIPT_SetFlags(iScriptAcc);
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
            SCRIPT_SetSignFlags(iScriptAcc);
            next = args + 4;
            break;
        case SOP_OR:
            /* value */
            iScriptAcc |= *(int *)args;
            SCRIPT_SetSignFlags(iScriptAcc);
            next = args + 4;
            break;
        case SOP_XOR:
            /* value */
            iScriptAcc ^= *(int *)args;
            SCRIPT_SetSignFlags(iScriptAcc);
            next = args + 4;
            break;
        case SOP_ADD:
            /* value */
            operand = *(int *)args;
            iScriptAcc += operand;
            SCRIPT_SetSignFlags(iScriptAcc);
            bScriptCarry = (uint)iScriptAcc < (uint)operand;
            /* Both numbers have the same sign, the result does not */
            bScriptOverflow = (oldAcc ^ operand) >= 0 && (oldAcc ^ iScriptAcc) < 0;
            next = args + 4;
            break;
        case SOP_SUB:
            /* value: adds the negated value */
            negated = -*(int *)args;
            iScriptAcc += negated;
            SCRIPT_SetSignFlags(iScriptAcc);
            bScriptCarry = (uint)oldAcc < negated;
            bScriptOverflow = (int)(oldAcc ^ negated) >= 0 && (oldAcc ^ iScriptAcc) < 0;
            next = args + 4;
            break;
        case SOP_RSUB:
            /* value: acc = value - acc */
            operand = *(int *)args;
            negated = -iScriptAcc;
            iScriptAcc = operand + negated;
            SCRIPT_SetSignFlags(iScriptAcc);
            bScriptCarry = (uint)operand < negated;
            bScriptOverflow = (int)(operand ^ negated) >= 0 && (operand ^ iScriptAcc) < 0;
            next = args + 4;
            break;
        case SOP_MUL:
            /* value */
            iScriptAcc *= *(int *)args;
            SCRIPT_SetSignFlags(iScriptAcc);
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
            SCRIPT_SetSignFlags(result);
            bScriptCarry = (uint)iScriptAcc < negated;
            bScriptOverflow = (int)(iScriptAcc ^ negated) >= 0 && (iScriptAcc ^ result) < 0;
            break;
        case SOP_TEST_FLAGS:
            /* mask: Z = none of these gob_flags is set */
            result = obj->gob_flags & *(uint *)args;
            SCRIPT_SetSignFlags(result);
            next = args + 4;
            break;
        case SOP_BEQ:
            next = SCRIPT_Branch(args, bScriptZero != 0);
            break;
        case SOP_BNE:
            next = SCRIPT_Branch(args, bScriptZero == 0);
            break;
        case SOP_BPL:
            next = SCRIPT_Branch(args, bScriptNegative == 0);
            break;
        case SOP_BMI:
            next = SCRIPT_Branch(args, bScriptNegative != 0);
            break;
        case SOP_BCS:
            /* Unused */
            next = SCRIPT_Branch(args, bScriptCarry != 0);
            break;
        case SOP_BCC:
            /* Unused */
            next = SCRIPT_Branch(args, bScriptCarry == 0);
            break;
        case SOP_BGT:
            /* This and the next three: signed */
            next = SCRIPT_Branch(args, bScriptZero == 0 && bScriptNegative == bScriptOverflow);
            break;
        case SOP_BGE:
            next = SCRIPT_Branch(args, bScriptNegative == bScriptOverflow);
            break;
        case SOP_BLT:
            /* Unused */
            next = SCRIPT_Branch(args, bScriptNegative != bScriptOverflow);
            break;
        case SOP_BLE:
            next = SCRIPT_Branch(args, bScriptZero != 0 || bScriptNegative != bScriptOverflow);
            break;
        case SOP_BHI:
            /* Unused */
            next = SCRIPT_Branch(args, bScriptZero == 0 && bScriptCarry != 0);
            break;
        case SOP_BLS:
            /* Unused */
            next = SCRIPT_Branch(args, bScriptZero != 0 || bScriptCarry == 0);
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
            obj->gob_scripts[args[0]].gas_scriptPtr = JUMP_TARGET(args + 1);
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
            /* All slots. Unused */
            for (n = 0; n < (int)_countof(obj->gob_events); n++) {
                obj->gob_events[n].goe_eventType = SEV_NONE;
            }
            break;
        case SOP_ON_EVENT:
            /* slot, event, offset: run the script there when the event (E_SEVENT) happens */
            obj->gob_events[args[0]].goe_eventType = args[1];
            obj->gob_events[args[0]].goe_eventScript = JUMP_TARGET(args + 2);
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
    exit(-1);
}
