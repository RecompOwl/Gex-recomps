#include "gex.h"

/* 0x40D5C0
   Type 329: hidden */
void Obj329Init(GXObject *obj, int bRemoved)
{
    obj->gob_currentFrameIndex = -1;
}

/* 0x40D5D0
   Type 329: empty */
void Obj329Doit(GXObject *obj)
{
}

/* 0x40D5E0
   Type 329: empty */
void Obj329Draw(GXObject *obj)
{
}

/* 0x40D5F0
   Opens a hint box (type 352) with text and picture at (x, y), used by the guide hints */
void MNU_InGameDialogBox(int x, int y, char *text, int iPicture)
{
    MsgBox *box;
    E_MBF *pFlags;

    box = (MsgBox *)GOB_AddObject(OBT_HINT_BOX, x, y, NULL);
    if (box != NULL) {
        pFlags = &box->mb_flags;
        box->mb_text = text;
        box->mb_margins = 0x6000a;
        box->mb_state = 0x70000;
        if (iCurrentLevel == LV_TITLE) {
            *pFlags = MBF_REMOVE_WHEN_CLOSED | MBF_WAIT_FOR_KEY;
        }
        else {
            *pFlags = MBF_REMOVE_WHEN_CLOSED | MBF_FREEZE_SCENE | MBF_WAIT_FOR_KEY;
        }
        box->mb_picture = apMsgBoxLoadData[iPicture];
        if (iMsgBoxStyle == 4 && box->mb_picture == NULL) {
            GOB_RemoveObject((GXObject *)box);
            return;
        }
        MsgBoxOpen(box);
        box->mb_state = (box->mb_state & 0xfffffff1) | 1;
        box->mb_width = 0;
        box->mb_height = 0;
        *pFlags |= MBF_REMOVE_WHEN_CLOSED;
        CLD_RemoveObjectCollision((GXObject *)box);
        box->gob_clidFunc = NULL;
    }
}

/* 0x40D6D0
   Object type 352 init: message box (text and optional picture) */
void MsgBoxInit(MsgBox *obj)
{
    GXLoadObject *loadData;
    bool bOnePicture;

    bOnePicture = false;
    loadData = obj->gob_objectLoadData;
    if (loadData != NULL && loadData->gxlob_version != 0 && loadData->gxlob_numAnims > 0 &&
        *loadData->gxlob_numFrames == 1) {
        bOnePicture = true;
    }
    if (obj->mb_font == NULL || !bOnePicture) {
        obj->mb_font = loadData;
    }
    else {
        /* Own graphics = picture of the box; the font comes from the object table */
        obj->mb_picture = loadData;
        obj->mb_font = paObjectLoadDataTable[((uint)obj->mb_font & 0xffff) - 1].gte_loadData;
    }
    obj->gob_objectLoadData = obj->mb_font;
}

/* 0x40D740
   Measures the text (or the picture in style 4) and sets the size of the box */
void MsgBoxOpen(MsgBox *obj)
{
    char *text;
    char *nextLine;
    int width;
    int boxW;
    int maxW;
    int boxH;
    uint lineFlags;
    char c;
    CD_UIMAGE *pImage;

    text = obj->mb_text;
    GOB_SetObjectDisplayPriority((GXObject *)obj, 9);
    obj->mb_flags |= MBF_READY;
    obj->mb_state &= 0xfffffff0;
    /* Style 4: the box fits round a picture (16 px on each side) */
    if (iMsgBoxStyle == 4 && obj->mb_picture != NULL) {
        pImage = (*(**obj->mb_picture->gxlob_anims)->gxfrm_images)->gximg_image;
        boxW = (pImage->cdu_image.cdi_width >> 16) + 0x20;
        boxH = (pImage->cdu_image.cdi_height >> 16) + 0x20;
        if (boxW < 5 || boxH < 5) {
            boxW = 0x64;
            boxH = 100;
        }
    }
    else {
        maxW = 0;
        boxH = (obj->mb_margins >> 16) * 2;
        for (c = *text; c != '\0'; c = *nextLine) {
            /* Else measure the text line by line */
            nextLine = MsgBoxSplitLine(text, &lineFlags);
            width = TXT_PixelLength(text);
            if (maxW < width >> 16) {
                maxW = width >> 16;
            }
            if ((lineFlags & 1) == 0) {
                /* Put the line break back that MsgBoxSplitLine replaced with 0 */
                *nextLine = '\\';
                nextLine += 2;
            }
            if (text != nextLine) {
                boxH += obj->mb_state >> 16;
            }
            text = nextLine;
        }
        boxW = maxW + (obj->mb_margins & 0xffff) * 2;
        boxH = boxH - (obj->mb_state >> 16) + 7;
    }
    obj->mb_fullSize = boxW | (boxH << 16);
    /* The box grows to this size in nMsgBoxGrowTicks */
    obj->mb_growW = (int)FIXED(boxW) / nMsgBoxGrowTicks;
    obj->mb_growH = FIXED(boxH) / nMsgBoxGrowTicks;
}

/* 0x40D890
   Cuts the text at the next backslash. Flags: 1 last line, 2 normal line, 4 the line before "\C" is centred */
char *MsgBoxSplitLine(char *text, uint *pFlags)
{
    uint flags;
    char c;

    c = *text;
    for (; c != '\0' && *text != '\\'; text++) {
        c = text[1];
    }
    if (text[1] == 'C' || (flags = 2, text[1] == 'c')) {
        flags = 4;
    }
    if (*text == '\0') {
        *pFlags = 1;
        return text;
    }
    *text = '\0';
    *pFlags = flags;
    return text;
}

/* 0x40D8E0
   Object type 352 doit */
void MsgBoxDoit(MsgBox *obj)
{
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0 && (obj->mb_flags & MBF_READY) == 0) {
        MsgBoxOpen(obj);
    }
}

/* 0x40D910
   Object type 352 collision: opens the box when touched */
void MsgBoxClid(MsgBox *obj, CollideInfo *clid)
{
    if (clid->cld_small != 0 && (obj->mb_state & 0xf) == 0 &&
        HIT_AREA_TYPE(obj->gob_pgobClidWith->gob_phaClid) == HA_ATTACK) {
        obj->mb_width = 0;
        obj->mb_height = 0;
        obj->mb_state = (obj->mb_state & 0xfffffff1) | 1;
    }
    obj->mb_state = (obj->mb_state & 0xfffffef) | 0x10;
}

/* Low 4 bits of mb_state: 0 closed, 1 new, 2 grows, 3 open, 4 shrinks, 5 just closed */
static void MsgBoxSetState(MsgBox *obj, uint state)
{
    obj->mb_state = (obj->mb_state & 0xfffffff0) | state;
}

/* 0x40D980
   Object type 352 draw: box grows from the screen centre, shows the text lines (\\ separated, centred), waits
   for any button, shrinks and removes itself; may freeze the scene. Widescreen: hard-coded 320x240 screen. */
void MsgBoxDraw(MsgBox *obj)
{
    GXObject picture;
    char *text;
    char *nextLine;
    uint lineFlags;
    uint fullWidth;
    uint fullHeight;
    int boxX;
    int boxY;
    int textX;

    fullWidth = FIXED(obj->mb_fullSize);
    fullHeight = obj->mb_fullSize & 0xffff0000;
    if ((obj->mb_state & 0xf) == 3) {
        /* Open: closes at once, or when any button or key is pressed */
        if ((obj->mb_flags & MBF_WAIT_FOR_KEY) == 0) {
            if ((obj->mb_state & 0x10) == 0) {
                MsgBoxSetState(obj, 4);
                obj->mb_width = fullWidth;
                obj->mb_height = fullHeight;
            }
        }
        else if (abPadPressed.run != 0 || abPadPressed.tongue != 0 || abPadPressed.jump != 0 ||
                 abPadPressed.tail != 0 || abPadPressed.pause != 0 || cLastKey != 0) {
            MsgBoxSetState(obj, 4);
            obj->mb_width = fullWidth;
            obj->mb_height = fullHeight;
            abPadPressed.pause = 0;
        }
    }
    obj->mb_state &= 0x0fffffef;
    if (obj->gob_objectLoadData != NULL) {
        obj->mb_animPhase += obj->mb_animSpeed;
        if (obj->mb_animPhase >= 0x10000) {
            obj->mb_animPhase -= 0x10000;
            obj->gob_currentFrameIndex++;
        }
        GOB_DisplayObject((GXObject *)obj);
    }
    switch (obj->mb_state & 0xf) {
    case 0:
        return;
    case 1:
        if ((obj->mb_flags & MBF_FREEZE_SCENE) != 0) {
            iFreezeTime++;
        }
        MsgBoxSetState(obj, 2);
        break;
    case 2:
        /* Grows */
        obj->mb_width = min(obj->mb_width + obj->mb_growW, (int)fullWidth);
        obj->mb_height = min((uint)(obj->mb_height + obj->mb_growH), fullHeight);
        if (obj->mb_width == fullWidth && obj->mb_height == fullHeight) {
            MsgBoxSetState(obj, 3);
        }
        break;
    case 4:
        /* Shrinks */
        obj->mb_width = max(obj->mb_width - obj->mb_growW, obj->mb_growW);
        obj->mb_height = max(obj->mb_height - obj->mb_growH, obj->mb_growH);
        if (obj->mb_width == obj->mb_growW && obj->mb_height == obj->mb_growH) {
            MsgBoxSetState(obj, 5);
            obj->mb_closeDelay = 20;
            if ((obj->mb_flags & MBF_FREEZE_SCENE) != 0) {
                iFreezeTime--;
            }
            if ((obj->mb_flags & MBF_REMOVE_WHEN_CLOSED) != 0) {
                GOB_RemoveObject((GXObject *)obj);
            }
            return;
        }
        break;
    case 5:
        /* Closed: a short wait before it can open again */
        obj->mb_closeDelay--;
        if (obj->mb_closeDelay <= 0) {
            MsgBoxSetState(obj, 0);
        }
        return;
    }
    /* Box centred on the 320x240 screen */
    boxX = (0x1400000 - obj->mb_width) >> 1;
    boxY = (0xf00000 - obj->mb_height) >> 1;
    DrawRect(boxX, boxY, obj->mb_width, obj->mb_height, uMsgBoxRgb555, uMsgBoxPixc);
    if ((obj->mb_state & 0xf) != 3) {
        return;
    }
    if (obj->mb_picture != NULL && iMsgBoxStyle == 4) {
        /* Picture at the screen centre (160, 120) */
        memset(&picture, 0, sizeof(picture));
        picture.gob_xpos = iCameraX + GEX_POS(160);
        picture.gob_ypos = iCameraY + GEX_POS(120);
        picture.gob_objectLoadData = obj->mb_picture;
        GOB_DisplayObject(&picture);
        return;
    }
    /* mb_margins: x in the lower, y in the upper half. The upper half of mb_state is the height of a line */
    boxX += FIXED(obj->mb_margins);
    boxY += obj->mb_margins & 0xffff0000;
    for (text = obj->mb_text; *text != '\0'; text = nextLine) {
        nextLine = MsgBoxSplitLine(text, &lineFlags);
        textX = boxX;
        if ((lineFlags & 4) != 0) {
            /* Centred in the box */
            textX += ((int)(fullWidth - TXT_PixelLength(text)) >> 1) - (int)FIXED(obj->mb_margins);
        }
        TXT_DrawPrintFP(textX, boxY, text);
        if ((lineFlags & 1) == 0) {
            /* Put the line break back that MsgBoxSplitLine replaced with 0 */
            *nextLine = '\\';
            nextLine += 2;
            boxY += obj->mb_state & 0xffff0000;
        }
    }
}
