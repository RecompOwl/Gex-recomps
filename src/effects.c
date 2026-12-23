#include "gex.h"

/* 0x42E2B0
   Draw function of the particles (type 92), which have no doit. gob_state = effects: 1 spins
   (prt_spin/prt_spinAccl), 2 x scale (prt_xScaleVel/prt_xScaleAccl), 4 y scale (prt_yScaleVel/prt_yScaleAccl),
   0x10 animated (prt_ticksPerFrame ticks a frame), 0x20 removed after the last frame. gob_flashTime = ticks to
   live, 0 = no limit */
void ParticleDraw(Particle *obj)
{
    int value;
    uint angle;
    GXObFrame *frame;
    E_PARTICLE effects;
    int origXScale;
    int origY;
    int origYScale;

    if ((obj->gob_flags & OB_ALLOWXCHANGE) != 0) {
        GOB_MoveX((GXObject *)obj);
    }
    if ((obj->gob_flags & OB_ALLOWYCHANGE) != 0) {
        GOB_MoveY((GXObject *)obj);
    }
    /* Particles move and change here, in the draw function */
    effects = obj->prt_effects;
    if ((effects & 0xf) != 0) {
        if ((effects & PTF_SPIN) != 0) {
            value = obj->prt_spinAccl + obj->prt_spin;
            obj->prt_spin = value;
            angle = value + obj->gob_angle;
            obj->gob_angle = angle;
            obj->gob_angle = angle & 0xff0000;
        }
        if ((effects & PTF_XSCALE) != 0) {
            value = obj->prt_xScaleAccl + obj->prt_xScaleVel;
            obj->prt_xScaleVel = value;
            obj->gob_xScale += value;
        }
        if ((effects & PTF_YSCALE) != 0) {
            value = obj->prt_yScaleAccl + obj->prt_yScaleVel;
            obj->prt_yScaleVel = value;
            obj->gob_yScale += value;
        }
    }
    if (((effects & PTF_ANIMATED) != 0) && (value = obj->prt_frameTicks + 1, obj->prt_frameTicks = value, obj->prt_ticksPerFrame <= value) ) {
        obj->prt_frameTicks = 0;
        obj->gob_currentFrameIndex++;
        if ((effects & PTF_REMOVE_AT_END) != 0) {
            /* Gone after the last frame */
            frame = GOB_GetFrameNoFallback((GXObject *)obj);
            if (frame == NULL) {
                GOB_RemoveAnyObject((GXObject *)obj);
                return;
            }
        }
    }
    /* Or when the time is over */
    if ((obj->prt_ticksLeft != 0) && (value = obj->prt_ticksLeft + -1, obj->prt_ticksLeft = value, value < 1)) {
        GOB_RemoveAnyObject((GXObject *)obj);
        return;
    }
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        value = obj->gob_xpos;
        origY = obj->gob_ypos;
        origXScale = obj->gob_xScale;
        origYScale = obj->gob_yScale;
        ZOOM_ApplyToObjectShifted((GXObject *)obj);
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_xpos = value;
        obj->gob_ypos = origY;
        obj->gob_xScale = origXScale;
        obj->gob_yScale = origYScale;
        return;
    }
    if ((obj->gob_angle == 0) && ((effects & (PTF_YSCALE|PTF_XSCALE)) == 0)) {
        GOB_DisplayObject((GXObject *)obj);
        return;
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x42E480
   Dust puff at Gex (particle type 3)
   [OFFICIAL_ALPHA] name verified against alpha 0x1e6cc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1E6CC
   3DO retail (LaunchMe) address: 0x24914 */
void EFECT_AddPuff(int x, int y, int direction, int angle, int priority)
{
    Particle *node;

    node = (Particle *)GOB_AddObject(OBT_PARTICLE,x,y,pPlayerObjectLoadData);
    if (node != NULL) {
        node->gob_flags = node->gob_flags | direction | (OB_ALLOWYCHANGE|OB_ALLOWXCHANGE);
        node->gob_maxxVel = 0x7fff0000;
        node->gob_xVel = (-(uint)((direction & 0x80000000U) == 0) & 0x20000) - 0x10000;
        node->gob_xAccl = 0;
        node->gob_maxyVel = 0x7fff0000;
        node->gob_yVel = -0x8000;
        node->gob_yAccl = 0;
        node->gob_angle = angle;
        node->gob_currentFrameGroup = 0x18;
        node->prt_ticksPerFrame = 3;
        node->prt_effects = PTF_REMOVE_AT_END|PTF_ANIMATED;
        GOB_SetObjectDisplayPriority((GXObject *)node,priority);
        if ((pPlayer->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            node->gob_flags2 |= OB2_SCALED_DRAW;
        }
    }
}

/* 0x42E550
   Type 288: all functions are empty */
void Obj288Init(GXObject *obj, int bRemoved)
{
}

/* 0x42E560
   Type 288: empty */
void Obj288Doit(GXObject *obj)
{
}

/* 0x42E570
   Type 288: empty */
void Obj288Draw(GXObject *obj)
{
}

/* 0x42E580
   Type 289: all functions are empty */
void Obj289Init(GXObject *obj, int bRemoved)
{
}

/* 0x42E590
   Type 289: empty */
void Obj289Doit(GXObject *obj)
{
}

/* 0x42E5A0
   Type 289: empty */
void Obj289Draw(GXObject *obj)
{
}

/* 0x42E5B0
   Type 290: all functions are empty */
void Obj290Init(GXObject *obj, int bRemoved)
{
}

/* 0x42E5C0
   Type 290: empty */
void Obj290Doit(GXObject *obj)
{
}

/* 0x42E5D0
   Type 290: empty */
void Obj290Draw(GXObject *obj)
{
}

/* 0x42E5E0
   Star of a hit (animation 0x19) that shrinks */
void EFECT_AddWhackStar(GXObject *obj, int x, int y)
{
    Particle *star;

    star = (Particle *)GOB_AddObject(OBT_PARTICLE,x,y,pPlayerObjectLoadData);
    if (star != NULL) {
        star->gob_currentFrameGroup = 0x19;
        star->prt_effects |= (PTF_40|PTF_YSCALE|PTF_XSCALE);
        star->prt_xScaleVel = iWhackStarScaleStep;
        star->prt_yScaleVel = iWhackStarScaleStep;
        star->prt_ticksLeft = nWhackStarTicks;
        GOB_SetObjectDisplayPriority((GXObject *)star,8);
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            star->gob_flags2 |= OB2_SCALED_DRAW;
        }
    }
}

/* 0x42E660
   Whack star at the middle of two collision rects (or of the object when clid is NULL); used by bounces and
   SCRIPT_WhackWhack */
void EFECT_AddWhackBetween(GXObject *obj, CollideInfo *clid)
{
    int midX;
    int midY;
    int leftX;
    int otherX;
    FrameInfo edges;
    int otherY;

    if (clid == NULL) {
        midX = CLD_ComputeAngleEdges(obj,&edges);
        if (midX != 0) {
            EFECT_AddWhackStar(obj,(edges.fi_right - edges.fi_left >> 1) + edges.fi_left, (edges.fi_bottom - edges.fi_top >> 1) + edges.fi_top);
            return;
        }
    }
    else {
        midX = (clid->cld_g).fi_left;
        midX = ((clid->cld_g).fi_right - midX >> 1) + midX;
        midY = (clid->cld_g).fi_top;
        otherY = (clid->cld_o).fi_top;
        midY = ((clid->cld_g).fi_bottom - midY >> 1) + midY;
        otherX = (clid->cld_o).fi_left;
        otherX = ((clid->cld_o).fi_right - otherX >> 1) + otherX;
        otherY = ((clid->cld_o).fi_bottom - otherY >> 1) + otherY;
        leftX = midX;
        if (otherX < midX) {
            leftX = otherX;
            otherX = midX;
        }
        midX = midY;
        if (otherY < midY) {
            midX = otherY;
            otherY = midY;
        }
        EFECT_AddWhackStar(obj,(otherX - leftX >> 1) + leftX,(otherY - midX >> 1) + midX);
    }
}
