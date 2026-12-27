#include "gex.h"

/* The original has no line for the options, although their screen exists. The lines move closer together */
static void MNU_AddOptionsItem(MenuItem *itemStart, MenuItem *itemPassword, MenuItem *itemExit)
{
    MenuItem *itemOptions;
    int lineHeight;

    itemOptions =
        (MenuItem *)GOB_AddObject(OBT_MENU_FONT, itemExit->gob_xpos, itemExit->gob_ypos, itemExit->gob_objectLoadData);
    if (itemOptions == NULL) {
        return;
    }
    /* Into the layer of the other lines */
    LST_DetachNode(&itemOptions->gob_node);
    itemOptions->gob_flags = itemExit->gob_flags;
    LST_AddNode(&alstActiveObjs[itemExit->gob_flags & OB_LAYER_MASK], &itemOptions->gob_node);
    itemOptions->mi_id = TITLE_OPTIONS;
    itemOptions->mi_kind = itemExit->mi_kind;
    itemOptions->mi_flags = itemExit->mi_flags;
    itemOptions->mi_text = "Options";
    itemOptions->mi_idAbove = TITLE_PASSWORD;
    itemOptions->mi_idBelow = TITLE_EXIT;
    itemPassword->mi_idBelow = TITLE_OPTIONS;
    itemExit->mi_idAbove = TITLE_OPTIONS;
    lineHeight = GEX_POS(20);
    itemStart->gob_ypos -= GEX_POS(2);
    itemPassword->gob_ypos = itemStart->gob_ypos + lineHeight;
    itemOptions->gob_ypos = itemPassword->gob_ypos + lineHeight;
    itemExit->gob_ypos = itemOptions->gob_ypos + lineHeight;
}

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
    strncpy(szPasswordEntry, "AAAAAAAA", PASSWORD_LENGTH + 1);
    PlayerInitData();
    obj->gob_xpos = GEX_POS(-10);
    obj->gob_ypos = GEX_POS(480);
    obj->tit_startTime = uTimer;
    iTitleBlink = FIXED(10);
    obj->tit_selectedId = 0;
    SND_VoiceAddSituation(VS_TITLE);
    MNU_SaveAndResetPadMap();
    /* In the level file Password is text 2 and Exit text 3: they change places here */
    itemStart = MNU_FindItem(1);
    itemStart->mi_flags |= MIF_HIDDEN;
    itemStart->mi_text = pszStart;
    itemPassword = MNU_FindItem(2);
    itemPassword->mi_flags |= MIF_HIDDEN;
    itemPassword->mi_text = pszPassword;
    itemExit = MNU_FindItem(3);
    itemExit->mi_flags |= MIF_HIDDEN;
    itemExit->mi_text = pszExit;
    itemPassword->mi_id = TITLE_PASSWORD;
    itemExit->mi_id = TITLE_EXIT;
    /* Start, Password, Exit from top to bottom */
    itemStart->mi_idAbove = TITLE_EXIT;
    itemStart->mi_idBelow = TITLE_PASSWORD;
    itemPassword->mi_idAbove = TITLE_START;
    itemPassword->mi_idBelow = TITLE_EXIT;
    itemExit->mi_idAbove = TITLE_PASSWORD;
    itemExit->mi_idBelow = TITLE_START;
    /* Recordings of the original do not have the new line */
    if (bTrace == 0) {
        MNU_AddOptionsItem(itemStart, itemPassword, itemExit);
    }
}

/* 0x40DEE0
   Unimplemented menu: empty */
void MNU_UnimpMenu(GXObject *obj)
{
}

/* Applies the password and leaves the title. Sound and music as the player had set them */
static void MNU_TitleStartGame(void)
{
    M1_StartFromPassword();
    bSfxEnabled = bSavedSfxEnabled;
    bVoiceEnabled = bSavedVoiceEnabled;
    M1_StopLevelMusic(1);
    eExitTransition = ET_FADE;
    bMusicEnabled = bSavedMusicEnabled;
    MNU_RestorePadMap();
}

static void MNU_ShowItem(int id)
{
    MenuItem *item;

    item = MNU_FindItem(id);
    if (item != NULL) {
        item->mi_flags &= ~MIF_HIDDEN;
        item->gob_currentFrameIndex = MENU_NORMAL;
    }
}

static void MNU_HideItem(int id)
{
    MenuItem *item;

    item = MNU_FindItem(id);
    if (item != NULL) {
        item->mi_flags |= MIF_HIDDEN;
    }
}

/* Logo and Gex slide in, one after the other */
static void MNU_TitleAnimate(TitleScreen *obj)
{
    switch (obj->gob_state) {
    case TTS_WAIT:
        if (obj->tit_startTime + TICKS_PER_SECOND / 2 <= (int)uTimer) {
            obj->tit_logoY = GEX_POS(300);
            obj->tit_gexY = GEX_POS(SCREEN_HEIGHT);
            obj->tit_gexX = GEX_POS(254);
            obj->tit_gexSlide = GEX_POS(201);
            obj->gob_yAccl = 0;
            obj->gob_xVel = GEX_POS(1);
            obj->gob_state = TTS_LOGO;
        }
        break;
    case TTS_LOGO:
        MNU_TitleDrawLogo(obj);
        if (obj->tit_startTime + TICKS_PER_SECOND * 3 / 2 <= (int)uTimer) {
            obj->gob_state = TTS_LOGO_AND_GEX;
        }
        break;
    case TTS_LOGO_AND_GEX:
        MNU_TitleDrawLogo(obj);
        MNU_TitleDrawGex(obj);
    }
}

/* The two cheats that work in the title screen */
static void MNU_TitleCheckCheats(void)
{
    if (u8CheatToActivate == CHEAT_FINISH_PLANET_X) {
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
    else if (u8CheatToActivate == CHEAT_PLANET_X_SELECT) {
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
    if (iDemoIndex >= NUM_DEMOS) {
        iDemoIndex = 0;
    }
    abPadMap[PADI_JUMP] = PADI_TAIL;
    abPadMap[PADI_TAIL] = PADI_JUMP;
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
    case TITLE_START:
        MNU_TitleStartGame();
        break;
    case TITLE_EXIT:
        WIN_RequestClose();
        SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
        break;
    case TITLE_OPTIONS:
        iCurrentLevel = LV_OPTIONS_SCREEN;
        iGameMode = GM_PLAY_LEVEL;
        eExitTransition = ET_FADE;
        SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
        break;
    case TITLE_PASSWORD:
        /* Hide the other lines, show the password line and the key help */
        MNU_HideItem(TITLE_START);
        MNU_HideItem(TITLE_OPTIONS);
        MNU_HideItem(TITLE_EXIT);
        entryItem = MNU_FindItem(TITLE_PASSWORD);
        entryItem->gob_drawFunc = (ObjectFunc *)MNU_DrawPasswordEntry;
        helpItem = MNU_FindItem(TITLE_PASSWORD_HELP);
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
    int neighbour;

    if (bPassScreenDrawn != 0) {
        return;
    }
    MNU_StirRandom();
    MNU_TitleAnimate(obj);
    if (bLevelSelectMode != 0 && abPadPressed.stop != 0) {
        iGameMode = GM_LEVEL_SELECT;
    }
    neighbour = 0;
    if (abPadPressed.up != 0) {
        neighbour = MTC_GET_ABOVE;
    }
    else if (abPadPressed.down != 0) {
        neighbour = MTC_GET_BELOW;
    }
    if (obj->tit_selectedId != 0 && neighbour != 0) {
        obj->tit_selectedId = MNU_TextCommand(obj->tit_selectedId, MTC_DESELECT | neighbour);
        MNU_TextCommand(obj->tit_selectedId, MTC_SELECT | MTC_RESET_COLOURS);
        SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
    }
    MNU_TitleCheckCheats();
    if (abPadPressed.jump != 0 || iLastKey == KEY_ENTER) {
        MNU_TitleChoose(obj->tit_selectedId);
    }
    else if (iPadDirection != 0) {
        nTitleIdleTicks = 0;
    }
    else {
        nTitleIdleTicks++;
        if (nTitleIdleTicks > 30 * TICKS_PER_SECOND) {
            MNU_TitleStartDemo();
        }
    }
}

/* 0x40E2F0
   Title: Gex slides in from the right, then winks once */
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
    obj->gob_currentFrameIndex = TITLE_FRAME_GEX;
    obj->gob_xpos = obj->tit_gexX + obj->tit_gexSlide;
    obj->gob_ypos = obj->tit_gexY;
    obj->gob_last_y = obj->tit_gexY;
    GOB_DisplayObject((GXObject *)obj);
    if (obj->tit_gexSlide > 0) {
        obj->tit_gexSlide /= 4;
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
        obj->gob_last_x = savedLastX;
        obj->gob_last_y = savedLastY;
        obj->gob_currentFrameIndex = savedFrame;
    }
    else if (iTitleBlink != 0) {
        /* Half a step per tick; the eye is closed in the last 2 steps */
        if (iTitleBlink <= FIXED(2)) {
            obj->gob_xpos = obj->tit_gexX - GEX_POS(12);
            obj->gob_last_x = obj->gob_xpos;
            obj->gob_currentFrameIndex = TITLE_FRAME_CLOSED_EYE;
            obj->gob_ypos = obj->tit_gexY - GEX_POS(148);
            obj->gob_last_y = obj->gob_ypos;
            GOB_DisplayObject((GXObject *)obj);
        }
        iTitleBlink -= FIXED(1) / 2;
    }
}

/* 0x40E3F0
   Title: the GEX logo rises; when it is up, the 3 menu texts appear */
void MNU_TitleDrawLogo(TitleScreen *obj)
{
    MenuItem *itemStart;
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
    obj->gob_ypos = obj->tit_logoY;
    obj->gob_last_y = obj->tit_logoY;
    obj->gob_xpos = GEX_POS(125);
    obj->gob_last_x = GEX_POS(125);
    obj->gob_currentFrameIndex = TITLE_FRAME_LOGO;
    if (obj->tit_logoY > GEX_POS(85)) {
        /* Still rising */
        obj->tit_logoY -= GEX_POS(8);
        obj->gob_ypos = obj->tit_logoY;
    }
    else {
        itemStart = MNU_FindItem(TITLE_START);
        if (bTitleMenuShown == 0) {
            bTitleMenuShown = 1;
            itemStart->mi_flags &= ~MIF_HIDDEN;
            itemStart->gob_currentFrameIndex = MENU_SELECTED;
            MNU_TextCommand(TITLE_START, MTC_RESET_COLOURS);
            obj->tit_selectedId = TITLE_START;
            MNU_ShowItem(TITLE_EXIT);
            MNU_ShowItem(TITLE_OPTIONS);
            MNU_ShowItem(TITLE_PASSWORD);
        }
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
    int savedFrame;
    void *savedPlut;
    ushort *src;
    ushort *plut;
    ushort *ring;
    ushort color;
    int n;
    int i;

    src = GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_currentFrameGroup, 0)->gxfrm_images[0]->gximg_plut;
    plut = GOB_StartWorkPlut(obj);
    plut[0] = src[0];
    if (obj->sp_bFirstDraw != 0) {
        /* Start with the palette of the picture */
        obj->sp_bFirstDraw = 0;
        for (i = 1; i < 16; i++) {
            plut[i] = src[i];
        }
    }
    else {
        /* Two rings of 6 colours (odd and even ones), each moves on by one place */
        for (n = 0; n < 2; n++) {
            ring = &plut[1 + n];
            color = ring[10];
            for (i = 10; i > 0; i -= 2) {
                ring[i] = ring[i - 2];
            }
            ring[0] = color;
        }
    }
    savedPlut = obj->gob_plut;
    savedY = obj->gob_ypos;
    savedFrame = obj->gob_currentFrameIndex;
    obj->gob_plut = plut;
    obj->gob_ypos = savedY - obj->sp_scroll - (iCurrentLevel == LV_SCREEN_134 ? GEX_POS(24) : GEX_POS(8));
    obj->gob_currentFrameIndex = 0;
    obj->gob_xpos = GEX_POS(159);
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_ypos = savedY;
    obj->gob_currentFrameIndex = savedFrame;
    obj->gob_plut = savedPlut;
    if (obj->sp_moveY != 0) {
        obj->gob_ypos = savedY + obj->sp_moveY;
    }
    /* 7 px per tick, repeats after 64 px */
    obj->sp_scroll = (obj->sp_scroll + GEX_POS(7)) & GEX_POS(63);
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
    item->gob_currentFrameIndex = MENU_SELECTED;
    MNU_DrawTextObject(item);
    item->gob_drawFunc = (ObjectFunc *)MNU_DrawTextObject;
    bPassScreenDrawn = 0;
    MNU_ShowItem(TITLE_START);
    MNU_ShowItem(TITLE_OPTIONS);
    MNU_ShowItem(TITLE_EXIT);
    helpItem = MNU_FindItem(TITLE_PASSWORD_HELP);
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
        uWrongPasswordUntil = uTimer + TICKS_PER_SECOND;
        return;
    }
    MNU_TitleStartGame();
    bTypingPassword = 0;
}

static void PasswordHandleKeys(MenuItem *item)
{
    /* iLastKey is a virtual key */
    if (abPadPressed.jump != 0 || iLastKey == KEY_ENTER) {
        PasswordTry();
    }
    else if (abPadPressed.tail != 0 || iLastKey == KEY_ESCAPE) {
        PasswordLeaveEntry(item);
    }
    else if (abPadPressed.up != 0 || iLastKey == KEY_UP) {
        PasswordChangeLetter(1);
    }
    else if (abPadPressed.down != 0 || iLastKey == KEY_DOWN) {
        PasswordChangeLetter(-1);
    }
    else if (abPadPressed.left != 0 || iLastKey == KEY_LEFT || iLastKey == KEY_BACKSPACE) {
        if (iPasswordCursor != 0) {
            iPasswordCursor--;
            SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        }
    }
    else if (abPadPressed.right != 0 || iLastKey == KEY_RIGHT) {
        if (iPasswordCursor < PASSWORD_LENGTH - 1) {
            iPasswordCursor++;
            SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        }
    }
    else if ((iLastKey >= 'A' && iLastKey <= 'Z') || (iLastKey >= 'a' && iLastKey <= 'z')) {
        if (iLastKey >= 'a') {
            iLastKey -= 'a' - 'A';
        }
        /* No sound when the last letter stays the same */
        if (iPasswordCursor != PASSWORD_LENGTH - 1 || (byte)szPasswordEntry[PASSWORD_LENGTH - 1] != iLastKey) {
            SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        }
        szPasswordEntry[iPasswordCursor] = iLastKey;
        if (iPasswordCursor < PASSWORD_LENGTH - 1) {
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
    item->gob_currentFrameIndex = MENU_NORMAL;
    /* No keys while WRONG is shown */
    if ((int)uWrongPasswordUntil < (int)uTimer) {
        bWrongPassword = 0;
        PasswordHandleKeys(item);
    }
    item->gob_xpos = GEX_POS(40);
    item->gob_ypos = GEX_POS(80);
    if (bWrongPassword != 0) {
        item->gob_currentFrameIndex = MENU_SELECTED;
        item->mi_text = pszWRONG;
        MNU_DrawTextObject(item);
    }
    else {
        szLetter[1] = '\0';
        item->mi_text = szLetter;
        for (i = 0; i < PASSWORD_LENGTH; i++) {
            item->gob_currentFrameIndex = i == iPasswordCursor ? MENU_SELECTED : MENU_NORMAL;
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

static void MNU_DrawHelpText(MenuItem *item, int x, int y, char *text)
{
    item->gob_xpos = GEX_POS(x);
    item->gob_ypos = GEX_POS(y);
    item->mi_text = text;
    MNU_DrawTextObject(item);
}

/* The key, or the button of the gamepad that does the same */
static void MNU_DrawHelpKey(MenuItem *item, int x, int y, char *key, int binding)
{
    if (!PAD_IsGamepadUsed()) {
        MNU_DrawHelpText(item, x, y, key);
    }
    else if ((item->mi_flags & MIF_HIDDEN) == 0) {
        TXT_DrawObjectFontString(GEX_POS(x), GEX_POS(y), FONT_SMALL, item->mi_id, OBT_MENU_FONT, -1,
                                 PAD_GetBindingName(binding), NULL, PAD_GetBindingColour(binding));
    }
}

/* 0x40EA90
   Key help under the password */
void MNU_DrawPasswordHelp(MenuItem *obj)
{
    MNU_DrawHelpText(obj, 30, 120, pszUpDown);
    MNU_DrawHelpText(obj, 130, 120, pszEnterPassword);
    MNU_DrawHelpKey(obj, 30, 145, pszEnter, BIND_JUMP);
    MNU_DrawHelpText(obj, 130, 145, pszUsePassword);
    MNU_DrawHelpKey(obj, 30, 170, pszEsc, BIND_WHIP);
    MNU_DrawHelpText(obj, 130, 170, pszCancel);
}
