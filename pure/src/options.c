#include "gex.h"

/* 0x40C4D0
   Object type 212 init: options screen in level 65 (GEX115.LEV). Nothing in the PC game leads there */
void OptionsScreenInit(OptionsScreen *obj)
{
    int i;

    bMusicTestUsed = 0;
    bBackgroundStatic = 0;
    eExitTransition = ET_FADE;
    for (i = 0; i < _countof(aOptionsGexAnims); i++) {
        aOptionsGexAnims[i].frame = 0;
    }
    /* Gex dances only to music. (The first select sets another animation) */
    obj->opt_gexAnim = bSavedMusicEnabled != 0 ? OGA_JUMP : OGA_STAND;
    bMusicTestPlaying = 1;
    iQueuedMusicTrack = 0;
    nOptionsVoiceTimer = 0;
}

/* Leaves the options: apply the buttons, restore the sound settings, back to the title */
static void OptionsExit(void)
{
    OptionsApplyButtonMap();
    iGameMode = GM_PLAY_LEVEL;
    eExitTransition = ET_FADE;
    iCurrentLevel = LV_TITLE;
    SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
    bSfxEnabled = bSavedSfxEnabled;
    bVoiceEnabled = bSavedVoiceEnabled;
    if (bMusicTestUsed != 0) {
        M1_StopLevelMusic(1);
    }
    bMusicEnabled = bSavedMusicEnabled;
}

/* Left/right on Sound, Voice or Music: switch it */
static void OptionsToggleItem(int id)
{
    MenuItem *item;

    item = MNU_FindItem(id);
    item->mi_value = item->mi_value == 0;
    SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
    switch (item->mi_id) {
    case OPTI_SFX:
        bSavedSfxEnabled = item->mi_value;
        break;
    case OPTI_MUSIC:
        if (item->mi_value != 0) {
            /* The result is not used */
            MNU_FindItem(OPTI_MUSIC_TEST);
        }
        bSavedMusicEnabled = item->mi_value;
        break;
    case OPTI_VOICE:
        bSavedVoiceEnabled = item->mi_value;
    }
}

/* Music test: left/right choose the level, jump plays its music and then its respawn track */
static void OptionsMusicTest(int id)
{
    MenuItem *item;
    int level;
    int track;

    if (abPadPressed.left != 0 || abPadPressed.right != 0) {
        item = MNU_FindItem(id);
        item->mi_value += abPadPressed.left != 0 ? -1 : 1;
        if (item->mi_value < 0) {
            item->mi_value = NUM_MUSIC_TESTS - 1;
        }
        else if (item->mi_value >= NUM_MUSIC_TESTS) {
            item->mi_value = 0;
        }
        SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
    }
    else if (abPadPressed.jump != 0) {
        item = MNU_FindItem(OPTI_MUSIC_TEST);
        if (iQueuedMusicTrack != 0) {
            return;
        }
        level = aMusicTest[item->mi_value].level;
        track = aLevelInfo[level].music;
        if (bMusicTestPlaying != 0) {
            SND_StopMusic();
        }
        SND_SetMusicTrack(track);
        bMusicTestUsed = 1;
        iQueuedMusicTrack = aLevelInfo[level].respawnMusic;
    }
}

/* Controls: give the pressed button to this action */
static void OptionsChooseButton(int id)
{
    char *glyph;

    if (abPadPressed.tongue != 0) {
        glyph = szPadTriangle;
    }
    else if (abPadPressed.jump != 0) {
        glyph = szPadCircle;
    }
    else if (abPadPressed.tail != 0) {
        glyph = szPadCross;
    }
    else if (abPadPressed.rightShift != 0) {
        glyph = szPadR1;
    }
    else if (abPadPressed.run != 0) {
        glyph = szPadL1;
    }
    else if (abPadPressed.extra12 != 0) {
        glyph = szPadSquare;
    }
    else if (abPadPressed.extra14 != 0) {
        glyph = szPadR2;
    }
    else if (abPadPressed.extra13 != 0) {
        glyph = szPadL2;
    }
    else {
        return;
    }
    OptionsAssignButton(id, glyph);
    SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
    nOptionsVoiceTimer = 0;
}

/* 0x40C540
   Object type 212 doit: moves in the options (E_OPTIONSITEM) and changes them */
void OptionsScreenDoit(OptionsScreen *obj)
{
    if (iQueuedMusicTrack != 0 && SND_MusicReady() != 0) {
        /* Music test: start the queued track */
        SND_SetMusicTrack(iQueuedMusicTrack);
        iQueuedMusicTrack = 0;
        SND_ResumeMusic();
        bMusicTestPlaying = 1;
    }
    if (obj->opt_idAbove == 0 || obj->opt_idBelow == 0) {
        OptionsSelectItem(obj, obj->opt_selectedId);
    }
    else if (obj->opt_selectedId == OPTI_EXIT && abPadPressed.jump != 0) {
        OptionsExit();
    }
    else if (abPadPressed.up != 0 || abPadPressed.down != 0) {
        OptionsSelectItem(obj, abPadPressed.up != 0 ? obj->opt_idAbove : obj->opt_idBelow);
        OptionsPickGexAnim(obj);
        SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        nOptionsVoiceTimer = OPTIONS_VOICE_TICKS;
    }
    else if (obj->opt_selectedKind == MIK_ON_OFF) {
        if (abPadPressed.left != 0 || abPadPressed.right != 0) {
            OptionsToggleItem(obj->opt_selectedId);
        }
    }
    else if (obj->opt_selectedKind == MIK_MUSIC_TEST) {
        OptionsMusicTest(obj->opt_selectedId);
    }
    else if (obj->opt_selectedKind == MIK_BUTTON) {
        OptionsChooseButton(obj->opt_selectedId);
    }
}

/* 0x40C940
   Writes the chosen buttons into abPadMap (used by RemapInputBits) */
void OptionsApplyButtonMap(void)
{
    byte action;
    int i;

    for (i = 0; i < _countof(aOptionsButtons); i++) {
        switch (aOptionsButtons[i].itemId) {
        case OPTI_TONGUE:
        case OPTI_HURL:
            action = PADI_TONGUE;
            break;
        case OPTI_TAIL:
            action = PADI_TAIL;
            break;
        case OPTI_JUMP:
            action = PADI_JUMP;
            break;
        case OPTI_RUN:
            action = PADI_RUN;
            break;
        default:
            action = PADI_RIGHT_SHIFT;
        }
        abPadMap[aOptionsButtons[i].padIndex] = action;
    }
}

/* Lights a text of the options screen and the text that belongs to it */
static MenuItem *OptionsMarkItem(int id, int frame)
{
    MenuItem *item;

    item = MNU_FindItem(id);
    item->gob_currentFrameIndex = frame;
    if (item->mi_linkedId > 0) {
        MNU_FindItem(item->mi_linkedId)->gob_currentFrameIndex = frame;
        if (id == OPTI_TONGUE) {
            MNU_FindItem(OPTI_TONGUE_LINE_2)->gob_currentFrameIndex = frame;
        }
    }
    return item;
}

/* 0x40CA70
   Moves the marker of the options screen to item id and lights the item and its linked text */
void OptionsSelectItem(OptionsScreen *obj, int id)
{
    MenuItem *item;
    int y;

    OptionsMarkItem(obj->opt_selectedId, MENU_NORMAL);
    item = OptionsMarkItem(id, MENU_SELECTED);
    obj->opt_idAbove = item->mi_idAbove;
    obj->opt_idBelow = item->mi_idBelow;
    obj->opt_selectedKind = item->mi_kind;
    obj->opt_selectedId = id;
    y = item->gob_ypos;
    if (id == OPTI_TONGUE) {
        /* Between its two lines */
        y -= GEX_POS(6);
    }
    MNU_FindItem(OPTI_CURSOR)->gob_ypos = y;
    uMenuTextColorPhase = 0;
}

/* 0x40CB70
   Gives a controller button to an action and swaps it with the action that had it */
void OptionsAssignButton(int id, char *glyph)
{
    MenuItem *item;
    MenuItem *otherItem;
    char *oldGlyph;
    int slot;
    int otherSlot;
    int otherId;

    item = MNU_FindItem(id);
    oldGlyph = item->mi_text;
    DEBUG_PrintToDebugger("Trying to make index %d (button %s) be button %s\n", id, oldGlyph, glyph);
    DEBUG_PrintToDebugger("Active gob = %x\n", item);
    if (strcmp(oldGlyph, glyph) != 0) {
        item->mi_text = glyph;
        for (slot = 0; slot < NUM_OPTIONS_BUTTONS; slot++) {
            if (aOptionsButtons[slot].itemId == id) {
                break;
            }
        }
        for (otherSlot = 0; otherSlot < NUM_OPTIONS_BUTTONS; otherSlot++) {
            if (strcmp(aOptionsButtons[otherSlot].glyph, glyph) == 0) {
                break;
            }
        }
        otherId = aOptionsButtons[otherSlot].itemId;
        if (otherId != -1) {
            /* The action that had this button gets the old one */
            otherItem = MNU_FindItem(otherId);
            DEBUG_PrintToDebugger("Found button %s\n", otherItem->mi_text);
            otherItem->mi_text = oldGlyph;
        }
        aOptionsButtons[otherSlot].itemId = aOptionsButtons[slot].itemId;
        aOptionsButtons[slot].itemId = otherId;
    }
}

/* 0x40CCA0
   Options screen: the animation of the small Gex depends on the selected item */
void OptionsPickGexAnim(OptionsScreen *obj)
{
    int oldAnim;

    oldAnim = obj->opt_gexAnim;
    switch (obj->opt_selectedId) {
    case OPTI_JUMP:
        obj->opt_gexAnim = OGA_JUMP;
        break;
    case OPTI_TAIL:
        obj->opt_gexAnim = OGA_TAIL;
        break;
    case OPTI_TONGUE:
        obj->opt_gexAnim = OGA_TONGUE;
        break;
    case OPTI_HURL:
        obj->opt_gexAnim = OGA_HURL;
        break;
    case OPTI_RUN:
        obj->opt_gexAnim = OGA_RUN;
        break;
    default:
        obj->opt_gexAnim = OGA_STAND;
    }
    if (oldAnim != obj->opt_gexAnim) {
        aOptionsGexAnims[obj->opt_gexAnim].frame = 0;
    }
}

/* Gex talks about the selected control */
static void OptionsTalk(OptionsScreen *obj)
{
    int vsit;

    if (obj->opt_selectedKind == MIK_BUTTON) {
        switch (obj->opt_selectedId) {
        case OPTI_TONGUE:
        case OPTI_HURL:
            /* One of two, by chance */
            vsit =
                FIXED_INT(aOptionsGexAnims[obj->opt_gexAnim].frame) % 2 == 0 ? VS_OPTIONS_TONGUE_2 : VS_OPTIONS_TONGUE;
            break;
        case OPTI_TAIL:
            vsit = VS_OPTIONS_TAIL;
            break;
        case OPTI_JUMP:
            vsit = VS_OPTIONS_JUMP;
            break;
        case OPTI_RUN:
            vsit = VS_OPTIONS_RUN;
            break;
        default:
            /* No other id exists; the original would use an undefined value */
            return;
        }
    }
    else {
        vsit = VS_TAIL_BOUNCE;
    }
    if (vsit != iOptionsLastVoice) {
        SND_VoiceClearPool();
        iOptionsLastVoice = vsit;
    }
    SND_VoiceAddSituation(vsit);
    SND_VoicePlay(vsit);
}

/* 0x40CD30
   Object type 212 draw: voice comments, the demonstrating Gex and the title text */
void OptionsScreenDraw(OptionsScreen *obj)
{
    OptionsGexAnim *anim;
    GXLoadObject *savedLoadData;
    int savedGroup;
    int savedIndex;
    int savedX;
    int savedY;

    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    if (nOptionsVoiceTimer < OPTIONS_VOICE_TICKS) {
        nOptionsVoiceTimer++;
    }
    else {
        OptionsTalk(obj);
        nOptionsVoiceTimer = 0;
    }
    /* Gex shows the selected move */
    savedGroup = obj->gob_currentFrameGroup;
    savedIndex = obj->gob_currentFrameIndex;
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedLoadData = obj->gob_objectLoadData;
    anim = &aOptionsGexAnims[obj->opt_gexAnim];
    obj->gob_objectLoadData = pPlayerObjectLoadData;
    obj->gob_currentFrameGroup = anim->group;
    obj->gob_currentFrameIndex = FIXED_INT(anim->frame);
    obj->gob_xpos = GEX_POS(255);
    obj->gob_ypos = GEX_POS(200);
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_objectLoadData = savedLoadData;
    obj->gob_currentFrameGroup = savedGroup;
    obj->gob_currentFrameIndex = savedIndex;
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    anim->frame += anim->speed;
    if (FIXED_INT(anim->frame) > anim->lastFrame) {
        anim->frame = 0;
    }
    TXT_DrawObjectFontString(obj->gob_xpos, obj->gob_ypos, FONT_LARGE, 0, OBT_OPTIONS_SCREEN, -1, obj->opt_title, NULL);
}
