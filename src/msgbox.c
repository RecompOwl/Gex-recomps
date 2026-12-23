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
    GXLoadObject *loadData;

    box = (MsgBox *)GOB_AddObject(OBT_HINT_BOX,x,y,NULL);
    if (box != NULL) {
        pFlags = &box->mb_flags;
        box->mb_text = text;
        box->mb_margins = 0x6000a;
        box->mb_state = 0x70000;
        if (iCurrentLevel == LV_TITLE) {
            *pFlags = MBF_REMOVE_WHEN_CLOSED|MBF_WAIT_FOR_KEY;
        }
        else {
            *pFlags = MBF_REMOVE_WHEN_CLOSED|MBF_FREEZE_SCENE|MBF_WAIT_FOR_KEY;
        }
        loadData = apMsgBoxLoadData[iPicture];
        box->mb_picture = loadData;
        if ((iMsgBoxStyle == 4) && (loadData == NULL)) {
            GOB_RemoveObject((GXObject *)box);
            return;
        }
        MsgBoxOpen(box);
        box->mb_state = box->mb_state & 0xfffffff1 | 1;
        box->mb_width = 0;
        box->mb_height = 0;
        *pFlags = *pFlags | MBF_REMOVE_WHEN_CLOSED;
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
    if ((((loadData != NULL) && (loadData->gxlob_version != 0)) && (0 < loadData->gxlob_numAnims)) && (*loadData->gxlob_numFrames == 1)) {
        bOnePicture = true;
    }
    if ((obj->mb_font == NULL) || (!bOnePicture)) {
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
    uint boxW;
    int maxW;
    int boxH;
    uint lineFlags;
    char c;
    CD_UIMAGE *pImage;

    text = obj->mb_text;
    GOB_SetObjectDisplayPriority((GXObject *)obj,9);
    obj->mb_flags |= MBF_READY;
    obj->mb_state &= 0xfffffff0;
    /* Style 4: the box fits round a picture (16 px on each side) */
    if ((iMsgBoxStyle == 4) && (obj->mb_picture != NULL)) {
        pImage = (*(**obj->mb_picture->gxlob_anims)->gxfrm_images)->gximg_image;
        boxW = ((pImage->cdu_image).cdi_width >> 0x10) + 0x20;
        boxH = ((pImage->cdu_image).cdi_height >> 0x10) + 0x20;
        if (((int)boxW < 5) || (boxH < 5)) {
            boxW = 100;
            boxH = 100;
        }
    }
    else {
        maxW = 0;
        boxH = (obj->mb_margins >> 0x10) * 2;
        c = *text;
        while (c != '\0') {
            /* Else measure the text line by line */
            nextLine = MsgBoxSplitLine(text,&lineFlags);
            width = TXT_PixelLength(text);
            if (maxW < width >> 0x10) {
                maxW = width >> 0x10;
            }
            if ((lineFlags & 1) == 0) {
                /* Put the line break back that MsgBoxSplitLine replaced with 0 */
                *nextLine = '\\';
                nextLine += 2;
            }
            if (text != nextLine) {
                boxH += (obj->mb_state >> 0x10);
            }
            text = nextLine;
            c = *nextLine;
        }
        boxW = maxW + (obj->mb_margins & 0xffff) * 2;
        boxH = (boxH - (obj->mb_state >> 0x10)) + 7;
    }
    obj->mb_fullSize = boxW | boxH << 0x10;
    /* The box grows to this size in nMsgBoxGrowTicks */
    obj->mb_growW = (int)(boxW << 0x10) / nMsgBoxGrowTicks;
    obj->mb_growH = (boxH << 0x10) / nMsgBoxGrowTicks;
}

/* 0x40D890
   Cuts the text at the next backslash. Flags: 1 last line, 2 normal line, 4 the line before "\C" is centred */
char *MsgBoxSplitLine(char *text, uint *pFlags)
{
    uint flags;
    char c;

    c = *text;
    for (; (c != '\0' && (*text != '\\')); text++) {
        c = text[1];
    }
    if ((text[1] == 'C') || (flags = 2, text[1] == 'c')) {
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
    int bRemoved;

    bRemoved = OBI_CheckRemoveObject((GXObject *)obj);
    if ((bRemoved == 0) && ((obj->mb_flags & MBF_READY) == 0)) {
        MsgBoxOpen(obj);
    }
}

/* 0x40D910
   Object type 352 collision: opens the box when touched */
void MsgBoxClid(MsgBox *obj, CollideInfo *clid)
{
    if (((clid->cld_small != 0) && ((obj->mb_state & 0xf) == 0)) && ((obj->gob_pgobClidWith->gob_phaClid->gxha_left & 0xffffU) == 1)) {
        obj->mb_width = 0;
        obj->mb_height = 0;
        obj->mb_state = obj->mb_state & 0xfffffff1 | 1;
    }
    obj->mb_state = obj->mb_state & 0xfffffef | 0x10;
}

/* 0x40D980
   Object type 352 draw: box grows from the screen centre, shows the text lines (\\ separated, centred), waits
   for any button, shrinks and removes itself; may freeze the scene. Widescreen: hard-coded 320x240 screen. */
void MsgBoxDraw(MsgBox *obj)
{
    char *text;
    int boxY;
    int boxX;
    char *nextLine;
    int textX;
    uint height;
    GXObject *pClear;
    GXObject picture;
    char c;
    GXLoadObject *pictureData;
    uint size;
    uint state;

    state = obj->mb_state;
    if (((byte)state & 0xf) == 3) {
        if ((obj->mb_flags & MBF_WAIT_FOR_KEY) == 0) {
            if ((state & 0x10) == 0) {
                obj->mb_state = state & 0xfffffff4 | 4;
                obj->mb_height = obj->mb_fullSize & 0xffff0000;
                obj->mb_width = obj->mb_fullSize << 0x10;
            }
        }
        else if (((((abPadPressed.run != '\0') || (abPadPressed.tongue != '\0')) || (abPadPressed.jump != '\0')) || ((abPadPressed.tail != '\0' || (abPadPressed.pause != '\0')))) || (cLastKey != '\0')) {
            obj->mb_state = state & 0xfffffff4 | 4;
            obj->mb_height = obj->mb_fullSize & 0xffff0000;
            obj->mb_width = obj->mb_fullSize << 0x10;
            abPadPressed.pause = '\0';
        }
    }
    obj->mb_state &= 0xfffffef;
    if (obj->gob_objectLoadData != NULL) {
        boxY = obj->mb_animSpeed + obj->mb_animPhase;
        obj->mb_animPhase = boxY;
        if (0xffff < boxY) {
            obj->mb_animPhase = boxY + -0x10000;
            obj->gob_currentFrameIndex++;
        }
        GOB_DisplayObject((GXObject *)obj);
    }
    state = obj->mb_state;
    switch(state & 0xf) {
    case 0:
        goto sw_caseD_0;
    case 1:
        if ((obj->mb_flags & MBF_FREEZE_SCENE) != 0) {
            iFreezeTime++;
        }
        obj->mb_state = obj->mb_state & 0xfffffff2 | 2;
        break;
    case 2:
        boxY = obj->mb_growW + obj->mb_width;
        size = obj->mb_fullSize;
        obj->mb_width = boxY;
        boxX = size * 0x10000;
        if (boxX <= boxY) {
            obj->mb_width = boxX;
        }
        height = obj->mb_growH + obj->mb_height;
        obj->mb_height = height;
        if ((size & 0xffff0000) <= height) {
            obj->mb_height = size & 0xffff0000;
        }
        if ((obj->mb_width == boxX) && (obj->mb_height == (size & 0xffff0000))) {
            obj->mb_state = state & 0xfffffff3 | 3;
        }
        break;
    case 4:
        boxY = obj->mb_growW;
        boxX = obj->mb_width - boxY;
        obj->mb_width = boxX;
        if (boxX <= boxY) {
            obj->mb_width = boxY;
        }
        boxX = obj->mb_growH;
        textX = obj->mb_height - boxX;
        obj->mb_height = textX;
        if (textX <= boxX) {
            obj->mb_height = boxX;
        }
        if ((obj->mb_width == boxY) && (obj->mb_height == boxX)) {
            obj->mb_closeDelay = 0x14;
            obj->mb_state = state & 0xfffffff5 | 5;
            if ((obj->mb_flags & MBF_FREEZE_SCENE) != 0) {
                iFreezeTime--;
            }
            if ((obj->mb_flags & MBF_REMOVE_WHEN_CLOSED) == 0) {
                return;
            }
            GOB_RemoveObject((GXObject *)obj);
            return;
        }
        break;
    case 5:
        boxY = obj->mb_closeDelay + -1;
        obj->mb_closeDelay = boxY;
        if (boxY < 1) {
            obj->mb_state = state & 0xfffffff0;
            return;
        }
        goto sw_caseD_0;
    }
    /* Box centred on the 320x240 screen */
    boxX = 0x1400000 - obj->mb_width >> 1;
    boxY = 0xf00000 - obj->mb_height >> 1;
    DrawRect(boxX,boxY,obj->mb_width,obj->mb_height,uMsgBoxRgb555,uMsgBoxPixc);
    if (((byte)obj->mb_state & 0xf) == 3) {
        pictureData = obj->mb_picture;
        if ((pictureData != NULL) && (iMsgBoxStyle == 4)) {
            pClear = &picture;
            for (boxY = 0x81; boxY != 0; boxY--) {
                (pClear->gob_node).nd_next = NULL;
                pClear = (GXObject *)&(pClear->gob_node).nd_prev;
            }
            /* Picture at the screen centre (160, 120) */
            picture.gob_xpos = iCameraX + 0xa00000;
            picture.gob_ypos = iCameraY + 0x780000;
            picture.gob_objectLoadData = pictureData;
            GOB_DisplayObject(&picture);
            return;
        }
        boxY += (obj->mb_margins & 0xffff0000);
        boxX += obj->mb_margins * 0x10000;
        c = *obj->mb_text;
        text = obj->mb_text;
        while (c != '\0') {
            nextLine = MsgBoxSplitLine(text,(uint *)&picture);
            if (((uint)picture.gob_node.nd_next & 4) == 0) {
                textX = boxX;
            }
            else {
                textX = TXT_PixelLength(text);
                textX = ((int)(obj->mb_fullSize * 0x10000 - textX) >> 1) + obj->mb_margins * -0x10000 + boxX ;
            }
            TXT_DrawPrintFP(textX,boxY,text);
            if (((uint)picture.gob_node.nd_next & 1) == 0) {
                *nextLine = '\\';
                nextLine += 2;
                boxY += (obj->mb_state & 0xffff0000);
            }
            text = nextLine;
            c = *nextLine;
        }
    }
sw_caseD_0:;
}
