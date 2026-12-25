#include "gex.h"

/* Puts an object back where it came from: free objects or reserve */
static void GOB_AddToFreeList(GXObject *obj)
{
    LST_AddNode(obj - paGXObjects < MAX_OBJECTS ? &lstVacantGXObjects : &lstReservedGXObjects, &obj->gob_node);
}

/* A free object for the game code. When particles have taken all of them, the parts of bosses, bombs and so on still get
   one from the reserve: many of these functions cannot do without. The original crashes then */
static GXObject *GOB_TakeFreeObject(E_OBJTYPE type)
{
    GXObject *obj;

    if ((uint)type >= COUNT_OF(aObjectTypeTable)) {
        return NULL;
    }
    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj == NULL && type != OBT_PARTICLE && type != OBT_SCORE_POPUP && type != OBT_BUMPER_FLASH) {
        obj = (GXObject *)LST_PopNode(&lstReservedGXObjects);
    }
    return obj;
}

/* 0x4194C0
   Makes the list of free objects and the empty lists of active objects
   [OFFICIAL_ALPHA] name verified against alpha 0x1394c
   3DO alpha (gex_alpha) address: 0x1394C */
void GOB_InitObjects(void)
{
    int i;

    LST_Init(&lstVacantGXObjects);
    LST_Init(&lstReservedGXObjects);
    paGXObjects = RIMP_Malloc((MAX_OBJECTS + NUM_RESERVED_OBJECTS) * sizeof(GXObject));
    for (i = 0; i < MAX_OBJECTS + NUM_RESERVED_OBJECTS; i++) {
        GOB_AddToFreeList(&paGXObjects[i]);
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

/* Where the members with a number are. SFD_plut and SFD_platform are addresses, they have no entry */
static const size_t auFieldOffset[] = {
    [SFD_points] = offsetof(GXObject, gob_points),
    [SFD_flags] = offsetof(GXObject, gob_flags),
    [SFD_state] = offsetof(GXObject, gob_state),
    [SFD_newState] = offsetof(GXObject, gob_newState),
    [SFD_xpos] = offsetof(GXObject, gob_xpos),
    [SFD_ypos] = offsetof(GXObject, gob_ypos),
    [SFD_xVel] = offsetof(GXObject, gob_xVel),
    [SFD_maxxVel] = offsetof(GXObject, gob_maxxVel),
    [SFD_xAccl] = offsetof(GXObject, gob_xAccl),
    [SFD_yVel] = offsetof(GXObject, gob_yVel),
    [SFD_maxyVel] = offsetof(GXObject, gob_maxyVel),
    [SFD_yAccl] = offsetof(GXObject, gob_yAccl),
    [SFD_work0] = offsetof(GXObject, gob_work0),
    [SFD_work1] = offsetof(GXObject, gob_work1),
    [SFD_work2] = offsetof(GXObject, gob_work2),
    [SFD_work3] = offsetof(GXObject, gob_work3),
    [SFD_work4] = offsetof(GXObject, gob_work4),
    [SFD_work5] = offsetof(GXObject, gob_work5),
    [SFD_work6] = offsetof(GXObject, gob_work6),
    [SFD_work7] = offsetof(GXObject, gob_work7),
    [SFD_flashTime] = offsetof(GXObject, gob_flashTime),
    [SFD_pixc] = offsetof(GXObject, gob_pixc),
    [SFD_angle] = offsetof(GXObject, gob_angle),
    [SFD_xScale] = offsetof(GXObject, gob_xScale),
    [SFD_yScale] = offsetof(GXObject, gob_yScale),
    [SFD_removeDist] = offsetof(GXObject, gob_removeDist),
    [SFD_xold] = offsetof(GXObject, gob_xold),
    [SFD_yold] = offsetof(GXObject, gob_yold),
    [SFD_oldContourDist] = offsetof(GXObject, gob_oldContourDist),
    [SFD_flags2] = offsetof(GXObject, gob_flags2),
    [SFD_leftEdge] = offsetof(GXObject, gob_leftEdge),
    [SFD_rightEdge] = offsetof(GXObject, gob_rightEdge),
    [SFD_topEdge] = offsetof(GXObject, gob_topEdge),
    [SFD_bottomEdge] = offsetof(GXObject, gob_bottomEdge),
    [SFD_oldGroup] = offsetof(GXObject, gob_oldGroup),
    [SFD_oldIndex] = offsetof(GXObject, gob_oldIndex),
    [SFD_oldFlags] = offsetof(GXObject, gob_oldFlags),
    [SFD_sWork0] = offsetof(GXObject, gob_sWork0),
    [SFD_sWork1] = offsetof(GXObject, gob_sWork1),
    [SFD_sWork2] = offsetof(GXObject, gob_sWork2),
    [SFD_sWork3] = offsetof(GXObject, gob_sWork3),
    [SFD_platHitType] = offsetof(GXObject, gob_platHitType),
};

/* Member of an object by its number (E_SFIELD), for scripts and start values */
int GOB_GetField(GXObject *obj, uint field)
{
    int value;

    if (obj == NULL || field >= COUNT_OF(auFieldOffset) || auFieldOffset[field] == 0) {
        DEBUG_Printf("Unknown field %d read\n", field);
        return 0;
    }
    memcpy(&value, (byte *)obj + auFieldOffset[field], sizeof(value));
    return value;
}

void GOB_SetField(GXObject *obj, uint field, int value)
{
    if (obj != NULL && field == SFD_plut) {
        /* Scripts can only remove it */
        obj->gob_plut = NULL;
        return;
    }
    if (obj == NULL || field >= COUNT_OF(auFieldOffset) || auFieldOffset[field] == 0) {
        DEBUG_Printf("Unknown field %d written\n", field);
        return;
    }
    memcpy((byte *)obj + auFieldOffset[field], &value, sizeof(value));
    /* In the original these two are the address of the path and of the next step in it */
    if (field == SFD_work3) {
        obj->plt_path = NULL;
    }
    else if (field == SFD_work4) {
        obj->plt_pos = NULL;
    }
}

/* One start value of an object from the level file */
static void GOB_SetStartValue(GXObject *obj, StartValue *value)
{
    if ((value->svl_type & VALUE_IS_POINTER) == 0) {
        GOB_SetField(obj, GOB_FIELD_NUMBER(value->svl_type), value->svl_value);
    }
    else if (GOB_FIELD_NUMBER(value->svl_type) == SFD_work3) {
        obj->plt_path = value->svl_path;
    }
    else {
        obj->mb_text = value->svl_text;
    }
}

/* Graphics with a number in the table of the level (from 1), NULL = no such number */
GXLoadObject *GOB_GetTableGraphics(int number)
{
    GXObjecTableEntry *entry;

    entry = M1_GetObjectEntry(number);
    return entry != NULL ? entry->gte_loadData : NULL;
}

/* Start values that belong to these graphics */
static void GOB_SetTableValues(GXObject *obj, int number)
{
    GXObjecTableEntry *entry;
    StartValue *value;

    entry = M1_GetObjectEntry(number);
    if (entry == NULL) {
        return;
    }
    for (value = entry->gte_initData; value->svl_type != 0; value++) {
        GOB_SetStartValue(obj, value);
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

    obj = GOB_TakeFreeObject(type);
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

    obj = GOB_TakeFreeObject(type);
    if (obj != NULL) {
        GOB_SetupObject(obj, type, x, y, GOB_GetTableGraphics(id), GOB_GetTypeFlags(type));
        GOB_SetTableValues(obj, id);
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
    StartValue *wired;
    ObjectIntro *linked;
    int layer;
    int loadId;
    int list;

    if (OIN_TYPE(intro->oin_IndexByYNType) >= COUNT_OF(aObjectTypeTable)) {
        return;
    }
    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj == NULL) {
        return;
    }
    memset(obj, 0, sizeof(*obj));
    layer = OIN_LAYER(intro->oin_FlagsNLoadID) + 1;
    if (layer >= LAYER_FRONT) {
        DEBUG_Printf("Error: Object type %d has too high a priority %d\n", OIN_TYPE(intro->oin_IndexByYNType), layer);
        /* Give the object back. BUG: it was not counted yet, so nActiveObjects is wrong now */
        GOB_AddToFreeList(obj);
        nActiveObjects--;
        return;
    }
    LST_AddNode(&alstActiveObjs[layer], &obj->gob_node);
    obj->gob_type = OIN_TYPE(intro->oin_IndexByYNType);
    typeData = &aObjectTypeTable[obj->gob_type];
    loadId = OIN_LOAD_ID(intro->oin_FlagsNLoadID);
    if (loadId != 0) {
        obj->gob_objectLoadData = GOB_GetTableGraphics(loadId);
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
        GOB_SetTableValues(obj, loadId);
    }
    /* Start values of this object, or other map objects to create */
    for (wired = intro->oin_pWired; wired->svl_type != 0; wired++) {
        if ((wired->svl_type & WIRED_CREATE_OBJECT) == 0) {
            GOB_SetStartValue(obj, wired);
        }
        else {
            list = WIRED_LIST(wired->svl_value);
            linked = &apObjIntroLists[list]->oit_rgOinFirst[WIRED_ENTRY(wired->svl_value)];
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
            GOB_AddToFreeList(obj);
            nActiveObjects--;
        }
    }
    if (nActiveObjects != 0) {
        DEBUG_Printf("ERROR: *** FREEING ALL OBJECTS, LIST CORRUPT! ***\n");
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
                GOB_AddToFreeList(obj);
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
    if (hotTable == NULL || table >= hotTable->gxhtb_numTables) {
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
        DEBUG_Printf("landeddist = %d, old = %d\n", GEX_POS_PIXEL(dist), GEX_POS_PIXEL(obj->gob_oldContourDist));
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
        DEBUG_Printf("gluedist = %d\n", GEX_POS_PIXEL(dist));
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
   Sound at an object: how loud it is on the left and right side depends on its place on the screen */
void GOB_MakeSound(GXObject *obj, int snd, int volume, int priority)
{
    int xOnScreen;
    int yOnScreen;
    int dx;
    int left;
    int right;
    int slot;

    xOnScreen = obj->gob_xpos - iCameraX;
    yOnScreen = obj->gob_ypos - iCameraY;
    /* Silent when more than 64 px left, right or above or 96 px below the screen */
    if (xOnScreen <= GEX_POS(-64) || xOnScreen >= GEX_POS(SCREEN_WIDTH + 64) || yOnScreen <= GEX_POS(-64) ||
        yOnScreen >= GEX_POS(SCREEN_HEIGHT + 96)) {
        return;
    }
    dx = GEX_POS_PIXEL(xOnScreen - SCREEN_MIDDLE_X);
    if (dx <= -SCREEN_WIDTH / 2) {
        /* Off screen: only on this side */
        left = SOUND_SIDE_FULL + (dx + SCREEN_WIDTH / 2) * 4;
        right = 0;
    }
    else if (dx < 0) {
        /* BUG: just left of the middle the right side is almost silent and gets louder to the left edge */
        left = SOUND_SIDE_FULL;
        right = SOUND_SIDE_FULL - (dx + SCREEN_WIDTH / 2) * 2;
    }
    else if (dx < SCREEN_WIDTH / 2) {
        left = SOUND_SIDE_FULL - dx * 2;
        right = SOUND_SIDE_FULL;
    }
    else {
        left = 0;
        right = SOUND_SIDE_FULL - (dx - SCREEN_WIDTH / 2) * 4;
    }
    left = min(max(left, 0), SOUND_SIDE_FULL);
    right = min(max(right, 0), SOUND_SIDE_FULL);
    /* Each object can have one sound with a loop */
    slot = (int)(obj - paGXObjects) + 2;
    if (slot < 2) {
        slot = 1;
    }
    SND_PlaySound(snd, left, right, volume, priority, slot);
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
    SND_PlaySound(snd, SOUND_SIDE_FULL, SOUND_SIDE_FULL, volume >> 1, 64, 1000);
}

/* A frame of an animation. NULL: no such frame */
GXObFrame *GOB_GetAnimFrame(GXLoadObject *loadData, int group, int index)
{
    if (loadData == NULL || group < 0 || group >= loadData->gxlob_nAnims || index < 0 ||
        index >= loadData->gxlob_anims[group].gan_nFrames) {
        return NULL;
    }
    return loadData->gxlob_anims[group].gan_frames[index];
}

/* A script of graphics. NULL: no such script */
byte *GOB_GetScript(GXLoadObject *loadData, int number)
{
    return loadData != NULL && number < loadData->gxlob_nScripts ? loadData->gxlob_scripts[number] : NULL;
}

/* Is there an animation with this number, and is the number of the frame possible? The number behind the last frame is */
static bool GOB_CheckFrame(GXObject *obj, int group, int index, char *groupError, char *indexError)
{
    GXLoadObject *loadData;

    loadData = obj->gob_objectLoadData;
    if (loadData == NULL || index < 0 || group < 0) {
        return false;
    }
    /* The graphics have these numbers only if gxlob_version is set */
    if (loadData->gxlob_version != 0) {
        if (group >= loadData->gxlob_numAnims) {
            DEBUG_Printf(groupError, obj->gob_type);
            return false;
        }
        if (index > loadData->gxlob_numFrames[group]) {
            DEBUG_Printf(indexError, obj->gob_type);
            return false;
        }
    }
    return true;
}

static bool GOB_CheckCurrentFrame(GXObject *obj)
{
    return GOB_CheckFrame(obj, obj->gob_currentFrameGroup, obj->gob_currentFrameIndex,
                          "ERROR: currentFrameGroup out of range for ob type #%d\n",
                          "ERROR: currentFrameIndex out of range for ob type #%d\n");
}

/* 0x41A380
   GXObFrame of the current group/index, falling back to frame 0 of the group; range errors printed */
GXObFrame *GOB_GetFrame(GXObject *obj)
{
    GXObFrame *frame;

    if (!GOB_CheckCurrentFrame(obj)) {
        return NULL;
    }
    frame = GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_currentFrameGroup, obj->gob_currentFrameIndex);
    return frame != NULL ? frame : GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_currentFrameGroup, 0);
}

/* 0x41A400
   Like GOB_GetFrame for gob_oldGroup/gob_oldIndex */
GXObFrame *GOB_GetOldFrame(GXObject *obj)
{
    GXObFrame *frame;

    if (!GOB_CheckFrame(obj, obj->gob_oldGroup, obj->gob_oldIndex, "ERROR: oldGroup out of range for ob type #%d\n",
                        "ERROR: oldIndex out of range for ob type #%d\n")) {
        return NULL;
    }
    frame = GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_oldGroup, obj->gob_oldIndex);
    return frame != NULL ? frame : GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_oldGroup, 0);
}

/* 0x41A480
   GXObFrame of the current group/index, 0 when the slot is empty (end of an animation) */
GXObFrame *GOB_GetFrameNoFallback(GXObject *obj)
{
    if (!GOB_CheckCurrentFrame(obj)) {
        return NULL;
    }
    return GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_currentFrameGroup, obj->gob_currentFrameIndex);
}

/* 0x41A500
   Like GOB_GetFrame, but at the end of an animation it also sets gob_currentFrameIndex back to 0 */
GXObFrame *GOB_GetCurrentFrame(GXObject *obj)
{
    GXObFrame *frame;

    if (!GOB_CheckCurrentFrame(obj)) {
        return NULL;
    }
    frame = GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_currentFrameGroup, obj->gob_currentFrameIndex);
    if (frame == NULL) {
        obj->gob_currentFrameIndex = 0;
        frame = GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_currentFrameGroup, 0);
    }
    return frame;
}
