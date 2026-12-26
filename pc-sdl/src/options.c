/* The options screen, level 65 (GEX115.LEV). It is in the files of the PC game, but nothing leads there: the PC version has
   dialogs of Windows instead. Here the title menu opens it, and it changes the real settings */
#include "gex.h"

/* 0x40C4D0
   Object type 212 init */
void OptionsScreenInit(OptionsScreen *obj, int bRemoved)
{
    int i;

    bMusicTestUsed = 0;
    bBackgroundStatic = 0;
    eExitTransition = ET_FADE;
    for (i = 0; i < COUNT_OF(aOptionsGexAnims); i++) {
        aOptionsGexAnims[i].frame = 0;
    }
    /* Gex dances only to music. (The first select sets another animation) */
    obj->opt_gexAnim = bSavedMusicEnabled != 0 ? OGA_JUMP : OGA_STAND;
    bMusicTestPlaying = 1;
    iQueuedMusicTrack = 0;
    nOptionsVoiceTimer = 0;
}

/* Leaves the options: saves them, back to the title */
static void OptionsExit(void)
{
    oSettings.set_bSfx = bSavedSfxEnabled;
    oSettings.set_bVoice = bSavedVoiceEnabled;
    oSettings.set_bMusic = bSavedMusicEnabled;
    SYS_SaveSettings();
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
    oSettings.set_bSfx = bSavedSfxEnabled;
    oSettings.set_bVoice = bSavedVoiceEnabled;
    oSettings.set_bMusic = bSavedMusicEnabled;
    SND_ApplySettings();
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

/* What the button of an item does, -1 = the item has no button */
static int OptionsGetBinding(int id)
{
    switch (id) {
    case OPTI_TONGUE:
    case OPTI_HURL:
        return BIND_LASH;
    case OPTI_TAIL:
        return BIND_WHIP;
    case OPTI_JUMP:
        return BIND_JUMP;
    case OPTI_RUN:
        return BIND_RUN;
    default:
        return -1;
    }
}

/* The colour of the name of the button */
uint OptionsGetButtonColour(const MenuItem *item)
{
    int binding;

    binding = OptionsGetBinding(item->mi_id);
    return binding >= 0 ? PAD_GetBindingColour(binding) : TEXT_COLOUR_NORMAL;
}

/* Shows the key or the button of the gamepad behind each action */
static void OptionsShowButtons(void)
{
    static const int aButtonItems[] = {OPTI_TONGUE, OPTI_TAIL, OPTI_JUMP, OPTI_RUN};
    MenuItem *item;
    int i;

    for (i = 0; i < COUNT_OF(aButtonItems); i++) {
        item = MNU_FindItem(aButtonItems[i]);
        if (item != NULL) {
            item->mi_text = PAD_GetBindingName(OptionsGetBinding(aButtonItems[i]));
        }
    }
}

/* 0x40C540
   Object type 212 doit: moves in the options (E_OPTIONSITEM) and changes them */
void OptionsScreenDoit(OptionsScreen *obj)
{
    OptionsShowButtons();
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
    else if (iLastKey == KEY_ESCAPE ||
             (obj->opt_selectedId == OPTI_EXIT && (abPadPressed.jump != 0 || iLastKey == KEY_ENTER))) {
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
    else if (obj->opt_selectedKind == MIK_BUTTON && PAD_BindPressed(OptionsGetBinding(obj->opt_selectedId))) {
        SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
        nOptionsVoiceTimer = 0;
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
    TXT_DrawObjectFontString(obj->gob_xpos, obj->gob_ypos, FONT_LARGE, 0, OBT_OPTIONS_SCREEN, -1, obj->opt_title, NULL,
                             TEXT_COLOUR_NORMAL);
}
