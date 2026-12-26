#include "gex.h"

/* 0x4096C0
   Allocates zeroed memory; NULL when there are too many pieces */
void *RIMP_Malloc(SIZE_T dwBytes)
{
    void *mem;
    int slot;

    while ((mem = GlobalAlloc(GPTR, dwBytes)) == NULL) {
        ERR_SpawnErrorBox(ERB_RETRY, szErrMsgBuffer);
    }
    if (nRIMPAllocCnt == _countof(apRimpAllocs)) {
        OutputDebugStringA(szErrAllocsOutOfBounds);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return NULL;
    }
    nRIMPAllocCnt++;
    slot = 0;
    while (apRimpAllocs[slot] != NULL) {
        slot++;
    }
    apRimpAllocs[slot] = mem;
    return mem;
}

/* 0x409740
   Frees memory from RIMP_Malloc */
void RIMP_Free(void *hMem)
{
    int slot;

    for (slot = 0; slot < (int)_countof(apRimpAllocs); slot++) {
        if (apRimpAllocs[slot] == hMem) {
            apRimpAllocs[slot] = NULL;
            nRIMPAllocCnt--;
            GlobalFree(hMem);
            return;
        }
    }
    OutputDebugStringA(szErrMemFree);
    /* Breakpoint (int 3): stops in the debugger, else the program ends */
    __debugbreak();
}

/* 0x4097A0
   Empty function
   Empty; the name is a guess from its place before RIMP_FreeAll */
void RIMP_Init(void)
{
}

/* 0x4097B0
   Frees everything RIMP_Malloc gave out */
void RIMP_FreeAll(void)
{
    int i;

    for (i = 0; i < (int)_countof(apRimpAllocs); i++) {
        if (apRimpAllocs[i] != NULL) {
            GlobalFree(apRimpAllocs[i]);
            apRimpAllocs[i] = NULL;
        }
    }
    nRIMPAllocCnt = 0;
}
