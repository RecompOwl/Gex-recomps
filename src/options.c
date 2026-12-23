#include "gex.h"

/* 0x40C4D0
   Object type 212 init: options screen in level 65 (GEX115.LEV). Nothing in the PC game leads there */
void OptionsScreenInit(OptionsScreen *obj)
{
    int *pFrame;
    int musicOn;

    bMusicTestUsed = 0;
    bBackgroundStatic = 0;
    eExitTransition = ET_FADE;
    obj->opt_gexAnim = 0;
    pFrame = &aOptionsGexAnims[0].frame;
    do {
        *pFrame = 0;
        musicOn = bSavedMusicEnabled;
        pFrame += 4;
    } while (pFrame < &aOptionsGexAnims[6].frame);
    obj->opt_gexAnim = 1;
    if (musicOn == 0) {
        obj->opt_gexAnim = 0;
    }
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

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id);
    item->mi_value = item->mi_value == 0;
    SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
    switch (item->mi_id) {
    case 2:
        bSavedSfxEnabled = item->mi_value;
        break;
    case 4:
        if (item->mi_value != 0) {
            /* The result is not used */
            GOB_FindByTypeAndId(OBT_MENU_FONT, 8);
        }
        bSavedMusicEnabled = item->mi_value;
        break;
    case 6:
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
        item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id);
        item->mi_value += abPadPressed.left != 0 ? -1 : 1;
        if (item->mi_value < 0) {
            item->mi_value = 19;
        }
        else if (item->mi_value > 19) {
            item->mi_value = 0;
        }
        SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
    }
    else if (abPadPressed.jump != 0) {
        item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 8);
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
   Object type 212 doit: item ids: 2 sfx, 4 music, 6 voice, 8 music test, 0xC tongue, 0xE tail, 0x10 jump, 0x12
   run, 0x15 exit, 0x70 hurl */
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
    else if (obj->opt_selectedId == 21 && abPadPressed.jump != 0) {
        OptionsExit();
    }
    else if (abPadPressed.up != 0 || abPadPressed.down != 0) {
        OptionsSelectItem(obj, abPadPressed.up != 0 ? obj->opt_idAbove : obj->opt_idBelow);
        OptionsPickGexAnim(obj);
        SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        nOptionsVoiceTimer = 210;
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
    byte to;
    byte *pPadIndex;
    byte from;

    pPadIndex = &aOptionsButtons[0].padIndex;
    do {
        switch (CONTAINER_OF(pPadIndex, OptionsButton, padIndex)->itemId) {
        case 0xc:
        case 0x70:
            /* Text number of the action -> pad index: tongue 4, jump 5, tail 6, run 8, none 9 */
            to = 4;
            break;
        default:
            to = 9;
            break;
        case 0xe:
            to = 6;
            break;
        case 0x10:
            to = 5;
            break;
        case 0x12:
            to = 8;
        }
        from = CONTAINER_OF(pPadIndex, OptionsButton, padIndex)->padIndex;
        if (from == 4) {
            abPadMap[4] = to;
        }
        else if (from == 5) {
            abPadMap[5] = to;
        }
        else if (from == 6) {
            abPadMap[6] = to;
        }
        else if (from == 8) {
            abPadMap[8] = to;
        }
        else if (from == 9) {
            abPadMap[9] = to;
        }
        else if (from == 12) {
            abPadMap[12] = to;
        }
        else if (from == 13) {
            abPadMap[13] = to;
        }
        else if (from == 14) {
            abPadMap[14] = to;
        }
        pPadIndex += 12;
    } while (pPadIndex < &aOptionsButtons[8].padIndex);
}

/* 0x40CA70
   Moves the marker of the options screen to item id and lights the item and its linked text */
void OptionsSelectItem(OptionsScreen *obj, int id)
{
    MenuItem *item;
    MenuItem *menuItem;
    MenuItem *newItem;
    MenuItem *cursorItem;
    int y;
    int linkedId;

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, obj->opt_selectedId);
    item->gob_currentFrameIndex = -1;
    if (item->mi_linkedId > 0) {
        menuItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, item->mi_linkedId);
        menuItem->gob_currentFrameIndex = -1;
        if (obj->opt_selectedId == 12) {
            ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 25))->gob_currentFrameIndex = -1;
        }
    }
    newItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id);
    obj->opt_idAbove = newItem->mi_idAbove;
    obj->opt_idBelow = newItem->mi_idBelow;
    linkedId = newItem->mi_linkedId;
    obj->opt_selectedKind = newItem->mi_kind;
    y = newItem->gob_ypos;
    newItem->gob_currentFrameIndex = 0;
    if (linkedId > 0) {
        ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, linkedId))->gob_currentFrameIndex = 0;
        if (id == 12) {
            ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 25))->gob_currentFrameIndex = 0;
        }
    }
    obj->opt_selectedId = id;
    cursorItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, 22);
    if (id == 12) {
        y -= GEX_POS(6);
    }
    cursorItem->gob_ypos = y;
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

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id);
    oldGlyph = item->mi_text;
    DEBUG_PrintToDebugger("Trying to make index %d (button %s) be button %s\n", id, oldGlyph, glyph);
    DEBUG_PrintToDebugger("Active gob = %x\n", item);
    if (strcmp(oldGlyph, glyph) != 0) {
        item->mi_text = glyph;
        for (slot = 0; slot < 8; slot++) {
            if (aOptionsButtons[slot].itemId == id) {
                break;
            }
        }
        for (otherSlot = 0; otherSlot < 8; otherSlot++) {
            if (strcmp(aOptionsButtons[otherSlot].glyph, glyph) == 0) {
                break;
            }
        }
        otherId = aOptionsButtons[otherSlot].itemId;
        if (otherId != -1) {
            /* The action that had this button gets the old one */
            otherItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, otherId);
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
    int id;
    int oldAnim;

    oldAnim = obj->opt_gexAnim;
    id = obj->opt_selectedId;
    if (id == 16) {
        obj->opt_gexAnim = 1;
    }
    else if (id == 14) {
        obj->opt_gexAnim = 2;
    }
    else if (id == 12) {
        obj->opt_gexAnim = 3;
    }
    else if (id == 112) {
        obj->opt_gexAnim = 4;
    }
    else {
        obj->opt_gexAnim = 5;
        if (id != 18) {
            obj->opt_gexAnim = 0;
        }
    }
    if (oldAnim != obj->opt_gexAnim) {
        aOptionsGexAnims[obj->opt_gexAnim].frame = 0;
    }
}

/* 0x40CD30
   Object type 212 draw: voice comments, the demonstrating Gex and the title text */
void OptionsScreenDraw(OptionsScreen *obj)
{
    int vsit;
    int anim;
    int savedGroup;
    int savedIndex;
    GXLoadObject *savedLoadData;
    int savedX;
    int savedY;

    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    if (nOptionsVoiceTimer < 210) {
        nOptionsVoiceTimer++;
    }
    else {
        if (obj->opt_selectedKind == MIK_BUTTON) {
            switch (obj->opt_selectedId) {
            case 0xc:
            case 0x70:
                vsit = ((aOptionsGexAnims[obj->opt_gexAnim].frame & 0x10000) == 0) + 4;
                break;
            default:
                /* No other id exists; the original would use an undefined value */
                break;
            case 0xe:
                vsit = 3;
                break;
            case 0x10:
                vsit = 2;
                break;
            case 0x12:
                vsit = 6;
            }
        }
        else {
            vsit = 20;
        }
        if (vsit != iOptionsLastVoice) {
            /* Every 210 frames Gex talks about the selected control */
            SND_VoiceClearPool();
            iOptionsLastVoice = vsit;
        }
        SND_VoiceAddSituation(vsit);
        SND_VoicePlay(vsit);
        nOptionsVoiceTimer = 0;
    }
    savedGroup = obj->gob_currentFrameGroup;
    savedIndex = obj->gob_currentFrameIndex;
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedLoadData = obj->gob_objectLoadData;
    obj->gob_objectLoadData = pPlayerObjectLoadData;
    obj->gob_currentFrameGroup = aOptionsGexAnims[obj->opt_gexAnim].group;
    anim = aOptionsGexAnims[obj->opt_gexAnim].frame;
    obj->gob_xpos = GEX_POS(255);
    obj->gob_ypos = GEX_POS(200);
    obj->gob_currentFrameIndex = anim >> 16;
    /* Gex shows the selected move at (255, 200) */
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_objectLoadData = savedLoadData;
    anim = obj->opt_gexAnim;
    obj->gob_currentFrameGroup = savedGroup;
    obj->gob_currentFrameIndex = savedIndex;
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    aOptionsGexAnims[anim].frame += aOptionsGexAnims[anim].speed;
    savedGroup = obj->opt_gexAnim;
    if (aOptionsGexAnims[savedGroup].lastFrame < aOptionsGexAnims[savedGroup].frame >> 16) {
        aOptionsGexAnims[savedGroup].frame = 0;
    }
    TXT_DrawObjectFontString(obj->gob_xpos, obj->gob_ypos, 90, 0, OBT_OPTIONS_SCREEN, -1, obj->opt_title, NULL);
}
