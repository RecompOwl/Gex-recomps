#include "gex.h"

/* 0x40B390
   Block pointer to address: bits 20-30 block number, bits 1-19 offset in the block, bit 0 set = not resolved
   yet */
void *BLOC_ResolvePtr(void **blockList, uint blockPtr)
{
    return (void *)(*(int *)(((blockPtr & 0x7ff00000) >> 0x12) + (int)blockList) + (blockPtr & 0xffffe));
}

/* 0x40B3B0
   A block was read: enters it in the block list; after the last one *bld_pData is set
   [OFFICIAL_ALPHA] name verified against alpha 0x68ac (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x068AC
   3DO retail (LaunchMe) address: 0x07BCC */
void BLOC_Loaded(uint (*ioReq)[7])
{
    int nLoaded;
    BlockRead *read;
    void *block;
    BlockLoad *load;

    read = (CONTAINER_OF(ioReq, AsyncRequest, arq_ioReq)->arq_owner).read;
    block = read->brd_block;
    load = read->brd_load;
    /* The first block starts with room for the block list (0xFFFFFFFF in the file) */
    if (read->brd_index == 0) {
        *load->bld_pBlockList = block;
    }
    (*load->bld_pBlockList)[read->brd_index] = block;
    nLoaded = load->bld_nLoaded + 1;
    load->bld_nLoaded = nLoaded;
    /* All read: the data starts behind the list and its ending 0 */
    if (nLoaded == load->bld_nBlocks) {
        *load->bld_pData = *load->bld_pBlockList + load->bld_nBlocks + 1;
    }
    read->brd_bBusy = 0;
    /* Drop finished reads from the ring */
    while ((iBlockReadHead != iBlockReadTail && (aBlockReads[iBlockReadHead].brd_bBusy == 0))) {
        iBlockReadHead++;
        if (iBlockReadHead == 9) {
            iBlockReadHead = 0;
        }
        nBlockReads--;
    }
}

/* 0x40B460
   Reads queued parts into free 0x2000-byte blocks. On PC a part is complete when this returns
   [OFFICIAL_ALPHA] name verified against alpha 0x69f4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x069F4
   3DO retail (LaunchMe) address: 0x07D14 */
int BLOC_BlockLoader(void)
{
    uint nBlocks;
    int nLeft;
    int nRoom;
    void *block;
    int iLoad;
    int iRead;
    BlockLoad *load;
    BlockRead *read;

    /* Close the files of finished loads */
    if (iBlockLoadCur != iBlockLoadClose) {
        do {
            if (aBlockLoads[iBlockLoadClose].bld_nLoaded != aBlockLoads[iBlockLoadClose].bld_nBlocks)
            break;
            CDIO_LevFileClose(&aBlockLoads[iBlockLoadClose].bld_file);
            iBlockLoadClose++;
            if (iBlockLoadClose == 10) {
                iBlockLoadClose = 0;
            }
            nBlockLoads--;
        } while (iBlockLoadCur != iBlockLoadClose);
    }
    /* At most 8 reads at a time (3DO); a started part is read completely anyway */
    nRoom = 8 - nBlockReads;
    iLoad = iBlockLoadCur;
    if (nFreeBlocks <= nRoom) {
        nRoom = nFreeBlocks;
    }
joined_r0x0040b4fa:
    while (true) {
        if (nRoom == 0) {
            iBlockLoadCur = iLoad;
            return 0;
        }
        if (iLoad != iBlockLoadTail) break;
        nRoom = 0;
    }
    /* New load: open the part and count its blocks */
    iBlockLoadCur = iLoad;
    if (aBlockLoads[iLoad].bld_bOpened == 0) {
        aBlockLoads[iLoad].bld_bOpened = 1;
        CDIO_LevFileOpen(aBlockLoads[iLoad].bld_dir,&aBlockLoads[iLoad].bld_file, aBlockLoads[iLoad].bld_fileNo);
        nBlocks = aBlockLoads[iLoad].bld_file.size + 0x1fff >> 0xd;
        aBlockLoads[iLoad].bld_nToRead = nBlocks;
        aBlockLoads[iLoad].bld_nBlocks = nBlocks;
        aBlockLoads[iLoad].bld_nLoaded = 0;
        /* Not enough free blocks: the game ends with exit code 10 */
        if (nFreeBlocks < aBlockLoads[iLoad].bld_nBlocks) {
            DEBUG_PrintToDebugger ("Error: Out Of Memory!!!: Blocks Free %ld, Needed %ld\n",nFreeBlocks, aBlockLoads[iLoad].bld_nBlocks);
            /* WARNING: Subroutine does not return */
            exit(10);
        }
    }
    nLeft = aBlockLoads[iLoad].bld_nToRead;
    if (nLeft != 0) goto code_r0x0040b58e;
    goto LAB_0040b68e;
code_r0x0040b58e:
    nRoom -= nLeft;
    do {
        /* Take a free block and read 0x2000 bytes into it */
        block = apFreeBlocks[iFreeBlockHead];
        DEBUG_Printf("load block %d to $%08lx\n",iBlockReadTail,block);
        iRead = iBlockReadTail;
        read = aBlockReads + iBlockReadTail;
        aBlockReads[iBlockReadTail].brd_request.arq_owner.read = read;
        aBlockReads[iRead].brd_block = block;
        aBlockReads[iRead].brd_index = aBlockLoads[iLoad].bld_nBlocks - aBlockLoads[iLoad].bld_nToRead;
        aBlockReads[iRead].brd_bBusy = 1;
        read->brd_load = aBlockLoads + iLoad;
        DEBUG_Printf("(%08lx) BlockLoad #%ld\n",block,iFreeBlockHead);
        aBlockLoads[iLoad].bld_nToRead = aBlockLoads[iLoad].bld_nToRead + -1;
        iBlockReadTail++;
        if (iBlockReadTail == 9) {
            iBlockReadTail = 0;
        }
        nBlockReads++;
        iFreeBlockHead++;
        if (((int)(nBlockMemSize + (nBlockMemSize >> 0x1f & 0x1fffU)) >> 0xd) - iFreeBlockHead == -1) {
            iFreeBlockHead = 0;
        }
        nFreeBlocks--;
        /* Read now, then call BLOC_Loaded directly */
        CDIO_AsyncRead(&aBlockLoads[iLoad].bld_file,&aBlockReads[iRead].brd_request,block,0x2000, NULL);
        BLOC_Loaded((void *)aBlockReads[iRead].brd_request.arq_ioReq);
        nLeft--;
    } while (nLeft != 0);
    load = aBlockLoads + iLoad;
    iLoad = iBlockLoadCur;
    if (load->bld_nToRead == 0) {
LAB_0040b68e:
        iLoad = iBlockLoadCur + 1;
        if (iBlockLoadCur + 1 == 10) {
            iBlockLoadCur = 0;
            iLoad = iBlockLoadCur;
        }
    }
    goto joined_r0x0040b4fa;
}

/* 0x40B6D0
   Cuts mem into nBlocks blocks and lists them; returns the end of the list
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x080E4 */
void **BLOC_AddBlocks(void **list, void *mem, int nBlocks)
{
    if (nBlocks < 1) {
        return list;
    }
    do {
        *list = mem;
        list++;
        mem = (void *)((int)mem + 0x2000);
        nBlocks--;
    } while (nBlocks != 0);
    return list;
}

/* 0x40B6F0
   Allocates the block memory: 138 blocks of 0x2000 bytes for all level data
   [OFFICIAL_ALPHA] name verified against alpha 0x6d90 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x06D90
   3DO retail (LaunchMe) address: 0x08138 */
void BLOC_OpenBlockSupport(void)
{
    void **list;

    iBlockLoadTail = 0;
    iBlockLoadClose = 0;
    iBlockLoadCur = 0;
    nBlockLoads = 0;
    iBlockReadTail = 0;
    iBlockReadHead = 0;
    nBlockReads = 0;
    /* Rounded down to blocks of 0x2000 bytes */
    iFreeBlockHead = 0;
    iFreeBlockTail = (int)(nBlockMemSize + (nBlockMemSize >> 0x1f & 0x1fffU)) >> 0xd;
    /* Ring of free blocks, one entry more than blocks */
    nFreeBlocks = iFreeBlockTail;
    apFreeBlocks = RIMP_Malloc(iFreeBlockTail * 4 + 4);
    /* Two pieces: 67 and 71 blocks */
    pBlockMemA = RIMP_Malloc(((int)(nBlockMemSizeA + (nBlockMemSizeA >> 0x1f & 0x1fffU)) >> 0xd) << 0xd);
    pBlockMemB = RIMP_Malloc((((int)(nBlockMemSize + (nBlockMemSize >> 0x1f & 0x1fffU)) >> 0xd) - ((int)(nBlockMemSizeA + (nBlockMemSizeA >> 0x1f & 0x1fffU)) >> 0xd)) * 0x2000);
    list = BLOC_AddBlocks(apFreeBlocks,pBlockMemA, (int)(nBlockMemSizeA + (nBlockMemSizeA >> 0x1f & 0x1fffU)) >> 0xd);
    BLOC_AddBlocks(list,pBlockMemB, ((int)(nBlockMemSize + (nBlockMemSize >> 0x1f & 0x1fffU)) >> 0xd) - ((int)(nBlockMemSizeA + (nBlockMemSizeA >> 0x1f & 0x1fffU)) >> 0xd));
    if (bBlockSupportOpened == 0) {
        bBlockSupportOpened = 1;
    }
}

/* 0x40B830
   Frees the block memory
   [OFFICIAL_ALPHA] name verified against alpha 0x6f74 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x06F74
   3DO retail (LaunchMe) address: 0x083F4 */
void BLOC_CloseBlockSupport(void)
{
    RIMP_Free(pBlockMemB);
    RIMP_Free(pBlockMemA);
    RIMP_Free(apFreeBlocks);
}

/* 0x40B860
   Gives the blocks of a part back; the list ends with 0
   [OFFICIAL_ALPHA] name verified against alpha 0x6fec (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x06FEC
   3DO retail (LaunchMe) address: 0x0846C */
void BLOC_FreeBlocks(void **blockList)
{
    void *block;

    if (blockList != NULL) {
        block = *blockList;
        while (block != NULL) {
            block = *blockList;
            blockList++;
            apFreeBlocks[iFreeBlockTail] = block;
            iFreeBlockTail++;
            if (((int)(nBlockMemSize + (nBlockMemSize >> 0x1f & 0x1fffU)) >> 0xd) - iFreeBlockTail == -1)
            {
                iFreeBlockTail = 0;
            }
            /* The list lies in the first block itself, so it must not be reused before the end */
            nFreeBlocks++;
            block = *blockList;
        }
    }
}

/* 0x40B8C0
   Queues part fileNo and loads it. *pBlockList gets its blocks, *pData the address of its first dword
   [OFFICIAL_ALPHA] name verified against alpha 0x7084 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07084
   3DO retail (LaunchMe) address: 0x08524 */
int BLOC_LoadBlocks(CDIO_Directory *dir, int fileNo, void ***pBlockList, void **pData)
{
    int i;

    *pData = NULL;
    i = iBlockLoadTail;
    aBlockLoads[iBlockLoadTail].bld_pBlockList = pBlockList;
    aBlockLoads[i].bld_pData = pData;
    aBlockLoads[i].bld_fileNo = fileNo;
    aBlockLoads[i].bld_dir = dir;
    aBlockLoads[i].bld_bOpened = 0;
    aBlockLoads[i].bld_unused = 0;
    iBlockLoadTail++;
    if (iBlockLoadTail == 10) {
        iBlockLoadTail = 0;
    }
    nBlockLoads++;
    i = BLOC_BlockLoader();
    return i;
}

/* 0x40B940
   Empty on PC: the blocks are already loaded
   [OFFICIAL_ALPHA] name verified against alpha 0x7170 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07170
   3DO retail (LaunchMe) address: 0x08610 */
void BLOC_WaitForBlocksToLoad(void)
{
}
