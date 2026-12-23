#include "gex.h"

/* 0x4194C0
   Makes the list of 100 free objects and the 10 empty lists of active objects
   [OFFICIAL_ALPHA] name verified against alpha 0x1394c
   3DO alpha (gex_alpha) address: 0x1394C */
void GOB_InitObjects(void)
{
    GXObject *obj;
    ListType *list;
    int objCount;

    LST_Init(&lstVacantGXObjects);
    objCount = 100;
    paGXObjects = RIMP_Malloc(0xc990);
    obj = paGXObjects;
    do {
        LST_AddNode(&lstVacantGXObjects,&obj->gob_node);
        objCount--;
        obj++;
    } while (objCount != 0);
    list = alstActiveObjs;
    do {
        LST_Init(list);
        list++;
    } while (list < alstActiveObjs + 10);
}

/* 0x419520
   Takes an object and its children and siblings out of the game: clears the pointers Gex holds to it; the
   memory is freed later (GOB_FreeAllRemovedObjects) */
void GOB_RemoveObject(GXObject *obj)
{
    do {
        if ((obj->gob_flags & OB_INIT_ON_REMOVE) != 0) {
            GOB_ExecInitFunc(obj,1);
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
    int n;
    E_OB layer;
    GXObject *dword;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj != NULL) {
        /* Layers in the table are 0-based, lists 1-based */
        layer = (aObjectTypeTable[type].gdat_flags & OB_LAYER_MASK) + 1;
        dword = obj;
        /* Clear the whole object */
        for (n = 0x81; n != 0; n--) {
            (dword->gob_node).nd_next = NULL;
            dword = (GXObject *)&(dword->gob_node).nd_prev;
        }
        LST_AddNode(alstActiveObjs + layer,(NodeType *)obj);
        obj->gob_objectLoadData = objLoadData;
        obj->gob_xpos = x;
        obj->gob_ypos = y;
        obj->gob_xold = x;
        obj->gob_yold = y;
        obj->gob_oldContourDist = 0x7fffffff;
        obj->gob_flags = aObjectTypeTable[type].gdat_flags & ~OB_LAYER_MASK | layer;
        obj->gob_type = type;
        obj->gob_xScale = 0x10000;
        obj->gob_yScale = 0x10000;
        obj->gob_removeDist = 0xc00000;
        obj->gob_initFunc = aObjectTypeTable[type].gdat_initFunc;
        obj->gob_clidFunc = aObjectTypeTable[type].gdat_clidFunc;
        obj->gob_doitFunc = aObjectTypeTable[type].gdat_doitFunc;
        obj->gob_drawFunc = aObjectTypeTable[type].gdat_drawFunc;
        CLD_AddObjectCollision (obj,(aObjectTypeTable[type].gdat_flags & OB_CLDPRIO_MASK) >> 4, (aObjectTypeTable[type].gdat_flags & OB_CLDTYPE_MASK) >> 8,CLD_CheckCollisionNormal);
        GOB_ExecInitFunc(obj,0);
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
    int n;
    E_OB playbackFlags;
    uint *pClear;
    uint *pValue;
    uint *pOffset;
    uint offset;
    GXLoadObject *loadData;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj != NULL) {
        loadData = paObjectLoadDataTable[id - 1].gte_loadData;
        playbackFlags = (aObjectTypeTable[type].gdat_flags & OB_LAYER_MASK) + 1;
        pClear = (uint *)obj;
        for (n = 0x81; n != 0; n--) {
            *pClear = 0;
            pClear++;
        }
        LST_AddNode(alstActiveObjs + playbackFlags,(NodeType *)obj);
        obj->gob_objectLoadData = loadData;
        obj->gob_xpos = x;
        obj->gob_ypos = y;
        obj->gob_xold = x;
        obj->gob_yold = y;
        obj->gob_oldContourDist = 0x7fffffff;
        obj->gob_flags = aObjectTypeTable[type].gdat_flags & ~OB_LAYER_MASK | playbackFlags;
        obj->gob_type = type;
        obj->gob_xScale = 0x10000;
        obj->gob_yScale = 0x10000;
        obj->gob_removeDist = 0xc00000;
        obj->gob_initFunc = aObjectTypeTable[type].gdat_initFunc;
        obj->gob_clidFunc = aObjectTypeTable[type].gdat_clidFunc;
        obj->gob_doitFunc = aObjectTypeTable[type].gdat_doitFunc;
        obj->gob_drawFunc = aObjectTypeTable[type].gdat_drawFunc;
        CLD_AddObjectCollision (obj,(aObjectTypeTable[type].gdat_flags & OB_CLDPRIO_MASK) >> 4, (aObjectTypeTable[type].gdat_flags & OB_CLDTYPE_MASK) >> 8,CLD_CheckCollisionNormal);
        loadObjIt = paObjectLoadDataTable[id - 1].gte_initData;
        /* Start values of the object from the level file */
        offset = loadObjIt->goid_gobPropertyOffset;
        while (offset != 0) {
            pValue = &loadObjIt->goid_gobPropertyValue;
            pOffset = &loadObjIt->goid_gobPropertyOffset;
            loadObjIt++;
            obj->gob_field[*pOffset & 0xffff] = *pValue;
            offset = loadObjIt->goid_gobPropertyOffset;
        }
        GOB_ExecInitFunc(obj,0);
        nActiveObjects++;
    }
    return obj;
}

/* 0x419840
   GOB_RemoveObject for an object of the map: its map entry may spawn it again (not with OB_NO_RESPAWN) */
void GOB_RemoveMapObject(GXObject *obj)
{
    uint *pIndexWord;

    if ((obj->gob_poin != NULL) && ((obj->gob_flags & OB_NO_RESPAWN) == 0)) {
        pIndexWord = &obj->gob_poin->oin_IndexByYNType;
        *pIndexWord = *pIndexWord & 0xffff7fff;
    }
    GOB_RemoveObject(obj);
}

/* 0x419870
   Creates an object from its map entry, and the objects wired to it */
void GOB_AddMapObject(ObjectIntro *intro, ObjectIntroTracker *tracker)
{
    GXObject *obj;
    E_OBJTYPE value;
    int nDwordsLeft;
    GXObjectInitData *initData;
    ObjectIntro *linked;
    E_OB layer;
    uint loadId;
    GXObject *pClear;
    ObjectIntro_Wired *wired;
    ObjectIntro_Wired *pNext;
    uint *pOffset;
    uint *pValue;
    uint property;

    obj = (GXObject *)LST_PopNode(&lstVacantGXObjects);
    if (obj != NULL) {
        pClear = obj;
        /* Clear the object */
        for (nDwordsLeft = 0x81; nDwordsLeft != 0; nDwordsLeft--) {
            (pClear->gob_node).nd_next = NULL;
            pClear = (GXObject *)&(pClear->gob_node).nd_prev;
        }
        layer = ((intro->oin_FlagsNLoadID & 0xf000000) >> 0x18) + 1;
        /* Only 8 layers: give the object back */
        if (8 < layer) {
            DEBUG_PrintToDebugger ("Error: Object type %ld has too high a priority %ld\n",intro->oin_IndexByYNType & 0x3fff,layer );
            LST_AddNode(&lstVacantGXObjects,(NodeType *)obj);
            nActiveObjects--;
            return;
        }
        LST_AddNode(alstActiveObjs + layer,(NodeType *)obj);
        value = intro->oin_IndexByYNType & 0x3fff;
        obj->gob_type = value;
        loadId = intro->oin_FlagsNLoadID & 0xffff;
        if (loadId != 0) {
            obj->gob_objectLoadData = paObjectLoadDataTable[loadId - 1].gte_loadData;
        }
        /* Start position: x in the high, y in the low 16 bits */
        obj->gob_xpos = intro->oin_InitPos & 0xffff0000;
        obj->gob_ypos = intro->oin_InitPos << 0x10;
        obj->gob_xold = obj->gob_xpos;
        obj->gob_yold = obj->gob_ypos;
        obj->gob_oldContourDist = 0x7fffffff;
        layer = aObjectTypeTable[value].gdat_flags & ~OB_LAYER_MASK | layer;
        obj->gob_flags = layer;
        obj->gob_flags = intro->oin_FlagsNLoadID & (OB_FLIPX|OB_FLIPY) | layer;
        obj->gob_xScale = 0x10000;
        obj->gob_yScale = 0x10000;
        obj->gob_removeDist = tracker->oit_dpixRemove;
        obj->gob_initFunc = aObjectTypeTable[value].gdat_initFunc;
        obj->gob_clidFunc = aObjectTypeTable[value].gdat_clidFunc;
        obj->gob_doitFunc = aObjectTypeTable[value].gdat_doitFunc;
        obj->gob_drawFunc = aObjectTypeTable[value].gdat_drawFunc;
        obj->gob_poin = intro;
        obj->gob_poit = tracker;
        /* Mark the map entry as in use */
        intro->oin_IndexByYNType |= 0x8000;
        CLD_AddObjectCollision (obj,(aObjectTypeTable[value].gdat_flags & OB_CLDPRIO_MASK) >> 4, (aObjectTypeTable[value].gdat_flags & OB_CLDTYPE_MASK) >> 8,CLD_CheckCollisionNormal) ;
        if (loadId != 0) {
            /* Start values shared by all objects with these graphics */
            initData = paObjectLoadDataTable[loadId - 1].gte_initData;
            property = initData->goid_gobPropertyOffset;
            while (property != 0) {
                pValue = &initData->goid_gobPropertyValue;
                pOffset = &initData->goid_gobPropertyOffset;
                initData++;
                obj->gob_field[*pOffset & 0xffff] = *pValue;
                property = initData->goid_gobPropertyOffset;
            }
        }
        /* Start values of this object; flag 0x10000000 = create another map object */
        wired = intro->oin_pWired;
        loadId = wired->type;
        while (loadId != 0) {
            loadId = wired->data;
            if ((wired->type & 0x10000000) == 0) {
                obj->gob_field[wired->type & 0xffff] = loadId;
            }
            else {
                linked = apObjIntroLists[loadId >> 0x10]->oit_rgOinFirst + (loadId & 0xffff);
                if ((linked->oin_IndexByYNType & 0x8000) == 0) {
                    GOB_AddMapObject(linked,apObjIntroLists[loadId >> 0x10]);
                }
            }
            pNext = wired + 1;
            wired++;
            loadId = pNext->type;
        }
        GOB_ExecInitFunc(obj,0);
        nActiveObjects++;
    }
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
    ListType *list;

    for (list = alstActiveObjs; list < alstActiveObjs + 10; list++) {
        while (obj = (GXObject *)LST_PopNode(list), obj != NULL) {
            if ((obj->gob_flags & OB_REMOVED) == 0) {
                GOB_RemoveMapObject(obj);
            }
            LST_AddNode(&lstVacantGXObjects,(NodeType *)obj);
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
    NodeType *x;
    ListType *list;
    NodeType *next;
    GXObject *nextObj;
    GXObject *obj;

    list = alstActiveObjs;
    CLD_FreeAllRemovedCollisionObjects();
    do {
        next = (((GXObject *)list->lst_head)->gob_node).nd_next;
        obj = (GXObject *)list->lst_head;
        while (next != NULL) {
            nextObj = (GXObject *)(obj->gob_node).nd_next;
            if ((obj->gob_flags & OB_REMOVED) != 0) {
                LST_DetachNode(&obj->gob_node);
                LST_AddNode(&lstVacantGXObjects,&obj->gob_node);
                nActiveObjects--;
            }
            obj = nextObj;
            next = (nextObj->gob_node).nd_next;
        }
        list++;
    } while (list < alstActiveObjs + 10);
}

/* 0x419B80
   Moves the object to another draw layer (0-9, higher = more in front) */
void GOB_SetObjectDisplayPriority(GXObject *node, int layerOff)
{
    LST_DetachNode(&node->gob_node);
    LST_AddNode(alstActiveObjs + layerOff,&node->gob_node);
    node->gob_flags = node->gob_flags & ~OB_LAYER_MASK | layerOff;
}

/* 0x419BC0
   Draws obj directly before (behind) other */
void GOB_PutObjectBehindObject(GXObject *obj, GXObject *other)
{
    LST_DetachNode(&obj->gob_node);
    LST_InsertNodeBefore(&other->gob_node,&obj->gob_node);
}

/* 0x419BE0
   Draws obj directly after (in front of) other */
void GOB_PutObjectInfrontOfObject(GXObject *obj, GXObject *other)
{
    LST_DetachNode(&obj->gob_node);
    LST_InsertNodeAfter(&other->gob_node,&obj->gob_node);
}

/* 0x419C00
   Hot spot of the current frame, relative to the object, with flip, scale and angle applied. 0 = the frame has
   none
   [OFFICIAL_ALPHA] SCRIPT_MoveToHotSpot/MoveToParentHotSpot/SnapToContour call it in both builds
   3DO alpha (gex_alpha) address: 0x145D4 */
int GOB_GetHotSpot(GXObject *obj, int table, int index, int *outX, int *outY)
{
    GXObFrame *frame;
    uint angleHi;
    int quarter2;
    int quarter1;
    int *sinTable;
    int quarter4;
    int quarter3;
    int x;
    uint sign2;
    uint sign1;
    uint sign4;
    uint *sinEntry;
    uint sign3;
    int negCos;
    int sinAddr;
    uint angle8;
    int y;
    uint angle90;
    uint cos;
    uint angle;
    uint sin;
    uint negSin;
    GXHotTable *hotTable;
    int *spots;

    frame = GOB_GetFrame(obj);
    if (frame == NULL) {
        return 0;
    }
    hotTable = frame->gxfrm_hotspots;
    if ((((hotTable == NULL) || (hotTable->gxhtb_numTables < table)) || (spots = hotTable->gxhtb_tables[table], spots == NULL)) || (*spots <= index)) {
        return 0;
    }
    x = spots[index * 2 + 1];
    y = spots[index * 2 + 2];
    if ((obj->gob_flags & OB_FLIPX) != 0) {
        /* Mirror and scale */
        x = -x;
    }
    if ((obj->gob_flags & OB_FLIPY) != 0) {
        y = -y;
    }
    if (obj->gob_xScale != 0x10000) {
        x = (x >> 0x10) * obj->gob_xScale;
    }
    if (obj->gob_yScale != 0x10000) {
        y = (y >> 0x10) * obj->gob_yScale;
    }
    angle = obj->gob_angle;
    if (angle == 0) {
        *outX = x;
        *outY = y;
        return 1;
    }
    /* Inline sine and cosine tables, angle in 256 steps */
    angleHi = angle & 0xffff0000;
    angle8 = (int)angle >> 0x10;
    if ((int)angleHi < 0) {
        if ((int)angleHi < -0x1000000) {
            sign1 = (int)-angle8 >> 0x1f;
            quarter1 = ((-angle8 ^ sign1) - sign1 & 0xff ^ sign1) - sign1;
            if (quarter1 < 0x81) {
                if (quarter1 < 0x41) {
                    negSin = aiSinQuarter[quarter1];
                }
                else {
                    negSin = aiSinQuarter[128 - quarter1];
                }
            }
            else if (quarter1 + -0x80 < 0x41) {
                negSin = -aiSinQuarter[quarter1 - 128];
            }
            else {
                negSin = -aiSinQuarter[256 - quarter1];
            }
        }
        else if ((int)angleHi < -0x800000) {
            if ((int)(-0x80 - angle8) < 0x41) {
                negSin = -aiSinQuarter[-128 - angle8];
            }
            else {
                negSin = -aiSinQuarter[angle8 + 256];
            }
        }
        else {
            if (-0x400001 < (int)angleHi) {
                sinTable = aiSinQuarter;
                goto LAB_00419e29;
            }
            negSin = aiSinQuarter[angle8 + 128];
        }
LAB_00419e34:
        sin = -negSin;
    }
    else if ((int)angleHi < 0x1000001) {
        if (0x800000 < (int)angleHi) {
            if ((int)(angle8 - 0x80) < 0x41) {
                negSin = aiSinQuarter[angle8 - 128];
            }
            else {
                sinTable = (aiSinQuarter + 256);
LAB_00419e29:
                negSin = sinTable[-angle8];
            }
            goto LAB_00419e34;
        }
        if ((int)angleHi < 0x400001) {
            sin = aiSinQuarter[angle8];
        }
        else {
            sin = aiSinQuarter[128 - angle8];
        }
    }
    else {
        sign2 = (int)angle >> 0x1f;
        quarter2 = ((angle8 ^ sign2) - sign2 & 0xff ^ sign2) - sign2;
        if (0x80 < quarter2) {
            if (quarter2 + -0x80 < 0x41) {
                negSin = aiSinQuarter[quarter2 - 128];
            }
            else {
                negSin = aiSinQuarter[256 - quarter2];
            }
            goto LAB_00419e34;
        }
        if (quarter2 < 0x41) {
            sin = aiSinQuarter[quarter2];
        }
        else {
            sin = aiSinQuarter[128 - quarter2];
        }
    }
    angle90 = angle8 + 0x40;
    if ((int)angle90 < 0) {
        if ((int)angle90 < -0x100) {
            sign3 = (int)(-angle8 - 0x40) >> 0x1f;
            quarter3 = ((-angle8 - 0x40 ^ sign3) - sign3 & 0xff ^ sign3) - sign3;
            if (quarter3 < 0x81) {
                if (0x40 < quarter3) {
                    sinEntry = (aiSinQuarter + 128) + -quarter3;
                    goto LAB_00419f8d;
                }
                negCos = aiSinQuarter[quarter3];
            }
            else if (quarter3 + -0x80 < 0x41) {
                negCos = -aiSinQuarter[quarter3 - 128];
            }
            else {
                negCos = -aiSinQuarter[256 - quarter3];
            }
        }
        else if ((int)angle90 < -0x80) {
            if ((int)(-0xc0 - angle8) < 0x41) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negCos = -aiSinQuarter[-192 - angle8];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negCos = -aiSinQuarter[angle8 + 320];
            }
        }
        else {
            if (-0x41 < (int)angle90) {
                sinAddr = (int)(aiSinQuarter - 64);
                goto LAB_00419f88;
            }
            negCos = aiSinQuarter[angle8 + 192];
        }
    }
    else if ((int)angle90 < 0x101) {
        if ((int)angle90 < 0x81) {
            if ((int)angle90 < 0x41) {
                cos = aiSinQuarter[angle8 + 0x40];
            }
            else {
                cos = aiSinQuarter[0x40 - angle8];
            }
            goto LAB_00419f91;
        }
        if (0x40 < (int)(angle8 - 0x40)) {
            sinAddr = (int)(aiSinQuarter + 192);
LAB_00419f88:
            sinEntry = (uint *)(sinAddr + angle8 * -4);
            goto LAB_00419f8d;
        }
        negCos = aiSinQuarter[angle8 - 64];
    }
    else {
        sign4 = (int)angle90 >> 0x1f;
        quarter4 = ((angle90 ^ sign4) - sign4 & 0xff ^ sign4) - sign4;
        if (quarter4 < 0x81) {
            if (quarter4 < 0x41) {
                cos = aiSinQuarter[quarter4];
            }
            else {
                cos = aiSinQuarter[128 - quarter4];
            }
            goto LAB_00419f91;
        }
        if (quarter4 + -0x80 < 0x41) {
            negCos = aiSinQuarter[quarter4 - 128];
        }
        else {
            sinEntry = (uint *)((aiSinQuarter + 256) + -quarter4);
LAB_00419f8d:
            negCos = *sinEntry;
        }
    }
    cos = -(int)negCos;
LAB_00419f91:
    /* Turn the point */
    *outX = (x >> 0x10) * cos - sin * (y >> 0x10);
    *outY = sin * (x >> 0x10) + (y >> 0x10) * cos;
    return 1;
}

/* 0x419FE0
   Bounds-checked RM_GetBlockAt on the level map; outside the map returns blocks[0] */
M1Block *M1_GetBlockAt(M1Level *lev, int x, int y)
{
    M1Block *block;

    if ((((x < 0) || (pLevData->lvl_map->rmp_width <= x)) || (y < 0)) || (pLevData->lvl_map->rmp_height <= y)) {
        return *lev->lvl_blocks;
    }
    block = RM_GetBlockAt(lev->lvl_map,lev->lvl_blocks,x,y);
    return block;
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
    int landed;

    landed = GOB_CheckLanding(obj,0);
    return landed;
}

/* 0x41A0A0
   Landing test with the object yOffset lower ('landeddist' debug print): snaps it onto a
   Contour from 16 px above to 1.5 px below its feet; 1 = landed or standing on a platform */
int GOB_CheckLanding(GXObject *obj, int yOffset)
{
    int dist;

    obj->gob_ypos += yOffset;
    /* Surface under the (moved) feet */
    dist = GOB_GetNearestContourDist(pLevData,obj);
    obj->gob_ypos -= yOffset;
    if ((2 < iDebugLevel) && ((GXObject *)pPlayer == obj)) {
        DEBUG_Printf("landeddist = %ld, old = %ld\n",dist >> 0x10,obj->gob_oldContourDist >> 0x10 );
    }
    /* Lands from 16 px below the surface to 1.5 px above, if it was not under it */
    if (((dist < 0x18001) && (iMinLandingDist <= dist)) && ((-0x20001 < obj->gob_oldContourDist || (obj->gob_oldContourDist < -0x7e000000)))) {
        obj->gob_oldContourDist = 0;
        obj->gob_ypos += dist;
        return 1;
    }
    /* No ground, but maybe on a platform */
    obj->gob_oldContourDist = dist;
    if ((obj->gob_platform == NULL) || (obj->gob_platHitType != 0)) {
        return 0;
    }
    return 1;
}

/* 0x41A160
   Keeps a walking object on the ground ('gluedist' debug print): snaps it to a contour within 16 px; 1 = on
   ground */
int GOB_GlueToContour(M1Level *lev, GXObject *obj)
{
    uint dist;
    int y;
    bool onPlatform;

    if ((obj->gob_platform == NULL) || (onPlatform = true, obj->gob_platHitType != 0)) {
        onPlatform = false;
    }
    /* Nearest surface, up to 16 px away */
    dist = GOB_GetNearestContourDist(lev,obj);
    if ((2 < iDebugLevel) && (obj == (GXObject *)pPlayer)) {
        DEBUG_Printf("gluedist = %ld\n",(int)dist >> 0x10);
    }
    if (((int)((dist ^ (int)dist >> 0x1f) - ((int)dist >> 0x1f)) < 0x100000) && ((!onPlatform || ((0 < obj->gob_oldContourDist && ((int)dist < 1)))))) {
        obj->gob_oldContourDist = 0;
        obj->gob_platform = NULL;
        obj->gob_platHitType = -1;
        y = obj->gob_ypos + dist;
        obj->gob_ypos = y;
        obj->gob_topEdge = y;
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
    if ((((-0x600000 < xOnScreen) && (xOnScreen < 0x1a00000)) && (-0x400000 < yOnScreen)) && (yOnScreen < 0x1500000)) {
        dx = xOnScreen + -0xa00000 >> 0x10;
        /* Off screen: 1 quieter for each pixel */
        if (dx < -0x9f) {
            volume = dx + 0xa0 + volume;
            /* Unlike on the right, a volume below 0 is not set to 0 here */
            if (0x500 < volume) {
                volume = 0x80;
            }
        }
        else if ((0x9f < dx) && (volume = volume + (0xa0 - dx), volume < 0)) {
            volume = 0;
        }
        /* In the middle unless less than 32 px from the edge or off screen */
        pan = 0;
        if (dx < -0x7f) {
            pan = dx + 0x80;
        }
        else if (0x7f < dx) {
            pan = dx + -0x80;
        }
        if (volume != 0) {
            SND_PlaySound(snd,pan,0,volume,unused4,0);
        }
    }
}

/* 0x41A320
   GOB_MakeSound at volume/2 (SCRIPT_PlaySoundWithVolume) */
void GOB_MakeSoundHalfVolume(GXObject *obj, int snd, int volume)
{
    GOB_MakeSound(obj,snd,volume >> 1,0x40);
}

/* 0x41A340
   GOB_MakeSound at volume 0x60 */
void GOB_MakeSoundDefault(GXObject *obj, int snd)
{
    GOB_MakeSound(obj,snd,0x60,0x40);
}

/* 0x41A360
   Sound in the middle, at half of volume */
void SND_PlaySound2D(int snd, int volume)
{
    SND_PlaySound(snd,0,0,volume >> 1,0x40,1000);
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
    if (((loadData != NULL) && (index = obj->gob_currentFrameIndex, -1 < index)) && (group = obj->gob_currentFrameGroup, -1 < group)) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: currentFrameGroup out of range for ob type #%ld\n",obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: currentFrameIndex out of range for ob type #%ld\n",obj->gob_type);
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
    if (((loadData != NULL) && (index = obj->gob_oldIndex, -1 < index)) && (group = obj->gob_oldGroup, -1 < group)) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: oldGroup out of range for ob type #%ld\n",obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: oldIndex out of range for ob type #%ld\n",obj->gob_type);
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
    if (((loadData != NULL) && (index = obj->gob_currentFrameIndex, -1 < index)) && (group = obj->gob_currentFrameGroup, -1 < group)) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: currentFrameGroup out of range for ob type #%ld\n",obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: currentFrameIndex out of range for ob type #%ld\n",obj->gob_type);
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
    if (((loadData != NULL) && (index = obj->gob_currentFrameIndex, -1 < index)) && (group = obj->gob_currentFrameGroup, -1 < group)) {
        if (loadData->gxlob_version != 0) {
            if (loadData->gxlob_numAnims <= group) {
                DEBUG_PrintToDebugger("ERROR: currentFrameGroup out of range for ob type #%ld\n",obj->gob_type);
                return NULL;
            }
            if (loadData->gxlob_numFrames[group] < index) {
                DEBUG_PrintToDebugger("ERROR: currentFrameIndex out of range for ob type #%ld\n",obj->gob_type);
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
