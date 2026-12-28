#include "gex.h"

/* 0x41FDD0
   Init of the parallax object: loads part pob_part of the level file, or shares it if already loaded */
void PAR_InitObject(ParallaxObject *obj, int phase)
{
    ParallaxSlot *slot;
    int i;
    int iFree;

    if (phase != 0) {
        return;
    }
    GOB_SetObjectDisplayPriority((GXObject *)obj, obj->pob_layer);
    iFree = COUNT_OF(aParallaxSlots);
    for (i = 0; i < (int)COUNT_OF(aParallaxSlots); i++) {
        if (aParallaxSlots[i].pls_levelPart == NULL) {
            /* Keeps the last free slot */
            iFree = i;
        }
        else if (aParallaxSlots[i].pls_part == obj->pob_part) {
            /* Already loaded: share it */
            obj->pob_list = aParallaxSlots[i].pls_list;
            return;
        }
    }
    if (iFree >= (int)COUNT_OF(aParallaxSlots)) {
        DEBUG_Printf("ERROR: To many parallaxs in one level!\n");
        return;
    }
    /* Not loaded: load it and fill the slot */
    slot = &aParallaxSlots[iFree];
    slot->pls_levelPart = PART_Load(pLevData->lvl_dir, obj->pob_part);
    if (slot->pls_levelPart == NULL) {
        return;
    }
    slot->pls_list = PAR_LoadParallaxs(slot->pls_levelPart);
    slot->pls_part = obj->pob_part;
    obj->pob_list = slot->pls_list;
}

/* 0x41FEB0
   Empty init of the second parallax object type */
void PAR_InitNothing(GXObject *obj, int bRemoved)
{
}

/* 0x41FEC0
   Types 4 and 5 draw: draws the parallax background */
void PAR_DrawObject(ParallaxObject *obj)
{
    if (bParallaxEnabled != 0 && obj->pob_list != NULL && *obj->pob_list != NULL) {
        PAR_DrawParallax(*obj->pob_list, iParallaxX, iParallaxY);
    }
}

/* 0x41FEF0
   Draws every strip of a parallax set: scrolls each strip by its speed against the camera movement, wraps it
   vertically, and draws its objects from left to right
   [OFFICIAL_ALPHA] name verified against alpha 0x11510 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11510
   3DO retail (LaunchMe) address: 0x15024 */
void PAR_DrawParallax(Parallax *par, int camX, int camY)
{
    ParaStrip *strip;
    ParaObject *obj;
    int windowY;
    int drawY;
    int oldCamY;
    int step;
    int x;
    int i;
    int s;
    bool bVisible;
    bool bFirstRound;

    oldCamY = par->par_oldYPos;
    par->par_oldYPos = camY;
    windowY = par->par_yPos % par->par_height;
    drawY = windowY;
    for (s = 0; (strip = par->par_strips[s]) != NULL; s++) {
        /* Scroll in y, wrapped by the height of the set */
        step = strip->prs_ySpeed * (GEX_POS_PIXEL(camY) - GEX_POS_PIXEL(oldCamY)) +
               (bLookingAhead ? strip->prs_yVel / 2 : strip->prs_yVel);
        strip->prs_yPos -= step;
        strip->prs_yPos2 -= step;
        while (strip->prs_yPos < 0) {
            strip->prs_yPos += par->par_height;
            strip->prs_yPos2 += par->par_height;
        }
        while (strip->prs_yPos >= par->par_height) {
            strip->prs_yPos -= par->par_height;
            strip->prs_yPos2 -= par->par_height;
        }
        /* Strip visible in the window, or in the one above it? */
        bVisible = true;
        if (strip->prs_yPos2 >= windowY && strip->prs_yPos <= windowY + GEX_POS(SCREEN_HEIGHT)) {
            drawY = windowY;
        }
        else if (strip->prs_yPos2 >= windowY + par->par_height &&
                 strip->prs_yPos <= windowY + par->par_height + GEX_POS(SCREEN_HEIGHT)) {
            drawY = windowY - par->par_height;
        }
        else {
            /* drawY keeps the value of the strip before */
            bVisible = false;
        }
        /* Half of the way of this frame */
        i16ParInterpDy = (short)(GEX_POS_PIXEL(strip->prs_yPos - strip->prs_yold + drawY) >> 1);
        strip->prs_yold = strip->prs_yPos + drawY;
        if (!bVisible) {
            continue;
        }
        /* Scroll in x: prs_firstImageNdx = object at the left edge, prs_xOffset = how far it is outside */
        step = strip->prs_xSpeed * (GEX_POS_PIXEL(camX) - GEX_POS_PIXEL(strip->prs_xold)) +
               (bLookingAhead ? strip->prs_xVel / 2 : strip->prs_xVel);
        strip->prs_xold = camX;
        strip->prs_xOffset += step;
        i16ParInterpDx = (short)(GEX_POS_PIXEL(-step) >> 1);
        while (strip->prs_xOffset < 0) {
            strip->prs_firstImageNdx =
                strip->prs_firstImageNdx == 0 ? strip->prs_lastImageNdx : strip->prs_firstImageNdx - 1;
            strip->prs_xOffset += strip->prs_objects[strip->prs_firstImageNdx]->gdo_dist;
        }
        while (strip->prs_xOffset >= strip->prs_objects[strip->prs_firstImageNdx]->gdo_dist) {
            strip->prs_xOffset -= strip->prs_objects[strip->prs_firstImageNdx]->gdo_dist;
            strip->prs_firstImageNdx =
                strip->prs_firstImageNdx == strip->prs_lastImageNdx ? 0 : strip->prs_firstImageNdx + 1;
        }
        /* Draw objects across the strip until the right screen edge */
        i = strip->prs_firstImageNdx;
        bFirstRound = true;
        for (x = -strip->prs_xOffset; x < GEX_POS(SCREEN_WIDTH); x += obj->gdo_dist) {
            obj = strip->prs_objects[i];
            if (bFirstRound) {
                /* Animate every object once */
                obj->gdo_animTimer += obj->gdo_animSpeed;
                if (obj->gdo_animTimer > FIXED(1)) {
                    obj->gdo_animTimer -= FIXED(1);
                    obj->gdo_currentFrameNdx++;
                }
            }
            PAR_DrawParaObject(obj, x + obj->gdo_xoffset, strip->prs_yPos + drawY + obj->gdo_yoffset);
            i++;
            if (i > strip->prs_lastImageNdx) {
                i = 0;
            }
            if (i == strip->prs_firstImageNdx) {
                bFirstRound = false;
            }
        }
    }
}

static ParaObject *PAR_ConvertObject(LevelPart *part, uint pos)
{
    ParaObject *object;

    /* Can be used more than once, then its animation runs faster */
    object = PART_Find(part, PS_PARALLAX_OBJECT, pos);
    if (object == NULL) {
        object = PART_AllocShared(part, PS_PARALLAX_OBJECT, pos, sizeof(*object));
        object->gdo_flags = PART_GetU32(part, pos);
        object->gdo_objectLoadData = GOB_ResolveObjectData(part, PART_Follow(part, pos + 4));
        object->gdo_currentFrameGroup = PART_GetU32(part, pos + 8);
        object->gdo_currentFrameNdx = PART_GetU32(part, pos + 12);
        object->gdo_xoffset = PART_GetU32(part, pos + 16);
        object->gdo_yoffset = PART_GetU32(part, pos + 20);
        object->gdo_dist = PART_GetU32(part, pos + 24);
        object->gdo_animSpeed = PART_GetU32(part, pos + 28);
        object->gdo_animTimer = PART_GetU32(part, pos + 32);
    }
    return object;
}

/* 0x420190
   Resolves one parallax: strips, their objects and the graphics
   [OFFICIAL_ALPHA] name verified against alpha 0x11888 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11888
   3DO retail (LaunchMe) address: 0x153EC */
static Parallax *PAR_ResolveParallax(LevelPart *part, uint pos)
{
    Parallax *par;
    ParaStrip *strip;
    uint stripPos;
    int nStrips;
    int nObjects;
    int i;
    int n;

    par = PART_Alloc(part, sizeof(*par));
    par->par_flags = PART_GetU32(part, pos);
    par->par_height = PART_GetU32(part, pos + 4);
    par->par_oldXPos = PART_GetU32(part, pos + 8);
    par->par_oldYPos = PART_GetU32(part, pos + 12);
    par->par_yPos = PART_GetU32(part, pos + 16);
    par->par_ySpeed = PART_GetU32(part, pos + 20);
    /* The strips, then the objects of each strip */
    nStrips = PART_CountPointers(part, pos + 24);
    par->par_strips = PART_Alloc(part, (nStrips + 1) * sizeof(ParaStrip *));
    for (i = 0; i < nStrips; i++) {
        stripPos = PART_Follow(part, pos + 24 + i * 4);
        strip = PART_Alloc(part, sizeof(*strip));
        strip->prs_flags = PART_GetU32(part, stripPos);
        strip->prs_xOffset = PART_GetU32(part, stripPos + 4);
        strip->prs_yPos = PART_GetU32(part, stripPos + 8);
        strip->prs_yPos2 = PART_GetU32(part, stripPos + 12);
        strip->prs_xSpeed = PART_GetU32(part, stripPos + 16);
        strip->prs_ySpeed = PART_GetU32(part, stripPos + 20);
        strip->prs_xVel = PART_GetU32(part, stripPos + 24);
        strip->prs_yVel = PART_GetU32(part, stripPos + 28);
        strip->prs_xold = PART_GetU32(part, stripPos + 32);
        strip->prs_yold = PART_GetU32(part, stripPos + 36);
        strip->prs_firstImageNdx = PART_GetU32(part, stripPos + 40);
        strip->prs_lastImageNdx = PART_GetU32(part, stripPos + 44);
        nObjects = PART_CountPointers(part, stripPos + 48);
        if (strip->prs_firstImageNdx < 0 || strip->prs_firstImageNdx >= nObjects || strip->prs_lastImageNdx < 0 ||
            strip->prs_lastImageNdx >= nObjects) {
            ERR_Fatal("Part %d of a level file has a damaged background", part->lpt_number);
        }
        strip->prs_objects = PART_Alloc(part, nObjects * sizeof(ParaObject *));
        for (n = 0; n < nObjects; n++) {
            strip->prs_objects[n] = PAR_ConvertObject(part, PART_Follow(part, stripPos + 48 + n * 4));
        }
        par->par_strips[i] = strip;
    }
    return par;
}

/* 0x420210
   Loads a parallax part of the level file; returns its null-terminated list
   [OFFICIAL_ALPHA] name verified against alpha 0x1197c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1197C
   3DO retail (LaunchMe) address: 0x154E0 */
Parallax **PAR_LoadParallaxs(LevelPart *part)
{
    Parallax **list;
    int n;
    int i;

    n = PART_CountPointers(part, part->lpt_root);
    list = PART_Alloc(part, (n + 1) * sizeof(Parallax *));
    for (i = 0; i < n; i++) {
        list[i] = PAR_ResolveParallax(part, PART_Follow(part, part->lpt_root + i * 4));
    }
    return list;
}

/* 0x4202D0
   Frees all loaded parallax parts
   [OFFICIAL_ALPHA] name verified against alpha 0x11ab0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11AB0
   3DO retail (LaunchMe) address: 0x15618 */
void PAR_ClearParallaxs(void)
{
    int i;

    for (i = 0; i < (int)COUNT_OF(aParallaxSlots); i++) {
        PART_Free(aParallaxSlots[i].pls_levelPart);
        aParallaxSlots[i].pls_levelPart = NULL;
    }
}
