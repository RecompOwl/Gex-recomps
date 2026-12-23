#include "gex.h"

/* 0x41FDD0
   Init of the parallax object: loads part pob_part of the level file, or shares it if already loaded */
void PAR_InitObject(ParallaxObject *obj, int phase)
{
    int i;
    int iFree;
    int j;

    if (phase == 0) {
        GOB_SetObjectDisplayPriority((GXObject *)obj, obj->pob_layer);
        i = 0;
        for (j = 0; j < 8; j++) {
            if (aParallaxSlots[j].pls_blocks == NULL) {
                /* Keeps the last free slot; with 8 used slots iFree is never set */
                iFree = i;
            }
            else {
                /* Already loaded: share it */
                if (aParallaxSlots[j].pls_part == obj->pob_part) {
                    obj->pob_list = aParallaxSlots[i].pls_list;
                    break;
                }
                if (aParallaxSlots[j].pls_blocks == NULL) {
                    iFree = i;
                }
            }
            i++;
        }
        if (i > 7) {
            if (iFree > 7) {
                DEBUG_PrintToDebugger("ERROR: To many parallaxs in one level!\n");
                return;
            }
            /* Not loaded: load it and fill the slot */
            obj->pob_list = PAR_LoadParallaxs(obj->pob_part, &obj->pob_blocks);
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
        PAR_DrawParallax(*obj->pob_list, iParallaxX, iParallaxY);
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
        step = strip->prs_ySpeed * ((camY >> 16) - (oldCamY >> 16)) + strip->prs_yVel;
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
        /* Strip visible in the 240-line window, or in the one above it? */
        bVisible = true;
        if (strip->prs_yPos2 >= windowY && strip->prs_yPos <= windowY + 0xf00000) {
            drawY = windowY;
        }
        else if (strip->prs_yPos2 >= windowY + par->par_height &&
                 strip->prs_yPos <= windowY + par->par_height + 0xf00000) {
            drawY = windowY - par->par_height;
        }
        else {
            /* drawY keeps the value of the strip before */
            bVisible = false;
        }
        i16ParInterpDy = (short)((strip->prs_yPos - strip->prs_yold + drawY) >> 17);
        strip->prs_yold = strip->prs_yPos + drawY;
        if (!bVisible) {
            continue;
        }
        /* Scroll in x: prs_firstImageNdx = object at the left edge, prs_xOffset = how far it is outside */
        step = strip->prs_xSpeed * ((camX >> 16) - (strip->prs_xold >> 16)) + strip->prs_xVel;
        strip->prs_xold = camX;
        strip->prs_xOffset += step;
        i16ParInterpDx = (short)(-step >> 17);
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
        /* Draw objects across the strip until the right screen edge (320) */
        i = strip->prs_firstImageNdx;
        bFirstRound = true;
        for (x = -strip->prs_xOffset; x < 0x1400000; x += obj->gdo_dist) {
            obj = strip->prs_objects[i];
            if (bFirstRound) {
                /* Animate every object once */
                obj->gdo_animTimer += obj->gdo_animSpeed;
                if (obj->gdo_animTimer > 0x10000) {
                    obj->gdo_animTimer -= 0x10000;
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
    ParaStrip **ppStrip;
    uint *pNext;
    ParaObject **ppObject;

    par = BLOC_ResolvePtr(blockList, parallaxPtr);
    ppStrip = par->par_strips;
    /* Strips, then the objects of each strip */
    for (strip = par->par_strips[0]; strip != NULL; strip = (ParaStrip *)*pNext) {
        strip = BLOC_ResolvePtr(blockList, (uint)*ppStrip);
        *ppStrip = strip;
        ppObject = strip->prs_objects;
        for (object = strip->prs_objects[0]; object != NULL; object = *ppObject) {
            object = BLOC_ResolvePtr(blockList, (uint)*ppObject);
            *ppObject = object;
            object->gdo_objectLoadData = GOB_ResolveObjectData(blockList, (uint)object->gdo_objectLoadData);
            ppObject++;
        }
        pNext = (uint *)(ppStrip + 1);
        ppStrip++;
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

    BLOC_LoadBlocks(pLevData->lvl_dir, fileNo, &blockList, (void **)&pCur);
    BLOC_WaitForBlocksToLoad();
    list = BLOC_ResolvePtr(blockList, (uint)*pCur);
    par = *list;
    pCur = list;
    while (par != NULL) {
        par = PAR_ResolveParallax(blockList, (uint)*pCur);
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
    int i;

    for (i = 0; i < 8; i++) {
        if (aParallaxSlots[i].pls_blocks != NULL) {
            PAR_FreeParallaxs(aParallaxSlots[i].pls_blocks);
            aParallaxSlots[i].pls_blocks = NULL;
        }
    }
}
