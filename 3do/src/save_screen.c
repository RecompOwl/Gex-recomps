/* The screen with the saved games (level 67): three video recorders, one below the other, each with the buttons
   play, erase and copy */
#include "gex.h"

/* svi_blink: the item blinks, the rest is the time (16.16) */
#define BLINK_ON 0x80000000u
/* svp_copyItem while the panel asks whether to erase */
#define ERASE_ASKS 0x10000

static SaveItem *SaveScreenFindItem(int id)
{
    return (SaveItem *)GOB_FindByTypeAndId(OBT_SAVE_SCREEN_ITEM, id);
}

static void SaveScreenSetFrame(int id, int frame)
{
    SaveItem *item;

    item = SaveScreenFindItem(id);
    if (item != NULL) {
        item->gob_currentFrameIndex = frame;
    }
}

/* 0x57E4C
   Digit of the number of remotes on a tape. No 0 in front */
static int SaveScreenGetDigit(int slot, bool bUnits)
{
    if (bUnits) {
        return anSaveSlotRemotes[slot] % 10;
    }
    return anSaveSlotRemotes[slot] < 10 ? -1 : anSaveSlotRemotes[slot] / 10;
}

static void SaveScreenShowCount(int slot)
{
    SaveScreenSetFrame(SVI_COUNT + slot * 2, SaveScreenGetDigit(slot, false));
    SaveScreenSetFrame(SVI_COUNT + slot * 2 + 1, SaveScreenGetDigit(slot, true));
}

/* 0x58138 */
static void SaveScreenCopySlot(int from, int to)
{
    anSaveSlotRemotes[to] = anSaveSlotRemotes[from];
    SAVE_CopySlot(from, to);
    SAVE_Store(0);
    SaveScreenShowCount(to);
}

/* 0x58200 */
static void SaveScreenClearSlot(int slot)
{
    anSaveSlotRemotes[slot] = 0;
    SAVE_ClearSlot(slot);
    SAVE_Store(0);
    SaveScreenShowCount(slot);
}

/* 0x57EC0
   Object type 110 init: a button, a recorder or a digit */
void SaveScreenItemInit(SaveItem *item, int bRemoved)
{
    int digit;

    SAVE_GetRemoteCounts(anSaveSlotRemotes);
    digit = item->svi_id - SVI_COUNT;
    if (item->svi_id == SVI_PLAY) {
        item->gob_currentFrameIndex = 0;
    }
    else if (digit < 0) {
        item->gob_currentFrameIndex = -1;
    }
    else if (digit < NUM_SAVE_SLOTS * 2) {
        item->gob_currentFrameIndex = SaveScreenGetDigit(digit / 2, digit % 2 != 0);
    }
    item->svi_blink = 0;
}

/* 0x5802C
   Empty */
void SaveScreenItemDoit(SaveItem *item)
{
}

/* 0x5803C
   Next step of the blinking; false = hidden now */
static bool SaveScreenBlink(SaveItem *item)
{
    uint time;

    time = item->svi_blink & ~BLINK_ON;
    if (time >= FIXED(2)) {
        item->svi_blink = BLINK_ON;
        return false;
    }
    time += FIXED(0.5);
    item->svi_blink = BLINK_ON | time;
    return time >= FIXED(1);
}

/* 0x580BC */
void SaveScreenItemDraw(SaveItem *item)
{
    if ((item->svi_blink & BLINK_ON) == 0 || SaveScreenBlink(item)) {
        GOB_DisplayObject((GXObject *)item);
    }
}

/* The recorder that belongs to a button */
static int SaveScreenGetRecorder(const SavePanel *panel)
{
    switch (panel->svp_kind) {
    case SVK_PLAY:
        return panel->svp_selected - SVI_PLAY + SVI_RECORDER;
    case SVK_ERASE:
        return panel->svp_selected - SVI_ERASE + SVI_RECORDER;
    case SVK_COPY:
        return panel->svp_selected - SVI_COPY + SVI_RECORDER;
    default:
        return panel->svp_selected;
    }
}

/* 0x590A8
   Selects an item. bFirst: the cursor is already there */
static void SaveScreenMoveCursor(SavePanel *panel, int id, bool bFirst, E_SAVEMOVE move)
{
    SaveItem *item;
    int oldRecorder;
    int recorder;

    oldRecorder = SaveScreenGetRecorder(panel);
    item = SaveScreenFindItem(id);
    if (item == NULL) {
        return;
    }
    panel->svp_left = item->svi_left;
    panel->svp_right = item->svi_right;
    panel->svp_up = item->svi_up;
    panel->svp_down = item->svi_down;
    if (item->svi_kind == SVK_EXIT && move == SVM_UP) {
        /* Exit is below the last recorder and above the first one: from there back to the same column */
        panel->svp_up = panel->svp_selected + 2;
        panel->svp_down = panel->svp_selected;
    }
    else if (item->svi_kind == SVK_EXIT && move == SVM_DOWN) {
        panel->svp_up = panel->svp_selected;
        panel->svp_down = panel->svp_selected - 2;
    }
    panel->svp_kind = item->svi_kind;
    if (panel->svp_kind == SVK_COPY) {
        panel->svp_copyItem = item->svi_copyTo;
    }
    else if (panel->svp_kind != SVK_COPY_TO) {
        panel->svp_copyItem = 0;
    }
    if (bFirst) {
        return;
    }
    panel->svp_selected = id;
    item->gob_currentFrameIndex = 0;
    recorder = SaveScreenGetRecorder(panel);
    if (recorder != oldRecorder) {
        SaveScreenSetFrame(oldRecorder, -1);
        item = SaveScreenFindItem(recorder);
        if (item != NULL) {
            item->gob_currentFrameIndex = 0;
            item->svi_blink = 0;
        }
    }
}

/* 0x59384
   The recorder of the selected button blinks or not */
static void SaveScreenHighlight(SavePanel *panel, bool bBlinks)
{
    SaveItem *item;

    item = SaveScreenFindItem(SaveScreenGetRecorder(panel));
    if (item != NULL) {
        item->svi_blink = bBlinks ? BLINK_ON | FIXED(1) : 0;
    }
}

/* 0x59488
   Object type 122 init: the cursor of the save screen */
void SaveScreenPanelInit(SavePanel *panel, int bRemoved)
{
    panel->svp_bNew = -1;
    panel->svp_selected = SVI_PLAY;
    panel->svp_question = SVQ_NONE;
    uMenuTextColorPhase = NO_COLOUR_CYCLE;
    MNU_SaveAndResetPadMap();
}

static void SaveScreenAsk(SavePanel *panel, bool bAsks)
{
    panel->svp_question = bAsks ? SVQ_ASKS : SVQ_NONE;
    SaveScreenHighlight(panel, bAsks);
    uMenuTextColorPhase = bAsks ? 0 : NO_COLOUR_CYCLE;
    SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
}

/* The cursor goes on, and the button before it is no longer lit */
static void SaveScreenGoTo(SavePanel *panel, int id, E_SAVEMOVE move)
{
    int oldId;

    if (panel->svp_kind == SVK_COPY_TO && move != SVM_SIDEWAYS) {
        SaveScreenHighlight(panel, false);
    }
    oldId = panel->svp_selected;
    SaveScreenMoveCursor(panel, id, false, move);
    SaveScreenSetFrame(oldId, -1);
    if (panel->svp_kind == SVK_COPY_TO && move != SVM_SIDEWAYS) {
        SaveScreenHighlight(panel, true);
    }
    SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
}

/* The answer to "copy to which tape": from the target back to the copy button */
static void SaveScreenEndCopy(SavePanel *panel)
{
    SaveScreenMoveCursor(panel, panel->svp_copyItem, false, SVM_DOWN);
    panel->svp_copyItem = panel->svp_selected - SVI_COPY + SVI_RECORDER;
    SaveScreenAsk(panel, false);
}

/* 0x594DC
   Object type 122 doit: moves the cursor and uses the buttons */
void SaveScreenPanelDoit(SavePanel *panel)
{
    bool bAnyButton;
    int source;

    if (panel->svp_bNew == -1) {
        SaveScreenMoveCursor(panel, panel->svp_selected, true, SVM_SIDEWAYS);
        panel->svp_bNew = 0;
        SaveScreenSetFrame(SVI_RECORDER, 0);
        return;
    }
    bAnyButton =
        abPadPressed.tongue != 0 || abPadPressed.tail != 0 || abPadPressed.jump != 0 || abPadPressed.pause != 0;
    if (abPadPressed.stop != 0 || (panel->svp_kind == SVK_EXIT && bAnyButton)) {
        iGameMode = GM_PLAY_LEVEL;
        iCurrentLevel = LV_TITLE;
        eExitTransition = ET_FADE;
        MNU_RestorePadMap();
        SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
        return;
    }
    if (panel->svp_kind == SVK_PLAY && bAnyButton) {
        MNU_RestorePadMap();
        SAVE_UseSlot(panel->svp_selected - SVI_PLAY);
        iGameMode = GM_CHANGE_LEVEL;
        eExitTransition = ET_FADE;
        SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
        return;
    }
    if (panel->svp_kind == SVK_ERASE) {
        if ((panel->svp_copyItem & ERASE_ASKS) != 0) {
            /* "B to erase, C to cancel" */
            if (abPadPressed.tail != 0 || abPadPressed.jump != 0) {
                if (abPadPressed.tail != 0) {
                    SaveScreenClearSlot(panel->svp_selected - SVI_ERASE);
                }
                panel->svp_copyItem = 0;
                SaveScreenAsk(panel, false);
            }
            return;
        }
        if (bAnyButton) {
            panel->svp_copyItem = ERASE_ASKS;
            SaveScreenAsk(panel, true);
            return;
        }
    }
    if (panel->svp_kind == SVK_COPY && bAnyButton) {
        source = panel->svp_selected;
        SaveScreenMoveCursor(panel, panel->svp_copyItem, false, SVM_SIDEWAYS);
        panel->svp_copyItem = source;
        SaveScreenAsk(panel, true);
        return;
    }
    if (panel->svp_kind == SVK_COPY_TO) {
        if (abPadPressed.tongue != 0) {
            SaveScreenCopySlot(panel->svp_copyItem - SVI_COPY, panel->svp_selected - SVI_RECORDER);
            SaveScreenEndCopy(panel);
            return;
        }
        if (abPadPressed.jump != 0) {
            SaveScreenEndCopy(panel);
            return;
        }
    }
    if (abPadPressed.left != 0 && panel->svp_left != -1) {
        SaveScreenGoTo(panel, panel->svp_left, SVM_SIDEWAYS);
    }
    else if (abPadPressed.up != 0 && panel->svp_up != -1) {
        SaveScreenGoTo(panel, panel->svp_up, SVM_UP);
    }
    else if (abPadPressed.right != 0 && panel->svp_right != -1) {
        SaveScreenGoTo(panel, panel->svp_right, SVM_SIDEWAYS);
    }
    else if (abPadPressed.down != 0 && panel->svp_down != -1) {
        SaveScreenGoTo(panel, panel->svp_down, SVM_DOWN);
    }
}

static void SaveScreenDrawText(int x, int y, char *text)
{
    TXT_DrawObjectFontString(x, y, FONT_SMALL, FONT_SMALL, OBT_MENU_FONT, uMenuTextColorPhase, text, NULL,
                             TEXT_COLOUR_NORMAL);
}

/* 0x59BCC
   Object type 122 draw: the panel and its question */
void SaveScreenPanelDraw(SavePanel *panel)
{
    GOB_DisplayObject((GXObject *)panel);
    if (panel->svp_question == SVQ_NONE) {
        return;
    }
    if (panel->svp_kind == SVK_ERASE) {
        SaveScreenDrawText(GEX_POS(95.5), GEX_POS(200), "B to erase");
        SaveScreenDrawText(GEX_POS(90), GEX_POS(218), "C to cancel");
    }
    else {
        SaveScreenDrawText(GEX_POS(55), GEX_POS(185), "Copy to which tape ?");
        SaveScreenDrawText(GEX_POS(115.5), GEX_POS(203), "A to copy");
        SaveScreenDrawText(GEX_POS(104.5), GEX_POS(221), "C to cancel");
    }
    MNU_AdvanceTextColor(FIXED(1));
}
