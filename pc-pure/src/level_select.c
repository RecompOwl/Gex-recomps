#include "gex.h"

/* Rows on the screen, the selected one in the middle */
#define VISIBLE_ROWS 9
#define ROW_HEIGHT GEX_POS(8)
#define LIST_X GEX_POS(24)
#define LIST_Y GEX_POS(140)
/* Left and right move by that many rows */
#define FAST_STEP 7

/* Jump starts, tail exits, up/down/left/right move. 1 = done */
static int LevelSelectHandlePad(LevelSelectEntry *entries, int nLevels)
{
    if (abPadHeld.jump != 0) {
        /* Start the level through its load scene */
        iGameMode = GM_LOAD_SCENE;
        return 1;
    }
    if (abPadHeld.tail != 0 || bNewGameRequested != 0) {
        iGameMode = GM_END;
        bNewGameRequested = 0;
        bLevelSelectMode = 0;
        iLevelSelectMenu = 0;
        bProgressCheatUsed = 0;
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
    return 0;
}

/* 0x420300
   Mode 0: hidden level select (iLevelSelectMenu picks the list) */
void GAME_ModeLevelSelect(void)
{
    LevelSelectEntry *entries;
    CDIO_Directory backDir;
    void *PTR32 *ppBackBlocks;
    GXLoadObject *backLoadData;
    GXObject backObj;
    int nLevels;
    int row;
    int selected;
    int bSkipDraw;
    int bDone;
    byte blink = 0;
    int i;

    entries = apLevelSelectLists[iLevelSelectMenu];
    /* Without the row that ends the list */
    nLevels = anLevelSelectRows[iLevelSelectMenu] - 1;
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    iCameraYFloored = 0;
    M1_StopLevelMusic(1);
    memset(&backObj, 0, sizeof(backObj));
    DRAW_CacheClear(1);
    GOB_LoadGXData();
    while (GOB_ResolveLoadObject() == 0) {
    }
    /* Background picture */
    CDIO_OpenDirectory(pRootDirectory, &backDir, GFILE_LEVEL_SELECT);
    BLOC_LoadBlocks(&backDir, 1, &ppBackBlocks, (void **)&backLoadData);
    BLOC_WaitForBlocksToLoad();
    backLoadData = GOB_ResolveObjectData(ppBackBlocks, (uint)backLoadData->gxlob_anims);
    backObj.gob_flags2 |= OB2_NO_INTERPOLATION;
    backObj.gob_objectLoadData = backLoadData;
    PAL_ResetFade();
    do {
        GXINP_ReadPads();
    } while (abPadHeld.pause != 0);
    GFX_ClearFrame();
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
        selected = row + VISIBLE_ROWS / 2;
        if (selected >= nLevels) {
            selected -= nLevels;
        }
        DrawRect(LIST_X, LIST_Y + VISIBLE_ROWS / 2 * ROW_HEIGHT - GEX_POS(1),
                 TXT_PixelLength(entries[selected].lse_name) + GEX_POS(27), ROW_HEIGHT + GEX_POS(1),
                 MAKE_RECT_COLOUR(31, 24, 0), PIXC_NORMAL);
        for (i = 0; i < VISIBLE_ROWS; i++) {
            TXT_DrawPrintFP(LIST_X, LIST_Y + i * ROW_HEIGHT, "%3d:%s", row, entries[row].lse_name);
            row++;
            if (entries[row].lse_name == NULL) {
                row = 0;
            }
        }
        /* blink has no start value in the original */
        blink++;
        if (blink % 8 < 5) {
            TXT_DrawPrintFP(GEX_POS(90), GEX_POS(32), "Press 'JUMP' to Start");
            TXT_DrawPrintFP(GEX_POS(90), GEX_POS(40), "Press 'TAIL WHIP' to Exit");
        }
        bSkipDraw = WIN_FrameLimiter();
        bSkipDraw |= iPaused;
        GFX_RenderFrame(bSkipDraw);
        if (iPaused == PAUSE_REQUESTED) {
            GFX_DrawPauseOverlay();
            iPaused = PAUSE_ACTIVE;
        }
        GFX_PresentFrame(bSkipDraw);
        GAME_WaitWhilePaused();
        GXINP_ReadPads();
        bDone = LevelSelectHandlePad(entries, nLevels);
    } while (bDone == 0 && bQuitGame == 0);
    PAL_StartFade(2, FADE_TO_BLACK);
    PAL_WaitForFade();
    BLOC_FreeBlocks(ppBackBlocks);
    CDIO_CloseDirectory(&backDir);
    iHealthPoints = 3;
    nPawContainers = 3;
    iCurrentLevel = entries[iLevelSelectRow].lse_levelPlus1 - 1;
}
