#include "gex.h"

/* 0x40C4D0
   Object type 212 init: options screen in level 65 (GEX115.LEV). Nothing in the PC game leads there */
void OptionsScreenInit(OptionsScreen *obj)
{
    int *pFrame;
    int musicOn;

    bMusicTestUsed = '\0';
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

/* 0x40C540
   Object type 212 doit: item ids: 2 sfx, 4 music, 6 voice, 8 music test, 0xC tongue, 0xE tail, 0x10 jump, 0x12
   run, 0x15 exit, 0x70 hurl */
void OptionsScreenDoit(OptionsScreen *obj)
{
    int selected;
    MenuItem *item;
    MenuItem *menuItem;
    MenuItem *musicItem;
    char *glyph;
    int kind;
    E_MIKIND newKind;
    byte track;

    if ((iQueuedMusicTrack != 0) && (selected = SND_MusicReady(), selected != 0)) {
        /* Music test: start the queued track */
        SND_SetMusicTrack(iQueuedMusicTrack);
        iQueuedMusicTrack = 0;
        SND_ResumeMusic();
        bMusicTestPlaying = 1;
    }
    if ((obj->opt_idAbove == 0) || (obj->opt_idBelow == 0)) {
        OptionsSelectItem(obj,obj->opt_selectedId);
    }
    else {
        selected = obj->opt_selectedId;
        if ((selected == 0x15) && (abPadPressed.jump != '\0')) {
            /* Exit: apply the buttons, restore the sound settings, back to the title */
            OptionsApplyButtonMap();
            iGameMode = GM_PLAY_LEVEL;
            eExitTransition = ET_FADE;
            iCurrentLevel = LV_TITLE;
            SND_PlaySound2D(0x44,0xff);
            bSfxEnabled = bSavedSfxEnabled;
            bVoiceEnabled = bSavedVoiceEnabled;
            if (bMusicTestUsed != '\0') {
                M1_StopLevelMusic(1);
            }
            bMusicEnabled = bSavedMusicEnabled;
            return;
        }
        if (abPadPressed.up != '\0') {
            OptionsSelectItem(obj,obj->opt_idAbove);
            OptionsPickGexAnim(obj);
            SND_PlaySound2D(0x45,0xff);
            nOptionsVoiceTimer = 0xd2;
            return;
        }
        if (abPadPressed.down != '\0') {
            OptionsSelectItem(obj,obj->opt_idBelow);
            OptionsPickGexAnim(obj);
            SND_PlaySound2D(0x45,0xff);
            nOptionsVoiceTimer = 0xd2;
            return;
        }
        newKind = obj->opt_selectedKind;
        if ((newKind == MIK_ON_OFF) && ((abPadPressed.left != '\0' || (abPadPressed.right != '\0')))) {
            /* Left/right on Sound, Voice or Music: switch it */
            item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,selected);
            selected = item->mi_value;
            item->mi_value = 0;
            if (selected == 0) {
                item->mi_value = 1;
            }
            SND_PlaySound2D(0x42,0xff);
            if (item->mi_id == 2) {
                if (item->mi_value == 1) {
                    bSavedSfxEnabled = 1;
                }
                else {
                    bSavedSfxEnabled = 0;
                }
            }
            else if ((item->mi_id == 6) && (bSavedVoiceEnabled = 1, item->mi_value != 1)) {
                bSavedVoiceEnabled = 0;
            }
            if (item->mi_id == 4) {
                if (item->mi_value == 1) {
                    GOB_FindByTypeAndId(OBT_MENU_FONT,8);
                    bSavedMusicEnabled = 1;
                    return;
                }
                bSavedMusicEnabled = 0;
                return;
            }
        }
        else {
            if (newKind == MIK_MUSIC_TEST) {
                if (abPadPressed.left == '\0') {
                    if (abPadPressed.right == '\0') {
                        if (abPadPressed.jump == '\0') {
                            return;
                        }
                        musicItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,8);
                        track = aLevelInfo[aMusicTest[musicItem->mi_value].level].music;
                        if (iQueuedMusicTrack != 0) {
                            return;
                        }
                        if (bMusicTestPlaying != 0) {
                            /* Jump on Music Test: play the chosen music, then its respawn track */
                            SND_StopMusic();
                        }
                        SND_SetMusicTrack((uint)track);
                        bMusicTestUsed = '\x01';
                        iQueuedMusicTrack = (uint)aLevelInfo[aMusicTest[musicItem->mi_value].level].respawnMusic ;
                        return;
                    }
                    kind = 1;
                }
                else {
                    kind = -1;
                }
                menuItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,selected);
                kind = menuItem->mi_value + kind;
                menuItem->mi_value = kind;
                if (kind < 0) {
                    menuItem->mi_value = 0x13;
                }
                else if (0x13 < kind) {
                    menuItem->mi_value = 0;
                }
                SND_PlaySound2D(0x45,0xff);
                return;
            }
            if ((newKind != MIK_5) && (newKind == MIK_BUTTON)) {
                if (abPadPressed.tongue == '\0') {
                    if (abPadPressed.jump == '\0') {
                        if (abPadPressed.tail == '\0') {
                            if (abPadPressed.rightShift == '\0') {
                                if (abPadPressed.run == '\0') {
                                    if (abPadPressed.extra12 == '\0') {
                                        if (abPadPressed.extra14 == '\0') {
                                            if (abPadPressed.extra13 == '\0') {
                                                return;
                                            }
                                            glyph = szPadL2;
                                        }
                                        else {
                                            glyph = szPadR2;
                                        }
                                    }
                                    else {
                                        glyph = szPadSquare;
                                    }
                                }
                                else {
                                    glyph = szPadL1;
                                }
                            }
                            else {
                                glyph = szPadR1;
                            }
                        }
                        else {
                            glyph = szPadCross;
                        }
                    }
                    else {
                        glyph = szPadCircle;
                    }
                }
                else {
                    glyph = szPadTriangle;
                }
                /* Controls: give the pressed button to this action */
                OptionsAssignButton(selected,glyph);
                SND_PlaySound2D(0x42,0xff);
                nOptionsVoiceTimer = 0;
                return;
            }
        }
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
        switch(CONTAINER_OF(pPadIndex, OptionsButton, padIndex)->itemId) {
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
        else if (from == 0xc) {
            abPadMap[0xc] = to;
        }
        else if (from == 0xd) {
            abPadMap[0xd] = to;
        }
        else if (from == 0xe) {
            abPadMap[0xe] = to;
        }
        pPadIndex += 0xc;
    } while (pPadIndex < &aOptionsButtons[8].padIndex);
}

/* 0x40CA70
   Moves the marker of the options screen to item id and lights the item and its linked text */
void OptionsSelectItem(OptionsScreen *obj, int id)
{
    MenuItem *item;
    MenuItem *menuItem;
    MenuItem *oldMarkItem;
    MenuItem *newItem;
    MenuItem *linkedItem;
    MenuItem *markItem;
    MenuItem *cursorItem;
    int y;
    int linkedId;

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,obj->opt_selectedId);
    item->gob_currentFrameIndex = -1;
    if (0 < item->mi_linkedId) {
        menuItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,item->mi_linkedId);
        menuItem->gob_currentFrameIndex = -1;
        if (obj->opt_selectedId == 0xc) {
            oldMarkItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,0x19);
            oldMarkItem->gob_currentFrameIndex = -1;
        }
    }
    newItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,id);
    obj->opt_idAbove = newItem->mi_idAbove;
    obj->opt_idBelow = newItem->mi_idBelow;
    linkedId = newItem->mi_linkedId;
    obj->opt_selectedKind = newItem->mi_kind;
    y = newItem->gob_ypos;
    newItem->gob_currentFrameIndex = 0;
    if (0 < linkedId) {
        linkedItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,linkedId);
        linkedItem->gob_currentFrameIndex = 0;
        if (id == 0xc) {
            markItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,0x19);
            markItem->gob_currentFrameIndex = 0;
        }
    }
    obj->opt_selectedId = id;
    cursorItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,0x16);
    if (id == 0xc) {
        y = y + -0x60000;
    }
    cursorItem->gob_ypos = y;
    uMenuTextColorPhase = 0;
}

/* 0x40CB70
   Gives a controller button to an action and swaps it with the action that had it */
void OptionsAssignButton(int id, char *glyph)
{
    MenuItem *item;
    int slot;
    int *pItemId;
    OptionsButton *button;
    MenuItem *menuItem;
    byte *a;
    int otherSlot;
    byte *b;
    int diff;
    OptionsButton *pGlyph;
    bool less;
    byte c;
    byte *oldGlyph;

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,id);
    oldGlyph = (byte *)item->mi_text;
    DEBUG_PrintToDebugger("Trying to make index %d (button %s) be button %s\n",id,oldGlyph,glyph);
    DEBUG_PrintToDebugger("Active gob = %x\n",item);
    a = oldGlyph;
    b = (byte *)glyph;
    do {
        c = *a;
        less = c < *b;
        if (c != *b) {
LAB_0040cbd3:
            slot = (1 - (uint)less) - (uint)(less != 0);
            goto LAB_0040cbd8;
        }
        if (c == 0) break;
        c = a[1];
        less = c < b[1];
        if (c != b[1]) goto LAB_0040cbd3;
        a += 2;
        b += 2;
    } while (c != 0);
    slot = 0;
LAB_0040cbd8:
    if (slot != 0) {
        item->mi_text = glyph;
        slot = 0;
        pItemId = &aOptionsButtons[0].itemId;
        do {
            if (*pItemId == id) break;
            pItemId += 3;
            slot++;
        } while (pItemId < &aOptionsButtons[8].itemId);
        otherSlot = 0;
        button = aOptionsButtons;
        do {
            a = (byte *)glyph;
            pGlyph = button;
            do {
                c = pGlyph->glyph[0];
                less = c < *a;
                if (c != *a) {
LAB_0040cc2f:
                    diff = (1 - (uint)less) - (uint)(less != 0);
                    goto LAB_0040cc34;
                }
                if (c == 0) break;
                c = pGlyph->glyph[1];
                less = c < a[1];
                if (c != a[1]) goto LAB_0040cc2f;
                pGlyph = (OptionsButton *)(pGlyph->glyph + 2);
                a += 2;
            } while (c != 0);
            diff = 0;
LAB_0040cc34:
            if (diff == 0) break;
            button++;
            otherSlot++;
        } while (button < (OptionsButton *)&aOptionsButtons[8].glyph);
        if (aOptionsButtons[otherSlot].itemId != -1) {
            menuItem = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,aOptionsButtons[otherSlot].itemId);
            /* The action that had this button gets the old one */
            DEBUG_PrintToDebugger("Found button %s\n",menuItem->mi_text);
            menuItem->mi_text = (char *)oldGlyph;
        }
        diff = aOptionsButtons[otherSlot].itemId;
        aOptionsButtons[otherSlot].itemId = aOptionsButtons[slot].itemId;
        aOptionsButtons[slot].itemId = diff;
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
    if (id == 0x10) {
        obj->opt_gexAnim = 1;
    }
    else if (id == 0xe) {
        obj->opt_gexAnim = 2;
    }
    else if (id == 0xc) {
        obj->opt_gexAnim = 3;
    }
    else if (id == 0x70) {
        obj->opt_gexAnim = 4;
    }
    else {
        obj->opt_gexAnim = 5;
        if (id != 0x12) {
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
    if (nOptionsVoiceTimer < 0xd2) {
        nOptionsVoiceTimer++;
    }
    else {
        if (obj->opt_selectedKind == MIK_BUTTON) {
            switch(obj->opt_selectedId) {
            case 0xc:
            case 0x70:
                vsit = ((aOptionsGexAnims[obj->opt_gexAnim].frame & 0x10000U) == 0) + 4;
                break;
            default:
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
            vsit = 0x14;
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
    obj->gob_xpos = 0xff0000;
    obj->gob_ypos = 0xc80000;
    obj->gob_currentFrameIndex = anim >> 0x10;
    /* Gex shows the selected move at (255, 200) */
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_objectLoadData = savedLoadData;
    anim = obj->opt_gexAnim;
    obj->gob_currentFrameGroup = savedGroup;
    obj->gob_currentFrameIndex = savedIndex;
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    aOptionsGexAnims[anim].frame = aOptionsGexAnims[anim].frame + aOptionsGexAnims[anim].speed;
    savedGroup = obj->opt_gexAnim;
    if (aOptionsGexAnims[savedGroup].lastFrame < aOptionsGexAnims[savedGroup].frame >> 0x10) {
        aOptionsGexAnims[savedGroup].frame = 0;
    }
    TXT_DrawObjectFontString (obj->gob_xpos,obj->gob_ypos,0x5a,0,OBT_OPTIONS_SCREEN,-1,obj->opt_title,NULL );
}
