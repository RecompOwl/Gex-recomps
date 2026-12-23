#include "gex.h"

/* 0x4096C0
   Allocates zeroed memory; at most 32 pieces at once */
void *RIMP_Malloc(SIZE_T dwBytes)
{
    HGLOBAL mem;
    uint *pListCur;
    int slot;

    do {
        mem = GlobalAlloc(64, dwBytes);
        if (mem == (HGLOBAL)0) {
            ERR_SpawnErrorBox(1, szErrMsgBuffer);
        }
        else {
            if (nRIMPAllocCnt == 32) {
                OutputDebugStringA(szErrAllocsOutOfBounds);
                /* Breakpoint (int 3): stops in the debugger, else the program ends */
                __debugbreak();
                return 0;
            }
            nRIMPAllocCnt++;
            slot = 0;
            if (apRimpAllocs[0] != NULL) {
                pListCur = (uint *)apRimpAllocs;
                do {
                    pListCur++;
                    slot++;
                } while (*pListCur != 0);
            }
            apRimpAllocs[slot] = mem;
        }
    } while (mem == (HGLOBAL)0);
    return mem;
}

/* 0x409740
   Frees memory from RIMP_Malloc */
void RIMP_Free(void *hMem)
{
    int slot;

    for (slot = 0; slot < 32; slot++) {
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

    for (i = 0; i < 32; i++) {
        if (apRimpAllocs[i] != (HGLOBAL)0) {
            GlobalFree(apRimpAllocs[i]);
            apRimpAllocs[i] = (HGLOBAL)0;
        }
    }
    nRIMPAllocCnt = 0;
}
