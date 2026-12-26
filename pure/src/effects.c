#include "gex.h"

#define MIDDLE(a, b) ((a) + (((b) - (a)) >> 1))

/* 0x42E2B0
   Draw function of the particles, which have no doit */
void ParticleDraw(Particle *obj)
{
    E_PARTICLE effects;
    int origX;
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
    if ((effects & PTF_SPIN) != 0) {
        obj->prt_spin += obj->prt_spinAccl;
        obj->gob_angle = GEX_ANGLE_WRAP(obj->gob_angle + obj->prt_spin);
    }
    if ((effects & PTF_XSCALE) != 0) {
        obj->prt_xScaleVel += obj->prt_xScaleAccl;
        obj->gob_xScale += obj->prt_xScaleVel;
    }
    if ((effects & PTF_YSCALE) != 0) {
        obj->prt_yScaleVel += obj->prt_yScaleAccl;
        obj->gob_yScale += obj->prt_yScaleVel;
    }
    if ((effects & PTF_ANIMATED) != 0) {
        obj->prt_frameTicks++;
        if (obj->prt_ticksPerFrame <= obj->prt_frameTicks) {
            obj->prt_frameTicks = 0;
            obj->gob_currentFrameIndex++;
            if ((effects & PTF_REMOVE_AT_END) != 0) {
                /* Gone after the last frame */
                if (GOB_GetFrameNoFallback((GXObject *)obj) == NULL) {
                    GOB_RemoveAnyObject((GXObject *)obj);
                    return;
                }
            }
        }
    }
    /* Or when the time is over */
    if (obj->prt_ticksLeft != 0) {
        obj->prt_ticksLeft--;
        if (obj->prt_ticksLeft <= 0) {
            GOB_RemoveAnyObject((GXObject *)obj);
            return;
        }
    }
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        origX = obj->gob_xpos;
        origY = obj->gob_ypos;
        origXScale = obj->gob_xScale;
        origYScale = obj->gob_yScale;
        ZOOM_ApplyToObjectShifted((GXObject *)obj);
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
        obj->gob_xScale = origXScale;
        obj->gob_yScale = origYScale;
        return;
    }
    if (obj->gob_angle == 0 && (effects & (PTF_YSCALE | PTF_XSCALE)) == 0) {
        GOB_DisplayObject((GXObject *)obj);
        return;
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x42E480
   Dust puff at Gex. direction = OB_FLIPX or 0
   [OFFICIAL_ALPHA] name verified against alpha 0x1e6cc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1E6CC
   3DO retail (LaunchMe) address: 0x24914 */
void EFECT_AddPuff(int x, int y, int direction, int angle, int priority)
{
    Particle *node;

    node = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
    if (node != NULL) {
        node->gob_flags |= direction | OB_ALLOWXCHANGE | OB_ALLOWYCHANGE;
        node->gob_maxxVel = SPEED_NO_LIMIT;
        node->gob_xVel = (direction & OB_FLIPX) == 0 ? GEX_POS(1) : GEX_POS(-1);
        node->gob_xAccl = 0;
        node->gob_maxyVel = SPEED_NO_LIMIT;
        node->gob_yVel = GEX_POS(-0.5);
        node->gob_yAccl = 0;
        node->gob_angle = angle;
        node->gob_currentFrameGroup = GXA_PUFF;
        node->prt_ticksPerFrame = 3;
        node->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
        GOB_SetObjectDisplayPriority((GXObject *)node, priority);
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
   Star of a hit that shrinks */
void EFECT_AddWhackStar(GXObject *obj, int x, int y)
{
    Particle *star;

    star = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
    if (star != NULL) {
        star->gob_currentFrameGroup = GXA_HIT_STAR;
        star->prt_effects |= PTF_40 | PTF_YSCALE | PTF_XSCALE;
        star->prt_xScaleVel = iWhackStarScaleStep;
        star->prt_yScaleVel = iWhackStarScaleStep;
        star->prt_ticksLeft = nWhackStarTicks;
        GOB_SetObjectDisplayPriority((GXObject *)star, 8);
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            star->gob_flags2 |= OB2_SCALED_DRAW;
        }
    }
}

/* 0x42E660
   Whack star in the middle between two collision rects (or on the object when clid is NULL); used by bounces and
   SCRIPT_WhackWhack */
void EFECT_AddWhackBetween(GXObject *obj, CollideInfo *clid)
{
    int x1;
    int x2;
    int y1;
    int y2;
    FrameInfo edges;

    if (clid == NULL) {
        if (CLD_ComputeAngleEdges(obj, &edges) != 0) {
            EFECT_AddWhackStar(obj, MIDDLE(edges.fi_left, edges.fi_right), MIDDLE(edges.fi_top, edges.fi_bottom));
        }
        return;
    }
    x1 = MIDDLE(clid->cld_g.fi_left, clid->cld_g.fi_right);
    y1 = MIDDLE(clid->cld_g.fi_top, clid->cld_g.fi_bottom);
    x2 = MIDDLE(clid->cld_o.fi_left, clid->cld_o.fi_right);
    y2 = MIDDLE(clid->cld_o.fi_top, clid->cld_o.fi_bottom);
    EFECT_AddWhackStar(obj, MIDDLE(min(x1, x2), max(x1, x2)), MIDDLE(min(y1, y2), max(y1, y2)));
}
