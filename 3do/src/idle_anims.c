#include "gex.h"

/* 0x1CFD8
   Requests part of the world directory with Gex idle animations */
void GOB_StartLoadIdleAnims(int part)
{
    if (pIdleAnims == NULL && bIdleAnimsLoading == 0 && bWorldDirOpen != 0) {
        pIdleAnimsPart = PART_Load(pWorldDirectory, part);
        iIdleAnimsPart = part;
        bIdleAnimsLoading = 1;
    }
}

/* 0x1D064
   Finishes GOB_StartLoadIdleAnims; 0 while still loading */
int GOB_PollIdleAnimsLoad(void)
{
    if (pIdleAnims == NULL && bIdleAnimsLoading != 0) {
        if (iDebugLevel > 2) {
            DEBUG_Printf("Loaded Idle #%d\n", iIdleAnimsPart);
        }
        bIdleAnimsLoading = 0;
        if (pIdleAnimsPart != NULL) {
            pIdleAnims = GOB_ResolveObjectData(pIdleAnimsPart, pIdleAnimsPart->lpt_root);
        }
    }
    return 1;
}

/* 0x1D120
   Frees the idle animations */
void GOB_FreeIdleAnims(void)
{
    if (pIdleAnims != NULL) {
        PART_Free(pIdleAnimsPart);
        pIdleAnims = NULL;
        pIdleAnimsPart = NULL;
        iIdleAnimsPart = 0;
    }
}

/* 0x1D178
   Switches to another set of idle animations; nothing if already loaded */
void GOB_LoadIdleAnims(int part)
{
    if (iIdleAnimsPart != part) {
        GOB_FreeIdleAnims();
        GOB_StartLoadIdleAnims(part);
    }
}
