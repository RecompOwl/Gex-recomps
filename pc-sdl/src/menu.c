#include "gex.h"

/* The buttons of the pad without the directions */
static const byte abAssignableButtons[8] = {PADI_TONGUE,      PADI_JUMP,     PADI_TAIL,     PADI_RUN,
                                            PADI_RIGHT_SHIFT, PADI_EXTRA_12, PADI_EXTRA_13, PADI_EXTRA_14};

static void MNU_ResetPadMap(void)
{
    int i;

    for (i = 0; i < COUNT_OF(abAssignableButtons); i++) {
        abPadMap[abAssignableButtons[i]] = abAssignableButtons[i];
    }
}

/* 0x40B950
   Menus use the standard buttons: saves the button assignment of the player and sets the default */
void MNU_SaveAndResetPadMap(void)
{
    int i;

    for (i = 0; i < COUNT_OF(abAssignableButtons); i++) {
        abSavedPadMap[i] = abPadMap[abAssignableButtons[i]];
    }
    MNU_ResetPadMap();
}

/* 0x40B9F0
   Brings back the button assignment saved by MNU_SaveAndResetPadMap */
void MNU_RestorePadMap(void)
{
    int i;

    for (i = 0; i < COUNT_OF(abAssignableButtons); i++) {
        abPadMap[abAssignableButtons[i]] = abSavedPadMap[i];
    }
}

/* 0x40BA50
   Object type 109 init: menu zoom transition, starts with a small picture */
void MnuZoomTransitionInit(MnuZoom *obj, int bRemoved)
{
    eExitTransition = ET_FADE;
    obj->mz_width = SCREEN_WIDTH / 5;
    obj->mz_height = SCREEN_WIDTH / 5;
    obj->gob_xScale = FIXED(5);
    obj->gob_yScale = FIXED(5);
    obj->gob_currentFrameIndex = 0;
    obj->mz_frame = 0;
    obj->gob_xpos = GEX_POS(159);
    obj->gob_ypos = GEX_POS(91);
    obj->mz_bLastPart = 0;
}

/* 0x40BAA0
   Empty: the draw function does everything */
void MnuZoomTransitionDoit(MnuZoom *obj)
{
}

/* 0x40BAB0
   Object type 109 draw: size grows up to the width of the screen, scale = screen width / size (5x down to 1x);
   in mode ZOOM_ENDS_MENU it then ends the game mode */
void MnuZoomTransitionDraw(MnuZoom *obj)
{
    int frame;

    frame = obj->mz_mode == ZOOM_ENDS_MENU ? FIXED_INT(obj->mz_frame) : 0;
    GOB_DisplayFrameAt((GXObject *)obj, 0, frame, obj->gob_xpos, obj->gob_ypos);
    /* 4 px wider and higher per tick. Scale in steps of 1/1024 */
    if (obj->mz_width != SCREEN_WIDTH) {
        obj->mz_width = min(obj->mz_width + 4, SCREEN_WIDTH);
        obj->gob_xScale = FIXED(SCREEN_WIDTH) / obj->mz_width & ~0x3f;
    }
    if (obj->mz_height != SCREEN_WIDTH) {
        obj->mz_height = min(obj->mz_height + 4, SCREEN_WIDTH);
        obj->gob_yScale = FIXED(SCREEN_WIDTH) / obj->mz_height & ~0x3f;
    }
    if (obj->mz_mode != ZOOM_ENDS_MENU) {
        return;
    }
    if (obj->mz_bLastPart == 1) {
        if (obj->mz_frame < FIXED(1)) {
            obj->mz_frame += FIXED(1) / 8;
        }
        else {
            /* Finished: leave the menu and start */
            iAppState = APP_GAME;
            iGameMode = GM_END;
            MNU_RestorePadMap();
        }
    }
    else if (obj->mz_bLastPart == 0 && obj->mz_width == SCREEN_WIDTH && obj->mz_height == SCREEN_WIDTH) {
        /* Full size: frames 0-3, 8 ticks each */
        obj->mz_frame += FIXED(1) / 8;
        if (FIXED_INT(obj->mz_frame) == 4) {
            obj->mz_frame = 0;
            obj->mz_bLastPart = 1;
        }
    }
}

/* 0x40BC20
   Object type 110 init: emptied. Item of the save screen in level 67 (three video decks with play, erase,
   copy) */
void SaveScreenItemInit(GXObject *obj, int bRemoved)
{
}

/* 0x40BC30
   Object type 110 doit: emptied, see SaveScreenItemInit */
void SaveScreenItemDoit(GXObject *obj)
{
}

/* 0x40BC40
   Object type 110 draw: emptied. With GOB_DisplayObject here the save screen shows up */
void SaveScreenItemDraw(GXObject *obj)
{
}

/* 0x40BC50
   Moves the colour cycle of the selected menu text on */
void MNU_AdvanceTextColor(int amount)
{
    if (uMenuTextColorPhase != NO_COLOUR_CYCLE) {
        /* Never NO_COLOUR_CYCLE */
        uMenuTextColorPhase = (uMenuTextColorPhase + amount) & ~0x80000000;
    }
}

/* Palettes for letters in other colours. They must stay until the frame is drawn, so every letter takes the next one */
#define NUM_LETTER_PLUTS 64
#define NUM_LETTER_COLOURS 16

/* One part of a colour, 0-31. light: 0 = the colour itself, 31 = half way to white */
static int TXT_TintPart(uint part, int brightness, int light)
{
    int value;

    value = (int)(part >> 3) * brightness / 31;
    return value + (31 - value) * light / 62;
}

/* The palette of the current letter in another colour (0xRRGGBB). The front of the letters is green with yellow lights,
   both without blue. Their side is blue and stays as it is */
static ushort *TXT_MakeLetterPlut(MenuItem *obj, uint colour)
{
    static ushort aauPluts[NUM_LETTER_PLUTS][PLUT_HEADER + NUM_LETTER_COLOURS];
    static int iNextPlut;
    GXObFrame *frame;
    const ushort *old;
    ushort *plut;
    int brightness;
    int light;
    int i;

    frame = GOB_GetCurrentFrame((GXObject *)obj);
    if (frame == NULL || frame->gxfrm_images == NULL || frame->gxfrm_images[0] == NULL ||
        frame->gxfrm_images[0]->gximg_plut == NULL || PLUT_KIND(frame->gxfrm_images[0]->gximg_plut) != PLUT_IS_16) {
        return NULL;
    }
    old = frame->gxfrm_images[0]->gximg_plut;
    plut = &aauPluts[iNextPlut][PLUT_HEADER];
    iNextPlut = (iNextPlut + 1) % NUM_LETTER_PLUTS;
    PLUT_MarkAsNew(plut, PLUT_IS_16);
    for (i = 0; i < NUM_LETTER_COLOURS; i++) {
        plut[i] = old[i];
        brightness = RGB555_G(old[i]);
        if (brightness > 0 && RGB555_B(old[i]) == 0) {
            light = RGB555_R(old[i]);
            plut[i] = (ushort)((old[i] & RGB555_TRANSPARENT) |
                               MAKE_RGB555(TXT_TintPart(colour >> 16 & 0xff, brightness, light),
                                           TXT_TintPart(colour >> 8 & 0xff, brightness, light),
                                           TXT_TintPart(colour & 0xff, brightness, light)));
        }
    }
    return plut;
}

/* 0x40BC70
   Draws a string with an object whose frames are glyphs (frame = char - ' '), with the scale of MIF_SCALE_MASK. fontId:
   FONT_*. wavePhase -1 = no wave. colour: 0xRRGGBB or TEXT_COLOUR_NORMAL */
void TXT_DrawObjectFontString(int x, int y, int fontId, int itemId, E_OBJTYPE type, int wavePhase, char *text,
                              MenuItem *obj, uint colour)
{
    int charWidth;
    int spaceWidth;
    int advance;
    int scale10;
    int wave;
    int baseY;
    int savedX;
    int savedY;
    int savedLastY;
    int savedXScale;
    int savedYScale;
    int savedFrame;
    uint savedPixc;
    void *savedPlut;
    bool bFades;
    bool bWaves;

    if (text == NULL) {
        return;
    }
    if (obj == NULL) {
        obj = (MenuItem *)GOB_FindByTypeAndId(type, itemId);
    }
    if (obj == NULL) {
        return;
    }
    charWidth = fontId == FONT_LARGE ? GEX_POS(16) : GEX_POS(11);
    savedXScale = obj->gob_xScale;
    savedYScale = obj->gob_yScale;
    /* 0 and 10 = normal */
    scale10 = MIF_SCALE10(obj->mi_flags);
    if (scale10 != 0 && scale10 != 10) {
        obj->gob_xScale = scale10 * savedXScale / 10;
        obj->gob_yScale = scale10 * savedYScale / 10;
        charWidth = scale10 * charWidth / 10;
    }
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedLastY = obj->gob_last_y;
    savedFrame = obj->gob_currentFrameIndex;
    obj->gob_xpos = x;
    obj->gob_ypos = y;
    spaceWidth = charWidth / 2 + LETTER_DISTANCE;
    charWidth += LETTER_DISTANCE;
    bFades = (obj->mi_flags & MIF_FADE_IN) != 0;
    bWaves = !bFades && wavePhase != -1;
    savedPixc = obj->gob_pixc;
    savedPlut = obj->gob_plut;
    if (bFades) {
        obj->gob_pixc = auTextFlashPixc[MIF_FADE_STEP(obj->mi_flags)];
    }
    for (; *text != '\0'; text++) {
        if (*text == ' ') {
            advance = spaceWidth;
        }
        else {
            advance = charWidth;
            obj->gob_currentFrameIndex = *text - ' ';
            obj->gob_flags2 |= OB2_NO_INTERPOLATION;
            baseY = obj->gob_ypos;
            if (bWaves) {
                /* Every letter on its own height, 3 pixels up and down */
                wave = GEX_POS_PIXEL(WRAP_MUL(obj->gob_xpos + baseY + wavePhase, 23));
                obj->gob_ypos = baseY + UTL_Sin((*text - ' ') * 13 + wave) * 3;
                obj->gob_last_y = obj->gob_ypos;
            }
            if (colour != TEXT_COLOUR_NORMAL) {
                obj->gob_plut = TXT_MakeLetterPlut(obj, colour);
            }
            GOB_DisplayObject((GXObject *)obj);
            if (bWaves) {
                obj->gob_ypos = baseY;
            }
        }
        obj->gob_xpos += advance;
        obj->gob_last_x += advance;
    }
    obj->gob_plut = savedPlut;
    if (bFades || bWaves) {
        obj->gob_pixc = savedPixc;
    }
    if (bFades) {
        if (MIF_FADE_STEP(obj->mi_flags) == NUM_FADE_STEPS) {
            obj->mi_flags &= ~MIF_FADE_IN;
        }
        else {
            obj->mi_flags += MIF_FADE_TICK;
        }
    }
    /* Bug in the game: the old last_y goes into last_x, and last_y gets a variable that was never set (left out here). No
       effect, menu text is not interpolated */
    obj->gob_last_x = savedLastY;
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    obj->gob_xScale = savedXScale;
    obj->gob_yScale = savedYScale;
    obj->gob_currentFrameIndex = savedFrame;
}

/* 0x40C110
   First active object with this type and gob_work0; 0 if none */
GXObject *GOB_FindByTypeAndId(E_OBJTYPE type, int id)
{
    GXObject *obj;
    int i;

    for (i = 0; i < NUM_LAYERS; i++) {
        for (obj = (GXObject *)alstActiveObjs[i].lst_head; obj->gob_node.nd_next != NULL;
             obj = (GXObject *)obj->gob_node.nd_next) {
            if (obj->gob_type == type && obj->gob_work0 == id) {
                return obj;
            }
        }
    }
    return NULL;
}

/* Line of a menu with this number. A line that is missing in the level is an empty one, the original crashes */
MenuItem *MNU_FindItem(int id)
{
    static MenuItem oMissingItem;
    static char szNoText[1];
    MenuItem *item;

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id);
    if (item == NULL) {
        memset(&oMissingItem, 0, sizeof(oMissingItem));
        oMissingItem.mi_text = szNoText;
        item = &oMissingItem;
    }
    return item;
}

/* 0x40C170
   Object type 122 init: emptied. Background panel of the save screen in level 67 */
void SaveScreenPanelInit(GXObject *obj, int bRemoved)
{
}

/* 0x40C180
   Object type 122 doit: emptied */
void SaveScreenPanelDoit(GXObject *obj)
{
}

/* 0x40C190
   Object type 122 draw: emptied */
void SaveScreenPanelDraw(GXObject *obj)
{
}

/* 0x40C1A0
   Works on a text of the title menu (E_MENUCOMMAND) */
int MNU_TextCommand(int id, uint uCommands)
{
    MenuItem *item;

    item = MNU_FindItem(id);
    if ((uCommands & MTC_SHOW) != 0) {
        item->mi_flags &= ~MIF_HIDDEN;
    }
    if ((uCommands & MTC_SELECT) != 0) {
        item->gob_currentFrameIndex = MENU_SELECTED;
    }
    if ((uCommands & MTC_DESELECT) != 0) {
        item->gob_currentFrameIndex = MENU_NORMAL;
    }
    if ((uCommands & MTC_RESET_COLOURS) != 0) {
        uMenuTextColorPhase = 0;
    }
    if ((uCommands & MTC_GET_ABOVE) != 0) {
        return item->mi_idAbove;
    }
    if ((uCommands & MTC_GET_BELOW) != 0) {
        return item->mi_idBelow;
    }
    return 0;
}

/* 0x40C210
   Type 123 init: one line of a menu */
void MenuItemInit(MenuItem *item, int bRemoved)
{
    eExitTransition = ET_FADE;
    bBackgroundStatic = 0;
    item->mi_value = 0;
    if (item->mi_kind == MIK_ON_OFF) {
        switch (item->mi_id) {
        case OPTI_SFX:
            item->mi_value = bSavedSfxEnabled != 0;
            break;
        case OPTI_MUSIC:
            item->mi_value = bSavedMusicEnabled != 0;
            break;
        case OPTI_VOICE:
            item->mi_value = bSavedVoiceEnabled != 0;
            break;
        default:
            item->mi_value = 1;
        }
    }
    if (iCurrentLevel == LV_OPTIONS_SCREEN && (item->mi_id == 2 || item->mi_id == 1)) {
        item->gob_currentFrameIndex = MENU_SELECTED;
    }
    else {
        item->gob_currentFrameIndex = MENU_NORMAL;
    }
}

/* 0x40C330
   Object type 123 doit: empty */
void MenuItemDoit(GXObject *obj)
{
}

/* 0x40C340
   Type 123 draw: one line of a menu with its value */
void MNU_DrawTextObject(MenuItem *obj)
{
    char *text;
    int fontId;
    int savedFrame;
    int phaseStep;

    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    if (OBI_CheckRemoveObject((GXObject *)obj) != 0) {
        return;
    }
    if ((obj->mi_flags & MIF_HIDDEN) != 0) {
        return;
    }
    if ((obj->mi_flags & MIF_NOT_AFTER_BOSS) != 0 && (aLevelInfo[iPrevLevel].flags & LVF_BOSS) != 0) {
        return;
    }
    if ((obj->mi_flags & MIF_ONLY_AFTER_BOSS) != 0 && (aLevelInfo[iPrevLevel].flags & LVF_BOSS) == 0) {
        return;
    }
    savedFrame = obj->gob_currentFrameIndex;
    if (obj->mi_kind == MIK_PICTURE) {
        obj->gob_currentFrameIndex = 0;
        GOB_DisplayObject((GXObject *)obj);
    }
    else {
        fontId = FONT_SMALL;
        switch (obj->mi_kind) {
        case MIK_ON_OFF:
            text = apszOffOn[obj->mi_value];
            break;
        case MIK_MUSIC_TEST:
            text = aMusicTest[obj->mi_value].name;
            break;
        case MIK_LARGE_TEXT:
            text = obj->mi_text;
            fontId = FONT_LARGE;
            break;
        default:
            text = obj->mi_text;
        }
        TXT_DrawObjectFontString(obj->gob_xpos, obj->gob_ypos, fontId, obj->mi_id, OBT_MENU_FONT,
                                 savedFrame == MENU_SELECTED ? (int)uMenuTextColorPhase : -1, text, NULL,
                                 obj->mi_kind == MIK_BUTTON ? OptionsGetButtonColour(obj) : TEXT_COLOUR_NORMAL);
    }
    obj->gob_currentFrameIndex = savedFrame;
    if (savedFrame == MENU_SELECTED) {
        phaseStep = FIXED(1);
        if ((obj->mi_flags & MIF_COLOUR_SPEED2) != 0) {
            phaseStep = FIXED(1) / 2;
        }
        else if ((obj->mi_flags & MIF_COLOUR_SPEED3) != 0) {
            phaseStep = FIXED(1) / 3;
        }
        MNU_AdvanceTextColor(phaseStep);
    }
}
