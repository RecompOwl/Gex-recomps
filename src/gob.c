#include "gex.h"

/* 0x4194C0
   Makes the list of 100 free objects and the 10 empty lists of active objects
   [OFFICIAL_ALPHA] name verified against alpha 0x1394c
   3DO alpha (gex_alpha) address: 0x1394C */
void GOB_InitObjects(void)
{
    GXObject *obj;
    int objCount;
    int i;

    LST_Init(&lstVacantGXObjects);
    paGXObjects = RIMP_Malloc(51600);
    obj = paGXObjects;
    for (objCount = 0; objCount < 100; objCount++) {
        LST_AddNode(&lstVacantGXObjects, &obj[objCount].gob_node);
    }
    for (i = 0; i < 10; i++) {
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

/* 0x4195D0
   Creates an object of a type at (x, y): takes a free one, clears it and fills it from aObjectTypeTable. NULL
   when none is free
   [OFFICIAL_ALPHA] name verified against alpha 0x13a8c
   3DO alpha (gex_alpha) address: 0x13A8C */
GXObject *GOB_AddObject(E_OBJTYPE type, int x, int y, GXLoadObject *objLoadData)
{
    GXObject *obj;
    E_OB layer;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj != NULL) {
        /* Layers in the table are 0-based, lists 1-based */
        layer = (aObjectTypeTable[type].gdat_flags & OB_LAYER_MASK) + 1;
        /* Clear the whole object */
        memset(obj, 0, sizeof(*obj));
        LST_AddNode(alstActiveObjs + layer, (NodeType *)obj);
        obj->gob_objectLoadData = objLoadData;
        obj->gob_xpos = x;
        obj->gob_ypos = y;
        obj->gob_xold = x;
        obj->gob_yold = y;
        obj->gob_oldContourDist = 0x7fffffff;
        obj->gob_flags = (aObjectTypeTable[type].gdat_flags & ~OB_LAYER_MASK) | layer;
        obj->gob_type = type;
        obj->gob_xScale = FIXED(1);
        obj->gob_yScale = FIXED(1);
        obj->gob_removeDist = GEX_POS(192);
        obj->gob_initFunc = aObjectTypeTable[type].gdat_initFunc;
        obj->gob_clidFunc = aObjectTypeTable[type].gdat_clidFunc;
        obj->gob_doitFunc = aObjectTypeTable[type].gdat_doitFunc;
        obj->gob_drawFunc = aObjectTypeTable[type].gdat_drawFunc;
        CLD_AddObjectCollision(obj, (aObjectTypeTable[type].gdat_flags & OB_CLDPRIO_MASK) >> 4,
                               (aObjectTypeTable[type].gdat_flags & OB_CLDTYPE_MASK) >> 8, CLD_CheckCollisionNormal);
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
    GXObjectInitData *loadObjIt;
    E_OB playbackFlags;
    uint *pValue;
    uint *pOffset;
    GXLoadObject *loadData;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj != NULL) {
        loadData = paObjectLoadDataTable[id - 1].gte_loadData;
        playbackFlags = (aObjectTypeTable[type].gdat_flags & OB_LAYER_MASK) + 1;
        memset(obj, 0, sizeof(*obj));
        LST_AddNode(alstActiveObjs + playbackFlags, (NodeType *)obj);
        obj->gob_objectLoadData = loadData;
        obj->gob_xpos = x;
        obj->gob_ypos = y;
        obj->gob_xold = x;
        obj->gob_yold = y;
        obj->gob_oldContourDist = 0x7fffffff;
        obj->gob_flags = (aObjectTypeTable[type].gdat_flags & ~OB_LAYER_MASK) | playbackFlags;
        obj->gob_type = type;
        obj->gob_xScale = FIXED(1);
        obj->gob_yScale = FIXED(1);
        obj->gob_removeDist = GEX_POS(192);
        obj->gob_initFunc = aObjectTypeTable[type].gdat_initFunc;
        obj->gob_clidFunc = aObjectTypeTable[type].gdat_clidFunc;
        obj->gob_doitFunc = aObjectTypeTable[type].gdat_doitFunc;
        obj->gob_drawFunc = aObjectTypeTable[type].gdat_drawFunc;
        CLD_AddObjectCollision(obj, (aObjectTypeTable[type].gdat_flags & OB_CLDPRIO_MASK) >> 4,
                               (aObjectTypeTable[type].gdat_flags & OB_CLDTYPE_MASK) >> 8, CLD_CheckCollisionNormal);
        loadObjIt = paObjectLoadDataTable[id - 1].gte_initData;
        /* Start values of the object from the level file */
        while (loadObjIt->goid_gobPropertyOffset != 0) {
            pValue = &loadObjIt->goid_gobPropertyValue;
            pOffset = &loadObjIt->goid_gobPropertyOffset;
            loadObjIt++;
            obj->gob_field[*pOffset & 0xffff] = *pValue;
        }
        GOB_ExecInitFunc(obj, 0);
        nActiveObjects++;
    }
    return obj;
}

/* 0x419840
   GOB_RemoveObject for an object of the map: its map entry may spawn it again (not with OB_NO_RESPAWN) */
void GOB_RemoveMapObject(GXObject *obj)
{
    uint *pIndexWord;

    if (obj->gob_poin != NULL && (obj->gob_flags & OB_NO_RESPAWN) == 0) {
        pIndexWord = &obj->gob_poin->oin_IndexByYNType;
        *pIndexWord &= 0xffff7fff;
    }
    GOB_RemoveObject(obj);
}

/* 0x419870
   Creates an object from its map entry, and the objects wired to it */
void GOB_AddMapObject(ObjectIntro *intro, ObjectIntroTracker *tracker)
{
    GXObject *obj;
    GXObjectData *typeData;
    GXObjectInitData *initData;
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
    layer = ((intro->oin_FlagsNLoadID >> 24) & 0xf) + 1;
    /* Only 8 layers: give the object back */
    if (layer > 8) {
        DEBUG_PrintToDebugger("Error: Object type %ld has too high a priority %ld\n", intro->oin_IndexByYNType & 0x3fff,
                              layer);
        LST_AddNode(&lstVacantGXObjects, (NodeType *)obj);
        nActiveObjects--;
        return;
    }
    LST_AddNode(&alstActiveObjs[layer], (NodeType *)obj);
    obj->gob_type = intro->oin_IndexByYNType & 0x3fff;
    typeData = &aObjectTypeTable[obj->gob_type];
    loadId = intro->oin_FlagsNLoadID & 0xffff;
    if (loadId != 0) {
        obj->gob_objectLoadData = paObjectLoadDataTable[loadId - 1].gte_loadData;
    }
    /* Start position: x in the high, y in the low 16 bits */
    obj->gob_xpos = GEX_POS_WHOLE(intro->oin_InitPos);
    obj->gob_ypos = GEX_POS(intro->oin_InitPos);
    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldContourDist = 0x7fffffff;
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
    /* Mark the map entry as in use */
    intro->oin_IndexByYNType |= 0x8000;
    CLD_AddObjectCollision(obj, (typeData->gdat_flags & OB_CLDPRIO_MASK) >> 4,
                           (typeData->gdat_flags & OB_CLDTYPE_MASK) >> 8, CLD_CheckCollisionNormal);
    if (loadId != 0) {
        /* Start values shared by all objects with these graphics */
        for (initData = paObjectLoadDataTable[loadId - 1].gte_initData; initData->goid_gobPropertyOffset != 0;
             initData++) {
            obj->gob_field[initData->goid_gobPropertyOffset & 0xffff] = initData->goid_gobPropertyValue;
        }
    }
    /* Start values of this object; flag 0x10000000 = create another map object */
    for (wired = intro->oin_pWired; wired->type != 0; wired++) {
        if ((wired->type & 0x10000000) == 0) {
            obj->gob_field[wired->type & 0xffff] = wired->data;
        }
        else {
            list = (uint)wired->data >> 16;
            linked = &apObjIntroLists[list]->oit_rgOinFirst[wired->data & 0xffff];
            if ((linked->oin_IndexByYNType & 0x8000) == 0) {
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

    for (i = 0; i < 10; i++) {
        while ((obj = (GXObject *)LST_PopNode(&alstActiveObjs[i])) != NULL) {
            if ((obj->gob_flags & OB_REMOVED) == 0) {
                GOB_RemoveMapObject(obj);
            }
            LST_AddNode(&lstVacantGXObjects, (NodeType *)obj);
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
   CLD_FreeAllRemovedCollisionObjects, then returns every OB_REMOVED object of the 10 display lists to
   lstVacantGXObjects */
void GOB_FreeAllRemovedObjects(void)
{
    NodeType *next;
    GXObject *nextObj;
    GXObject *obj;
    int i;

    CLD_FreeAllRemovedCollisionObjects();
    for (i = 0; i < 10; i++) {
        obj = (GXObject *)alstActiveObjs[i].lst_head;
        for (next = ((GXObject *)alstActiveObjs[i].lst_head)->gob_node.nd_next; next != NULL;
             next = nextObj->gob_node.nd_next) {
            nextObj = (GXObject *)obj->gob_node.nd_next;
            if ((obj->gob_flags & OB_REMOVED) != 0) {
                LST_DetachNode(&obj->gob_node);
                LST_AddNode(&lstVacantGXObjects, &obj->gob_node);
                nActiveObjects--;
            }
            obj = nextObj;
        }
    }
}

/* 0x419B80
   Moves the object to another draw layer (0-9, higher = more in front) */
void GOB_SetObjectDisplayPriority(GXObject *node, int layerOff)
{
    LST_DetachNode(&node->gob_node);
    LST_AddNode(alstActiveObjs + layerOff, &node->gob_node);
    node->gob_flags = (node->gob_flags & ~OB_LAYER_MASK) | layerOff;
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
    if (x < 0 || pLevData->lvl_map->rmp_width <= x || y < 0 || pLevData->lvl_map->rmp_height <= y) {
        return *lev->lvl_blocks;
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
    /* Lands from 16 px below the surface to 1.5 px above, if it was not under it */
    if (dist <= GEX_POS(1.5) && iMinLandingDist <= dist &&
        (obj->gob_oldContourDist > -0x20001 || obj->gob_oldContourDist < GEX_POS(-32256))) {
        obj->gob_oldContourDist = 0;
        obj->gob_ypos += dist;
        return 1;
    }
    /* No ground, but maybe on a platform */
    obj->gob_oldContourDist = dist;
    if (obj->gob_platform == NULL || obj->gob_platHitType != 0) {
        return 0;
    }
    return 1;
}

/* 0x41A160
   Keeps a walking object on the ground ('gluedist' debug print): snaps it to a contour within 16 px; 1 = on
   ground */
int GOB_GlueToContour(M1Level *lev, GXObject *obj)
{
    int dist;
    bool onPlatform;

    onPlatform = obj->gob_platform != NULL && obj->gob_platHitType == 0;
    /* Nearest surface, up to 16 px away */
    dist = GOB_GetNearestContourDist(lev, obj);
    if (iDebugLevel > 2 && obj == (GXObject *)pPlayer) {
        DEBUG_Printf("gluedist = %ld\n", GEX_POS_PIXEL(dist));
    }
    if (abs(dist) < GEX_POS(16) && (!onPlatform || (obj->gob_oldContourDist > 0 && dist <= 0))) {
        obj->gob_oldContourDist = 0;
        obj->gob_platform = NULL;
        obj->gob_platHitType = -1;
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
    int yOnScreen;
    int pan;
    int xOnScreen;
    int dx;

    xOnScreen = obj->gob_xpos - iCameraX;
    yOnScreen = obj->gob_ypos - iCameraY;
    /* Silent when more than 96 px left, right or below or 64 px above the screen */
    if (xOnScreen > GEX_POS(-96) && xOnScreen < GEX_POS(416) && yOnScreen > GEX_POS(-64) && yOnScreen < GEX_POS(336)) {
        dx = GEX_POS_PIXEL(xOnScreen - GEX_POS(160));
        /* Off screen: 1 quieter for each pixel */
        if (dx < -159) {
            volume += dx + 160;
            /* Unlike on the right, a volume below 0 is not set to 0 here */
            if (volume > 1280) {
                volume = 128;
            }
        }
        else if (dx >= 160) {
            volume += 160 - dx;
            if (volume < 0) {
                volume = 0;
            }
        }
        /* In the middle unless less than 32 px from the edge or off screen */
        pan = 0;
        if (dx < -127) {
            pan = dx + 128;
        }
        else if (dx >= 128) {
            pan = dx - 128;
        }
        if (volume != 0) {
            SND_PlaySound(snd, pan, 0, volume, unused4, 0);
        }
    }
}

/* 0x41A320
   GOB_MakeSound at volume/2 (SCRIPT_PlaySoundWithVolume) */
void GOB_MakeSoundHalfVolume(GXObject *obj, int snd, int volume)
{
    GOB_MakeSound(obj, snd, volume >> 1, 64);
}

/* 0x41A340
   GOB_MakeSound at volume 0x60 */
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

/* 0x41A380
   GXObFrame of the current group/index, falling back to frame 0 of the group; range errors printed */
GXObFrame *GOB_GetFrame(GXObject *obj)
{
    GXObFrame *frame;
    int group;
    int index;
    GXLoadObject *loadData;

    frame = NULL;
    loadData = obj->gob_objectLoadData;
    if (loadData != NULL && (index = obj->gob_currentFrameIndex) >= 0 && (group = obj->gob_currentFrameGroup) >= 0) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: currentFrameGroup out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: currentFrameIndex out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
        }
        frame = loadData->gxlob_anims[group][index];
        if (frame == NULL) {
            frame = *loadData->gxlob_anims[group];
        }
    }
    return frame;
}

/* 0x41A400
   Like GOB_GetFrame for gob_oldGroup/gob_oldIndex */
GXObFrame *GOB_GetOldFrame(GXObject *obj)
{
    GXObFrame *frame;
    int group;
    int index;
    GXLoadObject *loadData;

    frame = NULL;
    loadData = obj->gob_objectLoadData;
    if (loadData != NULL && (index = obj->gob_oldIndex) >= 0 && (group = obj->gob_oldGroup) >= 0) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: oldGroup out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: oldIndex out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
        }
        frame = loadData->gxlob_anims[group][index];
        if (frame == NULL) {
            frame = *loadData->gxlob_anims[group];
        }
    }
    return frame;
}

/* 0x41A480
   GXObFrame of the current group/index, 0 when the slot is empty (end of an animation) */
GXObFrame *GOB_GetFrameNoFallback(GXObject *obj)
{
    GXObFrame *frame;
    int group;
    int index;
    GXLoadObject *loadData;

    frame = NULL;
    loadData = obj->gob_objectLoadData;
    if (loadData != NULL && (index = obj->gob_currentFrameIndex) >= 0 && (group = obj->gob_currentFrameGroup) >= 0) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: currentFrameGroup out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: currentFrameIndex out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
        }
        frame = loadData->gxlob_anims[group][index];
    }
    return frame;
}

/* 0x41A500
   Like GOB_GetFrame, but at the end of an animation it also sets gob_currentFrameIndex back to 0 */
GXObFrame *GOB_GetCurrentFrame(GXObject *obj)
{
    GXObFrame *frame;
    int group;
    int index;
    GXLoadObject *loadData;

    frame = NULL;
    loadData = obj->gob_objectLoadData;
    if (loadData != NULL && (index = obj->gob_currentFrameIndex) >= 0 && (group = obj->gob_currentFrameGroup) >= 0) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: currentFrameGroup out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: currentFrameIndex out of range for ob type #%ld\n", obj->gob_type);
                return NULL;
            }
        }
        frame = loadData->gxlob_anims[group][index];
        if (frame == NULL) {
            obj->gob_currentFrameIndex = 0;
            frame = *loadData->gxlob_anims[group];
        }
    }
    return frame;
}
