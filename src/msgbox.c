#include "gex.h"

/* 0x5B978
   Type 329: hidden */
void Obj329Init(GXObject *obj, int bRemoved)
{
    obj->gob_currentFrameIndex = -1;
}

/* 0x5B990
   Type 329: empty */
void Obj329Doit(GXObject *obj)
{
}

/* 0x5B9A0
   Type 329: empty */
void Obj329Draw(GXObject *obj)
{
}

/* Low bits of mb_state */
static void MsgBoxSetState(MsgBox *obj, uint state)
{
    obj->mb_state = (obj->mb_state & ~MBS_MASK) | state;
}

/* Puts the line break back that MsgBoxSplitLine replaced with 0; returns the next line */
static char *MsgBoxJoinLine(char *lineEnd)
{
    *lineEnd = '\\';
    return lineEnd + 2;
}

/* 0x5B9B0
   Opens a hint box (type 352) with text and picture at (x, y), used by the guide hints */
void MNU_InGameDialogBox(int x, int y, char *text, int iPicture)
{
    MsgBox *box;

    box = (MsgBox *)GOB_AddObject(OBT_HINT_BOX, x, y, NULL);
    if (box == NULL) {
        return;
    }
    box->mb_text = text;
    box->mb_margins = PACK_XY(10, 6);
    box->mb_state = PACK_XY(MBS_CLOSED, MSGBOX_LETTER_HEIGHT);
    box->mb_flags = MBF_REMOVE_WHEN_CLOSED | MBF_WAIT_FOR_KEY;
    if (iCurrentLevel != LV_TITLE) {
        box->mb_flags |= MBF_FREEZE_SCENE;
    }
    box->mb_picture = apMsgBoxLoadData[iPicture];
    if (iMsgBoxStyle == MSGBOX_STYLE_PICTURE && box->mb_picture == NULL) {
        GOB_RemoveObject((GXObject *)box);
        return;
    }
    MsgBoxOpen(box);
    MsgBoxSetState(box, MBS_NEW);
    box->mb_width = 0;
    box->mb_height = 0;
    box->mb_flags |= MBF_REMOVE_WHEN_CLOSED;
    CLD_RemoveObjectCollision((GXObject *)box);
    box->gob_clidFunc = NULL;
}

/* 0x5BB1C
   Object type 352 init: message box (text and optional picture) */
void MsgBoxInit(MsgBox *obj, int bRemoved)
{
    GXLoadObject *loadData;
    bool bOnePicture;

    bOnePicture = false;
    loadData = obj->gob_objectLoadData;
    if (loadData != NULL && loadData->gxlob_version != 0 && loadData->gxlob_numAnims > 0 &&
        *loadData->gxlob_numFrames == 1) {
        bOnePicture = true;
    }
    if (obj->mb_fontNumber != 0 && bOnePicture) {
        /* Own graphics = picture of the box; the font comes from the object table (start value) */
        obj->mb_picture = loadData;
        obj->gob_objectLoadData = GOB_GetTableGraphics(WIRED_ENTRY(obj->mb_fontNumber));
    }
}

/* 0x5BBC8
   Measures the text (or the picture in style MSGBOX_STYLE_PICTURE) and sets the size of the box */
void MsgBoxOpen(MsgBox *obj)
{
    char *text;
    char *nextLine;
    int width;
    int boxW;
    int maxW;
    int boxH;
    int lineHeight;
    uint lineFlags;
    CD_UIMAGE *pImage;

    text = obj->mb_text;
    GOB_SetObjectDisplayPriority((GXObject *)obj, LAYER_FRONT);
    obj->mb_flags |= MBF_READY;
    MsgBoxSetState(obj, MBS_CLOSED);
    if (iMsgBoxStyle == MSGBOX_STYLE_PICTURE && obj->mb_picture != NULL) {
        /* The box fits round the picture, 16 px on each side */
        pImage = GOB_GetAnimFrame(obj->mb_picture, 0, 0)->gxfrm_images[0]->gximg_image;
        boxW = FIXED_INT(pImage->cdu_image.cdi_width) + 2 * 16;
        boxH = FIXED_INT(pImage->cdu_image.cdi_height) + 2 * 16;
        if (boxW < 5 || boxH < 5) {
            boxW = 100;
            boxH = 100;
        }
    }
    else {
        maxW = 0;
        lineHeight = PACKED_Y(obj->mb_state);
        boxH = PACKED_Y(obj->mb_margins) * 2;
        while (*text != '\0') {
            nextLine = MsgBoxSplitLine(text, &lineFlags);
            width = TXT_PixelLength(text);
            maxW = max(maxW, GEX_POS_PIXEL(width));
            if ((lineFlags & MBL_LAST) == 0) {
                nextLine = MsgBoxJoinLine(nextLine);
            }
            if (text != nextLine) {
                boxH += lineHeight;
            }
            text = nextLine;
        }
        boxW = maxW + PACKED_X(obj->mb_margins) * 2;
        boxH += MSGBOX_LETTER_HEIGHT - lineHeight;
    }
    obj->mb_fullSize = PACK_XY(boxW, boxH);
    /* The box grows to this size in nMsgBoxGrowTicks */
    obj->mb_growW = (int)GEX_POS(boxW) / nMsgBoxGrowTicks;
    obj->mb_growH = GEX_POS(boxH) / nMsgBoxGrowTicks;
}

/* 0x5BA98
   Cuts the text at the next backslash and tells what kind of line it is (E_MSGBOXLINE) */
char *MsgBoxSplitLine(char *text, uint *pFlags)
{
    while (*text != '\0' && *text != '\\') {
        text++;
    }
    if (*text == '\0') {
        *pFlags = MBL_LAST;
        return text;
    }
    *pFlags = text[1] == 'C' || text[1] == 'c' ? MBL_CENTRED : MBL_NORMAL;
    *text = '\0';
    return text;
}

/* 0x5BD58
   Object type 352 doit */
void MsgBoxDoit(MsgBox *obj)
{
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0 && (obj->mb_flags & MBF_READY) == 0) {
        MsgBoxOpen(obj);
    }
}

/* 0x5BD98
   Object type 352 collision: opens the box when touched */
void MsgBoxClid(MsgBox *obj, CollideInfo *clid)
{
    if (clid->cld_small != 0 && (obj->mb_state & MBS_MASK) == MBS_CLOSED &&
        HIT_AREA_TYPE(obj->gob_pgobClidWith->gob_phaClid) == HA_ATTACK) {
        obj->mb_width = 0;
        obj->mb_height = 0;
        MsgBoxSetState(obj, MBS_NEW);
    }
    obj->mb_state = (obj->mb_state & ~MBS_UNUSED_BITS) | MBS_TOUCHED;
}

/* Starts to close the box */
static void MsgBoxClose(MsgBox *obj)
{
    MsgBoxSetState(obj, MBS_SHRINKS);
    obj->mb_width = GEX_POS(PACKED_X(obj->mb_fullSize));
    obj->mb_height = GEX_POS(PACKED_Y(obj->mb_fullSize));
}

/* The lines of the text, separated by a backslash and a letter */
static void MsgBoxDrawText(MsgBox *obj, int boxX, int boxY)
{
    char *text;
    char *nextLine;
    uint lineFlags;
    int x;
    int y;

    y = boxY + GEX_POS(PACKED_Y(obj->mb_margins));
    text = obj->mb_text;
    while (*text != '\0') {
        nextLine = MsgBoxSplitLine(text, &lineFlags);
        x = boxX + GEX_POS(PACKED_X(obj->mb_margins));
        if ((lineFlags & MBL_CENTRED) != 0) {
            x = boxX + ((int)(GEX_POS(PACKED_X(obj->mb_fullSize)) - TXT_PixelLength(text)) >> 1);
        }
        TXT_DrawPrintP(x, y, text, 0);
        if ((lineFlags & MBL_LAST) == 0) {
            nextLine = MsgBoxJoinLine(nextLine);
            y += GEX_POS(PACKED_Y(obj->mb_state));
        }
        text = nextLine;
    }
}

/* Open: until a button is pressed, or as long as somebody touches it */
static void MsgBoxCheckClose(MsgBox *obj)
{
    bool bClose;

    if ((obj->mb_flags & MBF_WAIT_FOR_KEY) != 0) {
        bClose =
            abPadPressed.tongue != 0 || abPadPressed.tail != 0 || abPadPressed.jump != 0 || abPadPressed.pause != 0;
    }
    else {
        bClose = (obj->mb_state & MBS_TOUCHED) == 0;
    }
    if (bClose) {
        MsgBoxClose(obj);
    }
}

/* Opens and closes: the size of the box in this tick. false = nothing to draw */
static bool MsgBoxUpdateSize(MsgBox *obj)
{
    int fullWidth;
    int fullHeight;

    fullWidth = GEX_POS(PACKED_X(obj->mb_fullSize));
    fullHeight = GEX_POS(PACKED_Y(obj->mb_fullSize));
    switch (obj->mb_state & MBS_MASK) {
    case MBS_CLOSED:
        return false;
    case MBS_NEW:
        if ((obj->mb_flags & MBF_FREEZE_SCENE) != 0) {
            iFreezeTime++;
        }
        MsgBoxSetState(obj, MBS_GROWS);
        break;
    case MBS_GROWS:
        obj->mb_width = min(obj->mb_width + obj->mb_growW, fullWidth);
        obj->mb_height = min(obj->mb_height + obj->mb_growH, fullHeight);
        if (obj->mb_width == fullWidth && obj->mb_height == fullHeight) {
            MsgBoxSetState(obj, MBS_OPEN);
        }
        break;
    case MBS_SHRINKS:
        obj->mb_width = max(obj->mb_width - obj->mb_growW, obj->mb_growW);
        obj->mb_height = max(obj->mb_height - obj->mb_growH, obj->mb_growH);
        if (obj->mb_width == obj->mb_growW && obj->mb_height == obj->mb_growH) {
            MsgBoxSetState(obj, MBS_JUST_CLOSED);
            obj->mb_closeDelay = 20;
            if ((obj->mb_flags & MBF_FREEZE_SCENE) != 0) {
                iFreezeTime--;
            }
            if ((obj->mb_flags & MBF_REMOVE_WHEN_CLOSED) != 0) {
                GOB_RemoveObject((GXObject *)obj);
            }
            return false;
        }
        break;
    case MBS_JUST_CLOSED:
        /* A short wait before it can open again */
        obj->mb_closeDelay--;
        if (obj->mb_closeDelay <= 0) {
            MsgBoxSetState(obj, MBS_CLOSED);
        }
        return false;
    }
    return true;
}

/* The picture on the open box */
static void MsgBoxDrawPicture(MsgBox *obj)
{
    GXObject picture;

    memset(&picture, 0, sizeof(picture));
    picture.gob_xpos = iCameraX + SCREEN_MIDDLE_X;
    picture.gob_ypos = iCameraY + SCREEN_MIDDLE_Y;
    picture.gob_objectLoadData = obj->mb_picture;
    GOB_DisplayObject(&picture);
}

/* 0x5BE10
   Object type 352 draw: box grows from the screen centre, shows the text or the picture, waits for any button,
   shrinks and removes itself; may freeze the scene */
void MsgBoxDraw(MsgBox *obj)
{
    int boxX;
    int boxY;

    if ((obj->mb_state & MBS_MASK) == MBS_OPEN) {
        MsgBoxCheckClose(obj);
    }
    obj->mb_state &= ~(MBS_UNUSED_BITS | MBS_TOUCHED);
    if (obj->gob_objectLoadData != NULL) {
        obj->mb_animPhase += obj->mb_animSpeed;
        if (obj->mb_animPhase >= FIXED(1)) {
            obj->mb_animPhase -= FIXED(1);
            obj->gob_currentFrameIndex++;
        }
        GOB_DisplayObject((GXObject *)obj);
    }
    if (!MsgBoxUpdateSize(obj)) {
        return;
    }
    boxX = (GEX_POS(SCREEN_WIDTH) - obj->mb_width) >> 1;
    boxY = (GEX_POS(SCREEN_HEIGHT) - obj->mb_height) >> 1;
    DrawRect(boxX, boxY, obj->mb_width, obj->mb_height, uMsgBoxRgb555, uMsgBoxPixc);
    if ((obj->mb_state & MBS_MASK) != MBS_OPEN) {
        return;
    }
    if (iMsgBoxStyle == MSGBOX_STYLE_PICTURE && obj->mb_picture != NULL) {
        MsgBoxDrawPicture(obj);
    }
    else {
        MsgBoxDrawText(obj, boxX, boxY);
    }
}
