#include "gex.h"

/* 0x23ED4
   Fills auRezPlut with new black and white noise, once per tick */
void RezInit(GXObject *obj)
{
    int i;

    if (uTimer != uRezStaticTime) {
        uRezStaticTime = uTimer;
        for (i = 0; i < NUM_PLUT_COLOURS; i++) {
            auRezPlut[i] = UTL_ReallyRandom32() % 2 == 0 ? RGB555_WHITE : 0;
        }
    }
}

/* Position relative to the parents -> position in the level. Returns true if there is a parent */
static bool RezAddParentPos(GXObject *obj)
{
    GXObject *parent;

    for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
        obj->gob_xpos += parent->gob_xpos;
        obj->gob_ypos += parent->gob_ypos;
    }
    return obj->gob_parent != NULL;
}

static void RezRestorePos(GXObject *obj, bool bHasParent, int x, int y)
{
    if (bHasParent) {
        obj->gob_xpos = x;
        obj->gob_ypos = y;
    }
}

/* The object (unless picturePixc is 0) and over it the same shape filled with static */
static void RezDrawLayers(GXObject *obj, uint picturePixc, uint staticPixc)
{
    int savedX;
    int savedY;
    int savedXScale;
    int savedYScale;

    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedXScale = obj->gob_xScale;
    savedYScale = obj->gob_yScale;
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        ZOOM_ApplyToObjectShifted(obj);
    }
    if (picturePixc != 0) {
        obj->gob_pixc = picturePixc;
        obj->gob_plut = NULL;
        GOB_DisplayObjectScaleAndRotate(obj);
    }
    obj->gob_pixc = staticPixc;
    obj->gob_plut = auRezPlut;
    GOB_DisplayObjectScaleAndRotate(obj);
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
        obj->gob_xScale = savedXScale;
        obj->gob_yScale = savedYScale;
    }
}

/* 0x23F88
   Appearing, part 2: the object fades in, the static fades out; then the normal draw function */
void RezInDraw2(GXObject *obj)
{
    bool bHasParent;
    int savedX;
    int savedY;
    int step;

    RezInit(obj);
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    bHasParent = RezAddParentPos(obj);
    step = obj->gob_flashTime;
    if (auRezFade[step] != 0) {
        RezDrawLayers(obj, auRezFade[step], auRezFade[LAST_REZ_STEP - step]);
        obj->gob_flashTime++;
    }
    else {
        obj->gob_pixc = 0;
        obj->gob_plut = NULL;
        obj->gob_drawFunc = aObjectTypeTable[obj->gob_type].gdat_drawFunc;
        obj->gob_flashTime = 0;
        obj->gob_drawFunc(obj);
    }
    RezRestorePos(obj, bHasParent, savedX, savedY);
}

/* 0x24140
   Appearing, part 1: only static that fades in; then RezInDraw2 */
void RezInDraw(GXObject *obj)
{
    bool bHasParent;
    int savedX;
    int savedY;
    uint fade;

    RezInit(obj);
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    bHasParent = RezAddParentPos(obj);
    fade = auRezFade[obj->gob_flashTime];
    obj->gob_flashTime++;
    if (fade != 0) {
        RezDrawLayers(obj, 0, fade);
    }
    else {
        obj->gob_drawFunc = RezInDraw2;
        obj->gob_flashTime = 0;
        RezRestorePos(obj, bHasParent, savedX, savedY);
        RezInDraw2(obj);
    }
    RezRestorePos(obj, bHasParent, savedX, savedY);
}

/* 0x242A8
   Dissolving, part 2: the static fades out, then the object is removed (not with OB2_REZ_KEEP) */
void RezOutDraw2(GXObject *obj)
{
    bool bHasParent;
    int savedX;
    int savedY;
    uint fade;

    RezInit(obj);
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    bHasParent = RezAddParentPos(obj);
    if ((uint)obj->gob_flashTime <= LAST_REZ_STEP) {
        fade = auRezFade[LAST_REZ_STEP - obj->gob_flashTime];
        obj->gob_flashTime++;
        RezDrawLayers(obj, 0, fade);
    }
    else {
        obj->gob_flashTime = 0;
        obj->gob_pixc = 0;
        obj->gob_plut = NULL;
        obj->gob_drawFunc = aObjectTypeTable[obj->gob_type].gdat_drawFunc;
        if ((obj->gob_flags2 & OB2_REZ_KEEP) == 0) {
            GOB_RemoveAnyObject(obj);
        }
    }
    RezRestorePos(obj, bHasParent, savedX, savedY);
}

/* 0x24444
   Dissolving, part 1: the object fades out while static fades in over it; then RezOutDraw2 */
void RezOutDraw(GXObject *obj)
{
    bool bHasParent;
    int savedX;
    int savedY;
    int step;

    RezInit(obj);
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    bHasParent = RezAddParentPos(obj);
    step = obj->gob_flashTime;
    if (auRezFade[step] != 0) {
        obj->gob_flashTime++;
        RezDrawLayers(obj, auRezFade[LAST_REZ_STEP - step], auRezFade[step]);
    }
    else {
        obj->gob_flashTime = 0;
        obj->gob_drawFunc = RezOutDraw2;
        RezRestorePos(obj, bHasParent, savedX, savedY);
        RezOutDraw2(obj);
    }
    RezRestorePos(obj, bHasParent, savedX, savedY);
}

/* 0x245D0
   Starts the appearing effect */
void RezInObject(GXObject *obj)
{
    obj->gob_drawFunc = RezInDraw;
    obj->gob_flashTime = 0;
}

/* 0x2460C
   Starts the dissolving effect */
void RezOutObject(GXObject *obj)
{
    obj->gob_drawFunc = RezOutDraw;
    obj->gob_flashTime = 0;
}

/* 0x2464C
   Object, children and siblings die at once and dissolve */
void RezOutAll(GXObject *rezObj)
{
    if (rezObj->gob_sibling != NULL) {
        RezOutAll(rezObj->gob_sibling);
    }
    if (rezObj->gob_child != NULL) {
        RezOutAll(rezObj->gob_child);
    }
    /* Dead at once: no doit, no collision. It only dissolves now */
    if ((rezObj->gob_flags2 & OB2_REZ_KEEP) == 0) {
        if (pPlayer != NULL) {
            /* BUG: nothing ever writes uLastRezOutTime, so the count starts again each time and the line for 3
               quick kills never plays. With uTimer written there and SND_VoiceSetSituation(0x15) called it
               plays (tested) */
            if ((int)(uTimer - uLastRezOutTime) >= 16) {
                nRezOutsInARow = 0;
            }
            nRezOutsInARow++;
            if (nRezOutsInARow > 2) {
                SND_VoicePlay(VS_THREE_REZZED_OUT);
            }
        }
        rezObj->gob_doitFunc = NULL;
        rezObj->gob_clidFunc = NULL;
        CLD_RemoveObjectCollision(rezObj);
    }
    RezOutObject(rezObj);
}
