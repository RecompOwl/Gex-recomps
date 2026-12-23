#include "gex.h"

/* 0x409170
   Opens a file for reading; asks to retry when it is missing. At most 8 files at once */
HANDLE CDIO_Open(CHAR *lpFileName)
{
    HANDLE hFile;
    int handleCounter;
    HANDLE *pCur;
    HANDLE *pNext;

    /* No free handle: stop in the debugger */
    if (nFileHandles == 8) {
        OutputDebugStringA(szErrCDIOOutOfFHandles);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return 0;
    }
    /* Missing file: message box, then try again */
    while (hFile = CreateFileA(lpFileName,0x80000000,1,NULL,3,0x8000000, NULL), hFile == (HANDLE)0xffffffff) {
        ERR_SpawnErrorBox(1,szErrGexCouldNotOpenFile);
    }
    /* Remember the handle in the first free entry */
    handleCounter = 0;
    nFileHandles++;
    if (apFileHandles[0] != NULL) {
        pCur = apFileHandles;
        do {
            pNext = pCur + 1;
            pCur++;
            handleCounter++;
        } while (*pNext != NULL);
    }
    apFileHandles[handleCounter] = hFile;
    return hFile;
}

/* 0x409200
   Closes a file from CDIO_Open */
void CDIO_FileClose(HANDLE hFile)
{
    HANDLE *pCur;
    int handleCounter;

    pCur = apFileHandles;
    handleCounter = 0;
    do {
        if (*pCur == hFile) {
            CloseHandle(hFile);
            nFileHandles--;
            apFileHandles[handleCounter] = NULL;
            return;
        }
        pCur++;
        handleCounter++;
    } while (pCur < apFileHandles + 8);
    OutputDebugStringA(szErrUnkFileHandle);
    /* Breakpoint (int 3): stops in the debugger, else the program ends */
    __debugbreak();
}

/* 0x409250
   Reads bytes; asks to retry on an error. Fewer bytes at the end of the file are not reported */
void CDIO_Read(HANDLE hFile, void *lpBuffer, uint nNumberOfBytesToRead)
{
    int bOk;
    DWORD NumberOfBytesRead;

    bOk = ReadFile(hFile,lpBuffer,nNumberOfBytesToRead,&NumberOfBytesRead,NULL);
    while (bOk == 0) {
        ERR_SpawnErrorBox(1,szErrGexCouldNotOpenFile);
        bOk = ReadFile(hFile,lpBuffer,nNumberOfBytesToRead,&NumberOfBytesRead,NULL);
    }
}

/* 0x4092A0
   Size of an open file */
uint CDIO_GetFileSize(HANDLE hFile)
{
    DWORD size;

    while (true) {
        size = GetFileSize(hFile,NULL);
        if (size != 0xffffffff) break;
        ERR_SpawnErrorBox(1,szErrGexCouldNotOpenFile);
    }
    return size;
}

/* 0x4092D0
   Moves the read position */
void CDIO_Seek(HANDLE hFile, LONG lDistanceToMove, uint dwMoveMethod)
{
    DWORD pos;

    pos = SetFilePointer(hFile,lDistanceToMove,(PLONG)0x0,dwMoveMethod);
    while (pos == 0xffffffff) {
        ERR_SpawnErrorBox(1,szErrGexCouldNotOpenFile);
        pos = SetFilePointer(hFile,lDistanceToMove,(PLONG)0x0,dwMoveMethod);
    }
}

/* 0x409320
   Closes the container file and frees its table
   [OFFICIAL_ALPHA] name verified against alpha 0x528c8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x528C8
   3DO retail (LaunchMe) address: 0x68F28 */
int CDIO_CloseDirectory(CDIO_Directory *dir)
{
    /* 1 (root) and 2 (memory) are not real handles */
    if ((HANDLE)0x2 < dir->cdd_hFile) {
        CDIO_FileClose(dir->cdd_hFile);
        RIMP_Free(dir->cdd_entries);
    }
    dir->cdd_lastPart = 0;
    dir->cdd_entries = NULL;
    dir->cdd_hFile = NULL;
    return 0;
}

/* 0x409350
   Opens container file LEV/GEXnnn.LEV and reads its table of parts; rootDir is not used
   [OFFICIAL_ALPHA] name verified against alpha 0x52948 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x52948
   3DO retail (LaunchMe) address: 0x68FA8 */
int CDIO_OpenDirectory(CDIO_Directory *rootDir, CDIO_Directory *dir, int fileNo)
{
    HANDLE hFile;
    CHAR fileName [256];
    HGLOBAL idleFile;

    /* Number 13 is the idle animation file, already in memory */
    if (fileNo == 0xd) {
        /* The file starts with the number of the last part, then the table */
        dir->cdd_lastPart = *(int *)pIdleFileData;
        idleFile = pIdleFileData;
        dir->cdd_hFile = (HANDLE)0x2;
        dir->cdd_entries = (CDIO_DirEntry *)((int)idleFile + 4);
    }
    else {
        dir->cdd_lastPart = 0;
        dir->cdd_entries = NULL;
        dir->cdd_hFile = NULL;
        wsprintfA(fileName,"LEV\\GEX%.3d.LEV",fileNo);
        hFile = CDIO_Open(fileName);
        dir->cdd_hFile = hFile;
        CDIO_ReadDirectoryTable(dir);
    }
    return 1;
}

/* 0x4093E0
   Reads the table at the start of a LEV file: number of the last part, then one 16-byte entry per part */
int CDIO_ReadDirectoryTable(CDIO_Directory *dir)
{
    CDIO_DirEntry *entries;
    SIZE_T size;

    CDIO_Read(dir->cdd_hFile,&nDirLastPart,4);
    /* One entry more than the number: part 0 is empty */
    size = (nDirLastPart + 1) * 0x10;
    dir->cdd_lastPart = nDirLastPart;
    entries = RIMP_Malloc(size);
    dir->cdd_entries = entries;
    CDIO_Read(dir->cdd_hFile,entries,size);
    return 1;
}

/* 0x409430
   IDA name kept; the IDC entry LoadLEVFile has no 3DO source
   Finds one part of a container (or a whole loose file when dir is the root) for CDIO_ReadFileToMem */
int CDIO_LevFileOpen(CDIO_Directory *dir, CDIO_File *file, int fileNo)
{
    HANDLE hFile;
    uint size;
    CHAR fileName [256];

    file->size = 0;
    file->dir = NULL;
    file->hFile = NULL;
    file->pos = 0;
    file->dir = dir;
    /* Root: a loose file */
    if (dir->cdd_hFile == (HANDLE)0x1) {
        wsprintfA(fileName,"LEV\\GEX%.3d.LEV",fileNo);
        hFile = CDIO_Open(fileName);
        file->hFile = hFile;
        size = CDIO_GetFileSize(hFile);
        file->size = size;
    }
    else {
        /* Part of an open container */
        file->size = dir->cdd_entries[fileNo].cde_size;
        file->pos = dir->cdd_entries[fileNo].cde_offset;
        file->hFile = dir->cdd_hFile;
    }
    return 1;
}

/* 0x4094C0
   Forgets the part; only a loose file is really closed */
void CDIO_LevFileClose(CDIO_File *file)
{
    if (file->dir->cdd_hFile == (HANDLE)0x1) {
        CDIO_FileClose(file->hFile);
    }
    file->size = 0;
    file->dir = NULL;
    file->hFile = NULL;
    file->pos = 0;
}

/* 0x4094F0
   Reads the next size bytes of a part */
int CDIO_ReadFileToMem(CDIO_File *file, void *fileData, uint size)
{
    uint n;
    uint *src;
    uint *pPos;

    pPos = &file->pos;
    /* Idle animation file: copy from memory */
    if (file->hFile == (HANDLE)0x2) {
        src = (uint *)(*pPos + (int)pIdleFileData);
        for (n = size >> 2; n != 0; n--) {
            *(uint *)fileData = *src;
            src++;
            fileData = (uint *)((int)fileData + 4);
        }
        for (n = size & 3; n != 0; n--) {
            *(char *)fileData = (char)*src;
            src = (uint *)((int)src + 1);
            fileData = (uint *)((int)fileData + 1);
        }
    }
    else {
        CDIO_Seek(file->hFile,*pPos,0);
        CDIO_Read(file->hFile,fileData,size);
    }
    *pPos = *pPos + size;
    return 1;
}

/* 0x409560
   Reads all of IDL/GEX000.IDL into memory and sets up the root directory */
int CDIO_LoadIdleFile(void)
{
    HANDLE hFile;
    uint size;

    pRootDirectory->cdd_lastPart = 0;
    pRootDirectory->cdd_hFile = (HANDLE)0x1;
    hFile = CDIO_Open(szIdleFilePath);
    size = CDIO_GetFileSize(hFile);
    pIdleFileData = RIMP_Malloc(size);
    CDIO_Read(hFile,pIdleFileData,size);
    return 1;
}

/* 0x4095C0
   Closes files left open and frees the idle animation file */
void CDIO_CloseFileSystem(void)
{
    HANDLE *pCur;

    if (nFileHandles != 0) {
        pCur = apFileHandles;
        DEBUG_PrintToDebugger("CDIO: have %d open Files on CloseFileSystem\n",nFileHandles);
        do {
            if (*pCur != NULL) {
                CloseHandle(*pCur);
                *pCur = NULL;
            }
            pCur++;
        } while (pCur < apFileHandles + 8);
        nFileHandles = 0;
    }
    if (pIdleFileData != (HGLOBAL)0x0) {
        RIMP_Free(pIdleFileData);
    }
    pIdleFileData = (HGLOBAL)0x0;
}

/* 0x409630
   Allocates memory and loads a whole part into it (only the font uses this) */
void *CDIO_LoadLevToMem(CDIO_Directory *dir, int fileNo)
{
    void *fileData;
    CDIO_File file;

    CDIO_LevFileOpen(dir,&file,fileNo);
    fileData = RIMP_Malloc(file.size);
    CDIO_ReadFileToMem(&file,fileData,file.size);
    CDIO_LevFileClose(&file);
    return fileData;
}

/* 0x409680
   Asynchronous on 3DO; on PC it reads at once and then calls doneFunc */
int CDIO_AsyncRead(CDIO_File *file, AsyncRequest *request, void *fileData, uint size, void *doneFunc)
{
    request->arq_error = 0;
    CDIO_ReadFileToMem(file,fileData,size);
    if (doneFunc != NULL) {
        ((void (*)(void *))doneFunc)(request->arq_ioReq);
    }
    return 1;
}
