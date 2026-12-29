/* The saved games: three tapes in one file. It has the name and the contents of the file that the 3DO keeps in its
   NVRAM (/NVRAM/GEX_Videos), so both can use the same file */
#include "gex.h"

#define SAVE_FILE_NAME "GEX_Videos"
/* All numbers are big endian: a word that is not used, the slots, the checksum */
#define SAVE_FILE_SIZE 1460
#define SAVE_SLOT_SIZE 484
#define SAVE_POS_SLOTS 4
#define SAVE_POS_CHECKSUM 1456
/* Places in a slot. The last 16 bytes are not used */
#define SLOT_CURRENT_LEVEL 0
#define SLOT_PREV_LEVEL 4
#define SLOT_REMOTE_PIECES 8
#define SLOT_HELD_REMOTES 12
#define SLOT_BAR_REMOTE 36
#define SLOT_LEVEL_REMOTES 180
#define SLOT_LEVEL_PROGRESS 324

static byte abSaveFile[SAVE_FILE_SIZE]; /* 0x8366C */

static byte *SAVE_GetSlot(int slot)
{
    return &abSaveFile[SAVE_POS_SLOTS + slot * SAVE_SLOT_SIZE];
}

/* 0x5C314 */
static uint SAVE_Checksum(void)
{
    uint sum;
    int i;

    sum = 8;
    for (i = SAVE_POS_SLOTS; i < SAVE_POS_CHECKSUM; i++) {
        sum += abSaveFile[i];
    }
    return sum;
}

/* 0x5C3E8
   A new game: Gex is in the dome and can go to the graveyard */
static void SAVE_InitSlot(int slot)
{
    byte *save;
    int i;

    save = SAVE_GetSlot(slot);
    memset(save, 0, SAVE_SLOT_SIZE);
    save[SLOT_LEVEL_PROGRESS + LV_MAP_DOME] = LVP_OPEN;
    save[SLOT_LEVEL_PROGRESS + LV_MAP_GRAVE] = LVP_OPEN;
    save[SLOT_LEVEL_PROGRESS + LV_GRAVE4] = LVP_OPEN;
    save[SLOT_LEVEL_PROGRESS + LV_BONUS_7] = LVP_OPEN;
    UTL_WriteU32(save + SLOT_CURRENT_LEVEL, LV_MAP_DOME);
    UTL_WriteU32(save + SLOT_PREV_LEVEL, LV_MAP_GRAVE);
    for (i = 0; i < COUNT_OF(auHeldRemotes); i++) {
        UTL_WriteU32(save + SLOT_HELD_REMOTES + i * 4, RK_NONE);
    }
}

static void SAVE_Clear(void)
{
    int i;

    memset(abSaveFile, 0, sizeof(abSaveFile));
    for (i = 0; i < NUM_SAVE_SLOTS; i++) {
        SAVE_InitSlot(i);
    }
}

static bool SAVE_ReadFile(void)
{
    FILE *file;
    size_t size;

    file = SYS_OpenUserFile(SAVE_FILE_NAME, "rb");
    if (file == NULL) {
        return false;
    }
    size = fread(abSaveFile, 1, SAVE_FILE_SIZE, file);
    fclose(file);
    if (size != SAVE_FILE_SIZE || UTL_ReadU32(abSaveFile + SAVE_POS_CHECKSUM) != SAVE_Checksum()) {
        DEBUG_Printf("check sum does not match - clear GEX_Videos now!\n");
        return false;
    }
    return true;
}

static bool SAVE_WriteFile(void)
{
    FILE *file;
    size_t size;

    UTL_WriteU32(abSaveFile + SAVE_POS_CHECKSUM, SAVE_Checksum());
    file = SYS_OpenUserFile(SAVE_FILE_NAME, "wb");
    if (file == NULL) {
        return false;
    }
    size = fwrite(abSaveFile, 1, SAVE_FILE_SIZE, file);
    if (fclose(file) != 0 || size != SAVE_FILE_SIZE) {
        return false;
    }
    SYS_UserFilesChanged();
    return true;
}

/* 0x5C480
   Reads the saved games; makes new ones when they are missing or damaged */
void SAVE_Load(void)
{
    iSaveSlot = -1;
    if (bTrace != 0) {
        /* Tests always start with new games and do not write them */
        bSavingDisabled = 1;
    }
    if (bSavingDisabled == 0 && SAVE_ReadFile()) {
        return;
    }
    SAVE_Clear();
    if (bSavingDisabled == 0 && !SAVE_WriteFile()) {
        /* The 3DO starts the Storage Manager here, or plays without saving */
        bSavingDisabled = 1;
        VID_ShowError("The games cannot be saved.");
    }
}

/* 0x5C6EC
   Writes all slots; bCurrentGame: first copies the running game into its slot */
void SAVE_Store(int bCurrentGame)
{
    byte *save;
    int i;

    LOOK_GiveUp();
    if (bSavingDisabled != 0) {
        return;
    }
    if (bCurrentGame != 0 && iSaveSlot != -1) {
        save = SAVE_GetSlot(iSaveSlot);
        UTL_WriteU32(save + SLOT_CURRENT_LEVEL, iCurrentLevel);
        UTL_WriteU32(save + SLOT_PREV_LEVEL, iPrevLevel);
        UTL_WriteU32(save + SLOT_REMOTE_PIECES, uRemotePieces);
        for (i = 0; i < COUNT_OF(auHeldRemotes); i++) {
            UTL_WriteU32(save + SLOT_HELD_REMOTES + i * 4, auHeldRemotes[i]);
        }
        memcpy(save + SLOT_LEVEL_REMOTES, abLevelRemotes, NUM_LEVELS);
        memcpy(save + SLOT_BAR_REMOTE, abBarRemote, NUM_LEVELS);
        memcpy(save + SLOT_LEVEL_PROGRESS, abLevelProgress, NUM_LEVELS);
    }
    SAVE_WriteFile();
}

/* 0x5C8EC
   Number of remotes that Gex has taken, levelRemotes: table like abLevelRemotes */
static int SAVE_CountRemotes(const byte *levelRemotes)
{
    int count;
    int kind;
    int i;

    count = 0;
    for (i = 0; i < NUM_LEVELS; i++) {
        for (kind = 0; kind <= RK_LAST; kind++) {
            if ((LEVEL_REMOTES_TAKEN(levelRemotes[i]) & abRemoteKindBit[kind]) != 0) {
                count++;
            }
        }
    }
    return count;
}

/* 0x5C954
   Number of remotes on each tape. While a game runs only its own number changes */
void SAVE_GetRemoteCounts(int *counts)
{
    int i;

    if (iSaveSlot != -1) {
        counts[iSaveSlot] = SAVE_CountRemotes(abLevelRemotes);
        return;
    }
    for (i = 0; i < NUM_SAVE_SLOTS; i++) {
        counts[i] = SAVE_CountRemotes(SAVE_GetSlot(i) + SLOT_LEVEL_REMOTES);
    }
}

/* 0x5CA14 */
void SAVE_CopySlot(int from, int to)
{
    LOOK_GiveUp();
    if (from != to) {
        memcpy(SAVE_GetSlot(to), SAVE_GetSlot(from), SAVE_SLOT_SIZE);
    }
}

/* 0x5CA80 */
void SAVE_ClearSlot(int slot)
{
    LOOK_GiveUp();
    SAVE_InitSlot(slot);
}

/* 0x5CAD4
   Goes on with a saved game.
   BUG: the pieces of the remote for Planet X (uRemotePieces) are saved, but never read */
void SAVE_UseSlot(int slot)
{
    const byte *save;
    int i;

    save = SAVE_GetSlot(slot);
    iCurrentLevel = (E_LEVEL)UTL_ReadU32(save + SLOT_CURRENT_LEVEL);
    iPrevLevel = (E_LEVEL)UTL_ReadU32(save + SLOT_PREV_LEVEL);
    for (i = 0; i < COUNT_OF(auHeldRemotes); i++) {
        auHeldRemotes[i] = UTL_ReadU32(save + SLOT_HELD_REMOTES + i * 4);
    }
    memcpy(abLevelRemotes, save + SLOT_LEVEL_REMOTES, NUM_LEVELS);
    memcpy(abBarRemote, save + SLOT_BAR_REMOTE, NUM_LEVELS);
    memcpy(abLevelProgress, save + SLOT_LEVEL_PROGRESS, NUM_LEVELS);
    iSaveSlot = slot;
}
