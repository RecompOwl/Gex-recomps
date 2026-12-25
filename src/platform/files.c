/* The files of the installed game */
#include "gex.h"

#ifndef _WIN32
#include <dirent.h>
#include <strings.h>
#endif

#define MAX_PATH_LENGTH 2048

static char szGameFolder[MAX_PATH_LENGTH];

static FILE *SYS_OpenPath(const char *path)
{
    return fopen(path, "rb");
}

#ifndef _WIN32
/* The names of the game files were made for Windows, where capital and small letters are the same. Looks for a name in the
   folder path (its length) and appends it as it is written there */
static bool SYS_AppendRealName(char *path, size_t size, const char *name, size_t nameLength)
{
    DIR *folder;
    struct dirent *entry;
    size_t length;
    bool bFound;

    folder = opendir(path[0] != '\0' ? path : ".");
    if (folder == NULL) {
        return false;
    }
    bFound = false;
    length = strlen(path);
    while (!bFound && (entry = readdir(folder)) != NULL) {
        if (strlen(entry->d_name) == nameLength && strncasecmp(entry->d_name, name, nameLength) == 0 &&
            length + nameLength + 2 <= size) {
            path[length] = '/';
            memcpy(path + length + 1, entry->d_name, nameLength + 1);
            bFound = true;
        }
    }
    closedir(folder);
    return bFound;
}
#endif

/* Opens a file in a folder; name with / between its parts */
static FILE *SYS_OpenInFolder(const char *folder, const char *name)
{
    char path[MAX_PATH_LENGTH];
    FILE *file;
    int length;

    length = snprintf(path, sizeof(path), "%s/%s", folder, name);
    if (length < 0 || (size_t)length >= sizeof(path)) {
        return NULL;
    }
    file = SYS_OpenPath(path);
#ifndef _WIN32
    if (file == NULL) {
        size_t partLength;

        path[strlen(folder)] = '\0';
        for (; *name != '\0'; name += partLength + (name[partLength] == '/')) {
            partLength = strcspn(name, "/");
            if (!SYS_AppendRealName(path, sizeof(path), name, partLength)) {
                return NULL;
            }
        }
        file = SYS_OpenPath(path);
    }
#endif
    return file;
}

/* Is the game in this folder? Then all files are loaded from there */
bool SYS_FindGameFolder(const char *folder)
{
    FILE *file;

    if (strlen(folder) >= sizeof(szGameFolder)) {
        return false;
    }
    file = SYS_OpenInFolder(folder, "LEV/GEX001.LEV");
    if (file == NULL) {
        return false;
    }
    fclose(file);
    strcpy(szGameFolder, folder);
    return true;
}

/* Reads a whole file of the game. NULL when there is none; free it with free */
byte *SYS_LoadFile(const char *name, uint *pSize)
{
    FILE *file;
    byte *data;
    long size;

    *pSize = 0;
    file = SYS_OpenInFolder(szGameFolder, name);
    if (file == NULL) {
        DEBUG_Printf("No file %s\n", name);
        return NULL;
    }
    data = NULL;
    if (fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) >= 0 && fseek(file, 0, SEEK_SET) == 0) {
        /* Never 0 bytes: malloc may return NULL then */
        data = malloc((size_t)size + 1);
        if (data != NULL) {
            *pSize = (uint)fread(data, 1, (size_t)size, file);
        }
    }
    fclose(file);
    return data;
}
