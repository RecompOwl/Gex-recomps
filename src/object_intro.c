#include "gex.h"

/* 0x40F8C0
   Level start: creates the objects that must exist at once (flag 0x4000)
   [OFFICIAL_ALPHA] name verified against alpha 0x16428 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x16428
   3DO retail (LaunchMe) address: 0x1AEF0 */
void OBI_IntroduceAllImmediate(ObjectIntroTracker *objIntroTracker)
{
    ObjectIntro *intro;
    int i;

    i = 0;
    intro = objIntroTracker->oit_rgOinFirst;
    bIntroduceAllImmediate = 1;
    if (objIntroTracker->oit_cntOin > 0) {
        do {
            /* Bit 0x4000: must exist from the start (Gex, start doors) */
            if ((intro->oin_IndexByYNType & 0x4000) != 0) {
                (*objIntroTracker->oit_pAddFunc)(intro, objIntroTracker);
            }
            intro++;
            i++;
        } while (i < objIntroTracker->oit_cntOin);
    }
    bIntroduceAllImmediate = 0;
}

/* 0x40F910
   Every tick: creates the map objects that come into the spawn window around the screen. isRefreshed = look
   through the whole list
   [OFFICIAL_ALPHA] name verified against alpha 0x164cc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x164CC
   3DO retail (LaunchMe) address: 0x1AF94 */
uint OBI_IntroduceObjects(ObjectIntroTracker *oit, int camX, int camY, int isRefreshed)
{
    int xLeft;
    int xRight;
    int yTop;
    int yBottom;
    int last;
    ObjectIntro *intro;
    uint idx;
    int dirX;
    uint *pOrder;
    int j;
    int dirY;
    int iBottom2;
    int iTop;
    int iBottom;
    int margin;
    int iTop2;
    int iFirst;
    int iRight;
    int iLeft;
    ObjectIntro *intros;
    uint pos;

    /* Map objects are sorted by x; the high words of oin_IndexByYNType list them by y */
    intros = oit->oit_rgOinFirst;
    margin = oit->oit_dpixIntro;
    xLeft = camX - margin;
    xRight = oit->oit_cxScreen + camX + margin;
    yTop = camY - margin;
    yBottom = oit->oit_cyScreen + camY + margin;
    dirX = camX - oit->oit_dxScreen;
    last = oit->oit_cntOin - 1;
    dirY = camY - oit->oit_dyScreen;
    /* Full scan after a level start or camera jump */
    if (isRefreshed != 0) {
        pos = intros->oin_InitPos;
        intro = intros;
        for (iFirst = 0; (int)(pos & 0xffff0000) < xLeft && iFirst != last; iFirst++) {
            intro++;
            pos = intro->oin_InitPos;
        }
        if (iFirst <= 0) {
            oit->oit_iXL = iFirst;
        }
        else {
            oit->oit_iXL = iFirst - 1;
        }
        oit->oit_iXR = iFirst;
        dirX = 1;
        pOrder = &intros->oin_IndexByYNType;
        pos = intros[intros->oin_IndexByYNType >> 16].oin_InitPos;
        for (j = 0; (int)(pos * 0x10000) < yTop && j != last; j++) {
            pOrder += 4;
            pos = intros[*pOrder >> 16].oin_InitPos;
        }
        if (j <= 0) {
            oit->oit_iYT = j;
        }
        else {
            oit->oit_iYT = j - 1;
        }
        dirY = 1;
        oit->oit_iYB = j;
    }
    /* Camera moved left: spawn at the left edge */
    if (dirX < 0) {
        iLeft = oit->oit_iXL;
        intro = intros + iLeft;
        /* oin_InitPos: x pixel in the high word, y pixel in the low word */
        for (pos = intros[iLeft].oin_InitPos; xLeft <= (int)(pos & 0xffff0000); pos = intro->oin_InitPos) {
            /* Bit 0x8000 = already spawned */
            if (yTop <= (int)(pos * 0x10000) && (int)(pos * 0x10000) <= yBottom &&
                (intro->oin_IndexByYNType & 0x8000) == 0) {
                (*oit->oit_pAddFunc)(intro, oit);
            }
            if (iLeft == 0) {
                break;
            }
            iLeft--;
            intro--;
        }
        j = oit->oit_iXR;
        oit->oit_iXL = iLeft;
        for (intro = intros + j; xRight < (int)(intro->oin_InitPos & 0xffff0000); intro--) {
            if (j == 0) {
                goto LAB_0040faa8;
            }
            j--;
        }
        if (j < last) {
            j++;
        }
    LAB_0040faa8:
        oit->oit_iXR = j;
    }
    else {
        /* Camera moved right: spawn at the right edge */
        if (dirX > 0) {
            iRight = oit->oit_iXR;
            intro = intros + iRight;
            for (pos = intros[iRight].oin_InitPos; (int)(pos & 0xffff0000) <= xRight; pos = intro->oin_InitPos) {
                if (yTop <= (int)(pos * 0x10000) && (int)(pos * 0x10000) <= yBottom &&
                    (intro->oin_IndexByYNType & 0x8000) == 0) {
                    (*oit->oit_pAddFunc)(intro, oit);
                }
                if (iRight == last) {
                    break;
                }
                iRight++;
                intro++;
            }
            j = oit->oit_iXL;
            oit->oit_iXR = iRight;
            for (intro = intros + j; (int)(intro->oin_InitPos & 0xffff0000) < xLeft; intro++) {
                if (last == j) {
                    goto LAB_0040fb45;
                }
                j++;
            }
            if (j != 0) {
                j--;
            }
        LAB_0040fb45:
            oit->oit_iXL = j;
        }
    }
    /* Camera moved up: spawn at the top edge */
    if (dirY < 0) {
        iTop = oit->oit_iYT;
        pOrder = &intros[iTop].oin_IndexByYNType;
        idx = intros[iTop].oin_IndexByYNType >> 16;
        for (pos = intros[idx].oin_InitPos; yTop <= (int)(pos * 0x10000); pos = intros[idx].oin_InitPos) {
            if (xLeft <= (int)(pos & 0xffff0000) && (int)(pos & 0xffff0000) <= xRight &&
                (intros[idx].oin_IndexByYNType & 0x8000) == 0) {
                (*oit->oit_pAddFunc)(intros + idx, oit);
            }
            if (iTop == 0) {
                break;
            }
            pOrder -= 4;
            idx = *pOrder >> 16;
            iTop--;
        }
        iBottom = oit->oit_iYB;
        oit->oit_iYT = iTop;
        pOrder = &intros[iBottom].oin_IndexByYNType;
        while (yBottom < (int)(intros[*pOrder >> 16].oin_InitPos * 0x10000)) {
            if (iBottom == 0) {
                goto LAB_0040fbfd;
            }
            pOrder -= 4;
            iBottom--;
        }
        /* Bug in the game: compares the index with itself, should be with last. Never true, so one entry less
   is kept (harmless) */
        if (iBottom < iBottom) {
            iBottom++;
        }
    LAB_0040fbfd:
        oit->oit_iYB = iBottom;
    }
    else {
        /* Camera moved down: spawn at the bottom edge */
        if (dirY > 0) {
            iBottom2 = oit->oit_iYB;
            pOrder = &intros[iBottom2].oin_IndexByYNType;
            idx = intros[iBottom2].oin_IndexByYNType >> 16;
            for (pos = intros[idx].oin_InitPos; (int)(pos * 0x10000) <= yBottom; pos = intros[idx].oin_InitPos) {
                if (xLeft <= (int)(pos & 0xffff0000) && (int)(pos & 0xffff0000) <= xRight &&
                    (intros[idx].oin_IndexByYNType & 0x8000) == 0) {
                    (*oit->oit_pAddFunc)(intros + idx, oit);
                }
                if (iBottom2 == last) {
                    break;
                }
                pOrder += 4;
                idx = *pOrder >> 16;
                iBottom2++;
            }
            iTop2 = oit->oit_iYT;
            oit->oit_iYB = iBottom2;
            pOrder = &intros[iTop2].oin_IndexByYNType;
            while ((int)(intros[*pOrder >> 16].oin_InitPos * 0x10000) < yTop) {
                if (iTop2 == last) {
                    goto LAB_0040fcbc;
                }
                pOrder += 4;
                iTop2++;
            }
            if (iTop2 != 0) {
                iTop2--;
            }
        LAB_0040fcbc:
            oit->oit_iYT = iTop2;
        }
    }
    oit->oit_dxScreen = camX;
    oit->oit_dyScreen = camY;
    return camX;
}

/* 0x40FCE0
   Removes the object when it is more than gob_removeDist outside the 320x240 screen; 1 = removed
   [OFFICIAL_ALPHA] name verified against alpha 0x16b24 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x16B24
   3DO retail (LaunchMe) address: 0x1B5EC */
int OBI_CheckRemoveObject(GXObject *obj)
{
    int dist;

    dist = obj->gob_removeDist;
    if ((obj->gob_flags & OB_REMOVED) != 0) {
        return 1;
    }
    /* Farther than gob_removeDist outside the screen: remove; its map entry may spawn again */
    if (obj->gob_xpos < iCameraX - dist || iCameraX + dist + 0x1400000 < obj->gob_xpos ||
        obj->gob_ypos < iCameraY - dist || iCameraY + dist + 0xf00000 < obj->gob_ypos) {
        GOB_RemoveMapObject(obj);
        return 1;
    }
    return 0;
}

/* 0x40FD50
   Sets up a tracker: screen size, spawn and remove distance, function that creates an object
   [OFFICIAL_ALPHA] name verified against alpha 0x16bf0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x16BF0
   3DO retail (LaunchMe) address: 0x1B6CC */
void OBI_InitializeObjectIntroTracker(ObjectIntroTracker *obj, void *pAddFunc, int cxScreen, int cyScreen, int dxWrap,
                                      int dyWrap, int dpixIntro, int dpixRemove)
{
    obj->oit_pAddFunc = pAddFunc;
    obj->oit_dxWrap = dxWrap;
    obj->oit_dyWrap = dyWrap;
    obj->oit_iXL = -1;
    obj->oit_iXR = -1;
    obj->oit_iYT = -1;
    obj->oit_iYB = -1;
    obj->oit_dxScreen = -1;
    obj->oit_dyScreen = -1;
    obj->oit_cxScreen = cxScreen;
    obj->oit_cyScreen = cyScreen;
    obj->oit_dpixIntro = dpixIntro;
    obj->oit_dpixRemove = dpixRemove;
}

/* 0x40FDA0
   Allocates a tracker for a list of map objects
   [OFFICIAL_ALPHA] name verified against alpha 0x16cb0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x16CB0
   3DO retail (LaunchMe) address: 0x1B76C */
ObjectIntroTracker *OBI_NewObjectIntroTracker(ObjectIntro *firstObjIntro, int nObjIntros, void *pAddFunc, int cxScreen,
                                              int cyScreen, int dxWrap, int dyWrap, int dpixIntro, int dpixRemove)
{
    ObjectIntroTracker *pOit;

    pOit = RIMP_Malloc(60);
    if (pOit == NULL) {
        return NULL;
    }
    pOit->oit_rgOinFirst = firstObjIntro;
    pOit->oit_cntOin = nObjIntros;
    OBI_InitializeObjectIntroTracker(pOit, pAddFunc, cxScreen, cyScreen, dxWrap, dyWrap, dpixIntro, dpixRemove);
    return pOit;
}
