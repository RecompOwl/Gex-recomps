#include "gex.h"

/* 0x40B950
   Menus use the standard buttons: saves the button assignment of the player and sets the default */
void MNU_SaveAndResetPadMap(void)
{
    abSavedPadMap[7] = abPadMap[0xe];
    abSavedPadMap[0] = abPadMap[4];
    abSavedPadMap[1] = abPadMap[5];
    abSavedPadMap[2] = abPadMap[6];
    abSavedPadMap[3] = abPadMap[8];
    abSavedPadMap[4] = abPadMap[9];
    abPadMap[4] = 4;
    abPadMap[5] = 5;
    abSavedPadMap[5] = abPadMap[0xc];
    abSavedPadMap[6] = abPadMap[0xd];
    abPadMap[6] = 6;
    abPadMap[8] = 8;
    abPadMap[9] = 9;
    abPadMap[0xc] = 0xc;
    abPadMap[0xd] = 0xd;
    abPadMap[0xe] = 0xe;
}

/* 0x40B9F0
   Brings back the button assignment saved by MNU_SaveAndResetPadMap */
void MNU_RestorePadMap(void)
{
    abPadMap[4] = abSavedPadMap[0];
    abPadMap[5] = abSavedPadMap[1];
    abPadMap[6] = abSavedPadMap[2];
    abPadMap[8] = abSavedPadMap[3];
    abPadMap[9] = abSavedPadMap[4];
    abPadMap[0xc] = abSavedPadMap[5];
    abPadMap[0xd] = abSavedPadMap[6];
    abPadMap[0xe] = abSavedPadMap[7];
}

/* 0x40BA50
   Object type 109 init: menu zoom transition at (159, 91), size 64 (scale 5x) */
void MnuZoomTransitionInit(MnuZoom *obj)
{
    eExitTransition = ET_FADE;
    obj->mz_width = 0x40;
    obj->mz_height = 0x40;
    obj->gob_xScale = 0x50000;
    obj->gob_yScale = 0x50000;
    obj->gob_currentFrameIndex = 0;
    obj->mz_frame = 0;
    obj->gob_xpos = 0x9f0000;
    obj->gob_ypos = 0x5b0000;
    obj->mz_bLastPart = 0;
}

/* 0x40BAA0
   Empty: the draw function does everything */
void MnuZoomTransitionDoit(MnuZoom *obj)
{
}

/* 0x40BAB0
   Object type 109 draw: size grows 64 -> 320 by 4 per frame, scale = 320 / size (5x down to 1x); in mode 3 it
   then ends the game mode. Widescreen: hard-coded 320x240 screen. */
void MnuZoomTransitionDraw(MnuZoom *obj)
{
    uint t;
    int size;

    size = 0;
    if (obj->mz_mode == 3) {
        size = obj->mz_frame >> 0x10;
    }
    GOB_DisplayFrameAt((GXObject *)obj,0,size,obj->gob_xpos,obj->gob_ypos);
    /* 4 px wider and higher per tick, up to 320 */
    if (obj->mz_width != 0x140) {
        size = obj->mz_width + 4;
        obj->mz_width = size;
        if (0x140 < size) {
            obj->mz_width = 0x140;
        }
        obj->gob_xScale = (uint)(0x1400000 / (__int64)obj->mz_width) & 0xffffffc0;
    }
    if (obj->mz_height != 0x140) {
        size = obj->mz_height + 4;
        obj->mz_height = size;
        if (0x140 < size) {
            obj->mz_height = 0x140;
        }
        obj->gob_yScale = (uint)(0x1400000 / (__int64)obj->mz_height) & 0xffffffc0;
    }
    if (obj->mz_mode == 3) {
        if (obj->mz_bLastPart == 1) {
            if ((int)(obj->mz_frame & 0xffff0000U) < 0x10000) {
                obj->mz_frame += 0x2000;
            }
            else {
                /* Finished: leave the menu and start */
                iAppState = APP_GAME;
                iGameMode = GM_END;
                MNU_RestorePadMap();
            }
        }
        if ((((obj->mz_mode == 3) && (obj->mz_width == 0x140)) && (obj->mz_height == 0x140)) && ((obj->mz_bLastPart == 0 && (t = obj->mz_frame + 0x2000, obj->mz_frame = t, (t & 0xffff0000) == 0x40000)))) {
            obj->mz_frame = 0;
            obj->mz_bLastPart = 1;
        }
    }
}

/* 0x40BC20
   Object type 110 init: emptied. Item of the save screen in level 67 (three video decks with play, erase,
   copy) */
void SaveScreenItemInit(void)
{
}

/* 0x40BC30
   Object type 110 doit: emptied, see SaveScreenItemInit */
void SaveScreenItemDoit(void)
{
}

/* 0x40BC40
   Object type 110 draw: emptied. With GOB_DisplayObject here the save screen shows up */
void SaveScreenItemDraw(void)
{
}

/* 0x40BC50
   Moves the colour cycle of the selected menu text on; 0xffffffff = no cycle */
void MNU_AdvanceTextColor(int amount)
{
    if (uMenuTextColorPhase != 0xffffffff) {
        uMenuTextColorPhase = amount + uMenuTextColorPhase & 0x7fffffff;
    }
}

/* 0x40BC70
   Draws a string with an object whose frames are glyphs (frame = char - 0x20), optional scale (gob_work7 byte
   1, tenths) and centring */
void TXT_DrawObjectFontString(int x, int y, int fontId, int itemId, E_OBJTYPE type, int wavePhase, char *text, MenuItem *obj)
{
    int halfWidth;
    int glyph;
    uint angle;
    int waveY;
    uint scale10;
    int wave;
    int *sinTable;
    uint sign2;
    uint sign1;
    MenuItem *font;
    int lastX;
    uint charWidth;
    uint savedPixc;
    char *next;
    char *next2;
    char c;
    char c2;
    char c3;
    int savedX;
    int savedY;
    int savedXScale;
    int savedYScale;
    int savedLastY;
    int savedFrame;
    uint sin;
    uint negSin;
    uint savedPixc2;
    int baseY;
    uint flags;

    if (text != NULL) {
        if (fontId == 0x5a) {
            font = obj;
            if (obj == NULL) {
                font = (MenuItem *)GOB_FindByTypeAndId(type,itemId);
            }
            /* Letters 16 pixels wide, or 11 with the small font */
            charWidth = 0x100000;
        }
        else {
            if (obj == NULL) {
                obj = (MenuItem *)GOB_FindByTypeAndId(type,itemId);
            }
            charWidth = 0xb0000;
            font = obj;
        }
        savedXScale = font->gob_xScale;
        savedYScale = font->gob_yScale;
        /* Scale in tenths, 0 and 10 = normal */
        scale10 = (uint)*(byte *)((int)&font->mi_flags + 1);
        if ((scale10 != 0) && (scale10 != 10)) {
            font->gob_xScale = (int)(scale10 * savedXScale) / 10;
            font->gob_yScale = (int)(font->gob_yScale * scale10) / 10;
            charWidth = (scale10 * charWidth) / 10;
        }
        savedX = font->gob_xpos;
        savedY = font->gob_ypos;
        savedLastY = font->gob_last_y;
        savedFrame = font->gob_currentFrameIndex;
        font->gob_xpos = x;
        font->gob_ypos = y;
        halfWidth = (int)charWidth >> 1;
        if ((font->mi_flags & MIF_FADE_IN) == 0) {
            if (wavePhase == -1) {
                c = *text;
                while (c != '\0') {
                    if (*text == 0x20) {
                        font->gob_xpos = halfWidth + 0x20000 + font->gob_xpos;
                        lastX = font->gob_last_x + halfWidth + 0x20000;
                    }
                    else {
                        font->gob_currentFrameIndex = *text + -0x20;
                        font->gob_flags2 |= OB2_NO_INTERPOLATION;
                        GOB_DisplayObject((GXObject *)font);
                        font->gob_xpos = charWidth + 0x20000 + font->gob_xpos;
                        lastX = charWidth + 0x20000 + font->gob_last_x;
                    }
                    text++;
                    font->gob_last_x = lastX;
                    c = *text;
                }
            }
            else {
                /* Wave: every letter on its own height, 3 pixels up and down */
                savedPixc = font->gob_pixc;
                c2 = *text;
                while (c2 != '\0') {
                    if (*text == 0x20) {
                        font->gob_xpos = halfWidth + 0x20000 + font->gob_xpos;
                        font->gob_last_x = font->gob_last_x + halfWidth + 0x20000;
                    }
                    else {
                        glyph = *text + -0x20;
                        font->gob_currentFrameIndex = glyph;
                        baseY = font->gob_ypos;
                        wave = (font->gob_xpos + baseY + wavePhase) * 0x17 >> 0x10;
                        angle = glyph * 0xd + wave;
                        if ((int)angle < 0) {
                            if ((int)angle < -0x100) {
                                sign1 = (int)-angle >> 0x1f;
                                angle = ((-angle ^ sign1) - sign1 & 0xff ^ sign1) - sign1;
                                if ((int)angle < 0x81) {
                                    if (0x40 < (int)angle) {
                                        sinTable = (int *)(aiSinQuarter + 128);
                                        goto LAB_0040bfc1;
                                    }
                                    negSin = aiSinQuarter[angle];
                                }
                                else if ((int)(angle - 0x80) < 0x41) {
                                    negSin = -aiSinQuarter[angle - 128];
                                }
                                else {
                                    negSin = -aiSinQuarter[256 - angle];
                                }
                            }
                            else if ((int)angle < -0x80) {
                                if ((-0x80 - wave) + glyph * -0xd < 0x41) {
                                    negSin = -aiSinQuarter[-128 - angle];
                                }
                                else {
                                    negSin = -aiSinQuarter[angle + 256];
                                }
                            }
                            else {
                                if (-0x41 < (int)angle) {
                                    sinTable = aiSinQuarter;
                                    goto LAB_0040bfc1;
                                }
                                negSin = aiSinQuarter[angle + 128];
                            }
LAB_0040bfc8:
                            sin = -negSin;
                        }
                        else if ((int)angle < 0x101) {
                            if (0x80 < (int)angle) {
                                if (0x40 < (int)(angle - 0x80)) {
                                    sinTable = (aiSinQuarter + 256);
                                    goto LAB_0040bfc1;
                                }
                                negSin = aiSinQuarter[angle - 128];
                                goto LAB_0040bfc8;
                            }
                            if ((int)angle < 0x41) {
                                sin = aiSinQuarter[angle];
                            }
                            else {
                                sin = aiSinQuarter[128 - angle];
                            }
                        }
                        else {
                            sign2 = (int)angle >> 0x1f;
                            angle = ((angle ^ sign2) - sign2 & 0xff ^ sign2) - sign2;
                            if (0x80 < (int)angle) {
                                if ((int)(angle - 0x80) < 0x41) {
                                    negSin = aiSinQuarter[angle - 128];
                                }
                                else {
                                    sinTable = (aiSinQuarter + 256);
LAB_0040bfc1:
                                    negSin = sinTable[-angle];
                                }
                                goto LAB_0040bfc8;
                            }
                            if ((int)angle < 0x41) {
                                sin = aiSinQuarter[angle];
                            }
                            else {
                                sin = aiSinQuarter[128 - angle];
                            }
                        }
                        waveY = sin * 3 + baseY;
                        font->gob_ypos = waveY;
                        font->gob_last_y = waveY;
                        font->gob_flags2 |= OB2_NO_INTERPOLATION;
                        GOB_DisplayObject((GXObject *)font);
                        font->gob_ypos = baseY;
                        font->gob_xpos = charWidth + 0x20000 + font->gob_xpos;
                        font->gob_last_x = charWidth + 0x20000 + font->gob_last_x;
                    }
                    next = text + 1;
                    text++;
                    c2 = *next;
                }
                font->gob_pixc = savedPixc;
            }
        }
        else {
            /* Fade in */
            savedPixc2 = font->gob_pixc;
            font->gob_pixc = *(uint *)((int)auTextFlashPixc + ((uint)(font->mi_flags & MIF_FADE_STEP_MASK) >> 0x12));
            c3 = *text;
            while (c3 != '\0') {
                if (*text == 0x20) {
                    font->gob_xpos = halfWidth + 0x20000 + font->gob_xpos;
                    font->gob_last_x = font->gob_last_x + halfWidth + 0x20000;
                }
                else {
                    font->gob_currentFrameIndex = *text + -0x20;
                    font->gob_flags2 |= OB2_NO_INTERPOLATION;
                    GOB_DisplayObject((GXObject *)font);
                    font->gob_xpos = charWidth + 0x20000 + font->gob_xpos;
                    font->gob_last_x = charWidth + 0x20000 + font->gob_last_x;
                }
                next2 = text + 1;
                text++;
                c3 = *next2;
            }
            font->gob_pixc = savedPixc2;
            flags = font->mi_flags;
            if ((flags & 0xf00000) == 0xa00000) {
                font->mi_flags = flags & ~MIF_FADE_IN;
            }
            else {
                font->mi_flags = flags + 0x40000;
            }
        }
        /* Bug in the game: the old last_y goes into last_x. No effect, menu text is not interpolated */
        font->gob_last_x = savedLastY;
        font->gob_xpos = savedX;
        font->gob_last_y = savedPixc;
        font->gob_ypos = savedY;
        font->gob_xScale = savedXScale;
        font->gob_yScale = savedYScale;
        font->gob_currentFrameIndex = savedFrame;
    }
}

/* 0x40C110
   First active object with this type and gob_work0; 0 if none */
GXObject *GOB_FindByTypeAndId(E_OBJTYPE type, int id)
{
    ListType *list;
    GXObject *obj;
    bool found;
    NodeType *next;

    found = false;
    list = alstActiveObjs;
    do {
        obj = (GXObject *)list->lst_head;
        next = (obj->gob_node).nd_next;
        while (next != NULL) {
            if ((obj->gob_type == type) && (obj->gob_work0 == id)) {
                found = true;
                break;
            }
            obj = (GXObject *)(obj->gob_node).nd_next;
            next = (obj->gob_node).nd_next;
        }
        if ((found) || (list = list + 1, (ListType *)((int)&alstActiveObjs[9].lst_tailPred + 3) < list))
        {
            return (GXObject *)(!found - 1 & (uint)obj);
        }
    } while (true);
}

/* 0x40C170
   Object type 122 init: emptied. Background panel of the save screen in level 67 */
void SaveScreenPanelInit(void)
{
}

/* 0x40C180
   Object type 122 doit: emptied */
void SaveScreenPanelDoit(void)
{
}

/* 0x40C190
   Object type 122 draw: emptied */
void SaveScreenPanelDraw(void)
{
}

/* 0x40C1A0
   Works on a text of the title menu. Bits: 1 show, 2 highlight, 4 normal colour, 8 restart the colour cycle,
   0x10 return the id of the text above, 0x20 of the text below */
int MNU_TextCommand(int id, uint uCommands)
{
    MenuItem *item;

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,id);
    if ((uCommands & 1) != 0) {
        item->mi_flags &= ~MIF_HIDDEN;
    }
    if ((uCommands & 2) != 0) {
        item->gob_currentFrameIndex = 0;
    }
    if ((uCommands & 4) != 0) {
        item->gob_currentFrameIndex = -1;
    }
    if ((uCommands & 8) != 0) {
        uMenuTextColorPhase = 0;
    }
    if ((uCommands & 0x10) != 0) {
        return item->mi_idAbove;
    }
    if ((uCommands & 0x20) == 0) {
        return 0;
    }
    return item->mi_idBelow;
}

/* 0x40C210
   Type 123 init: one line of a menu. Fields mi_id .. mi_flags; mi_kind 1 on/off, 2 music test, 3 button */
void MenuItemInit(MenuItem *item)
{
    int enabled;
    int id;
    E_MIKIND kind;

    eExitTransition = ET_FADE;
    bBackgroundStatic = 0;
    kind = item->mi_kind;
    if (kind == MIK_ON_OFF) {
        id = item->mi_id;
        enabled = bSavedSfxEnabled;
        if ((((id != 2) && (enabled = bSavedMusicEnabled, id != 4)) && (enabled = bSavedVoiceEnabled, id != 6)) || (enabled != 0)) {
            item->mi_value = 1;
            goto LAB_0040c287;
        }
    }
    else if (kind != MIK_MUSIC_TEST) {
        item->mi_value = 0;
        goto LAB_0040c287;
    }
    item->mi_value = 0;
LAB_0040c287:
    if ((iCurrentLevel == LV_GLUE3) && ((item->mi_id == 2 || (item->mi_id == 1)))) {
        item->gob_currentFrameIndex = 0;
    }
    else {
        item->gob_currentFrameIndex = -1;
    }
    if (kind == MIK_BUTTON) {
        MenuItemInitButton(item);
    }
}

/* 0x40C2C0
   Options screen: links a button item to its entry in aOptionsButtons and sets the default button map */
void MenuItemInitButton(MenuItem *item)
{
    int *pItemId;

    pItemId = &aOptionsButtons[0].itemId;
    do {
        if (*pItemId == item->mi_id) {
            item->mi_text = (char *)(pItemId + -1);
        }
        pItemId += 3;
    } while (pItemId < &aOptionsButtons[8].itemId);
    abPadMap[4] = 4;
    abPadMap[5] = 5;
    abPadMap[6] = 6;
    abPadMap[8] = 8;
    abPadMap[9] = 9;
    abPadMap[0xc] = 0xc;
    abPadMap[0xd] = 0xd;
    abPadMap[0xe] = 0xe;
}

/* 0x40C330
   Object type 123 doit: empty */
void MenuItemDoit(void)
{
}

/* 0x40C340
   Type 123 draw: one line of a menu with its value. mi_flags 1 hidden, 2 fade in, 4 and 8 colour speed (E_MIF) */
void MNU_DrawTextObject(MenuItem *obj)
{
    int bRemoved;
    E_MIF speedBits;
    int wavePhase;
    int phaseStep;
    int y;
    E_MIF flags;
    int fontId;
    int savedFrame;
    int x;
    int itemId;
    char *text;

    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    bRemoved = OBI_CheckRemoveObject((GXObject *)obj);
    if (bRemoved != 0) {
        return;
    }
    flags = obj->mi_flags;
    if ((flags & MIF_HIDDEN) != 0) {
        return;
    }
    /* Not after a boss level / only after a boss level */
    if (((flags & MIF_NOT_AFTER_BOSS) != 0) && ((aLevelInfo[iPrevLevel].flags & LVF_BOSS) != 0)) {
        return;
    }
    if (((flags & MIF_ONLY_AFTER_BOSS) != 0) && ((aLevelInfo[iPrevLevel].flags & LVF_BOSS) == 0)) {
        return;
    }
    savedFrame = obj->gob_currentFrameIndex;
    wavePhase = -1;
    if (savedFrame == 0) {
        wavePhase = uMenuTextColorPhase;
    }
    /* mi_kind: 1 off/on, 2 music test name, 4 picture, 6 large font, others small font */
    switch(obj->mi_kind) {
    case MIK_ON_OFF:
        text = apszOffOn[obj->mi_value];
        y = obj->gob_ypos;
        itemId = obj->mi_id;
        x = obj->gob_xpos;
        fontId = 0x5b;
        break;
    case MIK_MUSIC_TEST:
        text = aMusicTest[obj->mi_value].name;
        y = obj->gob_ypos;
        itemId = obj->mi_id;
        x = obj->gob_xpos;
        fontId = 0x5b;
        break;
    default:
        text = obj->mi_text;
        itemId = obj->mi_id;
        fontId = 0x5b;
        goto LAB_0040c45d;
    case MIK_PICTURE:
        obj->gob_currentFrameIndex = 0;
        GOB_DisplayObject((GXObject *)obj);
        goto LAB_0040c46d;
    case MIK_LARGE_TEXT:
        text = obj->mi_text;
        itemId = obj->mi_id;
        fontId = 0x5a;
LAB_0040c45d:
        y = obj->gob_ypos;
        x = obj->gob_xpos;
    }
    TXT_DrawObjectFontString(x,y,fontId,itemId,OBT_MENU_FONT,wavePhase,text,NULL);
LAB_0040c46d:
    obj->gob_currentFrameIndex = savedFrame;
    if (savedFrame == 0) {
        speedBits = obj->mi_flags & (MIF_COLOUR_SPEED3|MIF_COLOUR_SPEED2);
        if (speedBits == 0) {
            phaseStep = 0x10000;
        }
        else if (speedBits == MIF_COLOUR_SPEED2) {
            phaseStep = 0x8000;
        }
        else if (speedBits == MIF_COLOUR_SPEED3) {
            phaseStep = 0x5555;
        }
        MNU_AdvanceTextColor(phaseStep);
    }
}
