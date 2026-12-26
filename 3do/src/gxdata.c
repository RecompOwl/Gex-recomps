#include "gex.h"

/* 0x004D0
   Loads the Gex graphics, a loose file. The original loads them in the background */
void GOB_LoadGXData(void)
{
    if (pPlayerObjectLoadData == NULL) {
        DEBUG_Printf("Loading GX Data\n");
        pGXDataPart = PART_Load(pRootDirectory, GFILE_GEX);
        if (pGXDataPart == NULL) {
            ERR_Fatal("The graphics of Gex are missing");
        }
        bGXDataLoading = 1;
    }
}

/* 0x00544
   Finishes GOB_LoadGXData; 0 while still loading */
int GOB_ResolveLoadObject(void)
{
    if (pPlayerObjectLoadData == NULL && bGXDataLoading != 0) {
        bGXDataLoading = 0;
        DEBUG_Printf("GOB_ResolveLoadObject()\n");
        pPlayerObjectLoadData = GOB_ResolveObjectData(pGXDataPart, pGXDataPart->lpt_root);
    }
    return 1;
}

/* 0x00614
   Frees the Gex graphics */
void GOB_FreeGXData(void)
{
    if (pPlayerObjectLoadData != NULL) {
        PART_Free(pGXDataPart);
        pPlayerObjectLoadData = NULL;
        pGXDataPart = NULL;
    }
}
