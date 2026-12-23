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
    obj->gob_xpos = GEX_POS(-10);
    obj->gob_ypos = GEX_POS(480);
    obj->tit_startTime = uTimer;
    iTitleBlink = 0xa0000;
    obj->tit_selectedId = 0;
    SND_VoiceAddSituation(VS_TITLE);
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

/* Logo and Gex slide in, one after the other */
static void MNU_TitleAnimate(TitleScreen *obj)
{
    switch (obj->gob_state) {
    case 0:
        if (obj->tit_startTime + 15 <= (int)uTimer) {
            obj->tit_logoY = GEX_POS(300);
            obj->tit_gexY = GEX_POS(SCREEN_HEIGHT);
            obj->tit_gexX = GEX_POS(254);
            obj->tit_gexSlide = GEX_POS(201);
            obj->gob_yAccl = 0;
            obj->gob_xVel = GEX_POS(1);
            obj->gob_state = 1;
        }
        break;
    case 1:
        MNU_TitleDrawLogo(obj);
        if (obj->tit_startTime + 45 <= (int)uTimer) {
            obj->gob_state++;
        }
        break;
    case 2:
        MNU_TitleDrawLogo(obj);
        MNU_TitleDrawGex(obj);
    }
}

/* The two cheats that work in the title screen */
static void MNU_TitleCheckCheats(void)
{
    if (u8CheatToActivate == CHEAT_9) {
        /* imaloserbaby: finishes Planet X and shows the ending gallery */
        abLevelProgress[LV_SCIFI1] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI2] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI3] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI4] |= LVP_FINISHED;
        abLevelProgress[LV_BONUS_7] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI_SL67] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI_SL68] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI_SL69] |= LVP_FINISHED;
        u8CheatToActivate = CHEAT_NONE;
        iGameMode = GM_SEQUENCE;
        bProgressCheatUsed = 1;
    }
    else if (u8CheatToActivate == CHEAT_10) {
        /* partyatroswell: Planet X level select */
        u8CheatToActivate = CHEAT_NONE;
        iCurrentLevel = LV_GRAVE1;
        iGameMode = GM_CHANGE_LEVEL;
        bLevelSelectMode = 1;
        iLevelSelectMenu = 1;
        bProgressCheatUsed = 1;
    }
}

static void MNU_TitleStartDemo(void)
{
    iDemoIndex++;
    if (iDemoIndex > 2) {
        iDemoIndex = 0;
    }
    abPadMap[5] = 6;
    abPadMap[6] = 5;
    iCurrentLevel = aiDemoLevel[iDemoIndex];
    bStartDemo = 1;
    eExitTransition = ET_FADE;
    while (GOB_ResolveLoadObject() == 0) {
    }
    bSfxEnabled = bSavedSfxEnabled;
    bVoiceEnabled = bSavedVoiceEnabled;
    if (bSavedMusicEnabled == 0) {
        SND_StopMusic();
    }
    bMusicEnabled = bSavedMusicEnabled;
}

/* Jump or Enter on a line of the menu */
static void MNU_TitleChoose(int id)
{
    MenuItem *entryItem;
    MenuItem *helpItem;

    switch (id) {
    case 1:
        /* Start */
        M1_StartFromPassword();
        bSfxEnabled = bSavedSfxEnabled;
        bVoiceEnabled = bSavedVoiceEnabled;
        M1_StopLevelMusic(1);
        eExitTransition = ET_FADE;
        bMusicEnabled = bSavedMusicEnabled;
        MNU_RestorePadMap();
        break;
    case 2:
        /* Exit */
        WIN_RequestClose();
        SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
        break;
    case 3:
        /* Password: hide Start and Exit, show the line and the key help */
        ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 1))->mi_flags |= MIF_HIDDEN;
        ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 2))->mi_flags |= MIF_HIDDEN;
        entryItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 3);
        entryItem->gob_drawFunc = (ObjectFunc *)MNU_DrawPasswordEntry;
        helpItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 4);
        helpItem->mi_flags &= ~MIF_HIDDEN;
        helpItem->gob_drawFunc = (ObjectFunc *)MNU_DrawPasswordHelp;
        iPasswordCursor = 0;
        uWrongPasswordUntil = uTimer + 2;
        bPassScreenDrawn = 1;
        bWrongPassword = 0;
        bTypingPassword = 1;
        SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
    }
}

/* 0x40DEF0
   Title screen, draw function of object type 91: logo, menu, cheats, demo after 30 seconds, change to the
   password line */
void MNU_PrintPassScreen(TitleScreen *obj)
{
    int move;

    if (bPassScreenDrawn != 0) {
        return;
    }
    MNU_StirRandom();
    MNU_TitleAnimate(obj);
    if (bLevelSelectMode != 0 && abPadPressed.stop != 0) {
        iGameMode = GM_LEVEL_SELECT;
    }
    move = 0;
    if (abPadPressed.up != 0) {
        move = 0x10;
    }
    else if (abPadPressed.down != 0) {
        move = 0x20;
    }
    if (obj->tit_selectedId != 0 && move != 0) {
        obj->tit_selectedId = MNU_TextCommand(obj->tit_selectedId, move | 4);
        MNU_TextCommand(obj->tit_selectedId, 10);
        SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
    }
    MNU_TitleCheckCheats();
    if (abPadPressed.jump != 0 || cLastKey == VK_RETURN) {
        MNU_TitleChoose(obj->tit_selectedId);
    }
    else if (iPadDirection != 0) {
        nTitleIdleTicks = 0;
    }
    else {
        /* 30 seconds without input: play the next demo */
        nTitleIdleTicks++;
        if (nTitleIdleTicks > 900) {
            MNU_TitleStartDemo();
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
                obj->gob_xpos = obj->tit_gexX - GEX_POS(12);
                obj->gob_last_x = obj->gob_xpos;
                obj->gob_currentFrameIndex = 6;
                obj->gob_ypos = obj->tit_gexY - GEX_POS(148);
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
    obj->gob_xpos = GEX_POS(125);
    obj->gob_last_x = GEX_POS(125);
    obj->gob_currentFrameIndex = 4;
    /* The logo has arrived: show the menu */
    if (logoY <= GEX_POS(85)) {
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
        obj->tit_logoY = logoY - GEX_POS(8);
        obj->gob_ypos = logoY - GEX_POS(8);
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
    obj->gob_ypos = newY - GEX_POS(8);
    if (iCurrentLevel == LV_SCREEN_134) {
        obj->gob_ypos = newY - GEX_POS(24);
    }
    obj->gob_currentFrameIndex = 0;
    obj->gob_xpos = GEX_POS(159);
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_ypos = savedY;
    obj->gob_currentFrameIndex = savedFrame;
    obj->gob_plut = savedPlut;
    if (obj->sp_moveY != 0) {
        obj->gob_ypos = obj->sp_moveY + savedY;
    }
    /* 7 px per tick, starts again after 64 px */
    scroll = obj->sp_scroll + GEX_POS(7);
    obj->sp_scroll = scroll;
    obj->sp_scroll = scroll & 0x3f0000;
}

/* Next or previous letter under the cursor, goes round between A and Z */
static void PasswordChangeLetter(int step)
{
    byte letter;

    letter = szPasswordEntry[iPasswordCursor] + step;
    if (step > 0 && letter > 'Z') {
        letter = 'A';
    }
    if (step < 0 && letter < 'A') {
        letter = 'Z';
    }
    szPasswordEntry[iPasswordCursor] = letter;
    SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
}

/* Esc or tail: back to the password menu */
static void PasswordLeaveEntry(MenuItem *item)
{
    MenuItem *helpItem;

    item->gob_xpos = GEX_POS(40);
    item->gob_ypos = GEX_POS(80);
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
    SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
    bTypingPassword = 0;
}

/* Jump or Enter: start the game from the password, or show WRONG for 1 second */
static void PasswordTry(void)
{
    if (PASS_Check(szPasswordEntry) == 0) {
        SND_PlaySound2D(SFX_HURT, SFX_2D_FULL_VOLUME);
        bWrongPassword = 1;
        uWrongPasswordUntil = uTimer + 30;
        return;
    }
    M1_StartFromPassword();
    bSfxEnabled = bSavedSfxEnabled;
    bVoiceEnabled = bSavedVoiceEnabled;
    M1_StopLevelMusic(1);
    eExitTransition = ET_FADE;
    bMusicEnabled = bSavedMusicEnabled;
    MNU_RestorePadMap();
    bTypingPassword = 0;
}

static void PasswordHandleKeys(MenuItem *item)
{
    /* cLastKey is a virtual key */
    if (abPadPressed.jump != 0 || cLastKey == VK_RETURN) {
        PasswordTry();
    }
    else if (abPadPressed.tail != 0 || cLastKey == VK_ESCAPE) {
        PasswordLeaveEntry(item);
    }
    else if (abPadPressed.up != 0 || cLastKey == VK_UP) {
        PasswordChangeLetter(1);
    }
    else if (abPadPressed.down != 0 || cLastKey == VK_DOWN) {
        PasswordChangeLetter(-1);
    }
    else if (abPadPressed.left != 0 || cLastKey == VK_LEFT || cLastKey == VK_BACK) {
        if (iPasswordCursor != 0) {
            iPasswordCursor--;
            SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        }
    }
    else if (abPadPressed.right != 0 || cLastKey == VK_RIGHT) {
        if (iPasswordCursor < 7) {
            iPasswordCursor++;
            SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        }
    }
    else if ((cLastKey >= 'A' && cLastKey <= 'Z') || (cLastKey >= 'a' && cLastKey <= 'z')) {
        if (cLastKey >= 'a') {
            cLastKey -= 'a' - 'A';
        }
        if (iPasswordCursor != 7 || (byte)szPasswordEntry[7] != cLastKey) {
            SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        }
        szPasswordEntry[iPasswordCursor] = cLastKey;
        if (iPasswordCursor < 7) {
            iPasswordCursor++;
        }
    }
}

/* 0x40E6A0
   Draw function of the password line while typing: keys, cursor, check, WRONG message */
void MNU_DrawPasswordEntry(MenuItem *item)
{
    char szLetter[2];
    char *savedText;
    int savedX;
    int savedY;
    int savedFrame;
    int i;

    savedX = item->gob_xpos;
    savedY = item->gob_ypos;
    savedText = item->mi_text;
    savedFrame = item->gob_currentFrameIndex;
    item->gob_currentFrameIndex = -1;
    /* No keys while WRONG is shown */
    if ((int)uWrongPasswordUntil < (int)uTimer) {
        bWrongPassword = 0;
        PasswordHandleKeys(item);
    }
    item->gob_xpos = GEX_POS(40);
    item->gob_ypos = GEX_POS(80);
    if (bWrongPassword != 0) {
        item->gob_currentFrameIndex = 0;
        item->mi_text = pszWRONG;
        MNU_DrawTextObject(item);
    }
    else {
        szLetter[1] = '\0';
        item->mi_text = szLetter;
        for (i = 0; i < 8; i++) {
            /* 0 = letter under the cursor, -1 = the others */
            item->gob_currentFrameIndex = i == iPasswordCursor ? 0 : -1;
            szLetter[0] = szPasswordEntry[i];
            MNU_DrawTextObject(item);
            item->gob_xpos += GEX_POS(18);
        }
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
    obj->gob_xpos = GEX_POS(30);
    obj->gob_ypos = GEX_POS(120);
    obj->mi_text = text;
    MNU_DrawTextObject(obj);
    text = pszEnterPassword;
    obj->gob_xpos = GEX_POS(130);
    obj->mi_text = text;
    obj->gob_ypos = GEX_POS(120);
    MNU_DrawTextObject(obj);
    text = pszEnter;
    obj->gob_xpos = GEX_POS(30);
    obj->mi_text = text;
    obj->gob_ypos = GEX_POS(145);
    MNU_DrawTextObject(obj);
    text = pszUsePassword;
    obj->gob_xpos = GEX_POS(130);
    obj->mi_text = text;
    obj->gob_ypos = GEX_POS(145);
    MNU_DrawTextObject(obj);
    text = pszEsc;
    obj->gob_xpos = GEX_POS(30);
    obj->mi_text = text;
    obj->gob_ypos = GEX_POS(170);
    MNU_DrawTextObject(obj);
    text = pszCancel;
    obj->gob_xpos = GEX_POS(130);
    obj->mi_text = text;
    obj->gob_ypos = GEX_POS(170);
    MNU_DrawTextObject(obj);
}
