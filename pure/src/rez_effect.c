#include "gex.h"

/* 0x436CB0
   PC only: draws with scale and angle only if the object needs it, otherwise with the faster GOB_DisplayObject */
void GOB_DisplayObjectAutoScaled(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0 || obj->gob_angle != 0) {
        GOB_DisplayObjectScaleAndRotate(obj);
    }
    else {
        GOB_DisplayObject(obj);
    }
}

/* 0x436CF0
   Fills oRezPlut with new black and white noise, once per tick
   [OFFICIAL_ALPHA] name verified against alpha 0x1ddb4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1DDB4
   3DO retail (LaunchMe) address: 0x23ED4 */
void RezInit(GXObject *obj)
{
    int i;

    if (uTimer != uRezStaticTime) {
        uRezStaticTime = uTimer;
        oRezPlut.header = PLUT_NOT_CACHED | PLUT_IS_256;
        oRezPlut.colours[0] = 0;
        for (i = 1; i < _countof(oRezPlut.colours); i++) {
            oRezPlut.colours[i] = UTL_ReallyRandom32() % 2 == 0 ? RGB555_WHITE : 0;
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

    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        savedX = obj->gob_xpos;
        savedY = obj->gob_ypos;
        savedXScale = obj->gob_xScale;
        savedYScale = obj->gob_yScale;
        ZOOM_ApplyToObjectShifted(obj);
    }
    if (picturePixc != 0) {
        obj->gob_pixc = picturePixc;
        obj->gob_plut = NULL;
        GOB_DisplayObjectAutoScaled(obj);
    }
    obj->gob_pixc = staticPixc;
    obj->gob_plut = oRezPlut.colours;
    GOB_DisplayObjectAutoScaled(obj);
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
        obj->gob_xScale = savedXScale;
        obj->gob_yScale = savedYScale;
    }
}

/* 0x436D50
   Appearing, part 2: the object fades in, the static fades out; then the normal draw function
   [OFFICIAL_ALPHA] name verified against alpha 0x1de68 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1DE68
   3DO retail (LaunchMe) address: 0x23F88 */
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

/* 0x436ED0
   Appearing, part 1: only static that fades in; then RezInDraw2
   [OFFICIAL_ALPHA] name verified against alpha 0x1e024 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1E024
   3DO retail (LaunchMe) address: 0x24140 */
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

/* 0x437010
   Dissolving, part 2: the static fades out, then the object is removed (not with OB2_REZ_KEEP)
   [OFFICIAL_ALPHA] Rez module order identical in both builds (RezInit..RezOutAll)
   3DO alpha (gex_alpha) address: 0x1E18C
   3DO retail (LaunchMe) address: 0x242A8 */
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

/* 0x437170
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

/* 0x4372F0
   Starts the appearing effect
   [OFFICIAL_ALPHA] name verified against alpha 0x1e4b8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1E4B8
   3DO retail (LaunchMe) address: 0x245D0 */
void RezInObject(GXObject *obj)
{
    obj->gob_drawFunc = RezInDraw;
    obj->gob_flashTime = 0;
}

/* 0x437310
   Starts the dissolving effect
   [OFFICIAL_ALPHA] Rez module order; sets gob_drawFunc=RezOutDraw
   3DO alpha (gex_alpha) address: 0x1E4F4
   3DO retail (LaunchMe) address: 0x2460C */
void RezOutObject(GXObject *obj)
{
    obj->gob_drawFunc = RezOutDraw;
    obj->gob_flashTime = 0;
}

/* 0x437330
   Object, children and siblings die at once and dissolve
   [OFFICIAL_ALPHA] SCRIPT_RezOut calls it
   3DO alpha (gex_alpha) address: 0x1E534
   3DO retail (LaunchMe) address: 0x2464C */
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
