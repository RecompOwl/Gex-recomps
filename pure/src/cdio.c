#include "gex.h"

/* 0x409170
   Opens a file for reading; asks to retry when it is missing. NULL when too many files are open */
HANDLE CDIO_Open(CHAR *lpFileName)
{
    HANDLE hFile;
    int slot;

    /* No free handle: stop in the debugger */
    if (nFileHandles == _countof(apFileHandles)) {
        OutputDebugStringA(szErrCDIOOutOfFHandles);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return NULL;
    }
    /* Missing file: message box, then try again */
    while ((hFile = CreateFileA(lpFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                FILE_FLAG_SEQUENTIAL_SCAN, NULL)) == INVALID_HANDLE_VALUE) {
        ERR_SpawnErrorBox(ERB_RETRY, szErrGexCouldNotOpenFile);
    }
    /* Remember the handle in the first free entry */
    nFileHandles++;
    slot = 0;
    while (apFileHandles[slot] != NULL) {
        slot++;
    }
    apFileHandles[slot] = hFile;
    return hFile;
}

/* 0x409200
   Closes a file from CDIO_Open */
void CDIO_FileClose(HANDLE hFile)
{
    int slot;

    for (slot = 0; slot < (int)_countof(apFileHandles); slot++) {
        if (apFileHandles[slot] == hFile) {
            CloseHandle(hFile);
            nFileHandles--;
            apFileHandles[slot] = NULL;
            return;
        }
    }
    OutputDebugStringA(szErrUnkFileHandle);
    /* Breakpoint (int 3): stops in the debugger, else the program ends */
    __debugbreak();
}

/* 0x409250
   Reads bytes; asks to retry on an error. Fewer bytes at the end of the file are not reported */
void CDIO_Read(HANDLE hFile, void *lpBuffer, uint nNumberOfBytesToRead)
{
    DWORD NumberOfBytesRead;

    while (ReadFile(hFile, lpBuffer, nNumberOfBytesToRead, &NumberOfBytesRead, NULL) == 0) {
        ERR_SpawnErrorBox(ERB_RETRY, szErrGexCouldNotOpenFile);
    }
}

/* 0x4092A0
   Size of an open file */
uint CDIO_GetFileSize(HANDLE hFile)
{
    DWORD size;

    while ((size = GetFileSize(hFile, NULL)) == INVALID_FILE_SIZE) {
        ERR_SpawnErrorBox(ERB_RETRY, szErrGexCouldNotOpenFile);
    }
    return size;
}

/* 0x4092D0
   Moves the read position */
void CDIO_Seek(HANDLE hFile, LONG lDistanceToMove, uint dwMoveMethod)
{
    while (SetFilePointer(hFile, lDistanceToMove, NULL, dwMoveMethod) == INVALID_SET_FILE_POINTER) {
        ERR_SpawnErrorBox(ERB_RETRY, szErrGexCouldNotOpenFile);
    }
}

/* 0x409320
   Closes the container file and frees its table
   [OFFICIAL_ALPHA] name verified against alpha 0x528c8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x528C8
   3DO retail (LaunchMe) address: 0x68F28 */
int CDIO_CloseDirectory(CDIO_Directory *dir)
{
    if (dir->cdd_hFile > CDIO_IN_MEMORY) {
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
    char fileName[256];

    if (fileNo == GFILE_IDLE) {
        /* Already in memory: number of the last part, then the table */
        dir->cdd_lastPart = *(int *)pIdleFileData;
        dir->cdd_hFile = CDIO_IN_MEMORY;
        dir->cdd_entries = (CDIO_DirEntry *)((int *)pIdleFileData + 1);
    }
    else {
        dir->cdd_lastPart = 0;
        dir->cdd_entries = NULL;
        dir->cdd_hFile = NULL;
        wsprintfA(fileName, "LEV\\GEX%.3d.LEV", fileNo);
        dir->cdd_hFile = CDIO_Open(fileName);
        CDIO_ReadDirectoryTable(dir);
    }
    return 1;
}

/* 0x4093E0
   Reads the table at the start of a LEV file: number of the last part, then one 16-byte entry per part */
int CDIO_ReadDirectoryTable(CDIO_Directory *dir)
{
    uint size;

    CDIO_Read(dir->cdd_hFile, &nDirLastPart, 4);
    /* One entry more than the number: part 0 is empty */
    size = (nDirLastPart + 1) * sizeof(CDIO_DirEntry);
    dir->cdd_lastPart = nDirLastPart;
    dir->cdd_entries = RIMP_Malloc(size);
    CDIO_Read(dir->cdd_hFile, dir->cdd_entries, size);
    return 1;
}

/* 0x409430
   Finds one part of a container (or a whole loose file when dir is the root) for CDIO_ReadFileToMem */
int CDIO_LevFileOpen(CDIO_Directory *dir, CDIO_File *file, int fileNo)
{
    char fileName[256];

    file->dir = dir;
    file->size = 0;
    file->hFile = NULL;
    file->pos = 0;
    if (dir->cdd_hFile == CDIO_ROOT) {
        /* Root: a loose file */
        wsprintfA(fileName, "LEV\\GEX%.3d.LEV", fileNo);
        file->hFile = CDIO_Open(fileName);
        file->size = CDIO_GetFileSize(file->hFile);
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
    if (file->dir->cdd_hFile == CDIO_ROOT) {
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
    if (file->hFile == CDIO_IN_MEMORY) {
        /* Idle animation file: copy from memory */
        memcpy(fileData, (byte *)pIdleFileData + file->pos, size);
    }
    else {
        CDIO_Seek(file->hFile, file->pos, FILE_BEGIN);
        CDIO_Read(file->hFile, fileData, size);
    }
    file->pos += size;
    return 1;
}

/* 0x409560
   Reads all of IDL/GEX000.IDL into memory and sets up the root directory */
int CDIO_LoadIdleFile(void)
{
    HANDLE hFile;
    uint size;

    pRootDirectory->cdd_lastPart = 0;
    pRootDirectory->cdd_hFile = CDIO_ROOT;
    hFile = CDIO_Open(szIdleFilePath);
    size = CDIO_GetFileSize(hFile);
    pIdleFileData = RIMP_Malloc(size);
    CDIO_Read(hFile, pIdleFileData, size);
    return 1;
}

/* 0x4095C0
   Closes files left open and frees the idle animation file */
void CDIO_CloseFileSystem(void)
{
    int i;

    if (nFileHandles != 0) {
        DEBUG_PrintToDebugger("CDIO: have %d open Files on CloseFileSystem\n", nFileHandles);
        for (i = 0; i < (int)_countof(apFileHandles); i++) {
            if (apFileHandles[i] != NULL) {
                CloseHandle(apFileHandles[i]);
                apFileHandles[i] = NULL;
            }
        }
        nFileHandles = 0;
    }
    if (pIdleFileData != NULL) {
        RIMP_Free(pIdleFileData);
    }
    pIdleFileData = NULL;
}

/* 0x409630
   Allocates memory and loads a whole part into it (only the font uses this) */
void *CDIO_LoadLevToMem(CDIO_Directory *dir, int fileNo)
{
    void *fileData;
    CDIO_File file;

    CDIO_LevFileOpen(dir, &file, fileNo);
    fileData = RIMP_Malloc(file.size);
    CDIO_ReadFileToMem(&file, fileData, file.size);
    CDIO_LevFileClose(&file);
    return fileData;
}

/* 0x409680
   Asynchronous on 3DO; on PC it reads at once and then calls doneFunc */
int CDIO_AsyncRead(CDIO_File *file, AsyncRequest *request, void *fileData, uint size, void *doneFunc)
{
    request->arq_error = 0;
    CDIO_ReadFileToMem(file, fileData, size);
    if (doneFunc != NULL) {
        ((void (*)(void *))doneFunc)(request->arq_ioReq);
    }
    return 1;
}
