#include "gex.h"

/* 0x420300
   Mode 0: hidden level select (iLevelSelectMenu picks the list) */
void GAME_ModeLevelSelect(void)
{
    uint bSkipDraw;
    int row;
    int value;
    int y;
    uint *pClear;
    byte blink = 0;
    GXLoadObject *backLoadData;
    int bDone;
    void **ppBackBlocks;
    CDIO_Directory backDir;
    GXObject backObj;
    LevelSelectEntry *entries;
    int nRows;

    entries = apLevelSelectLists[iLevelSelectMenu];
    nRows = anLevelSelectRows[iLevelSelectMenu];
    iCameraX = 0;
    iCameraY = 0;
    iCameraXFloored = 0;
    iCameraYFloored = 0;
    M1_StopLevelMusic(1);
    pClear = (uint *)&backObj;
    for (row = 0x81; row != 0; row--) {
        *pClear = 0;
        pClear++;
    }
    DRAW_CacheClear(1);
    GOB_LoadGXData();
    do {
        row = GOB_ResolveLoadObject();
    } while (row == 0);
    /* Background picture from GEX003.LEV */
    CDIO_OpenDirectory(pRootDirectory,&backDir,3);
    BLOC_LoadBlocks(&backDir,1,&ppBackBlocks,&backLoadData);
    BLOC_WaitForBlocksToLoad();
    backLoadData = GOB_ResolveObjectData(ppBackBlocks,(uint)backLoadData->gxlob_anims);
    backObj.gob_flags2 |= OB2_NO_INTERPOLATION;
    backObj.gob_objectLoadData = backLoadData;
    PAL_ResetFade();
    do {
        GXINP_ReadPads();
    } while (abPadHeld.pause != '\0');
    bDone = 0;
    GFX_ClearFrame();
    do {
        row = iLevelSelectRow + -4;
        if (row < 0) {
            row = nRows + -1 + row;
        }
        GFX_DrawBackground(0);
        GOB_DisplayObject(&backObj);
        if (nRows + -2 < iLevelSelectRow) {
            iLevelSelectRow = (iLevelSelectRow - nRows) + 1;
        }
        value = row + 4;
        if (nRows + -1 <= value) {
            value = (value - nRows) + 1;
        }
        value = TXT_PixelLength(entries[value].lse_name);
        y = 0x8c0000;
        DrawRect(0x180000,0xab0000,value + 0x1b0000,0x90000,0x7f00,0x1f001f00);
        do {
            TXT_DrawPrintFP(0x180000,y,"%3d:%s",row,entries[row].lse_name);
            row++;
            if (entries[row].lse_name == NULL) {
                row = 0;
            }
            /* List of 9 rows, the selected one in the middle */
            y += 0x80000;
        } while (y < 0xd40000);
        /* blink has no start value in the original, only its low 3 bits matter */
        blink++;
        if ((blink & 7) < 5) {
            TXT_DrawPrintFP(0x5a0000,0x200000,"Press 'JUMP' to Start");
            TXT_DrawPrintFP(0x5a0000,0x280000,"Press 'TAIL WHIP' to Exit");
        }
        bSkipDraw = WIN_FrameLimiter();
        bSkipDraw |= iPaused;
        GFX_RenderFrame(bSkipDraw);
        if (iPaused == 1) {
            GFX_DrawPauseOverlay();
            iPaused++;
        }
        GFX_PresentFrame(bSkipDraw);
        GAME_WaitWhilePaused();
        GXINP_ReadPads();
        /* Jump starts, tail exits, up/down move by 1, left/right by 7 */
        if (abPadHeld.jump == '\0') {
            if ((abPadHeld.tail == '\0') && (bNewGameRequested == 0)) {
                if (abPadPressed.up == '\0') {
                    if (abPadPressed.left == '\0') {
                        if (abPadPressed.down == '\0') {
                            if ((abPadPressed.right != '\0') && (iLevelSelectRow = iLevelSelectRow + 7, nRows + -2 < iLevelSelectRow)) {
                                iLevelSelectRow += (1 - nRows);
                            }
                        }
                        else {
                            iLevelSelectRow++;
                            if (entries[iLevelSelectRow].lse_name == NULL) {
                                iLevelSelectRow = 0;
                            }
                        }
                    }
                    else {
                        iLevelSelectRow = iLevelSelectRow + -7;
                        if (iLevelSelectRow < 0) {
                            iLevelSelectRow = nRows + -1 + iLevelSelectRow;
                        }
                    }
                }
                else {
                    iLevelSelectRow--;
                    if (iLevelSelectRow < 0) {
                        iLevelSelectRow = nRows + -2;
                    }
                }
            }
            else {
                bDone = 1;
                iGameMode = GM_END;
                bNewGameRequested = 0;
                bLevelSelectMode = 0;
                iLevelSelectMenu = 0;
                bProgressCheatUsed = 0;
            }
        }
        else {
            bDone = 1;
            /* Start the level through its load scene */
            iGameMode = GM_LOAD_SCENE;
        }
    } while ((bDone == 0) && (bQuitGame == 0));
    PAL_StartFade(2,0,0,0,0,0,0);
    PAL_WaitForFade();
    BLOC_FreeBlocks(ppBackBlocks);
    CDIO_CloseDirectory(&backDir);
    iHealthPoints = 3;
    nPawContainers = 3;
    /* The table stores level + 1 */
    iCurrentLevel = entries[iLevelSelectRow].lse_levelPlus1 + LV_NONE;
}
