#include "gex.h"

/* 0x41FDD0
   Init of the parallax object: loads part pob_part of the level file, or shares it if already loaded */
void PAR_InitObject(ParallaxObject *obj, int phase)
{
    Parallax **list;
    ParallaxSlot *slot;
    int i;
    int iFree;

    if (phase == 0) {
        GOB_SetObjectDisplayPriority((GXObject *)obj,obj->pob_layer);
        i = 0;
        slot = aParallaxSlots;
        do {
            if (slot->pls_blocks == NULL) {
LAB_0041fe1a:
                /* Keeps the last free slot; with 8 used slots iFree is never set */
                iFree = i;
            }
            else {
                /* Already loaded: share it */
                if (slot->pls_part == obj->pob_part) {
                    obj->pob_list = aParallaxSlots[i].pls_list;
                    break;
                }
                if (slot->pls_blocks == NULL) goto LAB_0041fe1a;
            }
            slot++;
            i++;
        } while (slot < aParallaxSlots + 8);
        if (7 < i) {
            if (7 < iFree) {
                DEBUG_PrintToDebugger("ERROR: To many parallaxs in one level!\n");
                return;
            }
            /* Not loaded: load it and fill the slot */
            list = PAR_LoadParallaxs(obj->pob_part,&obj->pob_blocks);
            obj->pob_list = list;
            aParallaxSlots[iFree].pls_blocks = obj->pob_blocks;
            aParallaxSlots[iFree].pls_list = obj->pob_list;
            aParallaxSlots[iFree].pls_part = obj->pob_part;
        }
    }
}

/* 0x41FEB0
   Empty init of the second parallax object type */
void PAR_InitNothing(void)
{
}

/* 0x41FEC0
   Types 4 and 5 draw: draws the parallax background */
void PAR_DrawObject(ParallaxObject *obj)
{
    if (bParallaxEnabled != 0) {
        PAR_DrawParallax(*obj->pob_list,iParallaxX,iParallaxY);
    }
}

/* 0x41FEF0
   Draws every strip of a parallax set: scrolls each strip by its speed against the camera movement, wraps it
   vertically, and draws its objects left to right until x >= 320. Widescreen: hard-coded 320x240 screen.
   [OFFICIAL_ALPHA] name verified against alpha 0x11510 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11510
   3DO retail (LaunchMe) address: 0x15024 */
void PAR_DrawParallax(Parallax *par, int camX, int camY)
{
    ParaObject *obj;
    int scroll;
    int next;
    int timer;
    int step;
    uint windowY;
    int idx;
    uint wrapY;
    int firstIdx;
    uint height;
    int oldCamY;
    ParaStrip **pStrip;
    ParaStrip *strip;
    bool visible;

    oldCamY = par->par_oldYPos;
    par->par_oldYPos = camY;
    height = par->par_height;
    windowY = par->par_yPos % height;
    /* Strip visible in the 240-line window? */
    strip = par->par_strips[0];
    pStrip = par->par_strips;
    do {
        if (strip == NULL) {
            return;
        }
        visible = false;
        strip = *pStrip;
        scroll = strip->prs_ySpeed * ((camY >> 0x10) - (oldCamY >> 0x10)) + strip->prs_yVel;
        strip->prs_yPos -= scroll;
        strip->prs_yPos2 -= scroll;
        scroll = strip->prs_yPos;
        while (scroll < 0) {
            strip->prs_yPos += par->par_height;
            strip->prs_yPos2 += par->par_height;
            scroll = strip->prs_yPos;
        }
        if (par->par_height <= strip->prs_yPos) {
            do {
                strip->prs_yPos -= par->par_height;
                strip->prs_yPos2 -= par->par_height;
            } while (par->par_height <= strip->prs_yPos);
        }
        if ((strip->prs_yPos2 < (int)windowY) || ((int)(windowY + 0xf00000) < strip->prs_yPos)) {
            if (((int)(windowY + height) <= strip->prs_yPos2) && (strip->prs_yPos <= (int)(height + 0xf00000 + windowY))) {
                wrapY = windowY - par->par_height;
                goto LAB_00420006;
            }
        }
        else {
            wrapY = windowY;
LAB_00420006:
            visible = true;
        }
        i16ParInterpDy = (short)((int)((strip->prs_yPos - strip->prs_yold) + wrapY) >> 0x11);
        strip->prs_yold = strip->prs_yPos + wrapY;
        if (visible) {
            scroll = strip->prs_xold;
            strip->prs_xold = camX;
            step = strip->prs_xSpeed * ((camX >> 0x10) - (scroll >> 0x10)) + strip->prs_xVel;
            scroll = strip->prs_xOffset + step;
            strip->prs_xOffset = scroll;
            i16ParInterpDx = (short)(-step >> 0x11);
            while (scroll < 0) {
                if (strip->prs_firstImageNdx == 0) {
                    step = strip->prs_lastImageNdx;
                }
                else {
                    step = strip->prs_firstImageNdx + -1;
                }
                strip->prs_firstImageNdx = step;
                scroll += strip->prs_objects[strip->prs_firstImageNdx]->gdo_dist;
                strip->prs_xOffset = scroll;
            }
            if (strip->prs_objects[strip->prs_firstImageNdx]->gdo_dist <= scroll) {
                do {
                    step = strip->prs_firstImageNdx;
                    scroll -= strip->prs_objects[step]->gdo_dist;
                    if (strip->prs_lastImageNdx == step) {
                        strip->prs_firstImageNdx = 0;
                    }
                    else {
                        strip->prs_firstImageNdx = step + 1;
                    }
                    strip->prs_xOffset = scroll;
                } while (strip->prs_objects[strip->prs_firstImageNdx]->gdo_dist <= scroll);
            }
            scroll = -scroll;
            idx = strip->prs_firstImageNdx;
            step = strip->prs_yPos;
            firstIdx = idx;
            do {
                next = idx + 1;
                obj = strip->prs_objects[idx];
                if (-1 < firstIdx) {
                    timer = obj->gdo_animSpeed + obj->gdo_animTimer;
                    obj->gdo_animTimer = timer;
                    if (0x10000 < timer) {
                        obj->gdo_animTimer = timer + -0x10000;
                        obj->gdo_currentFrameNdx++;
                    }
                }
                PAR_DrawParaObject(obj,obj->gdo_xoffset + scroll,wrapY + step + obj->gdo_yoffset);
                scroll += obj->gdo_dist;
                idx = next;
                if (strip->prs_lastImageNdx < next) {
                    idx = 0;
                }
                if (firstIdx == idx) {
                    firstIdx = -1;
                }
                /* Draw objects across the strip until the right screen edge (320) */
            } while (scroll < 0x1400000);
        }
        strip = pStrip[1];
        pStrip++;
    } while (true);
}

/* 0x420190
   Resolves one parallax: strips, their objects and the graphics
   [OFFICIAL_ALPHA] name verified against alpha 0x11888 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11888
   3DO retail (LaunchMe) address: 0x153EC */
Parallax *PAR_ResolveParallax(void **blockList, uint parallaxPtr)
{
    Parallax *par;
    ParaStrip *strip;
    ParaObject *object;
    GXLoadObject *data;
    ParaStrip **ppStrip;
    uint *pNext;
    ParaObject **ppObject;

    par = BLOC_ResolvePtr(blockList,parallaxPtr);
    ppStrip = par->par_strips;
    /* Strips, then the objects of each strip */
    strip = par->par_strips[0];
    while (strip != NULL) {
        strip = BLOC_ResolvePtr(blockList,(uint)*ppStrip);
        *ppStrip = strip;
        object = strip->prs_objects[0];
        ppObject = strip->prs_objects;
        while (object != NULL) {
            object = BLOC_ResolvePtr(blockList,(uint)*ppObject);
            *ppObject = object;
            data = GOB_ResolveObjectData(blockList,(uint)object->gdo_objectLoadData);
            object->gdo_objectLoadData = data;
            object = ppObject[1];
            ppObject++;
        }
        pNext = (uint *)(ppStrip + 1);
        ppStrip++;
        strip = (ParaStrip *)*pNext;
    }
    return par;
}

/* 0x420210
   Loads a parallax part of the level file; returns its null-terminated list
   [OFFICIAL_ALPHA] name verified against alpha 0x1197c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x1197C
   3DO retail (LaunchMe) address: 0x154E0 */
Parallax **PAR_LoadParallaxs(int fileNo, void ***pBlockList)
{
    Parallax **list;
    Parallax *par;
    Parallax **pCur;
    void **blockList;

    BLOC_LoadBlocks(pLevData->lvl_dir,fileNo,&blockList,(void **)&pCur);
    BLOC_WaitForBlocksToLoad();
    list = BLOC_ResolvePtr(blockList,(uint)*pCur);
    par = *list;
    pCur = list;
    while (par != NULL) {
        par = PAR_ResolveParallax(blockList,(uint)*pCur);
        *pCur = par;
        pCur++;
        par = *pCur;
    }
    *pBlockList = blockList;
    return list;
}

/* 0x4202B0
   Frees the blocks of a parallax part
   [OFFICIAL_ALPHA] name verified against alpha 0x11a64 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11A64
   3DO retail (LaunchMe) address: 0x155CC */
void PAR_FreeParallaxs(void **blockList)
{
    if (blockList != NULL) {
        BLOC_FreeBlocks(blockList);
    }
}

/* 0x4202D0
   Frees all loaded parallax parts
   [OFFICIAL_ALPHA] name verified against alpha 0x11ab0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x11AB0
   3DO retail (LaunchMe) address: 0x15618 */
void PAR_ClearParallaxs(void)
{
    ParallaxSlot *slot;

    slot = aParallaxSlots;
    do {
        if (slot->pls_blocks != NULL) {
            PAR_FreeParallaxs(slot->pls_blocks);
            slot->pls_blocks = NULL;
        }
        slot++;
    } while (slot < aParallaxSlots + 8);
}
