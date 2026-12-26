/* The options screen, level 65 */
#include "gex.h"

/* Which button does what. The screen changes obi_itemId */
typedef struct ButtonItem {
    char obi_button; /* name of the button on the pad */
    int obi_itemId; /* E_OPTIONSITEM, -1 = this button does nothing */
    int obi_padIndex;
    int obi_binding; /* E_BINDING */
} ButtonItem;

static ButtonItem aButtonItems[NUM_ASSIGNABLE_BUTTONS] = {
    {'A', OPTI_TONGUE, PADI_TONGUE, BIND_A}, {'B', OPTI_TAIL, PADI_TAIL, BIND_B}, {'C', OPTI_JUMP, PADI_JUMP, BIND_C},
    {'L', OPTI_RUN, PADI_RUN, BIND_L},       {'R', -1, PADI_RIGHT_SHIFT, BIND_R},
}; /* 0x7C5B8 */

/* 0x5A81C
   Object type 212 init */
void OptionsScreenInit(OptionsScreen *obj, int bRemoved)
{
    int i;

    bBackgroundStatic = 0;
    eExitTransition = ET_FADE;
    for (i = 0; i < COUNT_OF(aOptionsGexAnims); i++) {
        aOptionsGexAnims[i].frame = 0;
    }
    /* Gex dances only to music. (The first select sets another animation) */
    obj->opt_gexAnim = bMusicEnabled != 0 ? OGA_JUMP : OGA_STAND;
    bMusicTestPlaying = 1;
    iQueuedMusicTrack = 0;
    nOptionsVoiceTimer = 0;
}

/* 0x59E20
   Shows the button behind an action. The menu itself always uses the normal buttons */
void MenuItemInitButton(MenuItem *item)
{
    int i;

    for (i = 0; i < COUNT_OF(aButtonItems); i++) {
        if (aButtonItems[i].obi_itemId == item->mi_id && item->mi_text != NULL && item->mi_text[0] != '\0') {
            item->mi_text[0] = aButtonItems[i].obi_button;
        }
    }
    MNU_ResetPadMap();
}

/* The button of the gamepad (SDL_GameControllerButton) behind an action, -1 = none, or the layout shows the 3DO pad */
static int OptionsGetPadButton(const MenuItem *item)
{
    int i;

    if (oSettings.set_eButtonLayout == LAYOUT_3DO || item->mi_text == NULL || item->mi_text[0] == '\0') {
        return -1;
    }
    for (i = 0; i < COUNT_OF(aButtonItems); i++) {
        if (aButtonItems[i].obi_itemId == item->mi_id) {
            return oSettings.set_aPadButtons[aButtonItems[i].obi_binding];
        }
    }
    return -1;
}

/* The button behind an action. mi_text is always the one of the 3DO pad */
const char *OptionsGetButtonText(const MenuItem *item)
{
    int button;

    button = OptionsGetPadButton(item);
    return button >= 0 ? PAD_GetButtonName(button) : item->mi_text;
}

uint OptionsGetButtonColour(const MenuItem *item)
{
    int button;

    button = OptionsGetPadButton(item);
    return button >= 0 ? PAD_GetButtonColour(button) : TEXT_COLOUR_NORMAL;
}

/* 0x59EC8
   Gives the buttons their new meaning */
static void OptionsApplyButtonMap(void)
{
    int action;
    int i;

    for (i = 0; i < COUNT_OF(aButtonItems); i++) {
        switch (aButtonItems[i].obi_itemId) {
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
        abPadMap[aButtonItems[i].obi_padIndex] = action;
    }
}

/* 0x5A5E8
   The action of a button, -1 = none */
static int OptionsFindButtonItem(char button)
{
    int i;

    for (i = 0; i < COUNT_OF(aButtonItems); i++) {
        if (aButtonItems[i].obi_button == button) {
            return aButtonItems[i].obi_itemId;
        }
    }
    return -1;
}

/* 0x5A654 */
static void OptionsSwapButtonItems(int idA, int idB)
{
    int i;

    for (i = 0; i < COUNT_OF(aButtonItems); i++) {
        if (aButtonItems[i].obi_itemId == idA) {
            aButtonItems[i].obi_itemId = idB;
        }
        else if (aButtonItems[i].obi_itemId == idB) {
            aButtonItems[i].obi_itemId = idA;
        }
    }
}

/* 0x5A6DC
   Gives an action another button. The action that had it gets the old one */
static void OptionsAssignButton(int id, char button)
{
    MenuItem *item;
    char oldButton;
    int otherId;

    item = MNU_FindItem(id);
    oldButton = item->mi_text[0];
    if (oldButton == button || oldButton == '\0') {
        return;
    }
    item->mi_text[0] = button;
    otherId = OptionsFindButtonItem(button);
    if (otherId != -1) {
        item = MNU_FindItem(otherId);
        if (item->mi_text[0] != '\0') {
            item->mi_text[0] = oldButton;
        }
    }
    OptionsSwapButtonItems(id, otherId);
}

/* Name of the button that was pressed, 0 = none */
static char OptionsGetPressedButton(void)
{
    if (abPadPressed.tongue != 0) {
        return 'A';
    }
    if (abPadPressed.tail != 0) {
        return 'B';
    }
    if (abPadPressed.jump != 0) {
        return 'C';
    }
    if (abPadPressed.rightShift != 0) {
        return 'R';
    }
    if (abPadPressed.run != 0) {
        return 'L';
    }
    return '\0';
}

/* Leaves the options: back to the title */
static void OptionsExit(void)
{
    OptionsApplyButtonMap();
    oSettings.set_bSfx = bSfxEnabled;
    oSettings.set_bVoice = bVoiceEnabled;
    oSettings.set_bMusic = bMusicEnabled;
    SYS_SaveSettings();
    iGameMode = GM_PLAY_LEVEL;
    iCurrentLevel = LV_TITLE;
    eExitTransition = ET_FADE;
    SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
}

/* Plays the chosen music, then its respawn track */
static void OptionsStartMusic(void)
{
    if (iQueuedMusicTrack == 0) {
        if (bMusicTestPlaying != 0) {
            SND_StopMusic();
        }
        SND_SetMusicTrack(aLevelInfo[aMusicTest[MNU_FindItem(OPTI_MUSIC_TEST)->mi_value].level].music);
        iQueuedMusicTrack = 1;
    }
}

/* Sound, Voice or Music: switch it */
static void OptionsToggleItem(int id)
{
    MenuItem *item;

    item = MNU_FindItem(id);
    item->mi_value = item->mi_value == 0;
    SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
    switch (item->mi_id) {
    case OPTI_SFX:
        bSfxEnabled = item->mi_value;
        break;
    case OPTI_VOICE:
        bVoiceEnabled = item->mi_value;
        break;
    case OPTI_MUSIC:
        if (item->mi_value != 0) {
            bMusicEnabled = 1;
            OptionsStartMusic();
        }
        else {
            SND_StopMusic();
            bMusicEnabled = 0;
            bMusicTestPlaying = 0;
        }
    }
}

/* Music test: left and right choose the level, P plays its music */
static void OptionsMusicTest(int id)
{
    MenuItem *item;

    if (abPadPressed.left != 0 || abPadPressed.right != 0 || abPadPressed.tongue != 0) {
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
    else if (abPadPressed.pause != 0) {
        OptionsStartMusic();
    }
}

static void OptionsMoveTo(OptionsScreen *obj, int id, int sound)
{
    OptionsSelectItem(obj, id);
    OptionsPickGexAnim(obj);
    SND_PlaySound2D(sound, SFX_2D_FULL_VOLUME);
}

/* 0x5A8C4
   Object type 212 doit: moves in the options (E_OPTIONSITEM) and changes them */
void OptionsScreenDoit(OptionsScreen *obj)
{
    char button;
    int id;

    if (iQueuedMusicTrack != 0 && SND_IsMusicQueued() != 0) {
        /* Music test: start the queued track */
        iQueuedMusicTrack = 0;
        SND_SetMusicTrack(aLevelInfo[aMusicTest[MNU_FindItem(OPTI_MUSIC_TEST)->mi_value].level].respawnMusic);
        SND_ResumeMusic();
        bMusicTestPlaying = 1;
    }
    if (obj->opt_idAbove == 0 || obj->opt_idBelow == 0) {
        OptionsSelectItem(obj, obj->opt_selectedId);
        return;
    }
    if (obj->opt_selectedId == OPTI_EXIT &&
        (abPadPressed.pause != 0 || abPadPressed.tongue != 0 || abPadPressed.tail != 0 || abPadPressed.jump != 0)) {
        OptionsExit();
        return;
    }
    if (abPadPressed.stop != 0 && bMusicTestPlaying != 0) {
        bMusicTestPlaying = 0;
        SND_StopMusic();
    }
    if (abPadPressed.up != 0 || abPadPressed.down != 0) {
        OptionsMoveTo(obj, abPadPressed.up != 0 ? obj->opt_idAbove : obj->opt_idBelow, SFX_MENU_MOVE);
        nOptionsVoiceTimer = OPTIONS_VOICE_TICKS;
        return;
    }
    switch (obj->opt_selectedKind) {
    case MIK_ON_OFF:
        if (abPadPressed.left != 0 || abPadPressed.right != 0 || abPadPressed.tongue != 0) {
            OptionsToggleItem(obj->opt_selectedId);
        }
        break;
    case MIK_MUSIC_TEST:
        OptionsMusicTest(obj->opt_selectedId);
        break;
    case MIK_BUTTON:
        button = OptionsGetPressedButton();
        if (button != '\0') {
            OptionsAssignButton(obj->opt_selectedId, button);
            SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
            nOptionsVoiceTimer = 0;
        }
        break;
    case MIK_FIND_BUTTON:
        button = OptionsGetPressedButton();
        id = -1;
        if (button != '\0') {
            id = OptionsFindButtonItem(button);
        }
        else if (abPadPressed.left != 0 || abPadPressed.right != 0) {
            id = OPTI_JUMP;
        }
        if (id != -1) {
            OptionsMoveTo(obj, id, SFX_MENU_SELECT);
        }
        break;
    default:
        break;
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

/* 0x5A4B0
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

/* 0x5A764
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

/* 0x5AF64
   Object type 212 draw: voice comments, the demonstrating Gex and the title text */
void OptionsScreenDraw(OptionsScreen *obj)
{
    OptionsGexAnim *anim;
    GXLoadObject *savedLoadData;
    int savedGroup;
    int savedIndex;
    int savedX;
    int savedY;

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
