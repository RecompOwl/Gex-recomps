#include "gex.h"

/* Jump offsets are signed and count from their own first byte */
#define JUMP_TARGET(offset) ((offset) + (short)UTL_ReadU16(offset))
#define ARG_INT(args) ((int)UTL_ReadU32(args))
/* Then the script goes on in the next tick. Jumps, calls and script functions do not count */
#define MAX_COMMANDS_PER_TICK 200
/* The original hangs when a script only jumps around */
#define MAX_JUMPS_PER_TICK 100000

/* Graphics that scripts have in the accumulator or in a field */
#define MAX_GRAPHICS_NUMBERS 256
static GXLoadObject *apGraphicsNumbers[MAX_GRAPHICS_NUMBERS];
static int nGraphicsNumbers;

/* Scripts only know numbers. In the original an object or graphics is its address, here it is a number: objects
   count from 1 in the order of the pool, 0 = none */
int SCRIPT_NumberOfObject(GXObject *obj)
{
    return obj == NULL ? 0 : (int)(obj - paGXObjects) + 1;
}

GXObject *SCRIPT_ObjectWithNumber(int number)
{
    return number < 1 || number > MAX_OBJECTS + NUM_RESERVED_OBJECTS ? NULL : &paGXObjects[number - 1];
}

int SCRIPT_NumberOfGraphics(GXLoadObject *loadData)
{
    int i;

    if (loadData == NULL) {
        return 0;
    }
    for (i = 0; i < nGraphicsNumbers; i++) {
        if (apGraphicsNumbers[i] == loadData) {
            return i + 1;
        }
    }
    if (nGraphicsNumbers == MAX_GRAPHICS_NUMBERS) {
        return 0;
    }
    apGraphicsNumbers[nGraphicsNumbers] = loadData;
    nGraphicsNumbers++;
    return nGraphicsNumbers;
}

GXLoadObject *SCRIPT_GraphicsWithNumber(int number)
{
    return number < 1 || number > nGraphicsNumbers ? NULL : apGraphicsNumbers[number - 1];
}

/* Before a level starts: its graphics are other ones */
void SCRIPT_ForgetGraphics(void)
{
    nGraphicsNumbers = 0;
}

/* Address of a global variable, NULL = the script number does not exist or it is no number */
static int *SCRIPT_FindGlobal(uint number)
{
    return number < COUNT_OF(apScriptGlobals) ? apScriptGlobals[number] : NULL;
}

int SCRIPT_GetGlobal(uint number)
{
    int *global;

    switch (number) {
    case SGL_pPlayerObjectLoadData:
        return SCRIPT_NumberOfGraphics(pPlayerObjectLoadData);
    case SGL_pIdleAnims:
        return SCRIPT_NumberOfGraphics(pIdleAnims);
    case SGL_pPlayer:
        return SCRIPT_NumberOfObject((GXObject *)pPlayer);
    default:
        global = SCRIPT_FindGlobal(number);
        return global != NULL ? *global : 0;
    }
}

/* Element of a global array: which bonus levels were already entered. There is no other one */
int SCRIPT_GetArrayElement(uint number, int index)
{
    return number == SGL_abBonusEntered && index >= 0 && index < (int)COUNT_OF(abBonusEntered) ? abBonusEntered[index]
                                                                                               : 0;
}

static void SCRIPT_SetGlobal(uint number, int value)
{
    int *global;

    global = SCRIPT_FindGlobal(number);
    if (global != NULL) {
        *global = value;
    }
}

/* Flags of a value, as the ARM processor sets them */
static void SCRIPT_SetFlags(int value)
{
    bScriptNegative = value < 0;
    bScriptZero = value == 0;
    bScriptOverflow = 0;
    bScriptCarry = 1;
}

/* Flags of the difference a - b. Carry = nothing borrowed */
static void SCRIPT_SetFlagsOfDifference(int a, int b)
{
    int result;

    result = WRAP_SUB(a, b);
    bScriptNegative = result < 0;
    bScriptZero = result == 0;
    bScriptCarry = (uint)a >= (uint)b;
    /* The numbers have different signs and the result has the sign of b */
    bScriptOverflow = (a ^ b) < 0 && (a ^ result) < 0;
}

/* Commands that jump when their condition is true */
static bool SCRIPT_IsBranch(int command)
{
    switch (command) {
    case SOP_BEQ:
    case SOP_BNE:
    case SOP_BPL:
    case SOP_BMI:
    case SOP_BCS:
    case SOP_BCC:
    case SOP_BGT:
    case SOP_BGE:
    case SOP_BLT:
    case SOP_BLE:
    case SOP_BHI:
    case SOP_BLS:
        return true;
    default:
        return false;
    }
}

/* Is the condition of this branch command true? The scripts of the game do not use BCS, BCC, BLT, BHI and BLS */
static bool SCRIPT_IsConditionTrue(int command)
{
    bool bLess;

    bLess = bScriptNegative != bScriptOverflow;
    switch (command) {
    case SOP_BEQ:
        return bScriptZero != 0;
    case SOP_BNE:
        return bScriptZero == 0;
    case SOP_BPL:
        return bScriptNegative == 0;
    case SOP_BMI:
        return bScriptNegative != 0;
    case SOP_BCS:
        return bScriptCarry != 0;
    case SOP_BCC:
        return bScriptCarry == 0;
    /* Signed numbers */
    case SOP_BGT:
        return !bLess && bScriptZero == 0;
    case SOP_BGE:
        return !bLess;
    case SOP_BLT:
        return bLess;
    case SOP_BLE:
        return bLess || bScriptZero != 0;
    /* Unsigned numbers */
    case SOP_BHI:
        return bScriptCarry != 0 && bScriptZero == 0;
    case SOP_BLS:
        return bScriptCarry == 0 || bScriptZero != 0;
    default:
        return false;
    }
}

/* Jumps, calls and script functions do not count for MAX_COMMANDS_PER_TICK */
static bool SCRIPT_CommandCounts(int command, bool bJumped)
{
    switch (command) {
    case SOP_GOTO:
    case SOP_CALL:
    case SOP_RETURN:
    case SOP_FUNC:
        return false;
    default:
        return !bJumped;
    }
}

/* Commands that work on the accumulator with a number from the script */
static void SCRIPT_Calculate(int command, int operand)
{
    int oldAcc;

    oldAcc = iScriptAcc;
    switch (command) {
    case SOP_LD_IMM:
        /* Leaves the flags alone */
        iScriptAcc = operand;
        return;
    case SOP_CMP:
        SCRIPT_SetFlagsOfDifference(oldAcc, operand);
        return;
    case SOP_SUB:
        SCRIPT_SetFlagsOfDifference(oldAcc, operand);
        iScriptAcc = WRAP_SUB(oldAcc, operand);
        return;
    case SOP_RSUB:
        /* The other way round */
        SCRIPT_SetFlagsOfDifference(operand, oldAcc);
        iScriptAcc = WRAP_SUB(operand, oldAcc);
        return;
    case SOP_ADD:
        iScriptAcc = WRAP_ADD(oldAcc, operand);
        SCRIPT_SetFlags(iScriptAcc);
        bScriptCarry = (uint)iScriptAcc < (uint)operand;
        /* Both numbers have the same sign, the result does not */
        bScriptOverflow = (oldAcc ^ operand) >= 0 && (oldAcc ^ iScriptAcc) < 0;
        return;
    case SOP_MUL:
        iScriptAcc = WRAP_MUL(oldAcc, operand);
        break;
    case SOP_AND:
        iScriptAcc = oldAcc & operand;
        break;
    case SOP_OR:
        iScriptAcc = oldAcc | operand;
        break;
    case SOP_XOR:
        iScriptAcc = oldAcc ^ operand;
        break;
    }
    SCRIPT_SetFlags(iScriptAcc);
}

/* New object at the position of its creator. field 0 = same graphics as the creator, else the field that holds the
   graphics number. NULL when there are too many objects */
static GXObject *SCRIPT_CreateObject(GXObject *creator, E_OBJTYPE type, int field)
{
    GXObject *obj;

    if (field == 0) {
        obj = GOB_AddObject(type, creator->gob_xpos, creator->gob_ypos, creator->gob_objectLoadData);
    }
    else {
        obj = GOB_AddObjectByIndex(type, creator->gob_xpos, creator->gob_ypos, (ushort)GOB_GetField(creator, field));
    }
    if (obj != NULL) {
        GOB_PutObjectInfrontOfObject(obj, creator);
    }
    return obj;
}

/* 0x0B834
   Runs the script of one object until a command ends the tick. Returns where to go on next tick (0 = script
   ended).
   A command is one byte (E_SOP). Without SOP_COMMAND it is a MOVE: 7-bit signed x, then 7-bit signed y in pixels; bit 7
   of the second byte set = go on in the same tick. Otherwise bits 0-6 are the command and its arguments follow,
   unaligned.
   MOVE, END, WAIT, FRAME and NEXTFRAME end the tick, everything else runs on.
   One accumulator (iScriptAcc) and the Z/N/C/V flags of the ARM processor. They are globals, shared by all objects.
   LD_IMM does not set the flags. Jump offsets count from the first byte of the offset itself */
byte *SCRIPT_Interpret(GXObject *obj, GXAniScript *ctx, byte *script)
{
    GXObject *newObj;
    byte *args;
    byte *next;
    int command;
    int n;
    int nCommands;
    int nJumps;
    bool bJumped;
    bool bContinue;

    /* Still waiting */
    if (ctx->gas_waitCount != 0) {
        ctx->gas_waitCount--;
        return script;
    }
    bContinue = true;
    nCommands = 0;
    nJumps = 0;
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
            nCommands++;
            if (nCommands == MAX_COMMANDS_PER_TICK) {
                bContinue = false;
            }
            continue;
        }
        next = args;
        command = script[0] & ~SOP_COMMAND;
        bJumped = false;
        switch (command) {
        case SOP_END:
            next = NULL;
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
            /* offset: push the return address. More than 4 calls inside each other end the script, the original writes
               behind the stack */
            if (ctx->gas_stackDepth >= (int)COUNT_OF(ctx->gas_stack) - 1) {
                next = NULL;
                break;
            }
            ctx->gas_stackDepth++;
            ctx->gas_stack[ctx->gas_stackDepth] = args + 2;
            next = JUMP_TARGET(args);
            break;
        case SOP_RETURN:
            if (ctx->gas_stackDepth <= 0) {
                next = NULL;
                break;
            }
            next = ctx->gas_stack[ctx->gas_stackDepth];
            ctx->gas_stackDepth--;
            break;
        case SOP_POP:
            /* Forget one return address. Unused */
            if (ctx->gas_stackDepth > 0) {
                ctx->gas_stackDepth--;
            }
            break;
        case SOP_FUNC:
            /* number: call a script function (E_SFUNC); its result becomes the accumulator */
            iScriptFuncValue = iScriptAcc;
            n = UTL_ReadU16(args);
            if (n >= (int)COUNT_OF(apfnScriptFuncs)) {
                SCRIPT_Error("FUNC");
                next = NULL;
                break;
            }
            next = apfnScriptFuncs[n](args + 2, obj);
            iScriptAcc = iScriptFuncValue;
            SCRIPT_SetFlags(iScriptAcc);
            break;
        case SOP_SPAWN:
            /* Removed command. The original stops the program here */
            SCRIPT_Error("SPAWN");
            next = NULL;
            break;
        case SOP_SETPOS:
        case SOP_SETPOS_B:
            /* x, y in pixels. Unused */
            obj->gob_xpos = GEX_POS(UTL_ReadU16(args));
            obj->gob_ypos = GEX_POS(UTL_ReadU16(args + 2));
            next = args + 4;
            break;
        case SOP_CREATE:
            /* type, field: from here on the commands work on the new object, until CREATE_DONE. Z = creation failed
               (then they work on this object!) */
            pScriptCreator = obj;
            newObj = SCRIPT_CreateObject(obj, UTL_ReadU16(args), args[2]);
            if (newObj != NULL) {
                obj = newObj;
            }
            SCRIPT_SetFlags(SCRIPT_NumberOfObject(newObj));
            next = args + 3;
            break;
        case SOP_SKIP16:
            /* Ignores a 16-bit number. Unused */
            next = args + 2;
            break;
        case SOP_LD_GLOBAL:
            /* n: apScriptGlobals */
            iScriptAcc = SCRIPT_GetGlobal(args[0]);
            SCRIPT_SetFlags(iScriptAcc);
            next = args + 1;
            break;
        case SOP_LD_VAR:
        case SOP_ST_VAR:
            /* offset: variable inside the script data. Unused */
            next = args + 2;
            n = (short)UTL_ReadU16(args);
            if (command == SOP_ST_VAR) {
                UTL_WriteU32(args - 2 + n, iScriptAcc);
                break;
            }
            iScriptAcc = ARG_INT(args - 2 + n);
            SCRIPT_SetFlags(iScriptAcc);
            break;
        case SOP_LD_FIELD:
            /* n (E_SFIELD) */
            iScriptAcc = GOB_GetField(obj, args[0]);
            SCRIPT_SetFlags(iScriptAcc);
            next = args + 1;
            break;
        case SOP_LD_IMM:
        case SOP_AND:
        case SOP_OR:
        case SOP_XOR:
        case SOP_ADD:
        case SOP_SUB:
        case SOP_RSUB:
        case SOP_MUL:
        case SOP_CMP:
            /* value */
            SCRIPT_Calculate(command, ARG_INT(args));
            next = args + 4;
            break;
        case SOP_CMP_TEMP:
            /* Flags of acc - temp. Unused */
            SCRIPT_SetFlagsOfDifference(iScriptAcc, iScriptTemp);
            break;
        case SOP_TEST_FLAGS:
            /* mask: Z = none of these gob_flags is set */
            SCRIPT_SetFlags(obj->gob_flags & UTL_ReadU32(args));
            next = args + 4;
            break;
        case SOP_ST_GLOBAL:
            /* n */
            SCRIPT_SetGlobal(args[0], iScriptAcc);
            next = args + 1;
            break;
        case SOP_ST_FIELD:
            /* n (E_SFIELD) */
            GOB_SetField(obj, args[0], iScriptAcc);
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
            if (args[0] < COUNT_OF(obj->gob_scripts)) {
                obj->gob_scripts[args[0]].gas_scriptPtr = JUMP_TARGET(args + 1);
            }
            next = args + 3;
            break;
        case SOP_SWAP:
            /* acc and temp. Unused */
            n = iScriptAcc;
            iScriptAcc = iScriptTemp;
            iScriptTemp = n;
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
            for (n = 0; n < (int)COUNT_OF(obj->gob_events); n++) {
                obj->gob_events[n].goe_eventType = SEV_NONE;
            }
            break;
        case SOP_ON_EVENT:
            /* slot, event, offset: run the script there when the event (E_SEVENT) happens */
            if (args[0] < COUNT_OF(obj->gob_events)) {
                obj->gob_events[args[0]].goe_eventType = args[1];
                obj->gob_events[args[0]].goe_eventScript = JUMP_TARGET(args + 2);
            }
            next = args + 4;
            break;
        case SOP_OFF_EVENT:
            /* slot */
            if (args[0] < COUNT_OF(obj->gob_events)) {
                obj->gob_events[args[0]].goe_eventType = SEV_NONE;
            }
            next = args + 1;
            break;
        case SOP_CREATE_DONE:
            /* Back to the creating object */
            obj = pScriptCreator;
            break;
        default:
            if (SCRIPT_IsBranch(command)) {
                /* offset */
                bJumped = SCRIPT_IsConditionTrue(command);
                next = bJumped ? JUMP_TARGET(args) : args + 2;
            }
            break;
        }
        script = next;
        if (script == NULL) {
            /* The script ends */
            bContinue = false;
        }
        nJumps++;
        if (SCRIPT_CommandCounts(command, bJumped)) {
            nCommands++;
        }
        if (nCommands == MAX_COMMANDS_PER_TICK || nJumps == MAX_JUMPS_PER_TICK) {
            bContinue = false;
        }
    } while (bContinue);
    return script;
}

/* Prints a script error. The original also ends the program, here only the script stops */
void SCRIPT_Error(char *message)
{
    DEBUG_Printf("SCRIPT ERROR: %s\n", message);
}
