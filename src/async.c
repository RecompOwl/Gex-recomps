#include "gex.h"

/* 0x437E50
   16.16 fixed-point multiplication */
int UTL_FixMul(int a, int b)
{
    return ((b & 0xffff0000U) + (b & 0xffffU)) * (a >> 0x10) + (b >> 0x10) * (a & 0xffffU) + ((int)((b & 0xffffU) * (a & 0xffffU)) >> 0x10);
}

/* 0x437E90
   Loads a part to dest, cut to destSize. Poll ASYNC_DoneLoading
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x6874C */
void ASYNC_LoadFileToMem(CDIO_Directory *dir, int fileNo, AsyncLoad *load, void *dest, int destSize)
{
    CDIO_File *file;
    int rounded;
    uint size;

    load->asl_state = 0;
    file = &load->asl_file;
    CDIO_LevFileOpen(dir,file,fileNo);
    /* Whole 0x800-byte CD sectors */
    rounded = file->size + 0x7ff;
    size = ((int)(rounded + (rounded >> 0x1f & 0x7ffU)) >> 0xb) * 0x800;
    /* Too big: load only what fits */
    if (destSize < (int)size) {
        DEBUG_PrintToDebugger(szErrLoadTooBig,size,destSize);
        size = destSize;
    }
    (load->asl_request).arq_owner.load = load;
    CDIO_AsyncRead(file,&load->asl_request,dest,size,ASYNC_MarkDone);
}

/* 0x437F00
   Done function of ASYNC_LoadFileToMem
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x68710 */
void ASYNC_MarkDone(uint (*ioReq)[7])
{
    ((CONTAINER_OF(ioReq, AsyncRequest, arq_ioReq)->arq_owner).load)->asl_state = 1;
}

/* 0x437F10
   1 when loaded; closes the file the first time
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x6885C */
int ASYNC_DoneLoading(AsyncLoad *load)
{
    if (load->asl_state == 0) {
        return 0;
    }
    if (load->asl_state == 1) {
        CDIO_LevFileClose(&load->asl_file);
        load->asl_state = 2;
    }
    return 1;
}
