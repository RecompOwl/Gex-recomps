/* The file GXdata/bigfile: all data of the game except the videos. It is a directory, and the entries for the levels and
   the voices are directories again */
#include "gex.h"

/* A directory: number of entries, one entry that is not used, the entries, the names */
#define ENTRY_WORDS 3 /* hash of the name, size, position from the start of the directory */
#define ENTRY_SIZE (ENTRY_WORDS * 4)
#define ENTRY_IS_LOOSE_FILE 0x80000000u /* in its size: the file was not packed. Left over from the development */
#define MAX_ENTRIES 1000

static GameFile oBigFile;

/* 0x68D14
   Reads the table of a directory
   [OFFICIAL_STRING] function prints its own name in the 3DO build */
static void CDIO_ReadFileTables(CDIO_Directory *dir, uint pos)
{
    byte buffer[ENTRY_SIZE];
    uint nEntries;
    uint i;

    if (!SYS_ReadFile(&oBigFile, pos, buffer, 4) || (nEntries = UTL_ReadU32(buffer)) > MAX_ENTRIES) {
        ERR_Fatal("The file bigfile is damaged (position %x)", pos);
    }
    dir->cdd_nEntries = (int)nEntries;
    dir->cdd_entries = calloc(nEntries + 1, sizeof(CdEntry));
    if (dir->cdd_entries == NULL) {
        ERR_Fatal("Out of memory");
    }
    for (i = 1; i <= nEntries; i++) {
        if (!SYS_ReadFile(&oBigFile, pos + 4 + i * ENTRY_SIZE, buffer, ENTRY_SIZE)) {
            ERR_Fatal("The file bigfile is damaged (position %x)", pos);
        }
        dir->cdd_entries[i].size = UTL_ReadU32(buffer + 4);
        dir->cdd_entries[i].offset = pos + UTL_ReadU32(buffer + 8);
        if ((dir->cdd_entries[i].size & ENTRY_IS_LOOSE_FILE) != 0) {
            dir->cdd_entries[i].size = 0;
        }
    }
}

/* 0x68E9C
   Opens the bigfile */
void CDIO_OpenFileSystem(void)
{
    if (!SYS_OpenFile(&oBigFile, "GXdata/bigfile")) {
        ERR_Fatal("The file GXdata/bigfile is missing");
    }
    CDIO_ReadFileTables(pRootDirectory, 0);
}

/* 0x68F28
   Closes a directory
   [OFFICIAL_STRING] function prints its own name in the 3DO build */
void CDIO_CloseDirectory(CDIO_Directory *dir)
{
    free(dir->cdd_entries);
    memset(dir, 0, sizeof(*dir));
}

/* 0x68FA8
   Opens entry fileNo of another directory as a directory
   [OFFICIAL_STRING] function prints its own name in the 3DO build */
void CDIO_OpenDirectory(CDIO_Directory *root, CDIO_Directory *dir, int fileNo)
{
    CDIO_CloseDirectory(dir);
    if (CDIO_GetPartSize(root, fileNo) == 0) {
        ERR_Fatal("The bigfile has no directory %d", fileNo);
    }
    CDIO_ReadFileTables(dir, root->cdd_entries[fileNo].offset);
}

/* Size of a file, 0 = the directory does not have it */
uint CDIO_GetPartSize(CDIO_Directory *dir, int partNo)
{
    return partNo < 1 || partNo > dir->cdd_nEntries ? 0 : dir->cdd_entries[partNo].size;
}

/* Reads a piece of a file */
bool CDIO_ReadPart(CDIO_Directory *dir, int partNo, uint pos, byte *buffer, uint size)
{
    uint partSize;

    partSize = CDIO_GetPartSize(dir, partNo);
    return pos <= partSize && size <= partSize - pos &&
           SYS_ReadFile(&oBigFile, dir->cdd_entries[partNo].offset + pos, buffer, size);
}

/* 0x69860
   Loads a whole file. NULL = the directory does not have it. Free it with RIMP_Free */
byte *CDIO_LoadPart(CDIO_Directory *dir, int partNo, uint *pSize)
{
    byte *data;

    *pSize = CDIO_GetPartSize(dir, partNo);
    if (*pSize == 0) {
        return NULL;
    }
    data = RIMP_Malloc(*pSize);
    if (!CDIO_ReadPart(dir, partNo, 0, data, *pSize)) {
        ERR_Fatal("File %d of the bigfile cannot be read", partNo);
    }
    return data;
}
