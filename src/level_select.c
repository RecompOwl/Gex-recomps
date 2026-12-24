#include "gex.h"

/* Jump starts, tail exits, up/down move by 1, left/right by 7. 1 = done */
static int LevelSelectHandlePad(LevelSelectEntry *entries, int nRows)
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
            iLevelSelectRow = nRows - 2;
        }
    }
    else if (abPadPressed.left != 0) {
        iLevelSelectRow -= 7;
        if (iLevelSelectRow < 0) {
            iLevelSelectRow += nRows - 1;
        }
    }
    else if (abPadPressed.down != 0) {
        iLevelSelectRow++;
        if (entries[iLevelSelectRow].lse_name == NULL) {
            iLevelSelectRow = 0;
        }
    }
    else if (abPadPressed.right != 0) {
        iLevelSelectRow += 7;
        if (iLevelSelectRow > nRows - 2) {
            iLevelSelectRow -= nRows - 1;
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
    void **ppBackBlocks;
    GXLoadObject *backLoadData;
    GXObject backObj;
    int nRows;
    int row;
    int selected;
    int bSkipDraw;
    int bDone;
    byte blink = 0;
    int i;

    entries = apLevelSelectLists[iLevelSelectMenu];
    nRows = anLevelSelectRows[iLevelSelectMenu];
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
    /* Background picture from GEX003.LEV */
    CDIO_OpenDirectory(pRootDirectory, &backDir, 3);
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
        /* List of 9 rows, the selected one in the middle */
        row = iLevelSelectRow - 4;
        if (row < 0) {
            row += nRows - 1;
        }
        GFX_DrawBackground(0);
        GOB_DisplayObject(&backObj);
        if (iLevelSelectRow > nRows - 2) {
            iLevelSelectRow -= nRows - 1;
        }
        selected = row + 4;
        if (selected >= nRows - 1) {
            selected -= nRows - 1;
        }
        DrawRect(0x180000, 0xab0000, TXT_PixelLength(entries[selected].lse_name) + 0x1b0000, 0x90000, 0x7f00,
                 PIXC_NORMAL);
        for (i = 0; i < 9; i++) {
            TXT_DrawPrintFP(0x180000, 0x8c0000 + i * 0x80000, "%3d:%s", row, entries[row].lse_name);
            row++;
            if (entries[row].lse_name == NULL) {
                row = 0;
            }
        }
        /* blink has no start value in the original, only its low 3 bits matter */
        blink++;
        if ((blink & 7) < 5) {
            TXT_DrawPrintFP(0x5a0000, 0x200000, "Press 'JUMP' to Start");
            TXT_DrawPrintFP(0x5a0000, 0x280000, "Press 'TAIL WHIP' to Exit");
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
        bDone = LevelSelectHandlePad(entries, nRows);
    } while (bDone == 0 && bQuitGame == 0);
    PAL_StartFade(2, 0, 0, 0, 0, 0, 0);
    PAL_WaitForFade();
    BLOC_FreeBlocks(ppBackBlocks);
    CDIO_CloseDirectory(&backDir);
    iHealthPoints = 3;
    nPawContainers = 3;
    iCurrentLevel = entries[iLevelSelectRow].lse_levelPlus1 - 1;
}
