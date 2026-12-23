#include "gex.h"

/* 0x417F00
   Reads 4 bytes (low byte first) from a script and moves the script pointer on */
int SCRIPT_ReadInt32(byte **ppScript)
{
    byte b0;
    byte b1;
    byte b2;
    byte b3;
    byte *p;

    p = *ppScript;
    b3 = p[3];
    b1 = p[1];
    b2 = p[2];
    b0 = *p;
    *ppScript = p + 4;
    return ((uint)b3 << 0x10 | (uint)b1) << 8 | (uint)b2 << 0x10 | (uint)b0;
}

/* 0x417F40
   Reads a 16-bit value (low byte first) and moves the script on */
int SCRIPT_ReadUInt16(byte **ppScript)
{
    ushort value;

    value = *(ushort *)*ppScript;
    *ppScript = (byte *)((int)*ppScript + 2);
    return (uint)value;
}

/* 0x417F60
   Script function 0 (b fieldX, b fieldY): acc = til_flags (E_TILE) of the tile at the object position plus the
   offsets in two fields.
   [OFFICIAL_ALPHA] name verified against alpha 0xabe0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0ABE0
   3DO retail (LaunchMe) address: 0x0C96C */
byte *SCRIPT_CheckTileAtPos(byte *script, GXObject *obj)
{
    int attr;

    attr = M1_GetAttributeAt(pLevData,obj->gob_field[*script] + obj->gob_xpos, obj->gob_field[script[1]] + obj->gob_ypos);
    iScriptFuncValue = aTileAttributes[attr].til_flags;
    return script + 2;
}

/* 0x417FC0
   Script function 1 (b table, b index): moves the object by the hot spot of its own frame.
   [OFFICIAL_ALPHA] name verified against alpha 0xac80 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0AC80
   3DO retail (LaunchMe) address: 0x0CA0C */
byte *SCRIPT_MoveToHotSpot(byte *script, GXObject *obj)
{
    int spotObj;
    int x;
    int y;

    spotObj = GOB_GetHotSpot(obj,(uint)*script,(uint)script[1],&x,&y);
    if (spotObj != 0) {
        x = obj->gob_xpos + x;
        obj->gob_xpos = x;
        obj->gob_last_x = x;
        y = obj->gob_ypos + y;
        obj->gob_ypos = y;
        obj->gob_last_y = y;
    }
    return script + 2;
}

/* 0x418020
   Script function 2 (no arguments): graphics of the object = acc (a GXLoadObject pointer from LookupObjectData
   or GetObjectLoadData).
   [OFFICIAL_ALPHA] name verified against alpha 0xad24 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0AD24
   3DO retail (LaunchMe) address: 0x0CAB0 */
byte *SCRIPT_SetLoadObject(byte *script, GXObject *obj)
{
    obj->gob_objectLoadData = (GXLoadObject *)iScriptFuncValue;
    return script;
}

/* 0x418040
   Script function 3 (b field): acc = field of the parent, or of the creator when not linked; -1 without both.
   [OFFICIAL_ALPHA] name verified against alpha 0xad70 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0AD70
   3DO retail (LaunchMe) address: 0x0CAFC */
byte *SCRIPT_GetFieldFromParent(byte *script, GXObject *obj)
{
    GXObject *parent;

    parent = obj->gob_parent;
    if ((obj->gob_parent == NULL) && (parent = pScriptCreator, pScriptCreator == NULL)) {
        iScriptFuncValue = -1;
        return script + 1;
    }
    iScriptFuncValue = parent->gob_field[*script];
    return script + 1;
}

/* 0x418080
   Script function 4 (no arguments): acc = graphics number -> GXLoadObject pointer. Unused.
   [OFFICIAL_ALPHA] name verified against alpha 0xadd8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0ADD8
   3DO retail (LaunchMe) address: 0x0CBA0 */
byte *SCRIPT_LookupObjectData(byte *script, GXObject *obj)
{
    iScriptFuncValue = (int)paObjectLoadDataTable[(iScriptFuncValue & 0xffffU) - 1].gte_loadData;
    return script;
}

/* 0x4180A0
   Script function 5 (no arguments): runs the init function of the type again. Unused.
   [OFFICIAL_ALPHA] name verified against alpha 0xae48 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0AE48
   3DO retail (LaunchMe) address: 0x0CC10 */
byte *SCRIPT_InitObject(byte *script, GXObject *obj)
{
    GOB_ExecInitFunc(obj,0);
    return script;
}

/* 0x4180C0
   Script function 6 (no arguments): unlinks and removes the object; its children stay, without parent.
   [OFFICIAL_ALPHA] name verified against alpha 0xae9c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0AE9C
   3DO retail (LaunchMe) address: 0x0CC64 */
byte *SCRIPT_RemoveObject(byte *script, GXObject *obj)
{
    GXObject *other;
    GXObject *child;

    other = obj->gob_parent;
    if (other != NULL) {
        child = other->gob_child;
        if (obj == child) {
            other->gob_child = obj->gob_sibling;
        }
        else {
            other = child->gob_sibling;
            while (other != obj) {
                child = child->gob_sibling;
                other = child->gob_sibling;
            }
            child->gob_sibling = obj->gob_sibling;
        }
        obj->gob_parent = NULL;
        obj->gob_sibling = NULL;
    }
    other = obj->gob_child;
    if (other != NULL) {
        do {
            other->gob_parent = NULL;
            other = other->gob_sibling;
        } while (other != NULL);
        obj->gob_child = NULL;
    }
    GOB_RemoveAnyObject(obj);
    if (1 < iDebugLevel) {
        DEBUG_Printf("REMOVING OBJECT\n");
    }
    return script;
}

/* 0x418180
   Script function 7 (b table, b index): linked: position = hot spot of the parent. Not linked: own position
   (the creator's, after CREATE) plus the hot spot of the creator.
   [OFFICIAL_ALPHA] name verified against alpha 0xaf7c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0AF7C
   3DO retail (LaunchMe) address: 0x0CD44 */
byte *SCRIPT_MoveToParentHotSpot(byte *script, GXObject *obj)
{
    int spotObj;
    int x;
    int y;

    if (obj->gob_parent == NULL) {
        spotObj = GOB_GetHotSpot(pScriptCreator,(uint)*script,(uint)script[1],&x,&y);
        if (spotObj != 0) {
            obj->gob_xpos += x;
            obj->gob_ypos += y;
        }
    }
    else {
        spotObj = GOB_GetHotSpot(obj->gob_parent,(uint)*script,(uint)script[1],&x,&y);
        if (spotObj != 0) {
            obj->gob_xpos = x;
            obj->gob_ypos = y;
            return script + 2;
        }
    }
    return script + 2;
}

/* 0x418220
   Script function 8 (no arguments): acc = player x - own x (of the root parent), 16.16: negative = Gex is on
   the left.
   [OFFICIAL_ALPHA] name verified against alpha 0xb070 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B070
   3DO retail (LaunchMe) address: 0x0CE38 */
byte *SCRIPT_TrackGXPositionX(byte *script, GXObject *obj)
{
    int ownPos;
    GXObject *parent;
    GXObject *root;

    root = obj->gob_parent;
    if (root == NULL) {
        ownPos = obj->gob_xpos;
    }
    else {
        parent = root->gob_parent;
        while (parent != NULL) {
            root = root->gob_parent;
            parent = root->gob_parent;
        }
        ownPos = root->gob_xpos;
    }
    iScriptFuncValue = pPlayer->gob_xpos - ownPos;
    return script;
}

/* 0x418270
   Script function 9 (i range): acc = rand() % range.
   [OFFICIAL_ALPHA] name verified against alpha 0xb0f8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B0F8
   3DO retail (LaunchMe) address: 0x0CEC0 */
byte *SCRIPT_Random(byte *script, GXObject *obj)
{
    int range;
    int rnd;

    range = SCRIPT_ReadInt32(&script);
    rnd = rand();
    iScriptFuncValue = rnd % range;
    return script;
}

/* 0x4182A0
   Script function 10 (no arguments): acc = player y - own y (of the root parent).
   [OFFICIAL_ALPHA] name verified against alpha 0xb158 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B158
   3DO retail (LaunchMe) address: 0x0CF20 */
byte *SCRIPT_TrackGXPositionY(byte *script, GXObject *obj)
{
    int ownPos;
    GXObject *parent;
    GXObject *root;

    root = obj->gob_parent;
    if (root == NULL) {
        ownPos = obj->gob_ypos;
    }
    else {
        parent = root->gob_parent;
        while (parent != NULL) {
            root = root->gob_parent;
            parent = root->gob_parent;
        }
        ownPos = root->gob_ypos;
    }
    iScriptFuncValue = pPlayer->gob_ypos - ownPos;
    return script;
}

/* 0x4182F0
   Script function 11 (b field): copies the field to all children.
   [OFFICIAL_ALPHA] name verified against alpha 0xb1dc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B1DC
   3DO retail (LaunchMe) address: 0x0CFA4 */
byte *SCRIPT_CopyFieldToChildren(byte *script, GXObject *obj)
{
    GXObject *child;
    byte field;
    int value;

    field = *script;
    value = obj->gob_field[field];
    for (child = obj->gob_child; child != NULL; child = child->gob_sibling) {
        child->gob_field[field] = value;
    }
    return script + 1;
}

/* 0x418320
   Script function 12 (no arguments): becomes a child of the creator, at offset 0, 0. The position of a child
   is relative to its parent.
   [OFFICIAL_ALPHA] name verified against alpha 0xb248 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B248
   3DO retail (LaunchMe) address: 0x0D010 */
byte *SCRIPT_LinkObject(byte *script, GXObject *obj)
{
    GXObject *last;
    GXObject *next;

    obj->gob_xpos = 0;
    obj->gob_ypos = 0;
    obj->gob_parent = pScriptCreator;
    last = pScriptCreator->gob_child;
    if (last == NULL) {
        pScriptCreator->gob_child = obj;
        return script;
    }
    next = last->gob_sibling;
    while (next != NULL) {
        last = last->gob_sibling;
        next = last->gob_sibling;
    }
    last->gob_sibling = obj;
    obj->gob_sibling = NULL;
    return script;
}

/* 0x418390
   Script function 13 (b field): copies the field to the topmost parent.
   [OFFICIAL_ALPHA] name verified against alpha 0xb2e4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B2E4
   3DO retail (LaunchMe) address: 0x0D0AC */
byte *SCRIPT_CopyFieldToRoot(byte *script, GXObject *obj)
{
    int *ownFields;
    GXObject *parent;

    ownFields = obj->gob_field;
    parent = obj->gob_parent;
    while (parent != NULL) {
        obj = obj->gob_parent;
        parent = obj->gob_parent;
    }
    obj->gob_field[*script] = ownFields[*script];
    return script + 1;
}

/* 0x4183D0
   Script function 14 (b field): copies the field to the parent.
   [OFFICIAL_ALPHA] name verified against alpha 0xb350 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B350
   3DO retail (LaunchMe) address: 0x0D118 */
byte *SCRIPT_CopyFieldToParent(byte *script, GXObject *obj)
{
    if (obj->gob_parent != NULL) {
        obj->gob_parent->gob_field[*script] = obj->gob_field[*script];
    }
    return script + 1;
}

/* 0x418400
   Script function 15 (no arguments): leaves the parent; the position becomes absolute.
   [OFFICIAL_ALPHA] name verified against alpha 0xb3b4 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B3B4
   3DO retail (LaunchMe) address: 0x0D17C */
byte *SCRIPT_UnlinkObject(byte *script, GXObject *obj)
{
    int sumX;
    int sumY;
    GXObject *next;
    GXObject *other;
    int *pX;
    int *pY;

    sumX = 0;
    if (obj->gob_parent != NULL) {
        sumY = 0;
        other = obj->gob_parent->gob_child;
        if (1 < iDebugLevel) {
            DEBUG_Printf("UNLINK OBJECT\n");
        }
        if (other == obj) {
            obj->gob_parent->gob_child = obj->gob_sibling;
        }
        else {
            next = other->gob_sibling;
            while (next != obj) {
                other = other->gob_sibling;
                next = other->gob_sibling;
            }
            other->gob_sibling = obj->gob_sibling;
        }
        other = obj->gob_parent;
        next = other->gob_parent;
        while (next != NULL) {
            pX = &other->gob_xpos;
            pY = &other->gob_ypos;
            other = other->gob_parent;
            sumX += *pX;
            sumY += *pY;
            next = other->gob_parent;
        }
        obj->gob_xpos = obj->gob_xpos + other->gob_xpos + sumX;
        sumX = other->gob_ypos;
        obj->gob_parent = NULL;
        obj->gob_ypos = obj->gob_ypos + sumX + sumY;
    }
    return script;
}

/* 0x4184D0
   Script function 16 (no arguments): dissolves into static with children and siblings, then removes them
   (unless OB2_REZ_KEEP); the usual death of enemies.
   [OFFICIAL_ALPHA] name verified against alpha 0xb4cc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B4CC
   3DO retail (LaunchMe) address: 0x0D294 */
byte *SCRIPT_RezOut(byte *script, GXObject *obj)
{
    RezOutAll(obj);
    return script;
}

/* 0x4184F0
   Script function 17 (b n): 0 ScriptObjDoit, 1 PowerUpDoit, 2 PlatformDoit, 3 ScriptPathObjDoit.
   [OFFICIAL_ALPHA] name verified against alpha 0xb518 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B518
   3DO retail (LaunchMe) address: 0x0D2E0 */
byte *SCRIPT_SetDoitRoutine(byte *script, GXObject *obj)
{
    obj->gob_doitFunc = apfnScriptDoits[*script];
    return script + 1;
}

/* 0x418510
   Script function 18 (b n): 0 ScriptObjClid, 1 PowerUpClid (can be eaten), 2 PlatformClid, 3
   ScriptPlatformClid.
   [OFFICIAL_ALPHA] name verified against alpha 0xb56c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B56C
   3DO retail (LaunchMe) address: 0x0D334 */
byte *SCRIPT_SetClidRoutine(byte *script, GXObject *obj)
{
    obj->gob_clidFunc = apfnScriptClids[*script];
    return script + 1;
}

/* 0x418530
   Script function 22 (b n): 0 ScriptObjDraw, 1 GOB_DrawWithParentOffset (scaled and turned), 2 BurningObjDraw.
   [OFFICIAL_ALPHA] name verified against alpha 0xb5c0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B5C0
   3DO retail (LaunchMe) address: 0x0D388 */
byte *SCRIPT_SetDrawRoutine(byte *script, GXObject *obj)
{
    obj->gob_drawFunc = apfnScriptDraws[*script];
    return script + 1;
}

/* 0x418550
   Script function 19 (no arguments): flips block switch acc (1-3): all tiles of that group in the map become
   their alternate block.
   [OFFICIAL_ALPHA] name verified against alpha 0xb614 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B614
   3DO retail (LaunchMe) address: 0x0D3DC */
byte *SCRIPT_SwitchBlocks(byte *script, GXObject *obj)
{
    int nScreens;
    int nCells;
    RM_Screen **screens;
    M1Block *block;
    RM_SRow *row;
    int switchNo;
    RM_Map *map;
    RM_Screen *screen;
    bool valid;

    switchNo = iScriptFuncValue;
    if (iScriptFuncValue == 1) {
        valid = true;
        bBlockSwitch1 = (int)(bBlockSwitch1 == 0);
        nBlockSwitch1Flips++;
    }
    else if (iScriptFuncValue == 2) {
        valid = true;
        bBlockSwitch2 = (int)(bBlockSwitch2 == 0);
        nBlockSwitch2Flips++;
    }
    else if (iScriptFuncValue == 3) {
        valid = true;
        bBlockSwitch3 = (int)(bBlockSwitch3 == 0);
        nBlockSwitch3Flips++;
    }
    else {
        valid = false;
        DEBUG_PrintToDebugger("ERROR:Bad Switch Number #%ld\n",iScriptFuncValue);
    }
    if (valid) {
        /* All 64 cells of every map screen */
        map = pLevData->lvl_map;
        screens = map->rmp_screens;
        for (nScreens = map->rmp_screensAcross * map->rmp_screensDown; nScreens != 0; nScreens--) {
            screen = *screens;
            screens++;
            if (screen != NULL) {
                row = screen->rms_Rows;
                nCells = 0x40;
                do {
                    block = (M1Block *) ((row->rmr_plots[0] & 0x1f) * 0x10 + *(int *)(((row->rmr_plots[0] & 0xffffffe7) >> 3) + (int)pLevData->lvl_blocks));
                    if ((aTileAttributes[block->blk_attributeID].til_flags & TIL_SWITCH_MASK) >> 0x14 == switchNo) {
                        /* Block = lvl_blocks[id >> 5][id & 0x1f] */
                        row->rmr_plots[0] = block->blk_alternateID;
                    }
                    row = (RM_SRow *)(row->rmr_plots + 1);
                    nCells--;
                } while (nCells != 0);
            }
        }
    }
    return script;
}

/* 0x418680
   Script function 20 (no arguments): acc = 1 / -1 when Gex is below and within 16 px of the diagonal to the
   right / left, else 0.
   [OFFICIAL_ALPHA] name verified against alpha 0xb850 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B850
   3DO retail (LaunchMe) address: 0x0D618 */
byte *SCRIPT_TrackGXDiag(byte *script, GXObject *obj)
{
    int diff;
    int dx;
    int dy;

    dx = pPlayer->gob_xpos - obj->gob_xpos;
    dy = pPlayer->gob_ypos - obj->gob_ypos;
    diff = dx - dy;
    dx += dy;
    if (dy < 1) {
        iScriptFuncValue = 0;
        return script;
    }
    if ((-0x100000 < diff) && (diff < 0x100000)) {
        iScriptFuncValue = 1;
        return script;
    }
    if ((dx < -0xfffff) || (0xfffff < dx)) {
        iScriptFuncValue = 0;
        return script;
    }
    iScriptFuncValue = -1;
    return script;
}

/* 0x418720
   Script function 21 (b layer): moves the object to another draw layer.
   [OFFICIAL_ALPHA] name verified against alpha 0xb920 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B920
   3DO retail (LaunchMe) address: 0x0D6E8 */
byte *SCRIPT_SetDisplayPriority(byte *script, GXObject *obj)
{
    GOB_SetObjectDisplayPriority(obj,(uint)*script);
    return script + 1;
}

/* 0x418740
   Script function 23 (b type): collision type (OB_CLD_xxx >> 8); 0 = none.
   [OFFICIAL_ALPHA] name verified against alpha 0xb980 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B980
   3DO retail (LaunchMe) address: 0x0D748 */
byte *SCRIPT_SetCollisionType(byte *script, GXObject *obj)
{
    byte cldType;

    cldType = *script;
    CLD_SetObjectCollisionType(obj,(uint)cldType);
    obj->gob_flags = obj->gob_flags & ~OB_CLDTYPE_MASK | (uint)cldType << 8;
    return script + 1;
}

/* 0x418770
   Script function 24 (no arguments): acc = x movement of this tick.
   [OFFICIAL_ALPHA] name verified against alpha 0xb9ec (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0B9EC
   3DO retail (LaunchMe) address: 0x0D7B4 */
byte *SCRIPT_GetXDir(byte *script, GXObject *obj)
{
    iScriptFuncValue = obj->gob_xpos - obj->gob_xold;
    return script;
}

/* 0x418790
   Script function 25 (no arguments): acc = type of the object that hit this one, -1 if none.
   [OFFICIAL_ALPHA] name verified against alpha 0xba38 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BA38
   3DO retail (LaunchMe) address: 0x0D800 */
byte *SCRIPT_GetCLIDObjType(byte *script, GXObject *obj)
{
    if (obj->gob_pgobClidWith == NULL) {
        iScriptFuncValue = -1;
        return script;
    }
    iScriptFuncValue = obj->gob_pgobClidWith->gob_type;
    return script;
}

/* 0x4187C0
   Script function 26 (b field): acc = field of the object that hit this one.
   [OFFICIAL_ALPHA] name verified against alpha 0xbaa0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BAA0
   3DO retail (LaunchMe) address: 0x0D868 */
byte *SCRIPT_GetCLIDObjField(byte *script, GXObject *obj)
{
    iScriptFuncValue = obj->gob_pgobClidWith->gob_field[*script];
    return script + 1;
}

/* 0x4187F0
   Script function 27 (no arguments): draws the object behind its parent (or creator).
   [OFFICIAL_ALPHA] name verified against alpha 0xbaf8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BAF8
   3DO retail (LaunchMe) address: 0x0D8C0 */
byte *SCRIPT_DisplayBehindParent(byte *script, GXObject *obj)
{
    if (obj->gob_parent == NULL) {
        GOB_PutObjectBehindObject(obj,pScriptCreator);
        return script;
    }
    GOB_PutObjectBehindObject(obj,obj->gob_parent);
    return script;
}

/* 0x418830
   Script function 28 (no arguments): debug output of acc.
   [OFFICIAL_ALPHA] name verified against alpha 0xbb74 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BB74
   3DO retail (LaunchMe) address: 0x0D93C */
byte *SCRIPT_PrintWorkRegister(byte *script, GXObject *obj)
{
    if (1 < iDebugLevel) {
        DEBUG_Printf("Work Register : 0x%x\n",iScriptFuncValue);
    }
    return script;
}

/* 0x418860
   Script function 29 (no arguments): score popup with acc points (negative = lives). Unused.
   [OFFICIAL_ALPHA] name verified against alpha 0xbbfc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BBFC
   3DO retail (LaunchMe) address: 0x0D9C4 */
byte *SCRIPT_AddVisualScore(byte *script, GXObject *obj)
{
    GOB_AddScorePopup(obj,iScriptFuncValue,0,0);
    return script;
}

/* 0x418880
   Script function 45 (no arguments): score popup with the points of the object type (gdat_points).
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0DA28 */
byte *SCRIPT_AddScoreFromTable(byte *script, GXObject *obj)
{
    GOB_AddObjectScore(obj,0,0);
    return script;
}

/* 0x4188A0
   Script function 30 (no arguments): starts following the path in the start values.
   [OFFICIAL_ALPHA] name verified against alpha 0xbc60 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BC60
   3DO retail (LaunchMe) address: 0x0DA8C */
byte *SCRIPT_InitPath(byte *script, GXObject *obj)
{
    GOB_InitPath((Platform *)obj);
    return script;
}

/* 0x4188C0
   Script function 31 (no arguments): appears out of static.
   [OFFICIAL_ALPHA] name verified against alpha 0xbcb0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BCB0
   3DO retail (LaunchMe) address: 0x0DAD8 */
byte *SCRIPT_RezIn(byte *script, GXObject *obj)
{
    RezInObject(obj);
    return script;
}

/* 0x4188E0
   Script function 32 (b n): 0 normal boxes, 1 turned by gob_angle, 2 funky angle.
   [OFFICIAL_ALPHA] name verified against alpha 0xbcfc (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BCFC
   3DO retail (LaunchMe) address: 0x0DB24 */
byte *SCRIPT_SetCLIDCheckRoutine(byte *script, GXObject *obj)
{
    obj->gob_pCheckClidFunc = (ObjectPairFunc *)apfnScriptClidChecks[*script];
    return script + 1;
}

/* 0x418900
   Script function 33 (no arguments): puts the foot hot spot on the nearest ground within 32 px. Unused.
   [OFFICIAL_ALPHA] name verified against alpha 0xbd54 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BD54
   3DO retail (LaunchMe) address: 0x0DB7C */
byte *SCRIPT_SnapToContour(byte *script, GXObject *obj)
{
    int dist;
    int spotX;
    int spotY;

    dist = GOB_GetHotSpot(obj,0,0,&spotX,&spotY);
    if (dist != 0) {
        obj->gob_xpos += spotX;
        obj->gob_ypos += spotY;
        dist = GOB_GetNearestContourDist(pLevData,obj);
        if ((-0x200000 < dist) && (dist < 0x200000)) {
            obj->gob_ypos += dist;
        }
        obj->gob_xpos -= spotX;
        obj->gob_oldContourDist = 0x7fff0000;
        obj->gob_ypos -= spotY;
    }
    return script;
}

/* 0x418990
   Script function 34 (b a, b b): acc = field a - field b.
   [OFFICIAL_ALPHA] name verified against alpha 0xbe50 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BE50
   3DO retail (LaunchMe) address: 0x0DC78 */
byte *SCRIPT_SubFields(byte *script, GXObject *obj)
{
    iScriptFuncValue = obj->gob_field[*script] - obj->gob_field[script[1]];
    return script + 2;
}

/* 0x4189C0
   Script function 35 (no arguments): Toxic Turtle: one tick of the cut neck attack, used by no level.
   [OFFICIAL_ALPHA] name verified against alpha 0xbeb0 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BEB0
   3DO retail (LaunchMe) address: 0x0DCD8 */
byte *SCRIPT_TurtleHeadAttack(byte *script, GXObject *obj)
{
    iScriptFuncValue = TurtleHeadAttack(obj);
    return script;
}

/* 0x4189E0
   Script function 36 (no arguments): breaks the 3x3 block at the position.
   [OFFICIAL_ALPHA] name verified against alpha 0xbf0c (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x0BF0C
   3DO retail (LaunchMe) address: 0x0DD34 */
byte *SCRIPT_BreakTiles(byte *script, GXObject *obj)
{
    M1_BreakTilesAt(obj->gob_xpos,obj->gob_ypos);
    return script;
}

/* 0x418A00
   Script function 37 (i hue, i saturation, i value): recolours the object: hue shift in degrees, saturation
   and value in percent (+ or -).
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0DD88 */
byte *SCRIPT_AdjustPlut(byte *script, GXObject *obj)
{
    int hue;
    int saturation;
    int value;
    GXObFrame *frame;
    GXObject *self;

    hue = SCRIPT_ReadInt32(&script);
    saturation = SCRIPT_ReadInt32(&script);
    value = SCRIPT_ReadInt32(&script);
    self = obj;
    frame = GOB_GetFrameNoFallback(obj);
    if ((frame != NULL) && (frame->gxfrm_images != NULL)) {
        UTL_AdjustPLUT((*frame->gxfrm_images)->gximg_plut,self->gob_workPLUT,hue,saturation,value);
        self->gob_plut = self->gob_workPLUT;
    }
    return script;
}

/* 0x418A80
   Script function 38 (b n): acc >>= n (signed).
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0DE44 */
byte *SCRIPT_ShiftRight(byte *script, GXObject *obj)
{
    iScriptFuncValue = iScriptFuncValue >> (*script & 0x1f);
    return script + 1;
}

/* 0x418AA0
   Script function 39 (i dx, i dy): acc = tile attribute number at an offset in pixels.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0DE9C */
byte *SCRIPT_GetTileAttribute(byte *script, GXObject *obj)
{
    int dx;
    int dy;

    dx = SCRIPT_ReadInt32(&script);
    dy = SCRIPT_ReadInt32(&script);
    iScriptFuncValue = M1_GetAttributeAt(pLevData,obj->gob_xpos + dx * 0x10000,obj->gob_ypos + dy * 0x10000);
    return script;
}

/* 0x418AF0
   Script function 40 (b level): acc = abLevelProgress of the level: bit 1 open, bit 2 finished.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0DF2C */
byte *SCRIPT_GetLevelStatus(byte *script, GXObject *obj)
{
    iScriptFuncValue = (uint)abLevelProgress[*script];
    return script + 1;
}

/* 0x418B10
   Script function 41 (no arguments): splash at the water surface above the object.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0DF88 */
byte *SCRIPT_MakeSplash(byte *script, GXObject *obj)
{
    GOB_MakeSplash(obj);
    return script;
}

/* 0x418B30
   Script function 42 (w sound): sound at the object, volume 0x60.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0DFD8 */
byte *SCRIPT_PlaySound(byte *script, GXObject *obj)
{
    int snd;

    snd = SCRIPT_ReadUInt16(&script);
    GOB_MakeSoundDefault(obj,snd);
    return script;
}

/* 0x418B50
   Script function 43 (w sound, b volume): sound at the object at volume/4 (halved here and again in
   GOB_MakeSoundHalfVolume).
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E030 */
byte *SCRIPT_PlaySoundWithVolume(byte *script, GXObject *obj)
{
    int snd;
    byte volume;

    snd = SCRIPT_ReadUInt16(&script);
    volume = *script;
    script++;
    GOB_MakeSoundHalfVolume(obj,snd,(int)(uint)volume >> 1);
    return script;
}

/* 0x418B80
   Script function 44 (w sound, b volume): sound at volume/2, same loudness everywhere.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E0A0 */
byte *SCRIPT_PlaySoundNoPosition(byte *script, GXObject *obj)
{
    int snd;
    byte volume;

    snd = SCRIPT_ReadUInt16(&script);
    volume = *script;
    script++;
    SND_PlaySound2D(snd,(int)(uint)volume >> 1);
    return script;
}

/* 0x418BB0
   Script function 46 (b field): stores a pointer to the creator in the field, for GetLinkField / PutLinkField.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E10C */
byte *SCRIPT_LinkObject2(byte *script, GXObject *obj)
{
    obj->gob_field[*script] = (int)pScriptCreator;
    return script + 1;
}

/* 0x418BD0
   Script function 47 (no arguments): draws the object now; a script can draw itself several times a tick
   (menus, bonus stage texts).
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E160 */
byte *SCRIPT_DrawObject(byte *script, GXObject *obj)
{
    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    GOB_DisplayObjectScaleAndRotate(obj);
    return script;
}

/* 0x418C00
   Script function 48 (no arguments): whack star between the two objects of the current collision event.
   Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E1B0 */
byte *SCRIPT_WhackWhack(byte *script, GXObject *obj)
{
    EFECT_AddWhackBetween(obj,pScriptClidArg);
    return script;
}

/* 0x418C20
   Script function 49 (b field): acc %= field.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E20C */
byte *SCRIPT_ModWorkField(byte *script, GXObject *obj)
{
    iScriptFuncValue = iScriptFuncValue % obj->gob_field[*script];
    return script + 1;
}

/* 0x418C50
   Script function 50 (b field): acc += field.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E278 */
byte *SCRIPT_AddWorkField(byte *script, GXObject *obj)
{
    iScriptFuncValue += obj->gob_field[*script];
    return script + 1;
}

/* 0x418C80
   Script function 51 (b field): acc -= field.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E2D4 */
byte *SCRIPT_SubWorkField(byte *script, GXObject *obj)
{
    iScriptFuncValue -= obj->gob_field[*script];
    return script + 1;
}

/* 0x418CB0
   Script function 52 (no arguments): acc = own graphics pointer.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E330 */
byte *SCRIPT_GetObjectLoadData(byte *script, GXObject *obj)
{
    iScriptFuncValue = (int)obj->gob_objectLoadData;
    return script;
}

/* 0x418CD0
   Script function 78 (no arguments): numbers 78-85: prints an error.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E380 */
byte *SCRIPT_notImplemented(byte *script, GXObject *obj)
{
    DEBUG_PrintToDebugger("ERROR: Attempt to call non-implemented script function.\nProbably need new code\n");
    return script;
}

/* 0x418CF0
   Script function 53 (b situation): lets Gex talk about a voice situation (SND_VoiceAddSituation).
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E424 */
byte *SCRIPT_AddVoiceEntries(byte *script, GXObject *obj)
{
    SND_VoiceAddSituation((uint)*script);
    return script + 1;
}

/* 0x418D10
   Script function 54 (b situation): SND_VoicePlay.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E47C */
byte *SCRIPT_PlayVoice(byte *script, GXObject *obj)
{
    SND_VoicePlay((uint)*script);
    return script + 1;
}

/* 0x418D30
   Script function 55 (b situation): only this situation may speak from now on.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E4D0 */
byte *SCRIPT_ForceVoiceSituation(byte *script, GXObject *obj)
{
    SND_VoiceSetSituation((uint)*script);
    return script + 1;
}

/* 0x418D50
   Script function 56 (no arguments): acc = 1 when the forced situation is loaded.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E52C */
byte *SCRIPT_ForcedVoiceSituationReady(byte *script, GXObject *obj)
{
    iScriptFuncValue = SND_VoiceSituationReady();
    return script;
}

/* 0x418D60
   Script function 57 (no arguments): acc = 1 when no voice plays. Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E590 */
byte *SCRIPT_VoiceFinished(byte *script, GXObject *obj)
{
    iScriptFuncValue = SND_VoiceIsIdle();
    return script;
}

/* 0x418D70
   Script function 58 (b situation): voice line when Gex is within 60x40 px on the side the object does not
   look at.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E5E8 */
byte *SCRIPT_PlayVoiceIfGexSeesMe(byte *script, GXObject *obj)
{
    int offsetY;
    int offsetX;
    GXObject *parent;
    int savedX;
    int savedY;
    GXObject *grandParent;
    byte vsit;

    vsit = *script;
    parent = obj->gob_parent;
    if (parent != NULL) {
        offsetX = 0;
        offsetY = 0;
        savedX = obj->gob_xpos;
        savedY = obj->gob_ypos;
        grandParent = parent->gob_parent;
        while (grandParent != NULL) {
            offsetX += parent->gob_xpos;
            offsetY += parent->gob_ypos;
            parent = parent->gob_parent;
            grandParent = parent->gob_parent;
        }
        obj->gob_xpos = parent->gob_xpos + offsetX + savedX;
        obj->gob_ypos = parent->gob_ypos + offsetY + savedY;
    }
    GOB_PlayVoiceIfGexSeesMe(obj,(uint)vsit);
    if (parent != NULL) {
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
    }
    return script + 1;
}

/* 0x418E10
   Script function 59 (no arguments): forgets the camera checkpoint of this level.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E6B8 */
byte *SCRIPT_ClearMidPoint(byte *script, GXObject *obj)
{
    M1_ClearPlayingLevelCheckpoint();
    return script;
}

/* 0x418E20
   Script function 60 (no arguments): ends ForceVoiceSituation.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E708 */
byte *SCRIPT_UnforceVoiceSituation(byte *script, GXObject *obj)
{
    SND_VoiceClearSituation();
    return script;
}

/* 0x418E30
   Script function 61 (w ticks, b r0, b r1, b g0, b g1, b b0, b b1): fades the screen (PAL_StartFade); 0,255 =
   normal, 0,0 = black.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E760 */
byte *SCRIPT_AdjustScreenPalette(byte *script, GXObject *obj)
{
    int fadeInTime;
    byte *pB1;
    byte *pG1;
    byte *pB0;
    uint g0;
    uint r1;
    uint r0;

    fadeInTime = SCRIPT_ReadUInt16(&script);
    r0 = (uint)*script;
    r1 = (uint)script[1];
    pG1 = script + 3;
    g0 = (uint)script[2];
    pB0 = script + 4;
    pB1 = script + 5;
    script += 6;
    PAL_StartFade(fadeInTime,r0,r1,g0,(uint)*pG1,(uint)*pB0,(uint)*pB1);
    return script;
}

/* 0x418EE0
   Script function 62 (w global): acc = element acc of a global array.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E830 */
byte *SCRIPT_GetGlobalArrayValue(byte *script, GXObject *obj)
{
    int global;

    global = SCRIPT_ReadUInt16(&script);
    iScriptFuncValue = apScriptGlobals[global][iScriptFuncValue];
    return script;
}

/* 0x418F10
   Script function 63 (no arguments): frame group = acc.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E8A4 */
byte *SCRIPT_SetFrameGroup(byte *script, GXObject *obj)
{
    obj->gob_currentFrameGroup = iScriptFuncValue;
    return script;
}

/* 0x418F30
   Script function 64 (no arguments): frame index = acc.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E8F0 */
byte *SCRIPT_SetFrameIndex(byte *script, GXObject *obj)
{
    obj->gob_currentFrameIndex = iScriptFuncValue;
    return script;
}

/* 0x418F50
   Script function 65 (b link, b field, i value): field of the object whose pointer is in field link = value.
   Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E93C */
byte *SCRIPT_SetLinkField(byte *script, GXObject *obj)
{
    byte *pField;
    int value;
    uint field;
    byte linkField;

    pField = script + 1;
    /* = linked object->gob_field[field] (0x68 = start of the fields) */
    linkField = *script;
    script += 2;
    field = (uint)*pField;
    value = SCRIPT_ReadInt32(&script);
    *(int *)(obj->gob_field[linkField] + 0x68 + field * 4) = value;
    return script;
}

/* 0x418FA0
   Script function 66 (b link, b field): acc = field of the linked object.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0E9B4 */
byte *SCRIPT_GetLinkField(byte *script, GXObject *obj)
{
    /* = linked object->gob_field[...] (0x68 = start of the fields) */
    iScriptFuncValue = *(int *)(obj->gob_field[*script] + 0x68 + (uint)script[1] * 4);
    return script + 2;
}

/* 0x418FD0
   Script function 67 (b link, b field): field of the linked object = acc.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EA10 */
byte *SCRIPT_PutLinkField(byte *script, GXObject *obj)
{
    /* linked object->gob_field[...] (0x68 = start of the fields) */
    *(int *)(obj->gob_field[*script] + 0x68 + (uint)script[1] * 4) = iScriptFuncValue;
    return script + 2;
}

/* 0x419000
   Script function 68 (b offset, b field): prints the text whose address is in the field, with this object as
   font. Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EA6C */
byte *SCRIPT_PrintWithFont(byte *script, GXObject *obj)
{
    TXT_DrawObjectFontString (obj->gob_xpos,obj->gob_ypos,(uint)*script,0,OBT_SCENERY,-1, (char *)obj->gob_field[script[1]],(MenuItem *)obj);
    return script + 2;
}

/* 0x419040
   Script function 69 (no arguments): PlayerKill.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EAF4 */
byte *SCRIPT_KillPlayer(byte *script, GXObject *obj)
{
    PlayerKill();
    return script;
}

/* 0x419060
   Script function 70 (no arguments): gives Gex the remote in acc (level << 8 | kind).
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EB44 */
byte *SCRIPT_CollectAnItem(byte *script, GXObject *obj)
{
    PlayerAddHeldRemote(iScriptFuncValue);
    return script;
}

/* 0x419080
   Script function 71 (b pad): forgets the buttons of a pad. Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EB9C */
byte *SCRIPT_ClearController(byte *script, GXObject *obj)
{
    uint pad;
    int offset;

    pad = (uint)*script;
    /* 0x24 bytes per pad: 12 buttons held, 12 pressed */
    *(byte *)((int)&abPadHeld + pad * 0x24) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 1) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 2) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 3) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 4) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 5) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 6) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 7) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 8) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 9) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 10) = 0;
    *(byte *)((int)&abPadHeld + pad * 0x24 + 0xb) = 0;
    *(byte *)((int)&abPadPressed + pad * 0x24) = 0;
    *(byte *)((int)&abPadPressed + pad * 0x24 + 1) = 0;
    *(byte *)((int)&abPadPressed + pad * 0x24 + 2) = 0;
    *(byte *)((int)&abPadPressed + pad * 0x24 + 3) = 0;
    *(byte *)((int)&abPadPressed + pad * 0x24 + 4) = 0;
    *(byte *)((int)&abPadPressed + pad * 0x24 + 5) = 0;
    offset = pad * 0x24;
    /* (offset = pad * 0x24, as above) */
    uPadState = 0;
    *(byte *)((int)&abPadPressed + offset + 6) = 0;
    *(byte *)((int)&abPadPressed + offset + 7) = 0;
    *(byte *)((int)&abPadPressed + offset + 8) = 0;
    *(byte *)((int)&abPadPressed + offset + 9) = 0;
    *(byte *)((int)&abPadPressed + offset + 10) = 0;
    *(byte *)((int)&abPadPressed + offset + 0xb) = 0;
    return script + 1;
}

/* 0x419140
   Script function 72 (b offset): prints acc with 3 digits, with this object as font.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EDD8 */
byte *SCRIPT_PrintNumWithFont(byte *script, GXObject *obj)
{
    char digit;
    char text [4];

    digit = (char)(iScriptFuncValue / 100);
    if (digit == '\0') {
        text[0] = ' ';
    }
    else {
        text[0] = digit + '0';
    }
    digit = (char)((iScriptFuncValue / 10) % 10);
    if ((text[0] == ' ') && (digit == '\0')) {
        text[1] = ' ';
    }
    else {
        text[1] = digit + '0';
    }
    text[2] = (char)(iScriptFuncValue % 10) + '0';
    text[3] = '\0';
    TXT_DrawObjectFontString (obj->gob_xpos,obj->gob_ypos,(uint)*script,0,OBT_SCENERY,-1,text,(MenuItem *)obj);
    return script + 1;
}

/* 0x4191E0
   Script function 73 (no arguments): acc = level -> state of its remote: 0 not taken, 1 taken, 2 carried.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EF08 */
byte *SCRIPT_GetRemoteStatus(byte *script, GXObject *obj)
{
    iScriptFuncValue = M1_GetLevelRemoteState(iScriptFuncValue);
    return script;
}

/* 0x419200
   Script function 74 (b group, b index, i minX, i minY, i maxX, i maxY, b spot x4, b unused): stretches a
   frame between four hot spots. Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0EF68 */
byte *SCRIPT_CelToQuad(byte *script, GXObject *obj)
{
    int maxX;
    int maxY;
    int parent;
    int *pY;
    int i;
    int spotX;
    int spotY;
    int minX;
    int minY;
    uint group;
    uint index;
    int oldGroup;
    int oldIndex;
    int quadY [4];
    int quadX [4];
    uint spots [4];
    GXObject *frame;
    int *pX;
    GXObject *self;

    self = obj;
    oldGroup = obj->gob_currentFrameGroup;
    oldIndex = obj->gob_currentFrameIndex;
    group = (uint)*script;
    index = (uint)script[1];
    script += 2;
    minX = SCRIPT_ReadInt32(&script);
    minY = SCRIPT_ReadInt32(&script);
    maxX = SCRIPT_ReadInt32(&script);
    maxY = SCRIPT_ReadInt32(&script);
    spots[0] = (uint)*script;
    spots[1] = (uint)script[1];
    spots[2] = (uint)script[2];
    spots[3] = (uint)script[3];
    /* i = number of the hot spot * 4, byte offset into the arrays */
    i = 0;
    script += 5;
    do {
        parent = GOB_GetHotSpot(self,*(int *)((int)spots + i),0,&spotX,&spotY);
        if (parent != 0) {
            frame = self->gob_parent;
            pX = (int *)((int)quadX + i);
            if (frame == NULL) {
                parent = self->gob_ypos;
                *pX = self->gob_xpos + spotX;
            }
            else {
                parent = frame->gob_ypos;
                *pX = frame->gob_xpos + spotX;
            }
            pY = (int *)((int)quadY + i);
            *pY = parent + spotY;
            if (*pX < minX) {
                *pX = minX;
            }
            if (maxX < *pX) {
                *pX = maxX;
            }
            if (*pY < minY) {
                *pY = minY;
            }
            if (maxY < *pY) {
                *pY = maxY;
            }
            *pX = *pX - iCameraX;
            *pY = *pY - iCameraY;
        }
        i += 4;
    } while (i < 0x10);
    self->gob_currentFrameGroup = group;
    self->gob_currentFrameIndex = index;
    GOB_DisplayCelToQuad (self,0,quadX[0],quadY[0],quadX[1],quadY[1],quadX[2],quadY[2],quadX[3],quadY[3]);
    self->gob_currentFrameGroup = oldGroup;
    self->gob_currentFrameIndex = oldIndex;
    return script;
}

/* 0x4193B0
   Script function 75 (no arguments): acc = frame group of the parent, -1 without. Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0F234 */
byte *SCRIPT_GetParentGroup(byte *script, GXObject *obj)
{
    if (obj->gob_parent == NULL) {
        iScriptFuncValue = -1;
        return script;
    }
    iScriptFuncValue = obj->gob_parent->gob_currentFrameGroup;
    return script;
}

/* 0x4193E0
   Script function 76 (no arguments): acc = frame index of the parent, -1 without. Unused.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0F2A0 */
byte *SCRIPT_GetParentIndex(byte *script, GXObject *obj)
{
    if (obj->gob_parent == NULL) {
        iScriptFuncValue = -1;
        return script;
    }
    iScriptFuncValue = obj->gob_parent->gob_currentFrameIndex;
    return script;
}

/* 0x419410
   Script function 77 (i dx, i dy): acc = 1 when there is ground in the tile at an offset in pixels.
   [OFFICIAL_RETAIL] retail tracer name; script opcode table PC 0x458cc0 (+1 word) == retail 0x73088
   3DO retail (LaunchMe) address: 0x0F30C */
byte *SCRIPT_CheckContour(byte *script, GXObject *obj)
{
    int dx;
    int dy;
    M1Block *block;
    GXObject *self;

    dx = SCRIPT_ReadInt32(&script);
    dy = SCRIPT_ReadInt32(&script);
    self = obj;
    block = M1_GetBlockAt(pLevData,obj->gob_xpos + dx * 0x10000,obj->gob_ypos + dy * 0x10000);
    if ((block->blk_contourID & 0xfff) == 0) {
        iScriptFuncValue = 0;
        return script;
    }
    dx = M1_GetContourHeight(pLevData,(uint)block->blk_contourID, self->gob_xpos + dx * 0x10000 & 0x1fffff);
    if (dx == 0) {
        iScriptFuncValue = 0;
        return script;
    }
    iScriptFuncValue = 1;
    return script;
}
