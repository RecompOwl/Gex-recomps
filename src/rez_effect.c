#include "gex.h"

/* 0x436CB0
   PC only: draws with scale and angle only if the object needs it, otherwise with the faster GOB_DisplayObject */
void GOB_DisplayObjectAutoScaled(GXObject *obj)
{
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        GOB_DisplayObjectScaleAndRotate(obj);
        return;
    }
    if (obj->gob_angle == 0) {
        GOB_DisplayObject(obj);
        return;
    }
    GOB_DisplayObjectScaleAndRotate(obj);
}

/* 0x436CF0
   Fills auRezPlut with new black and white noise, once per tick
   [OFFICIAL_ALPHA] name verified against alpha 0x1ddb4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1DDB4
   3DO retail (LaunchMe) address: 0x23ED4 */
void RezInit(GXObject *obj)
{
    uint r;
    int n;
    ushort *dst;

    if (uTimer != uRezStaticTime) {
        dst = auRezPlut;
        n = 0xff;
        uRezStaticTime = uTimer;
        uRezPlutHeader = 0xffffff01;
        auRezPlut[0] = 0;
        do {
            dst++;
            r = UTL_ReallyRandom32();
            n--;
            *dst = -(ushort)((r & 1) == 0) & 0x7fff;
        } while (n != 0);
    }
}

/* 0x436D50
   Appearing, part 2: the object fades in, the static fades out; then the normal draw function
   [OFFICIAL_ALPHA] name verified against alpha 0x1de68 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1DE68
   3DO retail (LaunchMe) address: 0x23F88 */
void RezInDraw2(GXObject *obj)
{
    int sumY;
    int sumX;
    int origX;
    GXObject *parent;
    int drawX;
    int origY;
    int drawY;
    int origXScale;
    int origYScale;
    ObjectFunc *drawFunc;
    uint fade;
    GXObject *next;

    parent = obj->gob_parent;
    RezInit(obj);
    sumX = 0;
    /* Position relative to the parents -> position in the level */
    if (parent == NULL) {
        origX = obj->gob_xpos;
    }
    else {
        sumY = 0;
        origX = obj->gob_xpos;
        origY = obj->gob_ypos;
        next = parent->gob_parent;
        while (next != NULL) {
            sumX += parent->gob_xpos;
            sumY += parent->gob_ypos;
            parent = parent->gob_parent;
            next = parent->gob_parent;
        }
        obj->gob_xpos = parent->gob_xpos + sumX + origX;
        obj->gob_ypos = parent->gob_ypos + sumY + origY;
    }
    fade = auRezFade[obj->gob_flashTime];
    if (fade == 0) {
        /* Finished: back to the normal draw function of the type */
        drawFunc = aObjectTypeTable[obj->gob_type].gdat_drawFunc;
        obj->gob_pixc = 0;
        obj->gob_plut = NULL;
        obj->gob_drawFunc = drawFunc;
        obj->gob_flashTime = 0;
        (*drawFunc)(obj);
    }
    else {
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            drawX = obj->gob_xpos;
            drawY = obj->gob_ypos;
            origXScale = obj->gob_xScale;
            origYScale = obj->gob_yScale;
            ZOOM_ApplyToObjectShifted(obj);
        }
        /* Picture fades in, static fades out over it */
        obj->gob_pixc = fade;
        obj->gob_plut = NULL;
        GOB_DisplayObjectAutoScaled(obj);
        fade = auRezFade[10 - obj->gob_flashTime];
        obj->gob_plut = auRezPlut;
        obj->gob_pixc = fade;
        GOB_DisplayObjectAutoScaled(obj);
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            obj->gob_xpos = drawX;
            obj->gob_ypos = drawY;
            obj->gob_xScale = origXScale;
            obj->gob_yScale = origYScale;
        }
        obj->gob_flashTime++;
    }
    if (parent != NULL) {
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
    }
}

/* 0x436ED0
   Appearing, part 1: only static that fades in; then RezInDraw2
   [OFFICIAL_ALPHA] name verified against alpha 0x1e024 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1E024
   3DO retail (LaunchMe) address: 0x24140 */
void RezInDraw(GXObject *obj)
{
    int sumX;
    int sumY;
    int origY;
    GXObject *parent;
    int origX;
    int drawX;
    int drawY;
    int origXScale;
    int origYScale;
    uint fade;
    GXObject *next;

    parent = obj->gob_parent;
    RezInit(obj);
    sumX = 0;
    /* Position relative to the parents -> position in the level */
    if (parent == NULL) {
        origY = obj->gob_ypos;
        origX = obj->gob_xpos;
    }
    else {
        sumY = 0;
        origX = obj->gob_xpos;
        origY = obj->gob_ypos;
        next = parent->gob_parent;
        while (next != NULL) {
            sumX += parent->gob_xpos;
            sumY += parent->gob_ypos;
            parent = parent->gob_parent;
            drawX = origY;
            next = parent->gob_parent;
        }
        obj->gob_xpos = parent->gob_xpos + sumX + origX;
        obj->gob_ypos = parent->gob_ypos + sumY + origY;
    }
    fade = auRezFade[obj->gob_flashTime];
    obj->gob_flashTime++;
    if (fade == 0) {
        /* Then the picture fades in */
        obj->gob_drawFunc = RezInDraw2;
        obj->gob_flashTime = 0;
        if (parent != NULL) {
            obj->gob_xpos = origX;
            obj->gob_ypos = origY;
        }
        RezInDraw2(obj);
    }
    else {
        obj->gob_pixc = fade;
        /* Only the static, fading in */
        obj->gob_plut = auRezPlut;
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            drawX = obj->gob_xpos;
            drawY = obj->gob_ypos;
            origXScale = obj->gob_xScale;
            origYScale = obj->gob_yScale;
            ZOOM_ApplyToObjectShifted(obj);
        }
        GOB_DisplayObjectAutoScaled(obj);
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            obj->gob_xpos = drawX;
            obj->gob_ypos = drawY;
            obj->gob_xScale = origXScale;
            obj->gob_yScale = origYScale;
        }
    }
    if (parent != NULL) {
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
    }
}

/* 0x437010
   Dissolving, part 2: the static fades out, then the object is removed (not with OB2_REZ_KEEP)
   [OFFICIAL_ALPHA] Rez module order identical in both builds (RezInit..RezOutAll)
   3DO alpha (gex_alpha) address: 0x1E18C
   3DO retail (LaunchMe) address: 0x242A8 */
void RezOutDraw2(GXObject *obj)
{
    int sumX;
    int sumY;
    int origY;
    GXObject *parent;
    int origX;
    int drawX;
    int drawY;
    int origXScale;
    int origYScale;
    GXObject *next;
    uint step;

    parent = obj->gob_parent;
    RezInit(obj);
    sumX = 0;
    /* Position relative to the parents -> position in the level */
    if (parent == NULL) {
        origY = obj->gob_ypos;
        origX = obj->gob_xpos;
    }
    else {
        sumY = 0;
        origX = obj->gob_xpos;
        origY = obj->gob_ypos;
        next = parent->gob_parent;
        while (next != NULL) {
            sumX += parent->gob_xpos;
            sumY += parent->gob_ypos;
            parent = parent->gob_parent;
            drawX = origY;
            next = parent->gob_parent;
        }
        obj->gob_xpos = parent->gob_xpos + origX + sumX;
        obj->gob_ypos = parent->gob_ypos + sumY + origY;
    }
    step = obj->gob_flashTime;
    if (step < 0xb) {
        /* Only the static, fading out */
        obj->gob_pixc = auRezFade[10 - step];
        obj->gob_flashTime = step + 1;
        obj->gob_plut = auRezPlut;
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            drawX = obj->gob_xpos;
            drawY = obj->gob_ypos;
            origXScale = obj->gob_xScale;
            origYScale = obj->gob_yScale;
            ZOOM_ApplyToObjectShifted(obj);
        }
        GOB_DisplayObjectAutoScaled(obj);
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            obj->gob_xpos = drawX;
            obj->gob_ypos = drawY;
            obj->gob_xScale = origXScale;
            obj->gob_yScale = origYScale;
        }
    }
    else {
        obj->gob_flashTime = 0;
        obj->gob_pixc = 0;
        obj->gob_plut = NULL;
        /* Finished: remove the object, unless it is to stay */
        obj->gob_drawFunc = aObjectTypeTable[obj->gob_type].gdat_drawFunc;
        if ((obj->gob_flags2 & OB2_REZ_KEEP) == 0) {
            GOB_RemoveAnyObject(obj);
        }
    }
    if (parent != NULL) {
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
    }
}

/* 0x437170
   Name from the order of the functions in the 3DO alpha (0x1E32C). Dissolving, part 1: the static fades in
   over the object; then RezOutDraw2 */
void RezOutDraw(GXObject *obj)
{
    int sumY;
    int sumX;
    GXObject *parent;
    int origX;
    int origY;
    int drawX;
    int drawY;
    int origXScale;
    int origYScale;
    uint fade;
    GXObject *next;

    parent = obj->gob_parent;
    RezInit(obj);
    sumX = 0;
    /* Position relative to the parents -> position in the level */
    if (parent == NULL) {
        origX = obj->gob_xpos;
    }
    else {
        sumY = 0;
        origX = obj->gob_xpos;
        origY = obj->gob_ypos;
        next = parent->gob_parent;
        while (next != NULL) {
            sumX += parent->gob_xpos;
            sumY += parent->gob_ypos;
            parent = parent->gob_parent;
            next = parent->gob_parent;
        }
        obj->gob_xpos = parent->gob_xpos + sumX + origX;
        obj->gob_ypos = parent->gob_ypos + sumY + origY;
    }
    fade = auRezFade[obj->gob_flashTime];
    if (fade == 0) {
        obj->gob_flashTime = 0;
        /* Then the static fades out */
        obj->gob_drawFunc = RezOutDraw2;
        if (parent != NULL) {
            obj->gob_xpos = origX;
            obj->gob_ypos = origY;
        }
        RezOutDraw2(obj);
    }
    else {
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            drawX = obj->gob_xpos;
            drawY = obj->gob_ypos;
            origXScale = obj->gob_xScale;
            origYScale = obj->gob_yScale;
            ZOOM_ApplyToObjectShifted(obj);
        }
        /* Normal picture fades out, static fades in over it */
        obj->gob_pixc = auRezFade[10 - obj->gob_flashTime];
        obj->gob_flashTime++;
        obj->gob_plut = NULL;
        GOB_DisplayObjectAutoScaled(obj);
        obj->gob_pixc = fade;
        obj->gob_plut = auRezPlut;
        GOB_DisplayObjectAutoScaled(obj);
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            obj->gob_xpos = drawX;
            obj->gob_ypos = drawY;
            obj->gob_xScale = origXScale;
            obj->gob_yScale = origYScale;
        }
    }
    if (parent != NULL) {
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
    }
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
   [OFFICIAL_ALPHA] SCRIPT_RezOut calls it; IDC/IDA spelling RexOutAll was a typo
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
            if (0xf < (int)(uTimer - uLastRezOutTime)) {
                nRezOutsInARow = 0;
            }
            nRezOutsInARow++;
            if (2 < nRezOutsInARow) {
                SND_VoicePlay(0x15);
            }
        }
        rezObj->gob_doitFunc = NULL;
        rezObj->gob_clidFunc = NULL;
        CLD_RemoveObjectCollision(rezObj);
    }
    RezOutObject(rezObj);
}
