#include "gex.h"

/* 0x409880
   Requests the Gex graphics: loose file 2 (LEV/GEX002.LEV) */
void GOB_LoadGXData(void)
{
    if (pPlayerObjectLoadData == NULL) {
        DRAW_CacheClear(1);
        DEBUG_Printf("Loading GX Data\n");
        BLOC_LoadBlocks(pRootDirectory, 2, &ppGXDataBlocks, &pGXDataFile);
        bGXDataLoading = 1;
    }
}

/* 0x4098D0
   Finishes GOB_LoadGXData; 0 while still loading
   [OFFICIAL_STRING] function prints its own name in the PC build */
int GOB_ResolveLoadObject(void)
{
    if (pPlayerObjectLoadData == NULL && bGXDataLoading != 0) {
        if (pGXDataFile == NULL) {
            return 0;
        }
        bGXDataLoading = 0;
        DEBUG_Printf("GOB_ResolveLoadObject()\n");
        pPlayerObjectLoadData = GOB_ResolveObjectData(ppGXDataBlocks, *(uint *)pGXDataFile);
        DEBUG_Printf("freeblocks = %ld\n", nFreeBlocks);
    }
    return 1;
}

/* 0x409940
   Frees the Gex graphics */
void GOB_FreeGXData(void)
{
    if (pPlayerObjectLoadData != NULL) {
        BLOC_FreeBlocks(ppGXDataBlocks);
        pPlayerObjectLoadData = NULL;
        pGXDataFile = NULL;
    }
}
