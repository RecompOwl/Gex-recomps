#include "gex.h"

/* 0x4096C0
   Allocates zeroed memory; at most 32 pieces at once */
void *RIMP_Malloc(SIZE_T dwBytes)
{
    HGLOBAL mem;
    uint *pListCur;
    void *result;
    int slot;
    void *ptr;
    uint *pNext;

    do {
        mem = GlobalAlloc(0x40,dwBytes);
        if (mem == (HGLOBAL)0x0) {
            ERR_SpawnErrorBox(1,szErrMsgBuffer);
        }
        else {
            if (nRIMPAllocCnt == 0x20) {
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
                    pNext = pListCur + 1;
                    pListCur++;
                    slot++;
                } while (*pNext != 0);
            }
            apRimpAllocs[slot] = mem;
        }
    } while (mem == (HGLOBAL)0x0);
    return mem;
}

/* 0x409740
   Frees memory from RIMP_Malloc */
void RIMP_Free(void *hMem)
{
    int slot;
    void **pListCur;

    slot = 0;
    pListCur = apRimpAllocs;
    do {
        if (*pListCur == hMem) {
            apRimpAllocs[slot] = NULL;
            nRIMPAllocCnt--;
            GlobalFree(hMem);
            return;
        }
        pListCur++;
        slot++;
    } while (pListCur < apRimpAllocs + 32);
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
    void **pListCur;

    pListCur = apRimpAllocs;
    do {
        if (*pListCur != (HGLOBAL)0x0) {
            GlobalFree(*pListCur);
            *pListCur = (HGLOBAL)0x0;
        }
        pListCur++;
    } while (pListCur < apRimpAllocs + 32);
    nRIMPAllocCnt = 0;
}
