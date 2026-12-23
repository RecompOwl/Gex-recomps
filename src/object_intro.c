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

/* x and y of a map object (oin_InitPos: x pixel in the high word, y pixel in the low word) in 16.16 */
static int OBI_IntroX(ObjectIntro *intro)
{
    return (int)(intro->oin_InitPos & 0xffff0000);
}

static int OBI_IntroY(ObjectIntro *intro)
{
    return (int)(intro->oin_InitPos << 16);
}

/* Entry i of the list in y order (its order is in the high words of oin_IndexByYNType) */
static ObjectIntro *OBI_IntroByY(ObjectIntro *intros, int i)
{
    return &intros[intros[i].oin_IndexByYNType >> 16];
}

/* 0x40F910
   Every tick: creates the map objects that come into the spawn window around the screen. isRefreshed = look
   through the whole list
   [OFFICIAL_ALPHA] name verified against alpha 0x164cc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x164CC
   3DO retail (LaunchMe) address: 0x1AF94 */
void OBI_IntroduceObjects(ObjectIntroTracker *oit, int camX, int camY, int isRefreshed)
{
    ObjectIntro *intros;
    ObjectIntro *intro;
    int xLeft;
    int xRight;
    int yTop;
    int yBottom;
    int dirX;
    int dirY;
    int last;
    int i;

    /* Map objects are sorted by x; the high words of oin_IndexByYNType list them by y */
    intros = oit->oit_rgOinFirst;
    last = oit->oit_cntOin - 1;
    xLeft = camX - oit->oit_dpixIntro;
    xRight = camX + oit->oit_cxScreen + oit->oit_dpixIntro;
    yTop = camY - oit->oit_dpixIntro;
    yBottom = camY + oit->oit_cyScreen + oit->oit_dpixIntro;
    dirX = camX - oit->oit_dxScreen;
    dirY = camY - oit->oit_dyScreen;
    /* Full scan after a level start or camera jump */
    if (isRefreshed != 0) {
        for (i = 0; OBI_IntroX(&intros[i]) < xLeft && i != last; i++) {
        }
        oit->oit_iXL = i > 0 ? i - 1 : i;
        oit->oit_iXR = i;
        dirX = 1;
        for (i = 0; OBI_IntroY(OBI_IntroByY(intros, i)) < yTop && i != last; i++) {
        }
        oit->oit_iYT = i > 0 ? i - 1 : i;
        oit->oit_iYB = i;
        dirY = 1;
    }
    /* Bit 0x8000 of oin_IndexByYNType = already spawned */
    if (dirX < 0) {
        /* Camera moved left: spawn at the left edge */
        for (i = oit->oit_iXL; OBI_IntroX(&intros[i]) >= xLeft; i--) {
            intro = &intros[i];
            if (OBI_IntroY(intro) >= yTop && OBI_IntroY(intro) <= yBottom && (intro->oin_IndexByYNType & 0x8000) == 0) {
                (*oit->oit_pAddFunc)(intro, oit);
            }
            if (i == 0) {
                break;
            }
        }
        oit->oit_iXL = i;
        for (i = oit->oit_iXR; OBI_IntroX(&intros[i]) > xRight && i != 0; i--) {
        }
        if (OBI_IntroX(&intros[i]) <= xRight && i < last) {
            i++;
        }
        oit->oit_iXR = i;
    }
    else if (dirX > 0) {
        /* Camera moved right: spawn at the right edge */
        for (i = oit->oit_iXR; OBI_IntroX(&intros[i]) <= xRight; i++) {
            intro = &intros[i];
            if (OBI_IntroY(intro) >= yTop && OBI_IntroY(intro) <= yBottom && (intro->oin_IndexByYNType & 0x8000) == 0) {
                (*oit->oit_pAddFunc)(intro, oit);
            }
            if (i == last) {
                break;
            }
        }
        oit->oit_iXR = i;
        for (i = oit->oit_iXL; OBI_IntroX(&intros[i]) < xLeft && i != last; i++) {
        }
        if (OBI_IntroX(&intros[i]) >= xLeft && i != 0) {
            i--;
        }
        oit->oit_iXL = i;
    }
    if (dirY < 0) {
        /* Camera moved up: spawn at the top edge */
        for (i = oit->oit_iYT; OBI_IntroY(OBI_IntroByY(intros, i)) >= yTop; i--) {
            intro = OBI_IntroByY(intros, i);
            if (OBI_IntroX(intro) >= xLeft && OBI_IntroX(intro) <= xRight && (intro->oin_IndexByYNType & 0x8000) == 0) {
                (*oit->oit_pAddFunc)(intro, oit);
            }
            if (i == 0) {
                break;
            }
        }
        oit->oit_iYT = i;
        for (i = oit->oit_iYB; OBI_IntroY(OBI_IntroByY(intros, i)) > yBottom && i != 0; i--) {
        }
        /* Bug in the game: here it compares the index with itself instead of with last before it adds one, as the other
           three cases do. Never true, so one entry less is kept (harmless) */
        oit->oit_iYB = i;
    }
    else if (dirY > 0) {
        /* Camera moved down: spawn at the bottom edge */
        for (i = oit->oit_iYB; OBI_IntroY(OBI_IntroByY(intros, i)) <= yBottom; i++) {
            intro = OBI_IntroByY(intros, i);
            if (OBI_IntroX(intro) >= xLeft && OBI_IntroX(intro) <= xRight && (intro->oin_IndexByYNType & 0x8000) == 0) {
                (*oit->oit_pAddFunc)(intro, oit);
            }
            if (i == last) {
                break;
            }
        }
        oit->oit_iYB = i;
        for (i = oit->oit_iYT; OBI_IntroY(OBI_IntroByY(intros, i)) < yTop && i != last; i++) {
        }
        if (OBI_IntroY(OBI_IntroByY(intros, i)) >= yTop && i != 0) {
            i--;
        }
        oit->oit_iYT = i;
    }
    oit->oit_dxScreen = camX;
    oit->oit_dyScreen = camY;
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
