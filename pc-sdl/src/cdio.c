#include "gex.h"

/* Entry of the table at the start of a LEV or IDL file: number, size, position, 0 */
#define DIR_ENTRY_SIZE 16
#define DIR_ENTRY(partNo) (4 + (partNo) * DIR_ENTRY_SIZE)

/* Loads a LEV or IDL file. All of it: the largest has about 1 MB */
static void CDIO_LoadDirectory(CDIO_Directory *dir, const char *fileName)
{
    dir->cdd_data = SYS_LoadFile(fileName, &dir->cdd_size);
    if (dir->cdd_data == NULL) {
        ERR_Fatal("Gex could not open the file %s", fileName);
    }
    dir->cdd_lastPart = dir->cdd_size < 4 ? 0 : (int)UTL_ReadU32(dir->cdd_data);
    if (dir->cdd_lastPart < 1 || (uint)dir->cdd_lastPart > dir->cdd_size / DIR_ENTRY_SIZE) {
        /* Without a table: a file with only one part */
        dir->cdd_lastPart = 0;
    }
}

/* 0x409320
   Closes a container file
   [OFFICIAL_ALPHA] name verified against alpha 0x528c8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x528C8
   3DO retail (LaunchMe) address: 0x68F28 */
void CDIO_CloseDirectory(CDIO_Directory *dir)
{
    LOOK_GiveUp();
    free(dir->cdd_data);
    dir->cdd_data = NULL;
    dir->cdd_size = 0;
    dir->cdd_lastPart = 0;
}

/* 0x409350
   Opens container file LEV/GEXnnn.LEV, or the idle animations
   [OFFICIAL_ALPHA] name verified against alpha 0x52948 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x52948
   3DO retail (LaunchMe) address: 0x68FA8 */
void CDIO_OpenDirectory(CDIO_Directory *dir, int fileNo)
{
    char fileName[32];

    CDIO_CloseDirectory(dir);
    if (fileNo == GFILE_IDLE) {
        CDIO_LoadDirectory(dir, "IDL/GEX000.IDL");
        return;
    }
    snprintf(fileName, sizeof(fileName), "LEV/GEX%.3d.LEV", fileNo);
    CDIO_LoadDirectory(dir, fileName);
}

/* Part of an open file, NULL = it has no such part. The data belongs to the directory */
byte *CDIO_GetPart(CDIO_Directory *dir, int partNo, uint *pSize)
{
    byte *entry;
    uint size;
    uint pos;

    *pSize = 0;
    if (dir->cdd_data != NULL && dir->cdd_lastPart == 0) {
        *pSize = partNo == 0 ? dir->cdd_size : 0;
        return partNo == 0 ? dir->cdd_data : NULL;
    }
    if (dir->cdd_data == NULL || partNo < 0 || partNo > dir->cdd_lastPart ||
        (uint)DIR_ENTRY(partNo + 1) > dir->cdd_size) {
        return NULL;
    }
    entry = dir->cdd_data + DIR_ENTRY(partNo);
    size = UTL_ReadU32(entry + 4);
    pos = UTL_ReadU32(entry + 8);
    if (pos > dir->cdd_size || size > dir->cdd_size - pos) {
        return NULL;
    }
    *pSize = size;
    return dir->cdd_data + pos;
}
