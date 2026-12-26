#include "gex.h"

/* 0x1AEF0
   Level start: creates the objects that must exist at once */
void OBI_IntroduceAllImmediate(ObjectIntroTracker *objIntroTracker)
{
    ObjectIntro *intro;
    int i;

    bIntroduceAllImmediate = 1;
    for (i = 0; i < objIntroTracker->oit_cntOin; i++) {
        intro = &objIntroTracker->oit_rgOinFirst[i];
        if ((intro->oin_IndexByYNType & OIN_AT_START) != 0) {
            objIntroTracker->oit_pAddFunc(intro, objIntroTracker);
        }
    }
    bIntroduceAllImmediate = 0;
}

static int OBI_IntroX(ObjectIntro *intro)
{
    return OIN_X(intro->oin_InitPos);
}

static int OBI_IntroY(ObjectIntro *intro)
{
    return OIN_Y(intro->oin_InitPos);
}

/* Creates the object unless it exists already */
static void OBI_Spawn(ObjectIntroTracker *oit, ObjectIntro *intro)
{
    if ((intro->oin_IndexByYNType & OIN_SPAWNED) == 0) {
        oit->oit_pAddFunc(intro, oit);
    }
}

/* Entry i of the list in y order */
static ObjectIntro *OBI_IntroByY(ObjectIntro *intros, int i)
{
    return &intros[OIN_INDEX_BY_Y(intros[i].oin_IndexByYNType)];
}

/* The map objects sorted along one axis, and the spawn window on both axes */
typedef struct IntroAxis {
    ObjectIntroTracker *iax_tracker;
    bool iax_bVertical; /* sorted by y, otherwise by x */
    int iax_min; /* window along this axis */
    int iax_max;
    int iax_otherMin; /* window along the other axis */
    int iax_otherMax;
} IntroAxis;

/* Entry i in the order of the axis */
static ObjectIntro *OBI_GetIntro(IntroAxis *axis, int i)
{
    ObjectIntro *intros;

    intros = axis->iax_tracker->oit_rgOinFirst;
    return axis->iax_bVertical ? OBI_IntroByY(intros, i) : &intros[i];
}

/* Position of entry i along the axis */
static int OBI_GetIntroPos(IntroAxis *axis, int i)
{
    ObjectIntro *intro;

    intro = OBI_GetIntro(axis, i);
    return axis->iax_bVertical ? OBI_IntroY(intro) : OBI_IntroX(intro);
}

/* Entry i is in the window along the axis: creates it if it is in the window of the other axis too */
static void OBI_SpawnIfInWindow(IntroAxis *axis, int i)
{
    ObjectIntro *intro;
    int otherPos;

    intro = OBI_GetIntro(axis, i);
    otherPos = axis->iax_bVertical ? OBI_IntroX(intro) : OBI_IntroY(intro);
    if (otherPos >= axis->iax_otherMin && otherPos <= axis->iax_otherMax) {
        OBI_Spawn(axis->iax_tracker, intro);
    }
}

/* Looks for the window in the whole list, after a level start or camera jump */
static void OBI_FindWindow(IntroAxis *axis, int last, int *first, int *end)
{
    int i;

    i = 0;
    while (OBI_GetIntroPos(axis, i) < axis->iax_min && i != last) {
        i++;
    }
    *first = i > 0 ? i - 1 : i;
    *end = i;
}

/* The camera moved left or up: creates what comes into the window at its start. *first and *end are the entries just
   outside of the window */
static void OBI_MoveWindowBack(IntroAxis *axis, int last, int *first, int *end)
{
    int i;

    for (i = *first; OBI_GetIntroPos(axis, i) >= axis->iax_min; i--) {
        OBI_SpawnIfInWindow(axis, i);
        if (i == 0) {
            break;
        }
    }
    *first = i;
    i = *end;
    while (OBI_GetIntroPos(axis, i) > axis->iax_max && i != 0) {
        i--;
    }
    /* BUG: for y the game compares the index with itself instead of with last, so it never adds one and keeps one entry
       less (harmless) */
    if (!axis->iax_bVertical && OBI_GetIntroPos(axis, i) <= axis->iax_max && i < last) {
        i++;
    }
    *end = i;
}

/* The camera moved right or down: creates what comes into the window at its end */
static void OBI_MoveWindowForward(IntroAxis *axis, int last, int *first, int *end)
{
    int i;

    for (i = *end; OBI_GetIntroPos(axis, i) <= axis->iax_max; i++) {
        OBI_SpawnIfInWindow(axis, i);
        if (i == last) {
            break;
        }
    }
    *end = i;
    i = *first;
    while (OBI_GetIntroPos(axis, i) < axis->iax_min && i != last) {
        i++;
    }
    if (OBI_GetIntroPos(axis, i) >= axis->iax_min && i != 0) {
        i--;
    }
    *first = i;
}

/* cameraMove: which way the camera went along the axis */
static void OBI_UpdateAxis(IntroAxis *axis, int cameraMove, int isRefreshed, int *first, int *end)
{
    int last;

    last = axis->iax_tracker->oit_cntOin - 1;
    if (isRefreshed != 0) {
        OBI_FindWindow(axis, last, first, end);
        OBI_MoveWindowForward(axis, last, first, end);
    }
    else if (cameraMove < 0) {
        OBI_MoveWindowBack(axis, last, first, end);
    }
    else if (cameraMove > 0) {
        OBI_MoveWindowForward(axis, last, first, end);
    }
}

/* 0x1AF94
   Every tick: creates the map objects that come into the spawn window around the screen. isRefreshed = look
   through the whole list */
void OBI_IntroduceObjects(ObjectIntroTracker *oit, int camX, int camY, int isRefreshed)
{
    IntroAxis xAxis;
    IntroAxis yAxis;

    xAxis.iax_tracker = oit;
    xAxis.iax_bVertical = false;
    xAxis.iax_min = camX - oit->oit_dpixIntro;
    xAxis.iax_max = camX + oit->oit_cxScreen + oit->oit_dpixIntro;
    yAxis.iax_tracker = oit;
    yAxis.iax_bVertical = true;
    yAxis.iax_min = camY - oit->oit_dpixIntro;
    yAxis.iax_max = camY + oit->oit_cyScreen + oit->oit_dpixIntro;
    xAxis.iax_otherMin = yAxis.iax_min;
    xAxis.iax_otherMax = yAxis.iax_max;
    yAxis.iax_otherMin = xAxis.iax_min;
    yAxis.iax_otherMax = xAxis.iax_max;
    OBI_UpdateAxis(&xAxis, camX - oit->oit_dxScreen, isRefreshed, &oit->oit_iXL, &oit->oit_iXR);
    OBI_UpdateAxis(&yAxis, camY - oit->oit_dyScreen, isRefreshed, &oit->oit_iYT, &oit->oit_iYB);
    oit->oit_dxScreen = camX;
    oit->oit_dyScreen = camY;
}

/* 0x1B5EC
   Removes the object when it is more than gob_removeDist outside the screen; 1 = removed */
int OBI_CheckRemoveObject(GXObject *obj)
{
    int dist;

    dist = obj->gob_removeDist;
    if ((obj->gob_flags & OB_REMOVED) != 0) {
        return 1;
    }
    /* Farther than gob_removeDist outside the screen: remove; its map entry may spawn again */
    if (obj->gob_xpos < WRAP_SUB(iCameraX, dist) || obj->gob_xpos > WRAP_ADD(iCameraX + GEX_POS(SCREEN_WIDTH), dist) ||
        obj->gob_ypos < WRAP_SUB(iCameraY, dist) || obj->gob_ypos > WRAP_ADD(iCameraY + GEX_POS(SCREEN_HEIGHT), dist)) {
        GOB_RemoveMapObject(obj);
        return 1;
    }
    return 0;
}

/* 0x1B6CC
   Sets up a tracker: screen size, spawn and remove distance, function that creates an object */
void OBI_InitializeObjectIntroTracker(ObjectIntroTracker *obj, ObjectIntroFunc *pAddFunc, int cxScreen, int cyScreen,
                                      int dxWrap, int dyWrap, int dpixIntro, int dpixRemove)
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

/* 0x1B76C
   Allocates a tracker for a list of map objects */
ObjectIntroTracker *OBI_NewObjectIntroTracker(ObjectIntro *firstObjIntro, int nObjIntros, ObjectIntroFunc *pAddFunc,
                                              int cxScreen, int cyScreen, int dxWrap, int dyWrap, int dpixIntro,
                                              int dpixRemove)
{
    ObjectIntroTracker *pOit;

    pOit = RIMP_Malloc(sizeof(ObjectIntroTracker));
    pOit->oit_rgOinFirst = firstObjIntro;
    pOit->oit_cntOin = nObjIntros;
    OBI_InitializeObjectIntroTracker(pOit, pAddFunc, cxScreen, cyScreen, dxWrap, dyWrap, dpixIntro, dpixRemove);
    return pOit;
}
