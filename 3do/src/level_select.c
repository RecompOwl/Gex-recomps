#include "gex_hidden.h"

/* Rows on the screen, the selected one in the middle */
#define VISIBLE_ROWS 9
#define ROW_HEIGHT GEX_POS(8)
#define LIST_X GEX_POS(32)
#define LIST_Y GEX_POS(148)
/* Left and right move by that many rows */
#define FAST_STEP 7

/* Pad 2 moves the bar over the selected row and changes its size (pixels) */
static int iBarTop;
static int iBarExtraWidth;
static int iBarExtraHeight;

/* Any button starts, stop exits, up/down/left/right move. 1 = done */
static int LevelSelectHandlePad(LevelSelectEntry *entries, int nLevels)
{
    if (abPadHeld.tongue != 0 || abPadHeld.tail != 0 || abPadHeld.jump != 0 || abPadHeld.pause != 0) {
        /* Start the level through its load scene */
        iGameMode = GM_LOAD_SCENE;
        return 1;
    }
    if (abPadHeld.stop != 0 || bNewGameRequested) {
        iGameMode = GM_END;
        return 1;
    }
    if (abPadPressed.up != 0) {
        iLevelSelectRow--;
        if (iLevelSelectRow < 0) {
            iLevelSelectRow = nLevels - 1;
        }
    }
    else if (abPadPressed.left != 0) {
        iLevelSelectRow -= FAST_STEP;
        if (iLevelSelectRow < 0) {
            iLevelSelectRow += nLevels;
        }
    }
    else if (abPadPressed.down != 0) {
        iLevelSelectRow++;
        if (entries[iLevelSelectRow].lse_name == NULL) {
            iLevelSelectRow = 0;
        }
    }
    else if (abPadPressed.right != 0) {
        iLevelSelectRow += FAST_STEP;
        if (iLevelSelectRow >= nLevels) {
            iLevelSelectRow -= nLevels;
        }
    }
    else if (abPad2Held.up != 0) {
        iBarTop--;
    }
    else if (abPad2Held.down != 0) {
        iBarExtraHeight++;
    }
    else if (abPad2Held.left != 0) {
        iBarExtraWidth--;
    }
    else if (abPad2Held.right != 0) {
        iBarExtraWidth++;
    }
    return 0;
}

static LevelPart *LevelSelectLoadBackground(GXObject *background)
{
    CDIO_Directory dir;
    LevelPart *part;

    memset(background, 0, sizeof(*background));
    memset(&dir, 0, sizeof(dir));
    CDIO_OpenDirectory(pRootDirectory, &dir, GFILE_LEVEL_SELECT);
    part = PART_Load(&dir, 1);
    CDIO_CloseDirectory(&dir);
    if (part != NULL) {
        background->gob_objectLoadData = GOB_ResolveObjectData(part, part->lpt_root);
    }
    return part;
}

/* The list goes round, with the selected row under the bar in the middle */
static void LevelSelectDraw(LevelSelectEntry *entries, int nLevels, GXObject *background)
{
    int row;
    int i;

    row = iLevelSelectRow - VISIBLE_ROWS / 2;
    if (row < 0) {
        row += nLevels;
    }
    GFX_DrawBackground(0);
    GOB_DisplayObject(background);
    if (iLevelSelectRow >= nLevels) {
        iLevelSelectRow -= nLevels;
    }
    DrawRect(LIST_X, LIST_Y + VISIBLE_ROWS / 2 * ROW_HEIGHT + GEX_POS(iBarTop - 1), GEX_POS(96 + iBarExtraWidth),
             ROW_HEIGHT + GEX_POS(1 + iBarExtraHeight), MAKE_RECT_COLOUR(31, 24, 0), PIXC_NORMAL);
    for (i = 0; i < VISIBLE_ROWS; i++) {
        TXT_DrawPrintFP(LIST_X, LIST_Y + i * ROW_HEIGHT, "%3d:%s", row, entries[row].lse_name);
        row++;
        if (entries[row].lse_name == NULL) {
            row = 0;
        }
    }
    TXT_DrawPrintFP(GEX_POS(170), GEX_POS(180), "Press %s to Start", PAD_GetBindingName(BIND_P));
    CEL_DrawCels();
    GFX_PresentFrame();
}

/* 0x14720
   Mode 0: hidden level select (iLevelSelectMenu picks the list) */
void GAME_ModeLevelSelect(void)
{
    LevelSelectEntry *entries;
    LevelPart *backgroundPart;
    GXObject background;
    int nLevels;
    int bDone;

    entries = apLevelSelectLists[iLevelSelectMenu];
    /* Without the row that ends the list */
    nLevels = anLevelSelectRows[iLevelSelectMenu] - 1;
    iBarTop = 0;
    iBarExtraWidth = 0;
    iBarExtraHeight = 0;
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    iCameraYFloored = 0;
    GOB_LoadGXData();
    while (GOB_ResolveLoadObject() == 0) {
    }
    backgroundPart = LevelSelectLoadBackground(&background);
    GFX_FadeFromBlack(2);
    do {
        WIN_WaitVblanks(1);
        GXINP_ReadPads();
    } while (abPadHeld.pause != 0 && bQuitGame == 0);
    do {
        LevelSelectDraw(entries, nLevels, &background);
        GAME_WaitWhilePaused();
        WIN_WaitVblanks(VBLANKS_PER_TICK);
        GXINP_ReadPads();
        bDone = LevelSelectHandlePad(entries, nLevels);
    } while (bDone == 0 && bQuitGame == 0);
    GFX_FadeToBlack(2);
    PAL_StartFade(0, FADE_TO_BLACK);
    PART_Free(backgroundPart);
    iHealthPoints = 3;
    nPawContainers = 3;
    iCurrentLevel = entries[iLevelSelectRow].lse_levelPlus1 - 1;
    /* The original loads the levels of the hidden games as if Gex could play them */
    if (iGameMode == GM_LOAD_SCENE && GAME_ChooseHiddenGame(iCurrentLevel)) {
        iGameMode = GM_END;
    }
}
