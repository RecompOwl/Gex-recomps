/* The files of the game: on an image of the 3DO disc, or in a folder with the unpacked disc */
#include "gex.h"

#include <SDL_stdinc.h>
#ifdef _WIN32
#include <wchar.h>
#endif
#ifdef GEX_WEB_PAGE
#include <emscripten.h>
#endif

#define MAX_PATH_LENGTH 2048

/* File system of the 3DO (Opera): all numbers are big endian, places are counted in blocks */
#define DISC_BLOCK_SIZE 2048
#define DISC_SYNC_BYTE 0x5a
#define DISC_LABEL_SIZE 132
#define LABEL_SYNC 1 /* 5 sync bytes */
#define LABEL_ROOT_BLOCK 100
#define FOLDER_NEXT_BLOCK 0
#define FOLDER_END 12
#define FOLDER_FIRST_ENTRY 16
#define FOLDER_IS_LAST 0xffffffffu
#define ENTRY_KIND 0
#define ENTRY_SIZE 16
#define ENTRY_NAME 32
#define ENTRY_NAME_LENGTH 32
#define ENTRY_LAST_COPY 64
#define ENTRY_FIRST_BLOCK 68
#define ENTRY_KIND_MASK 0xff
#define ENTRY_KIND_FOLDER 7

/* An image can also have the raw sectors of the disc: 12 bytes sync, 4 bytes header, the data, error correction */
#define RAW_SECTOR_SIZE 2352
#define RAW_HEADER_SIZE 16

static char szGamePath[MAX_PATH_LENGTH];
static FILE *pDiscImage; /* NULL = the game is in a folder */
static bool bRawSectors;

#ifdef GEX_WEB_PAGE
/* The image on the page is too large to load it as a whole */
EM_ASYNC_JS(uint, WEB_ReadImage, (uint pos, void *buffer, uint size), {
    const data = await Module.discImage.slice(pos, pos + size).arrayBuffer();
    HEAPU8.set(new Uint8Array(data), buffer);
    return data.byteLength;
});
#endif

/* fopen for names in UTF-8, on Windows too */
FILE *SYS_OpenPath(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t *widePath;
    wchar_t *wideMode;
    FILE *file;

    widePath = (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", path, strlen(path) + 1);
    wideMode = (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", mode, strlen(mode) + 1);
    file = widePath != NULL && wideMode != NULL ? _wfopen(widePath, wideMode) : NULL;
    SDL_free(widePath);
    SDL_free(wideMode);
    return file;
#else
    return fopen(path, mode);
#endif
}

static bool SYS_ReadAt(FILE *file, uint pos, void *buffer, uint size)
{
    /* The image has more than 256 MB, but less than 2 GB: enough for a long with 32 bits */
    return fseek(file, (long)pos, SEEK_SET) == 0 && fread(buffer, 1, size, file) == size;
}

static bool DISC_ReadImage(uint pos, void *buffer, uint size)
{
#ifdef GEX_WEB_PAGE
    return WEB_ReadImage(pos, buffer, size) == size;
#else
    return SYS_ReadAt(pDiscImage, pos, buffer, size);
#endif
}

/* Reads from the image, pos without the raw parts of the sectors */
static bool DISC_Read(uint pos, void *buffer, uint size)
{
    byte *dest;
    uint sector;
    uint offset;
    uint n;

    if (!bRawSectors) {
        return DISC_ReadImage(pos, buffer, size);
    }
    dest = buffer;
    while (size > 0) {
        sector = pos / DISC_BLOCK_SIZE;
        offset = pos % DISC_BLOCK_SIZE;
        n = min(size, DISC_BLOCK_SIZE - offset);
        if (!DISC_ReadImage(sector * RAW_SECTOR_SIZE + RAW_HEADER_SIZE + offset, dest, n)) {
            return false;
        }
        dest += n;
        pos += n;
        size -= n;
    }
    return true;
}

static bool DISC_NameIs(const byte *entry, const char *name, size_t length)
{
    const char *entryName;

    entryName = (const char *)entry + ENTRY_NAME;
    return length < ENTRY_NAME_LENGTH && SDL_strncasecmp(entryName, name, length) == 0 && entryName[length] == '\0';
}

/* Looks for a file on the image; name with / between its parts */
static bool DISC_FindFile(const char *name, uint *pPos, uint *pSize)
{
    byte block[DISC_BLOCK_SIZE];
    size_t length;
    uint firstBlock;
    uint nextBlock;
    uint pos;
    uint end;
    bool bFound;

    if (!DISC_Read(0, block, DISC_LABEL_SIZE)) {
        return false;
    }
    firstBlock = UTL_ReadU32(block + LABEL_ROOT_BLOCK);
    *pSize = 0;
    for (; *name != '\0'; name += length + (name[length] == '/')) {
        length = strcspn(name, "/");
        bFound = false;
        for (nextBlock = 0; !bFound && nextBlock != FOLDER_IS_LAST;
             nextBlock = UTL_ReadU32(block + FOLDER_NEXT_BLOCK)) {
            if (!DISC_Read((firstBlock + nextBlock) * DISC_BLOCK_SIZE, block, sizeof(block))) {
                return false;
            }
            end = min(UTL_ReadU32(block + FOLDER_END), DISC_BLOCK_SIZE);
            pos = UTL_ReadU32(block + FOLDER_FIRST_ENTRY);
            while (pos < end && end - pos >= ENTRY_FIRST_BLOCK + 4) {
                if (DISC_NameIs(block + pos, name, length)) {
                    firstBlock = UTL_ReadU32(block + pos + ENTRY_FIRST_BLOCK);
                    *pSize = UTL_ReadU32(block + pos + ENTRY_SIZE);
                    bFound = true;
                    break;
                }
                pos += ENTRY_FIRST_BLOCK + 4;
                /* A list of further copies of the file */
                pos += min(UTL_ReadU32(block + pos - 8), DISC_BLOCK_SIZE) * 4;
            }
            if (bFound) {
                break;
            }
        }
        if (!bFound) {
            return false;
        }
    }
    *pPos = firstBlock * DISC_BLOCK_SIZE;
    return true;
}

/* Is this file an image of a 3DO disc? Then it stays open */
static bool DISC_Open(const char *path)
{
    byte label[RAW_HEADER_SIZE + DISC_LABEL_SIZE];
    uint start;
    uint size;
    uint pos;

    pDiscImage = SYS_OpenPath(path, "rb");
    if (pDiscImage == NULL) {
        return false;
    }
    if (DISC_ReadImage(0, label, sizeof(label))) {
        for (start = 0; start <= RAW_HEADER_SIZE; start += RAW_HEADER_SIZE) {
            bRawSectors = start != 0;
            if (label[start] == 1 && label[start + LABEL_SYNC] == DISC_SYNC_BYTE &&
                label[start + LABEL_SYNC + 4] == DISC_SYNC_BYTE && DISC_FindFile("GXdata/bigfile", &pos, &size)) {
                return true;
            }
        }
    }
    fclose(pDiscImage);
    pDiscImage = NULL;
    return false;
}

/* Is the game here? path is a folder or an image of the disc. Then all files are loaded from there */
bool SYS_FindGameFiles(const char *path)
{
    GameFile file;

    if (strlen(path) >= sizeof(szGamePath)) {
        return false;
    }
    strcpy(szGamePath, path);
    if (DISC_Open(path)) {
        return true;
    }
    if (!SYS_OpenFile(&file, "GXdata/bigfile")) {
        return false;
    }
    SYS_CloseFile(&file);
    return true;
}

/* Opens a file of the game; name with / between its parts */
bool SYS_OpenFile(GameFile *file, const char *name)
{
    char path[MAX_PATH_LENGTH + 64];
    long size;

    memset(file, 0, sizeof(*file));
    if (pDiscImage != NULL) {
        return DISC_FindFile(name, &file->gmf_pos, &file->gmf_size);
    }
    snprintf(path, sizeof(path), "%s/%s", szGamePath, name);
    file->gmf_file = SYS_OpenPath(path, "rb");
    if (file->gmf_file == NULL) {
        DEBUG_Printf("No file %s\n", path);
        return false;
    }
    if (fseek(file->gmf_file, 0, SEEK_END) != 0 || (size = ftell(file->gmf_file)) < 0) {
        SYS_CloseFile(file);
        return false;
    }
    file->gmf_size = (uint)size;
    return true;
}

void SYS_CloseFile(GameFile *file)
{
    if (file->gmf_file != NULL) {
        fclose(file->gmf_file);
    }
    memset(file, 0, sizeof(*file));
}

/* Reads a piece of an open file. false = it is not all there */
bool SYS_ReadFile(GameFile *file, uint pos, void *buffer, uint size)
{
    if (pos > file->gmf_size || size > file->gmf_size - pos) {
        return false;
    }
    if (pDiscImage != NULL) {
        return DISC_Read(file->gmf_pos + pos, buffer, size);
    }
    return file->gmf_file != NULL && SYS_ReadAt(file->gmf_file, pos, buffer, size);
}

/* Reads a whole file of the game. NULL when there is none; free it with free */
byte *SYS_LoadFile(const char *name, uint *pSize)
{
    GameFile file;
    byte *data;

    *pSize = 0;
    if (!SYS_OpenFile(&file, name)) {
        return NULL;
    }
    /* Never 0 bytes: malloc may return NULL then */
    data = malloc((size_t)file.gmf_size + 1);
    if (data != NULL && SYS_ReadFile(&file, 0, data, file.gmf_size)) {
        *pSize = file.gmf_size;
    }
    else {
        free(data);
        data = NULL;
    }
    SYS_CloseFile(&file);
    return data;
}
