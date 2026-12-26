#include "gex.h"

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
    if (abPadHeld.stop != 0) {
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

/* 0x420300
   Mode 0: hidden level select (iLevelSelectMenu picks the list) */
void GAME_ModeLevelSelect(void)
{
    LevelSelectEntry *entries;
    CDIO_Directory backDir;
    LevelPart *backPart;
    GXObject backObj;
    int nLevels;
    int row;
    int bDone;
    int i;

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
    memset(&backObj, 0, sizeof(backObj));
    GOB_LoadGXData();
    while (GOB_ResolveLoadObject() == 0) {
    }
    /* Background picture */
    memset(&backDir, 0, sizeof(backDir));
    CDIO_OpenDirectory(pRootDirectory, &backDir, GFILE_LEVEL_SELECT);
    backPart = PART_Load(&backDir, 1);
    CDIO_CloseDirectory(&backDir);
    if (backPart != NULL) {
        backObj.gob_objectLoadData = GOB_ResolveObjectData(backPart, PART_Follow(backPart, backPart->lpt_root));
    }
    GFX_FadeFromBlack(2);
    do {
        WIN_WaitVblanks(1);
        GXINP_ReadPads();
    } while (abPadHeld.pause != 0 && bQuitGame == 0);
    do {
        row = iLevelSelectRow - VISIBLE_ROWS / 2;
        if (row < 0) {
            row += nLevels;
        }
        GFX_DrawBackground(0);
        GOB_DisplayObject(&backObj);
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
        TXT_DrawPrintFP(GEX_POS(170), GEX_POS(180), "Press START to Start");
        CEL_DrawCels();
        GFX_PresentFrame();
        GAME_WaitWhilePaused();
        WIN_WaitVblanks(VBLANKS_PER_TICK);
        GXINP_ReadPads();
        bDone = LevelSelectHandlePad(entries, nLevels);
    } while (bDone == 0 && bQuitGame == 0);
    GFX_FadeToBlack(2);
    PAL_StartFade(0, FADE_TO_BLACK);
    PART_Free(backPart);
    iHealthPoints = 3;
    nPawContainers = 3;
    iCurrentLevel = entries[iLevelSelectRow].lse_levelPlus1 - 1;
}
