#include "gex.h"

/* 0x41FC20
   Sets up the two controllers
   [OFFICIAL_ALPHA] name verified against alpha 0x7434 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07434
   3DO retail (LaunchMe) address: 0x088D4 */
void GXINP_InitPads(void)
{
    pControllersUnused = aControllers;
    InitControllers(2, aControllers);
}

/* 0x41FC40
   Reads pad 1 into abPadHeld, abPadPressed and iPadDirection
   [OFFICIAL_ALPHA] name verified against alpha 0x74a8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x074A8
   3DO retail (LaunchMe) address: 0x08930 */
void GXINP_ReadPads(void)
{
    uint bits;
    uint newBits;

    bits = ReadController(0);
    uPadState = bits;
    RemapInputBits(bits, abPadMap, (byte *)&abPadHeld);
    iPadDirection = (int)abPadDirection[bits & PADDIR_MASK];
    newBits = FilterInputForJustOn(0, bits);
    RemapInputBits(newBits, abPadMap, (byte *)&abPadPressed);
    uJumpHeld = (uint)(byte)abPadHeld.jump;
}

/* 0x41FCB0
   Requests part of the world directory with Gex idle animations */
void GOB_StartLoadIdleAnims(int part)
{
    if (pIdleAnims == NULL && bIdleAnimsLoading == 0 && bWorldDirOpen != 0) {
        BLOC_LoadBlocks(pWorldDirectory, part, &ppIdleAnimsBlocks, &pIdleAnimsFile);
        iIdleAnimsPart = part;
        bIdleAnimsLoading = 1;
    }
}

/* 0x41FD00
   Finishes GOB_StartLoadIdleAnims; 0 while still loading */
int GOB_PollIdleAnimsLoad(void)
{
    if (pIdleAnims == NULL && bIdleAnimsLoading != 0) {
        if (pIdleAnimsFile == NULL) {
            return 0;
        }
        if (iDebugLevel > 2) {
            DEBUG_Printf("Loaded Idle #%ld\n", iIdleAnimsPart);
        }
        bIdleAnimsLoading = 0;
        pIdleAnims = GOB_ResolveObjectData(ppIdleAnimsBlocks, *(uint *)pIdleAnimsFile);
    }
    return 1;
}

/* 0x41FD70
   Frees the idle animations */
void GOB_FreeIdleAnims(void)
{
    if (pIdleAnims != NULL) {
        GOB_UncacheObjectData(pIdleAnims);
        BLOC_FreeBlocks(ppIdleAnimsBlocks);
        pIdleAnims = NULL;
        pIdleAnimsFile = NULL;
        iIdleAnimsPart = 0;
    }
}

/* 0x41FDB0
   Switches to another set of idle animations; nothing if already loaded */
void GOB_LoadIdleAnims(int part)
{
    if (iIdleAnimsPart != part) {
        GOB_FreeIdleAnims();
        GOB_StartLoadIdleAnims(part);
    }
}
