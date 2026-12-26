#include "gex.h"

/* 0x40B390
   Block pointer to address */
void *BLOC_ResolvePtr(void *PTR32 *blockList, uint blockPtr)
{
    return (byte *)blockList[BLOCK_PTR_NUMBER(blockPtr)] + BLOCK_PTR_OFFSET(blockPtr);
}

/* 0x40B3B0
   A block was read: enters it in the block list; after the last one *bld_pData is set
   [OFFICIAL_ALPHA] name verified against alpha 0x68ac (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x068AC
   3DO retail (LaunchMe) address: 0x07BCC */
void BLOC_Loaded(uint (*ioReq)[7])
{
    BlockRead *read;
    void *block;
    BlockLoad *load;

    read = CONTAINER_OF(ioReq, AsyncRequest, arq_ioReq)->arq_owner.read;
    block = read->brd_block;
    load = read->brd_load;
    /* The first block starts with room for the block list (0xFFFFFFFF in the file) */
    if (read->brd_index == 0) {
        *load->bld_pBlockList = block;
    }
    (*load->bld_pBlockList)[read->brd_index] = block;
    load->bld_nLoaded++;
    /* All read: the data starts behind the list and its ending 0 */
    if (load->bld_nLoaded == load->bld_nBlocks) {
        *load->bld_pData = *load->bld_pBlockList + load->bld_nBlocks + 1;
    }
    read->brd_bBusy = 0;
    /* Drop finished reads from the ring */
    while (iBlockReadHead != iBlockReadTail && aBlockReads[iBlockReadHead].brd_bBusy == 0) {
        iBlockReadHead++;
        if (iBlockReadHead == _countof(aBlockReads)) {
            iBlockReadHead = 0;
        }
        nBlockReads--;
    }
}

/* 0x40B460
   Reads queued parts into free blocks. On PC a part is complete when this returns
   [OFFICIAL_ALPHA] name verified against alpha 0x69f4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x069F4
   3DO retail (LaunchMe) address: 0x07D14 */
int BLOC_BlockLoader(void)
{
    BlockLoad *load;
    BlockRead *read;
    void *block;
    int nRoom;
    int n;

    /* Close the files of finished loads */
    while (iBlockLoadClose != iBlockLoadCur &&
           aBlockLoads[iBlockLoadClose].bld_nLoaded == aBlockLoads[iBlockLoadClose].bld_nBlocks) {
        CDIO_LevFileClose(&aBlockLoads[iBlockLoadClose].bld_file);
        iBlockLoadClose++;
        if (iBlockLoadClose == _countof(aBlockLoads)) {
            iBlockLoadClose = 0;
        }
        nBlockLoads--;
    }
    /* Limited reads at a time (3DO); a started part is read completely anyway */
    nRoom = min((int)_countof(aBlockReads) - 1 - nBlockReads, nFreeBlocks);
    while (nRoom != 0 && iBlockLoadCur != iBlockLoadTail) {
        load = &aBlockLoads[iBlockLoadCur];
        if (load->bld_bOpened == 0) {
            /* New load: open the part and count its blocks */
            load->bld_bOpened = 1;
            CDIO_LevFileOpen(load->bld_dir, &load->bld_file, load->bld_fileNo);
            load->bld_nBlocks = (load->bld_file.size + BLOCK_SIZE - 1) / BLOCK_SIZE;
            load->bld_nToRead = load->bld_nBlocks;
            load->bld_nLoaded = 0;
            /* Not enough free blocks: the game ends */
            if (nFreeBlocks < load->bld_nBlocks) {
                DEBUG_PrintToDebugger("Error: Out Of Memory!!!: Blocks Free %ld, Needed %ld\n", nFreeBlocks,
                                      load->bld_nBlocks);
                exit(EXIT_LOAD_ERROR);
            }
        }
        nRoom -= load->bld_nToRead;
        for (n = load->bld_nToRead; n != 0; n--) {
            /* Take a free block and read into it */
            block = apFreeBlocks[iFreeBlockHead];
            DEBUG_Printf("load block %d to $%08lx\n", iBlockReadTail, block);
            read = &aBlockReads[iBlockReadTail];
            read->brd_request.arq_owner.read = read;
            read->brd_block = block;
            read->brd_index = load->bld_nBlocks - load->bld_nToRead;
            read->brd_bBusy = 1;
            read->brd_load = load;
            DEBUG_Printf("(%08lx) BlockLoad #%ld\n", block, iFreeBlockHead);
            load->bld_nToRead--;
            iBlockReadTail++;
            if (iBlockReadTail == _countof(aBlockReads)) {
                iBlockReadTail = 0;
            }
            nBlockReads++;
            iFreeBlockHead++;
            if (iFreeBlockHead == NUM_BLOCKS + 1) {
                iFreeBlockHead = 0;
            }
            nFreeBlocks--;
            /* Read now, then call BLOC_Loaded directly */
            CDIO_AsyncRead(&load->bld_file, &read->brd_request, block, BLOCK_SIZE, NULL);
            BLOC_Loaded((void *)read->brd_request.arq_ioReq);
        }
        if (load->bld_nToRead == 0) {
            iBlockLoadCur++;
            if (iBlockLoadCur == _countof(aBlockLoads)) {
                iBlockLoadCur = 0;
            }
        }
    }
    return 0;
}

/* 0x40B6D0
   Cuts mem into nBlocks blocks and lists them; returns the end of the list
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x080E4 */
void **BLOC_AddBlocks(void **list, void *mem, int nBlocks)
{
    int i;

    for (i = 0; i < nBlocks; i++) {
        list[i] = (byte *)mem + i * BLOCK_SIZE;
    }
    return nBlocks > 0 ? list + nBlocks : list;
}

/* 0x40B6F0
   Allocates the memory for all level data: 138 blocks
   [OFFICIAL_ALPHA] name verified against alpha 0x6d90 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x06D90
   3DO retail (LaunchMe) address: 0x08138 */
void BLOC_OpenBlockSupport(void)
{
    void **list;
    int nBlocksA;

    iBlockLoadTail = 0;
    iBlockLoadClose = 0;
    iBlockLoadCur = 0;
    nBlockLoads = 0;
    iBlockReadTail = 0;
    iBlockReadHead = 0;
    nBlockReads = 0;
    /* Ring of free blocks, one entry more than blocks */
    iFreeBlockHead = 0;
    iFreeBlockTail = NUM_BLOCKS;
    nFreeBlocks = NUM_BLOCKS;
    apFreeBlocks = RIMP_Malloc((NUM_BLOCKS + 1) * sizeof(void *));
    /* Two pieces: 67 and 71 blocks */
    nBlocksA = nBlockMemSizeA / BLOCK_SIZE;
    pBlockMemA = RIMP_Malloc(nBlocksA * BLOCK_SIZE);
    pBlockMemB = RIMP_Malloc((NUM_BLOCKS - nBlocksA) * BLOCK_SIZE);
    list = BLOC_AddBlocks(apFreeBlocks, pBlockMemA, nBlocksA);
    BLOC_AddBlocks(list, pBlockMemB, NUM_BLOCKS - nBlocksA);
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
void BLOC_FreeBlocks(void *PTR32 *blockList)
{
    if (blockList == NULL) {
        return;
    }
    /* The list lies in the first block itself, so it must not be reused before the end */
    for (; *blockList != NULL; blockList++) {
        apFreeBlocks[iFreeBlockTail] = *blockList;
        iFreeBlockTail++;
        if (iFreeBlockTail == NUM_BLOCKS + 1) {
            iFreeBlockTail = 0;
        }
        nFreeBlocks++;
    }
}

/* 0x40B8C0
   Queues part fileNo and loads it. *pBlockList gets its blocks, *pData the address of its first dword
   [OFFICIAL_ALPHA] name verified against alpha 0x7084 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07084
   3DO retail (LaunchMe) address: 0x08524 */
int BLOC_LoadBlocks(CDIO_Directory *dir, int fileNo, void *PTR32 **pBlockList, void **pData)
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
    if (iBlockLoadTail == _countof(aBlockLoads)) {
        iBlockLoadTail = 0;
    }
    nBlockLoads++;
    return BLOC_BlockLoader();
}

/* 0x40B940
   Empty on PC: the blocks are already loaded
   [OFFICIAL_ALPHA] name verified against alpha 0x7170 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x07170
   3DO retail (LaunchMe) address: 0x08610 */
void BLOC_WaitForBlocksToLoad(void)
{
}
