#include "gex.h"

/* 0x40DDA0
   Title screen, init function of object type 91 */
void MNU_PrintMainMenu(TitleScreen *obj, int bRemoved)
{
    MenuItem *itemStart;
    MenuItem *itemPassword;
    MenuItem *itemExit;

    eExitTransition = ET_FADE;
    nTitleIdleTicks = 0;
    bProgressCheatUsed = 0;
    bTitleMenuShown = 0;
    bPassScreenDrawn = 0;
    strncpy(szPasswordEntry, "AAAAAAAA", 9);
    PlayerInitData();
    obj->gob_xpos = -0xa0000;
    obj->gob_ypos = 0x1e00000;
    obj->tit_startTime = uTimer;
    iTitleBlink = 0xa0000;
    obj->tit_selectedId = 0;
    SND_VoiceAddSituation(1);
    MNU_SaveAndResetPadMap();
    itemStart = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 1);
    itemStart->mi_flags |= MIF_HIDDEN;
    itemStart->mi_text = pszStart;
    itemPassword = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 2);
    itemPassword->mi_flags |= MIF_HIDDEN;
    itemPassword->mi_text = pszPassword;
    itemExit = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 3);
    itemExit->mi_flags |= MIF_HIDDEN;
    itemExit->mi_text = pszExit;
    /* Ids and neighbours: Start 1, Password 3, Exit 2 */
    itemPassword->mi_id = 3;
    itemExit->mi_id = 2;
    itemStart->mi_idAbove = 2;
    itemStart->mi_idBelow = 3;
    itemPassword->mi_idAbove = 1;
    itemPassword->mi_idBelow = 2;
    itemExit->mi_idAbove = 3;
    itemExit->mi_idBelow = 1;
}

/* 0x40DEE0
   Unimplemented menu: empty */
void MNU_UnimpMenu(void)
{
}

/* 0x40DEF0
   Title screen, draw function of object type 91: logo, menu, cheats, demo after 30 seconds, change to the
   password line */
void MNU_PrintPassScreen(TitleScreen *obj)
{
    int value;
    MenuItem *entryItem;
    MenuItem *helpItem;
    uint uMove;

    if (bPassScreenDrawn == 0) {
        MNU_StirRandom();
        value = obj->gob_state;
        if (value == 0) {
            if (obj->tit_startTime + 15 <= (int)uTimer) {
                obj->tit_logoY = 0x12c0000;
                obj->tit_gexY = 0xf00000;
                obj->tit_gexX = 0xfe0000;
                obj->tit_gexSlide = 0xc90000;
                obj->gob_yAccl = 0;
                obj->gob_xVel = 0x10000;
                obj->gob_state = 1;
            }
        }
        else if (value == 1) {
            MNU_TitleDrawLogo(obj);
            if (obj->tit_startTime + 45 <= (int)uTimer) {
                obj->gob_state++;
            }
        }
        else if (value == 2) {
            MNU_TitleDrawLogo(obj);
            MNU_TitleDrawGex(obj);
        }
        if (bLevelSelectMode != 0 && abPadPressed.stop != 0) {
            iGameMode = GM_LEVEL_SELECT;
        }
        if (abPadPressed.up == 0) {
            uMove = abPadPressed.down == 0 ? 0 : 0x20;
        }
        else {
            uMove = 0x10;
        }
        if (obj->tit_selectedId != 0 && uMove != 0) {
            value = MNU_TextCommand(obj->tit_selectedId, uMove | 4);
            obj->tit_selectedId = value;
            MNU_TextCommand(value, 10);
            SND_PlaySound2D(69, 255);
        }
        /* imaloserbaby: finishes Planet X and shows the ending gallery */
        if (u8CheatToActivate == CHEAT_9) {
            abLevelProgress[28] |= LVP_FINISHED;
            abLevelProgress[29] |= LVP_FINISHED;
            abLevelProgress[30] |= LVP_FINISHED;
            abLevelProgress[31] |= LVP_FINISHED;
            abLevelProgress[62] |= LVP_FINISHED;
            abLevelProgress[136] |= LVP_FINISHED;
            abLevelProgress[137] |= LVP_FINISHED;
            abLevelProgress[138] |= LVP_FINISHED;
            u8CheatToActivate = CHEAT_NONE;
            iGameMode = GM_SEQUENCE;
            bProgressCheatUsed = 1;
        }
        else {
            /* partyatroswell: Planet X level select */
            if (u8CheatToActivate == CHEAT_10) {
                u8CheatToActivate = CHEAT_NONE;
                iCurrentLevel = LV_GRAVE1;
                iGameMode = GM_CHANGE_LEVEL;
                bLevelSelectMode = 1;
                iLevelSelectMenu = 1;
                bProgressCheatUsed = 1;
            }
        }
        if (abPadPressed.jump == 0 && cLastKey != VK_RETURN) {
            if (iPadDirection != 0) {
                nTitleIdleTicks = 0;
                return;
            }
            /* 30 seconds without input: play the next demo */
            nTitleIdleTicks++;
            if (nTitleIdleTicks > 900) {
                iDemoIndex++;
                if (iDemoIndex > 2) {
                    iDemoIndex = 0;
                }
                abPadMap[5] = 6;
                abPadMap[6] = 5;
                iCurrentLevel = aiDemoLevel[iDemoIndex];
                bStartDemo = 1;
                eExitTransition = ET_FADE;
                do {
                    value = GOB_ResolveLoadObject();
                } while (value == 0);
                bSfxEnabled = bSavedSfxEnabled;
                bVoiceEnabled = bSavedVoiceEnabled;
                if (bSavedMusicEnabled == 0) {
                    SND_StopMusic();
                }
                bMusicEnabled = bSavedMusicEnabled;
            }
        }
        else {
            value = obj->tit_selectedId;
            if (value == 1) {
                /* Start */
                M1_StartFromPassword();
                bSfxEnabled = bSavedSfxEnabled;
                bVoiceEnabled = bSavedVoiceEnabled;
                M1_StopLevelMusic(1);
                eExitTransition = ET_FADE;
                bMusicEnabled = bSavedMusicEnabled;
                MNU_RestorePadMap();
                return;
            }
            if (value == 2) {
                /* Exit */
                WIN_RequestClose();
                SND_PlaySound2D(68, 255);
                return;
            }
            if (value != 3) {
                return;
            }
            ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 1))->mi_flags |= MIF_HIDDEN;
            ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 2))->mi_flags |= MIF_HIDDEN;
            entryItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 3);
            /* Password: hide Start and Exit, show the line and the key help */
            entryItem->gob_drawFunc = (ObjectFunc *)MNU_DrawPasswordEntry;
            helpItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 4);
            helpItem->mi_flags &= ~MIF_HIDDEN;
            helpItem->gob_drawFunc = (ObjectFunc *)MNU_DrawPasswordHelp;
            iPasswordCursor = 0;
            uWrongPasswordUntil = uTimer + 2;
            bPassScreenDrawn = 1;
            bWrongPassword = 0;
            bTypingPassword = 1;
            SND_PlaySound2D(68, 255);
        }
    }
}

/* 0x40E2F0
   Title: Gex slides in from the right, then winks once (frame 6 = closed eye) */
void MNU_TitleDrawGex(TitleScreen *obj)
{
    int savedX;
    int savedFrame;
    int savedLastX;
    int savedLastY;
    int savedY;

    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedLastX = obj->gob_last_x;
    savedLastY = obj->gob_last_y;
    savedFrame = obj->gob_currentFrameIndex;
    obj->gob_last_x = obj->tit_gexX + obj->tit_gexSlide * 2;
    obj->gob_currentFrameIndex = 3;
    obj->gob_xpos = obj->tit_gexX + obj->tit_gexSlide;
    obj->gob_ypos = obj->tit_gexY;
    obj->gob_last_y = obj->tit_gexY;
    GOB_DisplayObject((GXObject *)obj);
    if (obj->tit_gexSlide <= 0) {
        if (iTitleBlink != 0) {
            if (iTitleBlink <= 0x20000) {
                obj->gob_xpos = obj->tit_gexX - 0xc0000;
                obj->gob_last_x = obj->gob_xpos;
                obj->gob_currentFrameIndex = 6;
                obj->gob_ypos = obj->tit_gexY - 0x940000;
                obj->gob_last_y = obj->gob_ypos;
                GOB_DisplayObject((GXObject *)obj);
            }
            iTitleBlink -= 0x8000;
        }
    }
    else {
        obj->tit_gexSlide >>= 2;
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
        obj->gob_last_x = savedLastX;
        obj->gob_last_y = savedLastY;
        obj->gob_currentFrameIndex = savedFrame;
    }
}

/* 0x40E3F0
   Title: the GEX logo rises; when it is up, the 3 menu texts appear */
void MNU_TitleDrawLogo(TitleScreen *obj)
{
    MenuItem *item;
    MenuItem *menuItem;
    MenuItem *item3;
    int logoY;
    int savedFrame;
    int savedLastX;
    int savedLastY;
    uint savedPixc;
    int savedX;
    int savedY;

    savedPixc = obj->gob_pixc;
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedLastX = obj->gob_last_x;
    savedLastY = obj->gob_last_y;
    savedFrame = obj->gob_currentFrameIndex;
    logoY = obj->tit_logoY;
    obj->gob_ypos = logoY;
    obj->gob_last_y = logoY;
    obj->gob_xpos = 0x7d0000;
    obj->gob_last_x = 0x7d0000;
    obj->gob_currentFrameIndex = 4;
    /* The logo has arrived: show the menu */
    if (logoY <= 0x550000) {
        item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 1);
        if (bTitleMenuShown == 0) {
            bTitleMenuShown = 1;
            item->mi_flags &= ~MIF_HIDDEN;
            item->gob_currentFrameIndex = 0;
            MNU_TextCommand(1, 8);
            obj->tit_selectedId = 1;
            menuItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 2);
            menuItem->mi_flags &= ~MIF_HIDDEN;
            menuItem->gob_currentFrameIndex = -1;
            item3 = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 3);
            item3->mi_flags &= ~MIF_HIDDEN;
            item3->gob_currentFrameIndex = -1;
        }
    }
    else {
        /* Moves up by 8 px per tick */
        obj->tit_logoY = logoY - 0x80000;
        obj->gob_ypos = logoY - 0x80000;
    }
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    obj->gob_last_x = savedLastX;
    obj->gob_last_y = savedLastY;
    obj->gob_currentFrameIndex = savedFrame;
    obj->gob_pixc = savedPixc;
}

/* 0x40E520
   Moves both random generators on, so that the game starts differently each time */
void MNU_StirRandom(void)
{
    UTL_ReallyRandom32();
    UTL_ReallyRandom(100);
}

/* 0x40E530
   Start values of a static panel; it never blends between frames */
void StaticPanelInit(StaticPanel *obj, int bRemoved)
{
    obj->sp_bFirstDraw = 1;
    obj->sp_scroll = 0;
    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
}

/* 0x40E560
   Empty: the panel only gets drawn */
void StaticPanelDoit(StaticPanel *obj)
{
}

/* 0x40E570
   Static panel (type 278): scrolls and rotates its palette */
void StaticPanelDraw(StaticPanel *obj)
{
    int savedY;
    int newY;
    uint scroll;
    ushort *src;
    ushort *dst;
    ushort color;
    int savedFrame;
    void *savedPlut;

    dst = obj->gob_workPLUT + 1;
    src = (*(*obj->gob_objectLoadData->gxlob_anims[obj->gob_currentFrameGroup])->gxfrm_images)->gximg_plut;
    obj->gob_dummy_for_pluts = -0x100;
    obj->gob_workPLUT[0] = *src;
    if (obj->sp_bFirstDraw == 0) {
        for (savedY = 0; savedY < 2; savedY++) {
            /* Two rings of 6 colours, each moves on by one place */
            color = dst[savedY + 10];
            dst[savedY + 10] = dst[savedY + 8];
            dst[savedY + 8] = dst[savedY + 6];
            dst[savedY + 6] = dst[savedY + 4];
            dst[savedY + 4] = dst[savedY + 2];
            dst[savedY + 2] = dst[savedY];
            dst[savedY] = color;
        }
    }
    else {
        obj->sp_bFirstDraw = 0;
        for (savedY = 0; savedY < 15; savedY++) {
            src++;
            /* First time: copy the palette of the picture */
            dst[savedY] = *src;
        }
    }
    savedPlut = obj->gob_plut;
    savedY = obj->gob_ypos;
    savedFrame = obj->gob_currentFrameIndex;
    obj->gob_plut = obj->gob_workPLUT;
    newY = savedY - obj->sp_scroll;
    obj->gob_ypos = newY - 0x80000;
    if (iCurrentLevel == LV_SCREEN_134) {
        obj->gob_ypos = newY - 0x180000;
    }
    obj->gob_currentFrameIndex = 0;
    obj->gob_xpos = 0x9f0000;
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_ypos = savedY;
    obj->gob_currentFrameIndex = savedFrame;
    obj->gob_plut = savedPlut;
    if (obj->sp_moveY != 0) {
        obj->gob_ypos = obj->sp_moveY + savedY;
    }
    /* 7 px per tick, starts again after 64 px */
    scroll = obj->sp_scroll + 0x70000;
    obj->sp_scroll = scroll;
    obj->sp_scroll = scroll & 0x3f0000;
}

/* 0x40E6A0
   Draw function of the password line while typing: keys, cursor, check, WRONG message */
void MNU_DrawPasswordEntry(MenuItem *item)
{
    MenuItem *helpItem;
    int i;
    char szLetter[2];
    int savedY;
    int savedFrame;
    char *savedText;
    char letter;
    byte *pLetter;
    int savedX;
    char *text;

    savedX = item->gob_xpos;
    savedText = item->mi_text;
    savedY = item->gob_ypos;
    savedFrame = item->gob_currentFrameIndex;
    item->gob_currentFrameIndex = -1;
    /* No keys while WRONG is shown */
    if ((int)uWrongPasswordUntil < (int)uTimer) {
        bWrongPassword = 0;
        if (abPadPressed.jump == 0 && cLastKey != VK_RETURN) {
            if (abPadPressed.tail == 0 && cLastKey != VK_ESCAPE) {
                /* cLastKey is a virtual key: & up, ( down, % left, ' right */
                if (abPadPressed.up == 0 && cLastKey != VK_UP) {
                    if (abPadPressed.down == 0 && cLastKey != VK_DOWN) {
                        /* Left or backspace: one letter back */
                        if (abPadPressed.left == 0 && cLastKey != VK_LEFT && cLastKey != VK_BACK) {
                            if (abPadPressed.right == 0 && cLastKey != VK_RIGHT) {
                                if ((VK_NUMPAD0 < cLastKey && cLastKey < VK_F12) ||
                                    ('@' < cLastKey && cLastKey < '[')) {
                                    /* a-z -> A-Z */
                                    if ('Z' < cLastKey) {
                                        cLastKey -= 32;
                                    }
                                    if (iPasswordCursor != 7 || (uint)(byte)szPasswordEntry[7] != (int)cLastKey) {
                                        SND_PlaySound2D(69, 255);
                                    }
                                    i = iPasswordCursor;
                                    szPasswordEntry[iPasswordCursor] = cLastKey;
                                    if (i < 7) {
                                        iPasswordCursor = i + 1;
                                    }
                                }
                            }
                            else if (iPasswordCursor < 7) {
                                iPasswordCursor++;
                                SND_PlaySound2D(69, 255);
                            }
                        }
                        else if (iPasswordCursor != 0) {
                            iPasswordCursor--;
                            SND_PlaySound2D(69, 255);
                        }
                    }
                    else {
                        pLetter = (byte *)(szPasswordEntry + iPasswordCursor);
                        letter = szPasswordEntry[iPasswordCursor];
                        *pLetter = letter - 1U;
                        if ((byte)(letter - 1U) <= 64) {
                            *pLetter = 90;
                        }
                        SND_PlaySound2D(69, 255);
                    }
                }
                else {
                    pLetter = (byte *)(szPasswordEntry + iPasswordCursor);
                    letter = szPasswordEntry[iPasswordCursor];
                    *pLetter = letter + 1U;
                    if ((byte)(letter + 1U) > 90) {
                        *pLetter = 65;
                    }
                    SND_PlaySound2D(69, 255);
                }
            }
            else {
                item->gob_xpos = 0x280000;
                item->gob_ypos = 0x500000;
                /* Esc or tail: back to the password menu */
                item->mi_text = szPasswordEntry;
                item->gob_currentFrameIndex = 0;
                MNU_DrawTextObject(item);
                item->gob_drawFunc = (ObjectFunc *)MNU_DrawTextObject;
                bPassScreenDrawn = 0;
                ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 1))->mi_flags &= ~MIF_HIDDEN;
                ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 2))->mi_flags &= ~MIF_HIDDEN;
                helpItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 4);
                helpItem->mi_flags |= MIF_HIDDEN;
                helpItem->gob_drawFunc = (ObjectFunc *)MNU_DrawTextObject;
                SND_PlaySound2D(68, 255);
                bTypingPassword = 0;
            }
        }
        else if (PASS_Check(szPasswordEntry) == 0) {
            SND_PlaySound2D(118, 255);
            bWrongPassword = 1;
            /* Show WRONG for 1 second */
            uWrongPasswordUntil = uTimer + 30;
        }
        else {
            M1_StartFromPassword();
            bSfxEnabled = bSavedSfxEnabled;
            bVoiceEnabled = bSavedVoiceEnabled;
            M1_StopLevelMusic(1);
            eExitTransition = ET_FADE;
            bMusicEnabled = bSavedMusicEnabled;
            MNU_RestorePadMap();
            bTypingPassword = 0;
        }
    }
    text = pszWRONG;
    if (bWrongPassword == 0) {
        item->mi_text = szLetter;
        szLetter[1] = 0;
        item->gob_xpos = 0x280000;
        item->gob_ypos = 0x500000;
        for (i = 0; i < 8; i++) {
            /* 0 = letter under the cursor, -1 = the others */
            item->gob_currentFrameIndex = (iPasswordCursor == i) - 1;
            szLetter[0] = szPasswordEntry[i];
            MNU_DrawTextObject(item);
            item->gob_xpos += 0x120000;
        }
    }
    else {
        item->gob_xpos = 0x280000;
        item->gob_ypos = 0x500000;
        item->gob_currentFrameIndex = 0;
        item->mi_text = text;
        MNU_DrawTextObject(item);
    }
    item->mi_text = savedText;
    item->gob_xpos = savedX;
    item->gob_ypos = savedY;
    item->gob_currentFrameIndex = savedFrame;
}

/* 0x40EA90
   Key help under the password */
void MNU_DrawPasswordHelp(MenuItem *obj)
{
    char *text;

    text = pszUpDown;
    obj->gob_xpos = 0x1e0000;
    obj->gob_ypos = 0x780000;
    obj->mi_text = text;
    MNU_DrawTextObject(obj);
    text = pszEnterPassword;
    obj->gob_xpos = 0x820000;
    obj->mi_text = text;
    obj->gob_ypos = 0x780000;
    MNU_DrawTextObject(obj);
    text = pszEnter;
    obj->gob_xpos = 0x1e0000;
    obj->mi_text = text;
    obj->gob_ypos = 0x910000;
    MNU_DrawTextObject(obj);
    text = pszUsePassword;
    obj->gob_xpos = 0x820000;
    obj->mi_text = text;
    obj->gob_ypos = 0x910000;
    MNU_DrawTextObject(obj);
    text = pszEsc;
    obj->gob_xpos = 0x1e0000;
    obj->mi_text = text;
    obj->gob_ypos = 0xaa0000;
    MNU_DrawTextObject(obj);
    text = pszCancel;
    obj->gob_xpos = 0x820000;
    obj->mi_text = text;
    obj->gob_ypos = 0xaa0000;
    MNU_DrawTextObject(obj);
}
