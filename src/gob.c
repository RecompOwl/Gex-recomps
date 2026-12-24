#include "gex.h"

/* 0x4194C0
   Makes the list of free objects and the empty lists of active objects
   [OFFICIAL_ALPHA] name verified against alpha 0x1394c
   3DO alpha (gex_alpha) address: 0x1394C */
void GOB_InitObjects(void)
{
    int i;

    LST_Init(&lstVacantGXObjects);
    paGXObjects = RIMP_Malloc(MAX_OBJECTS * sizeof(GXObject));
    for (i = 0; i < MAX_OBJECTS; i++) {
        LST_AddNode(&lstVacantGXObjects, &paGXObjects[i].gob_node);
    }
    for (i = 0; i < NUM_LAYERS; i++) {
        LST_Init(&alstActiveObjs[i]);
    }
}

/* 0x419520
   Takes an object and its children and siblings out of the game: clears the pointers Gex holds to it; the
   memory is freed later (GOB_FreeAllRemovedObjects) */
void GOB_RemoveObject(GXObject *obj)
{
    do {
        if ((obj->gob_flags & OB_INIT_ON_REMOVE) != 0) {
            GOB_ExecInitFunc(obj, 1);
        }
        CLD_RemoveObjectCollision(obj);
        if (pEatenObject == obj) {
            pEatenObject = NULL;
        }
        if (pClimbObject == obj) {
            pClimbObject = NULL;
        }
        if (pTouchedSolid == obj) {
            pTouchedSolid = NULL;
        }
        if (pSolidContact0 == obj) {
            pSolidContact0 = NULL;
        }
        if (pSolidContact1 == obj) {
            pSolidContact1 = NULL;
        }
        if (pMouthObject == obj) {
            pMouthObject = NULL;
        }
        obj->gob_flags |= OB_REMOVED;
        if (obj->gob_child != NULL) {
            GOB_RemoveObject(obj->gob_child);
        }
        obj = obj->gob_sibling;
    } while (obj != NULL);
}

/* Fills a new object and puts it into the list of its layer. flags: with the layer in it */
static void GOB_SetupObject(GXObject *obj, E_OBJTYPE type, int x, int y, GXLoadObject *loadData, E_OB flags)
{
    memset(obj, 0, sizeof(*obj));
    LST_AddNode(&alstActiveObjs[flags & OB_LAYER_MASK], &obj->gob_node);
    obj->gob_objectLoadData = loadData;
    obj->gob_xpos = x;
    obj->gob_ypos = y;
    obj->gob_xold = x;
    obj->gob_yold = y;
    obj->gob_oldContourDist = SURFACE_FAR;
    obj->gob_flags = flags;
    obj->gob_type = type;
    obj->gob_xScale = FIXED(1);
    obj->gob_yScale = FIXED(1);
    obj->gob_removeDist = GEX_POS(192);
    obj->gob_initFunc = aObjectTypeTable[type].gdat_initFunc;
    obj->gob_clidFunc = aObjectTypeTable[type].gdat_clidFunc;
    obj->gob_doitFunc = aObjectTypeTable[type].gdat_doitFunc;
    obj->gob_drawFunc = aObjectTypeTable[type].gdat_drawFunc;
    CLD_AddObjectCollision(obj, CLD_PRIORITY(aObjectTypeTable[type].gdat_flags),
                           CLD_TYPE(aObjectTypeTable[type].gdat_flags), CLD_CheckCollisionNormal);
}

/* Flags of a new object of a type. Layers in the table are 0-based, lists 1-based */
static E_OB GOB_GetTypeFlags(E_OBJTYPE type)
{
    E_OB flags;

    flags = aObjectTypeTable[type].gdat_flags;
    return (flags & ~OB_LAYER_MASK) | ((flags & OB_LAYER_MASK) + 1);
}

/* Start values of an object from the level file: a list of field numbers and values */
static void GOB_SetStartValues(GXObject *obj, GXObjectInitData *values)
{
    for (; values->goid_gobPropertyOffset != 0; values++) {
        obj->gob_field[GOB_FIELD_NUMBER(values->goid_gobPropertyOffset)] = values->goid_gobPropertyValue;
    }
}

/* 0x4195D0
   Creates an object of a type at (x, y): takes a free one, clears it and fills it from aObjectTypeTable. NULL
   when none is free
   [OFFICIAL_ALPHA] name verified against alpha 0x13a8c
   3DO alpha (gex_alpha) address: 0x13A8C */
GXObject *GOB_AddObject(E_OBJTYPE type, int x, int y, GXLoadObject *objLoadData)
{
    GXObject *obj;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj != NULL) {
        GOB_SetupObject(obj, type, x, y, objLoadData, GOB_GetTypeFlags(type));
        GOB_ExecInitFunc(obj, 0);
        nActiveObjects++;
    }
    return obj;
}

/* 0x4196E0
   Like GOB_AddObject, but the graphics are given as number in the object table of the level (from 1), whose
   start values are copied into the object */
GXObject *GOB_AddObjectByIndex(E_OBJTYPE type, int x, int y, ushort id)
{
    GXObject *obj;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj != NULL) {
        GOB_SetupObject(obj, type, x, y, paObjectLoadDataTable[id - 1].gte_loadData, GOB_GetTypeFlags(type));
        GOB_SetStartValues(obj, paObjectLoadDataTable[id - 1].gte_initData);
        GOB_ExecInitFunc(obj, 0);
        nActiveObjects++;
    }
    return obj;
}

/* 0x419840
   GOB_RemoveObject for an object of the map: its map entry may spawn it again (not with OB_NO_RESPAWN) */
void GOB_RemoveMapObject(GXObject *obj)
{
    if (obj->gob_poin != NULL && (obj->gob_flags & OB_NO_RESPAWN) == 0) {
        obj->gob_poin->oin_IndexByYNType &= ~OIN_SPAWNED;
    }
    GOB_RemoveObject(obj);
}

/* 0x419870
   Creates an object from its map entry, and the objects wired to it */
void GOB_AddMapObject(ObjectIntro *intro, ObjectIntroTracker *tracker)
{
    GXObject *obj;
    GXObjectData *typeData;
    ObjectIntro_Wired *wired;
    ObjectIntro *linked;
    int layer;
    int loadId;
    int list;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj == NULL) {
        return;
    }
    memset(obj, 0, sizeof(*obj));
    layer = OIN_LAYER(intro->oin_FlagsNLoadID) + 1;
    if (layer >= LAYER_FRONT) {
        DEBUG_PrintToDebugger("Error: Object type %ld has too high a priority %ld\n",
                              OIN_TYPE(intro->oin_IndexByYNType), layer);
        /* Give the object back. BUG: it was not counted yet, so nActiveObjects is wrong now */
        LST_AddNode(&lstVacantGXObjects, &obj->gob_node);
        nActiveObjects--;
        return;
    }
    LST_AddNode(&alstActiveObjs[layer], &obj->gob_node);
    obj->gob_type = OIN_TYPE(intro->oin_IndexByYNType);
    typeData = &aObjectTypeTable[obj->gob_type];
    loadId = OIN_LOAD_ID(intro->oin_FlagsNLoadID);
    if (loadId != 0) {
        obj->gob_objectLoadData = paObjectLoadDataTable[loadId - 1].gte_loadData;
    }
    obj->gob_xpos = OIN_X(intro->oin_InitPos);
    obj->gob_ypos = OIN_Y(intro->oin_InitPos);
    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldContourDist = SURFACE_FAR;
    obj->gob_flags =
        (intro->oin_FlagsNLoadID & (OB_FLIPX | OB_FLIPY)) | (typeData->gdat_flags & ~OB_LAYER_MASK) | layer;
    obj->gob_xScale = FIXED(1);
    obj->gob_yScale = FIXED(1);
    obj->gob_removeDist = tracker->oit_dpixRemove;
    obj->gob_initFunc = typeData->gdat_initFunc;
    obj->gob_clidFunc = typeData->gdat_clidFunc;
    obj->gob_doitFunc = typeData->gdat_doitFunc;
    obj->gob_drawFunc = typeData->gdat_drawFunc;
    obj->gob_poin = intro;
    obj->gob_poit = tracker;
    intro->oin_IndexByYNType |= OIN_SPAWNED;
    CLD_AddObjectCollision(obj, CLD_PRIORITY(typeData->gdat_flags), CLD_TYPE(typeData->gdat_flags),
                           CLD_CheckCollisionNormal);
    if (loadId != 0) {
        /* Shared by all objects with these graphics */
        GOB_SetStartValues(obj, paObjectLoadDataTable[loadId - 1].gte_initData);
    }
    /* Start values of this object, or other map objects to create */
    for (wired = intro->oin_pWired; wired->type != 0; wired++) {
        if ((wired->type & WIRED_CREATE_OBJECT) == 0) {
            obj->gob_field[GOB_FIELD_NUMBER(wired->type)] = wired->data;
        }
        else {
            list = WIRED_LIST(wired->data);
            linked = &apObjIntroLists[list]->oit_rgOinFirst[WIRED_ENTRY(wired->data)];
            if ((linked->oin_IndexByYNType & OIN_SPAWNED) == 0) {
                GOB_AddMapObject(linked, apObjIntroLists[list]);
            }
        }
    }
    GOB_ExecInitFunc(obj, 0);
    nActiveObjects++;
}

/* 0x419A80
   GOB_RemoveMapObject or GOB_RemoveObject, depending on OB_IS_MAPOBJECT. Not in the 3DO version */
void GOB_RemoveAnyObject(GXObject *obj)
{
    if ((obj->gob_flags & OB_IS_MAPOBJECT) == 0) {
        GOB_RemoveObject(obj);
        return;
    }
    GOB_RemoveMapObject(obj);
}

/* 0x419AA0
   Frees all objects of the 10 display lists and their collision objects
   [OFFICIAL_ALPHA]
   3DO alpha (gex_alpha) address: 0x1423C */
void GOB_RemoveAllObjects(void)
{
    GXObject *obj;
    int i;

    for (i = 0; i < NUM_LAYERS; i++) {
        while ((obj = (GXObject *)LST_PopNode(&alstActiveObjs[i])) != NULL) {
            if ((obj->gob_flags & OB_REMOVED) == 0) {
                GOB_RemoveMapObject(obj);
            }
            LST_AddNode(&lstVacantGXObjects, &obj->gob_node);
            nActiveObjects--;
        }
    }
    if (nActiveObjects != 0) {
        DEBUG_PrintToDebugger("ERROR: *** FREEING ALL OBJECTS, LIST CORRUPT! ***\n");
    }
    nActiveObjects = 0;
    CLD_RemoveAllCollisionObjects();
}

/* 0x419B20
   CLD_FreeAllRemovedCollisionObjects, then returns every OB_REMOVED object of the display lists to
   lstVacantGXObjects */
void GOB_FreeAllRemovedObjects(void)
{
    GXObject *next;
    GXObject *obj;
    int i;

    CLD_FreeAllRemovedCollisionObjects();
    for (i = 0; i < NUM_LAYERS; i++) {
        for (obj = (GXObject *)alstActiveObjs[i].lst_head; obj->gob_node.nd_next != NULL; obj = next) {
            next = (GXObject *)obj->gob_node.nd_next;
            if ((obj->gob_flags & OB_REMOVED) != 0) {
                LST_DetachNode(&obj->gob_node);
                LST_AddNode(&lstVacantGXObjects, &obj->gob_node);
                nActiveObjects--;
            }
        }
    }
}

/* 0x419B80
   Moves the object to another draw layer (LAYER_*, higher = more in front) */
void GOB_SetObjectDisplayPriority(GXObject *obj, int layer)
{
    LST_DetachNode(&obj->gob_node);
    LST_AddNode(&alstActiveObjs[layer], &obj->gob_node);
    obj->gob_flags = (obj->gob_flags & ~OB_LAYER_MASK) | layer;
}

/* 0x419BC0
   Draws obj directly before (behind) other */
void GOB_PutObjectBehindObject(GXObject *obj, GXObject *other)
{
    LST_DetachNode(&obj->gob_node);
    LST_InsertNodeBefore(&other->gob_node, &obj->gob_node);
}

/* 0x419BE0
   Draws obj directly after (in front of) other */
void GOB_PutObjectInfrontOfObject(GXObject *obj, GXObject *other)
{
    LST_DetachNode(&obj->gob_node);
    LST_InsertNodeAfter(&other->gob_node, &obj->gob_node);
}

/* 0x419C00
   Hot spot of the current frame, relative to the object, with flip, scale and angle applied. 0 = the frame has
   none
   [OFFICIAL_ALPHA] SCRIPT_MoveToHotSpot/MoveToParentHotSpot/SnapToContour call it in both builds
   3DO alpha (gex_alpha) address: 0x145D4 */
int GOB_GetHotSpot(GXObject *obj, int table, int index, int *outX, int *outY)
{
    GXObFrame *frame;
    GXHotTable *hotTable;
    int *spots;
    int x;
    int y;
    int sine;
    int cosine;

    frame = GOB_GetFrame(obj);
    if (frame == NULL) {
        return 0;
    }
    hotTable = frame->gxfrm_hotspots;
    if (hotTable == NULL || hotTable->gxhtb_numTables < table) {
        return 0;
    }
    /* Number of spots, then x and y of each */
    spots = hotTable->gxhtb_tables[table];
    if (spots == NULL || spots[0] <= index) {
        return 0;
    }
    x = spots[index * 2 + 1];
    y = spots[index * 2 + 2];
    /* Mirror and scale */
    if ((obj->gob_flags & OB_FLIPX) != 0) {
        x = -x;
    }
    if ((obj->gob_flags & OB_FLIPY) != 0) {
        y = -y;
    }
    if (obj->gob_xScale != FIXED(1)) {
        x = GEX_POS_PIXEL(x) * obj->gob_xScale;
    }
    if (obj->gob_yScale != FIXED(1)) {
        y = GEX_POS_PIXEL(y) * obj->gob_yScale;
    }
    if (obj->gob_angle == 0) {
        *outX = x;
        *outY = y;
        return 1;
    }
    /* Turn the point */
    sine = UTL_Sin(GEX_ANGLE_STEP(obj->gob_angle));
    cosine = UTL_Cos(GEX_ANGLE_STEP(obj->gob_angle));
    *outX = GEX_POS_PIXEL(x) * cosine - GEX_POS_PIXEL(y) * sine;
    *outY = GEX_POS_PIXEL(x) * sine + GEX_POS_PIXEL(y) * cosine;
    return 1;
}

/* 0x419FE0
   Bounds-checked RM_GetBlockAt on the level map; outside the map returns blocks[0] */
M1Block *M1_GetBlockAt(M1Level *lev, int x, int y)
{
    if (x < 0 || x >= pLevData->lvl_map->rmp_width || y < 0 || y >= pLevData->lvl_map->rmp_height) {
        return lev->lvl_blocks[0];
    }
    return RM_GetBlockAt(lev->lvl_map, lev->lvl_blocks, x, y);
}

/* 0x41A030
   Draws another frame of the object at another position */
void GOB_DisplayFrameAt(GXObject *obj, int group, int index, int x, int y)
{
    int origGroup;
    int origIndex;
    int origX;
    int origY;

    origGroup = obj->gob_currentFrameGroup;
    origIndex = obj->gob_currentFrameIndex;
    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    obj->gob_xpos = x;
    obj->gob_ypos = y;
    obj->gob_currentFrameIndex = index;
    obj->gob_currentFrameGroup = group;
    GOB_DisplayObjectScaleAndRotate(obj);
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
    obj->gob_currentFrameIndex = origIndex;
    obj->gob_currentFrameGroup = origGroup;
}

/* 0x41A090
   GOB_CheckLanding with the feet at the object position */
int GOB_CheckLandingHere(GXObject *obj)
{
    return GOB_CheckLanding(obj, 0);
}

/* 0x41A0A0
   Landing test with the object yOffset lower ('landeddist' debug print): snaps it onto a
   Contour from 16 px above to 1.5 px below its feet; 1 = landed or standing on a platform */
int GOB_CheckLanding(GXObject *obj, int yOffset)
{
    int dist;

    obj->gob_ypos += yOffset;
    /* Surface under the (moved) feet */
    dist = GOB_GetNearestContourDist(pLevData, obj);
    obj->gob_ypos -= yOffset;
    if (iDebugLevel > 2 && (GXObject *)pPlayer == obj) {
        DEBUG_Printf("landeddist = %ld, old = %ld\n", GEX_POS_PIXEL(dist), GEX_POS_PIXEL(obj->gob_oldContourDist));
    }
    /* Only if it was not more than 2 px below the surface before, or there was none (nearly NO_CONTOUR: the test of
       the neighbour tiles adds 32 px) */
    if (dist <= GEX_POS(1.5) && dist >= iMinLandingDist &&
        (obj->gob_oldContourDist >= GEX_POS(-2) || obj->gob_oldContourDist < NO_CONTOUR + MAP_SCREEN_SIZE)) {
        obj->gob_oldContourDist = 0;
        obj->gob_ypos += dist;
        return 1;
    }
    /* No ground, but maybe on a platform */
    obj->gob_oldContourDist = dist;
    return obj->gob_platform != NULL && obj->gob_platHitType == PHT_ON_TOP;
}

/* 0x41A160
   Keeps a walking object on the ground ('gluedist' debug print): snaps it to a contour within 16 px; 1 = on
   ground */
int GOB_GlueToContour(M1Level *lev, GXObject *obj)
{
    int dist;
    bool onPlatform;

    onPlatform = obj->gob_platform != NULL && obj->gob_platHitType == PHT_ON_TOP;
    /* Nearest surface, up to 16 px away */
    dist = GOB_GetNearestContourDist(lev, obj);
    if (iDebugLevel > 2 && obj == (GXObject *)pPlayer) {
        DEBUG_Printf("gluedist = %ld\n", GEX_POS_PIXEL(dist));
    }
    if (abs(dist) < GEX_POS(16) && (!onPlatform || (obj->gob_oldContourDist > 0 && dist <= 0))) {
        obj->gob_oldContourDist = 0;
        obj->gob_platform = NULL;
        obj->gob_platHitType = PHT_NONE;
        obj->gob_ypos += dist;
        obj->gob_topEdge = obj->gob_ypos;
        return 1;
    }
    if (onPlatform) {
        /* Stays on its platform */
        obj->gob_topEdge = obj->gob_ypos;
        obj->gob_ypos = obj->gob_yold;
        obj->gob_oldContourDist = 0;
        return 1;
    }
    obj->gob_oldContourDist = dist;
    return 0;
}

/* 0x41A250
   Sound at an object: volume and pan depend on its place on the screen */
void GOB_MakeSound(GXObject *obj, int snd, int volume, int unused4)
{
    int xOnScreen;
    int yOnScreen;
    int pan;
    int dx;

    xOnScreen = obj->gob_xpos - iCameraX;
    yOnScreen = obj->gob_ypos - iCameraY;
    /* Silent when more than 96 px left, right or below or 64 px above the screen */
    if (xOnScreen <= GEX_POS(-96) || xOnScreen >= GEX_POS(SCREEN_WIDTH + 96) || yOnScreen <= GEX_POS(-64) ||
        yOnScreen >= GEX_POS(SCREEN_HEIGHT + 96)) {
        return;
    }
    dx = GEX_POS_PIXEL(xOnScreen - SCREEN_MIDDLE_X);
    /* Off screen: 1 quieter for each pixel */
    if (dx <= -SCREEN_WIDTH / 2) {
        volume += dx + SCREEN_WIDTH / 2;
        /* Unlike on the right, a volume below 0 is not set to 0 here */
        if (volume > 1280) {
            volume = 128;
        }
    }
    else if (dx >= SCREEN_WIDTH / 2) {
        volume -= dx - SCREEN_WIDTH / 2;
        if (volume < 0) {
            volume = 0;
        }
    }
    /* In the middle unless less than 32 px from the edge or off screen */
    pan = 0;
    if (dx <= -(SCREEN_WIDTH / 2 - 32)) {
        pan = dx + (SCREEN_WIDTH / 2 - 32);
    }
    else if (dx >= SCREEN_WIDTH / 2 - 32) {
        pan = dx - (SCREEN_WIDTH / 2 - 32);
    }
    if (volume != 0) {
        SND_PlaySound(snd, pan, 0, volume, unused4, 0);
    }
}

/* 0x41A320
   GOB_MakeSound at volume/2 (SCRIPT_PlaySoundWithVolume) */
void GOB_MakeSoundHalfVolume(GXObject *obj, int snd, int volume)
{
    GOB_MakeSound(obj, snd, volume >> 1, 64);
}

/* 0x41A340
   GOB_MakeSound at normal volume */
void GOB_MakeSoundDefault(GXObject *obj, int snd)
{
    GOB_MakeSound(obj, snd, 96, 64);
}

/* 0x41A360
   Sound in the middle, at half of volume */
void SND_PlaySound2D(int snd, int volume)
{
    SND_PlaySound(snd, 0, 0, volume >> 1, 64, 1000);
}

/* The frames of an animation. NULL if there are none, or if a number is out of range (only tested if gxlob_version is
   set) */
static GXObFrame *PTR32 *GOB_FindAnim(GXObject *obj, int group, int index, char *groupError, char *indexError)
{
    GXLoadObject *loadData;

    loadData = obj->gob_objectLoadData;
    if (loadData == NULL || index < 0 || group < 0) {
        return NULL;
    }
    if (loadData->gxlob_version != 0) {
        if (group >= loadData->gxlob_numAnims) {
            DEBUG_PrintToDebugger(groupError, obj->gob_type);
            return NULL;
        }
        if (index > loadData->gxlob_numFrames[group]) {
            DEBUG_PrintToDebugger(indexError, obj->gob_type);
            return NULL;
        }
    }
    return loadData->gxlob_anims[group];
}

static GXObFrame *PTR32 *GOB_FindCurrentAnim(GXObject *obj)
{
    return GOB_FindAnim(obj, obj->gob_currentFrameGroup, obj->gob_currentFrameIndex,
                        "ERROR: currentFrameGroup out of range for ob type #%ld\n",
                        "ERROR: currentFrameIndex out of range for ob type #%ld\n");
}

/* 0x41A380
   GXObFrame of the current group/index, falling back to frame 0 of the group; range errors printed */
GXObFrame *GOB_GetFrame(GXObject *obj)
{
    GXObFrame *PTR32 *anim;

    anim = GOB_FindCurrentAnim(obj);
    if (anim == NULL) {
        return NULL;
    }
    return anim[obj->gob_currentFrameIndex] != NULL ? anim[obj->gob_currentFrameIndex] : anim[0];
}

/* 0x41A400
   Like GOB_GetFrame for gob_oldGroup/gob_oldIndex */
GXObFrame *GOB_GetOldFrame(GXObject *obj)
{
    GXObFrame *PTR32 *anim;

    anim = GOB_FindAnim(obj, obj->gob_oldGroup, obj->gob_oldIndex, "ERROR: oldGroup out of range for ob type #%ld\n",
                        "ERROR: oldIndex out of range for ob type #%ld\n");
    if (anim == NULL) {
        return NULL;
    }
    return anim[obj->gob_oldIndex] != NULL ? anim[obj->gob_oldIndex] : anim[0];
}

/* 0x41A480
   GXObFrame of the current group/index, 0 when the slot is empty (end of an animation) */
GXObFrame *GOB_GetFrameNoFallback(GXObject *obj)
{
    GXObFrame *PTR32 *anim;

    anim = GOB_FindCurrentAnim(obj);
    return anim != NULL ? anim[obj->gob_currentFrameIndex] : NULL;
}

/* 0x41A500
   Like GOB_GetFrame, but at the end of an animation it also sets gob_currentFrameIndex back to 0 */
GXObFrame *GOB_GetCurrentFrame(GXObject *obj)
{
    GXObFrame *PTR32 *anim;

    anim = GOB_FindCurrentAnim(obj);
    if (anim == NULL) {
        return NULL;
    }
    if (anim[obj->gob_currentFrameIndex] == NULL) {
        obj->gob_currentFrameIndex = 0;
    }
    return anim[obj->gob_currentFrameIndex];
}
