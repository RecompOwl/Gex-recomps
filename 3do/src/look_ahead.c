/* 60fps rendering. The game has 30 ticks per second, and nearly everything in it counts them, so that number must stay.
   Between two ticks the next one is played in secret, with the buttons of this moment. The picture halfway to it is shown, then
   everything is taken back. The real tick comes later and knows nothing about it: the game is the same with and without this */
#include <setjmp.h>

#include "gex.h"

/* All variables of the game. The list is made from gex_globals.h by CMake */
typedef struct GameVariable {
    void *gva_place;
    size_t gva_size;
} GameVariable;

#define VARIABLE(name) {(void *)&name, sizeof(name)},
static const GameVariable aGameVariables[] = {
#include "gex_variables.h"
};

/* Where an object was drawn in the last real tick. Copies of objects that are not in the pool have no fixed address, they are
   told apart by their graphics and their order */
typedef struct DrawnPlace {
    const GXObject *dpl_obj; /* NULL = not in the pool */
    const GXLoadObject *dpl_graphics;
    E_OBJTYPE dpl_type;
    int dpl_letter;
    bool dpl_bFound; /* the secret tick has drawn it too */
    bool dpl_bQuad;
    ObjectPlace dpl_place;
    XYPair dpl_corners[4]; /* if dpl_bQuad */
} DrawnPlace;

/* More drawn objects than that have no halfway place */
#define MAX_PLACES 1024
/* Everything that moves further in one tick has jumped: a door, a new start, stripes that begin again */
#define MAX_STEP GEX_POS(48)

bool bLookingAhead;
static jmp_buf oWayBack;
/* The copy: variables (with both screens), memory of RIMP_Malloc */
static byte *pCopy;
static size_t copySize;

static DrawnPlace aPlaces[MAX_PLACES];
static int nPlaces;
static int iNextPlace; /* where the search begins: the order hardly changes */
/* Cameras of the last tick, of the secret one, and between them. Whole pixels */
static XYPair oLastCamera;
static XYPair oNextCamera;
static XYPair oMiddleCamera;
static XYPair oLastParallax;

/* The portal effect turns and scales the whole picture */
typedef struct PortalView {
    bool plv_bActive;
    XYPair plv_scale;
    XYPair plv_offset;
} PortalView;

static PortalView oLastPortal;

static void LOOK_SaveState(void)
{
    size_t size;
    byte *copy;
    size_t i;

    size = RIMP_GetStateSize();
    for (i = 0; i < COUNT_OF(aGameVariables); i++) {
        size += aGameVariables[i].gva_size;
    }
    if (size > copySize) {
        free(pCopy);
        pCopy = malloc(size);
        if (pCopy == NULL) {
            ERR_Fatal("Not enough memory");
        }
        copySize = size;
    }
    copy = pCopy;
    for (i = 0; i < COUNT_OF(aGameVariables); i++) {
        memcpy(copy, aGameVariables[i].gva_place, aGameVariables[i].gva_size);
        copy += aGameVariables[i].gva_size;
    }
    RIMP_SaveState(copy);
}

static void LOOK_RestoreState(void)
{
    const byte *copy;
    size_t i;

    copy = pCopy;
    for (i = 0; i < COUNT_OF(aGameVariables); i++) {
        memcpy(aGameVariables[i].gva_place, copy, aGameVariables[i].gva_size);
        copy += aGameVariables[i].gva_size;
    }
    RIMP_RestoreState(copy);
}

static int LOOK_GetDistance(XYPair a, XYPair b)
{
    return max(abs(a.xy_x - b.xy_x), abs(a.xy_y - b.xy_y));
}

/* Whole pixels, so that nothing trembles against the tiles */
static XYPair LOOK_GetMiddleCamera(XYPair last, XYPair now)
{
    if (LOOK_GetDistance(last, now) <= MAX_STEP) {
        now.xy_x -= GEX_POS(GEX_POS_PIXEL(now.xy_x - last.xy_x) / 2);
        now.xy_y -= GEX_POS(GEX_POS_PIXEL(now.xy_y - last.xy_y) / 2);
    }
    return now;
}

/* The camera of this tick is set, the drawing begins. The secret tick draws with the camera in the middle */
void LOOK_PlaceCamera(void)
{
    XYPair parallax;

    parallax.xy_x = iParallaxX;
    parallax.xy_y = iParallaxY;
    if (!bLookingAhead) {
        nPlaces = 0;
        oLastPortal.plv_bActive = false;
        oLastCamera.xy_x = iCameraXFloored;
        oLastCamera.xy_y = iCameraYFloored;
        oLastParallax = parallax;
        return;
    }
    oNextCamera.xy_x = iCameraXFloored;
    oNextCamera.xy_y = iCameraYFloored;
    oMiddleCamera = LOOK_GetMiddleCamera(oLastCamera, oNextCamera);
    iCameraXFloored = oMiddleCamera.xy_x;
    iCameraYFloored = oMiddleCamera.xy_y;
    parallax = LOOK_GetMiddleCamera(oLastParallax, parallax);
    iParallaxX = parallax.xy_x;
    iParallaxY = parallax.xy_y;
}

/* The portal effect of this tick begins. The secret tick uses the values between the two ticks */
void LOOK_PlacePortal(void)
{
    if (!bLookingAhead) {
        oLastPortal.plv_bActive = true;
        oLastPortal.plv_scale.xy_x = iPortalXScale;
        oLastPortal.plv_scale.xy_y = iPortalYScale;
        oLastPortal.plv_offset.xy_x = iPortalOffsetX;
        oLastPortal.plv_offset.xy_y = iPortalOffsetY;
    }
    else if (oLastPortal.plv_bActive) {
        iPortalXScale -= (iPortalXScale - oLastPortal.plv_scale.xy_x) / 2;
        iPortalYScale -= (iPortalYScale - oLastPortal.plv_scale.xy_y) / 2;
        iPortalOffsetX -= (iPortalOffsetX - oLastPortal.plv_offset.xy_x) / 2;
        iPortalOffsetY -= (iPortalOffsetY - oLastPortal.plv_offset.xy_y) / 2;
    }
}

/* NULL: obj is only a copy for drawing. The hidden games have no pool */
static const GXObject *LOOK_GetPoolObject(const GXObject *obj)
{
    if (paGXObjects == NULL || obj < paGXObjects || obj >= paGXObjects + MAX_OBJECTS + NUM_RESERVED_OBJECTS) {
        return NULL;
    }
    return obj;
}

/* The letters of a text are one object. If the text changes, they are other letters and have not moved */
static int LOOK_GetLetter(const GXObject *obj)
{
    return obj->gob_type == OBT_MENU_FONT ? obj->gob_currentFrameIndex : 0;
}

/* A new place in the list. NULL: no room, or nobody needs it */
static DrawnPlace *LOOK_AddPlace(const GXObject *obj, bool bQuad)
{
    DrawnPlace *place;

    if (oSettings.set_b60FpsRendering == 0 || nPlaces == MAX_PLACES) {
        return NULL;
    }
    place = &aPlaces[nPlaces];
    nPlaces++;
    place->dpl_obj = LOOK_GetPoolObject(obj);
    place->dpl_graphics = obj->gob_objectLoadData;
    place->dpl_type = obj->gob_type;
    place->dpl_letter = LOOK_GetLetter(obj);
    place->dpl_bFound = false;
    place->dpl_bQuad = bQuad;
    return place;
}

/* Where the same object was drawn in the last tick, NULL = it is new */
static const DrawnPlace *LOOK_FindPlace(const GXObject *obj, bool bQuad)
{
    const GXObject *poolObj;
    DrawnPlace *place;
    int i;

    poolObj = LOOK_GetPoolObject(obj);
    for (i = 0; i < nPlaces; i++) {
        place = &aPlaces[(iNextPlace + i) % nPlaces];
        if (place->dpl_obj == poolObj && place->dpl_type == obj->gob_type &&
            place->dpl_graphics == obj->gob_objectLoadData && place->dpl_letter == LOOK_GetLetter(obj) &&
            place->dpl_bQuad == bQuad && !place->dpl_bFound) {
            place->dpl_bFound = true;
            iNextPlace = (iNextPlace + i + 1) % nPlaces;
            return place;
        }
    }
    return NULL;
}

/* Middle of one coordinate on the screen. It is taken in the world, where things at rest keep their place on the tiles. But what
   stands still on the screen, such as Gex when the camera follows him, stays there too: never outside the two places */
static int LOOK_GetMiddle(int last, int next, int lastCamera, int nextCamera, int middleCamera)
{
    int middle;

    last += lastCamera;
    next += nextCamera;
    middle = next - (next - last) / 2 - middleCamera;
    last -= lastCamera;
    next -= nextCamera;
    return min(max(middle, min(last, next)), max(last, next));
}

/* Middle of two points on the screen. Without movement in the world or on the screen it is no jump */
static XYPair LOOK_GetMiddlePoint(XYPair last, XYPair next, bool bJumped)
{
    if (bJumped) {
        next.xy_x += oNextCamera.xy_x - oMiddleCamera.xy_x;
        next.xy_y += oNextCamera.xy_y - oMiddleCamera.xy_y;
        return next;
    }
    next.xy_x = LOOK_GetMiddle(last.xy_x, next.xy_x, oLastCamera.xy_x, oNextCamera.xy_x, oMiddleCamera.xy_x);
    next.xy_y = LOOK_GetMiddle(last.xy_y, next.xy_y, oLastCamera.xy_y, oNextCamera.xy_y, oMiddleCamera.xy_y);
    return next;
}

static bool LOOK_HasJumped(XYPair last, XYPair next)
{
    XYPair lastInWorld;
    XYPair nextInWorld;

    lastInWorld.xy_x = last.xy_x + oLastCamera.xy_x;
    lastInWorld.xy_y = last.xy_y + oLastCamera.xy_y;
    nextInWorld.xy_x = next.xy_x + oNextCamera.xy_x;
    nextInWorld.xy_y = next.xy_y + oNextCamera.xy_y;
    return LOOK_GetDistance(last, next) > MAX_STEP && LOOK_GetDistance(lastInWorld, nextInWorld) > MAX_STEP;
}

/* The shorter way around. A quarter turn or more is no movement but another direction */
static int LOOK_GetMiddleAngle(int last, int next)
{
    int turn;

    turn = ((next - last + GEX_ANGLE(180)) & (GEX_FULL_CIRCLE - 1)) - GEX_ANGLE(180);
    return abs(turn) < GEX_ANGLE(90) ? (next - turn / 2) & (GEX_FULL_CIRCLE - 1) : next;
}

/* Where an object is to be drawn: at its place, or in the secret tick halfway to it */
ObjectPlace LOOK_GetObjectPlace(const GXObject *obj, int xScale, int yScale, int angle)
{
    DrawnPlace *newPlace;
    const DrawnPlace *last;
    ObjectPlace place;
    bool bJumped;

    place.opl_pos.xy_x = obj->gob_xpos - iCameraXFloored;
    place.opl_pos.xy_y = obj->gob_ypos - iCameraYFloored;
    place.opl_xScale = xScale;
    place.opl_yScale = yScale;
    place.opl_angle = angle;
    if (!bLookingAhead) {
        newPlace = LOOK_AddPlace(obj, false);
        if (newPlace != NULL) {
            newPlace->dpl_place = place;
        }
        return place;
    }
    last = LOOK_FindPlace(obj, false);
    if (last == NULL) {
        return place;
    }
    place.opl_pos.xy_x = obj->gob_xpos - oNextCamera.xy_x;
    place.opl_pos.xy_y = obj->gob_ypos - oNextCamera.xy_y;
    bJumped = LOOK_HasJumped(last->dpl_place.opl_pos, place.opl_pos);
    place.opl_pos = LOOK_GetMiddlePoint(last->dpl_place.opl_pos, place.opl_pos, bJumped);
    if (!bJumped) {
        place.opl_xScale = xScale - (xScale - last->dpl_place.opl_xScale) / 2;
        place.opl_yScale = yScale - (yScale - last->dpl_place.opl_yScale) / 2;
        place.opl_angle = LOOK_GetMiddleAngle(last->dpl_place.opl_angle, angle);
    }
    return place;
}

/* The same for a picture that is stretched over four corners on the screen */
void LOOK_PlaceQuad(const GXObject *obj, XYPair *corners)
{
    DrawnPlace *newPlace;
    const DrawnPlace *last;
    bool bJumped;
    int i;

    if (!bLookingAhead) {
        newPlace = LOOK_AddPlace(obj, true);
        if (newPlace != NULL) {
            memcpy(newPlace->dpl_corners, corners, sizeof(newPlace->dpl_corners));
        }
        return;
    }
    last = LOOK_FindPlace(obj, true);
    bJumped = last == NULL;
    for (i = 0; i < 4 && !bJumped; i++) {
        bJumped = LOOK_HasJumped(last->dpl_corners[i], corners[i]);
    }
    for (i = 0; i < 4; i++) {
        corners[i] = LOOK_GetMiddlePoint(bJumped ? corners[i] : last->dpl_corners[i], corners[i], bJumped);
    }
}

/* A text that goes with an object: how far it has to be moved. Only in the secret tick */
XYPair LOOK_GetTextShift(const GXObject *obj)
{
    ObjectPlace place;
    XYPair shift;

    place = LOOK_GetObjectPlace(obj, FIXED(1), FIXED(1), 0);
    shift.xy_x = 0;
    shift.xy_y = 0;
    if (bLookingAhead) {
        shift.xy_x = place.opl_pos.xy_x - (obj->gob_xpos - iCameraX);
        shift.xy_y = place.opl_pos.xy_y - (obj->gob_ypos - iCameraY);
    }
    return shift;
}

/* Only while a level moves. The options screen of the game changes settings, which are not in the copy. The developers get
   the picture of every tick with their texts */
static bool LOOK_IsPossible(void)
{
    return oSettings.set_b60FpsRendering != 0 && bSceneUninitialized == 0 && iFreezeTime == 0 && iPaused == 0 &&
           bGameDrawingDisabled == 0 && bPauseAllowed != 0 && !bNewGameRequested && bQuitGame == 0 &&
           iPlayingLevel != LV_OPTIONS_SCREEN && !DEV_IsEnabled();
}

/* For everything that cannot be taken back, such as files and waits: the secret tick ends at once, without a picture */
void LOOK_GiveUp(void)
{
    if (bLookingAhead) {
        longjmp(oWayBack, 1);
    }
}

/* Call it between two ticks. Shows the picture in the middle between them at this vblank */
void LOOK_ShowHalfwayPicture(uint vblank)
{
    if (!LOOK_IsPossible()) {
        return;
    }
    WIN_WaitUntilVblank(vblank);
    /* An event can pause the game or open a window. Too late: no time for a picture more */
    if (!LOOK_IsPossible() || WIN_GetVblanks() != vblank) {
        return;
    }
    LOOK_SaveState();
    bLookingAhead = true;
    iNextPlace = 0;
    if (setjmp(oWayBack) == 0) {
        M1_PlayTick();
        CEL_DrawCels();
        GFX_PresentFrame();
    }
    bLookingAhead = false;
    LOOK_RestoreState();
}
