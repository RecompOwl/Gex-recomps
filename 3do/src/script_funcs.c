#include "gex.h"

#define PAD_BUTTONS_SIZE 36 /* of one pad in the 3DO version */

/* 0x0C8D8
   Reads 4 bytes (low byte first) from a script and moves the script pointer on */
int SCRIPT_ReadInt32(byte **ppScript)
{
    byte *p;

    p = *ppScript;
    *ppScript += 4;
    return (int)UTL_ReadU32(p);
}

/* 0x0C930
   Reads a 16-bit value (low byte first) and moves the script on */
int SCRIPT_ReadUInt16(byte **ppScript)
{
    ushort value;

    value = UTL_ReadU16(*ppScript);
    *ppScript += 2;
    return (uint)value;
}

/* 0x0C96C
   Script function 0 (b fieldX, b fieldY): acc = til_flags (E_TILE) of the tile at the object position plus the
   offsets in two fields. */
byte *SCRIPT_CheckTileAtPos(byte *script, GXObject *obj)
{
    int attr;

    attr = M1_GetAttributeAt(pLevData, GOB_GetField(obj, script[0]) + obj->gob_xpos,
                             GOB_GetField(obj, script[1]) + obj->gob_ypos);
    iScriptFuncValue = aTileAttributes[attr].til_flags;
    return script + 2;
}

/* 0x0CA0C
   Script function 1 (b table, b index): moves the object by the hot spot of its own frame. */
byte *SCRIPT_MoveToHotSpot(byte *script, GXObject *obj)
{
    int x;
    int y;

    if (GOB_GetHotSpot(obj, script[0], script[1], &x, &y) != 0) {
        obj->gob_xpos += x;
        obj->gob_ypos += y;
    }
    return script + 2;
}

/* 0x0CAB0
   Script function 2 (no arguments): graphics of the object = acc (a GXLoadObject pointer from LookupObjectData
   or GetObjectLoadData). */
byte *SCRIPT_SetLoadObject(byte *script, GXObject *obj)
{
    obj->gob_objectLoadData = SCRIPT_GraphicsWithNumber(iScriptFuncValue);
    return script;
}

/* 0x0CAFC
   Script function 3 (b field): acc = field of the parent, or of the creator when not linked; -1 without both. */
byte *SCRIPT_GetFieldFromParent(byte *script, GXObject *obj)
{
    GXObject *parent;

    parent = obj->gob_parent != NULL ? obj->gob_parent : pScriptCreator;
    iScriptFuncValue = parent != NULL ? GOB_GetField(parent, *script) : -1;
    return script + 1;
}

/* 0x0CBA0
   Script function 4 (no arguments): acc = graphics number -> GXLoadObject pointer. Unused. */
byte *SCRIPT_LookupObjectData(byte *script, GXObject *obj)
{
    iScriptFuncValue = SCRIPT_NumberOfGraphics(GOB_GetTableGraphics((ushort)iScriptFuncValue));
    return script;
}

/* 0x0CC10
   Script function 5 (no arguments): runs the init function of the type again. Unused. */
byte *SCRIPT_InitObject(byte *script, GXObject *obj)
{
    GOB_ExecInitFunc(obj, 0);
    return script;
}

/* 0x0CC64
   Script function 6 (no arguments): unlinks and removes the object; its children stay, without parent. */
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
            for (; child->gob_sibling != obj; child = child->gob_sibling) {
            }
            child->gob_sibling = obj->gob_sibling;
        }
        obj->gob_parent = NULL;
        obj->gob_sibling = NULL;
    }
    other = obj->gob_child;
    if (other != NULL) {
        for (; other != NULL; other = other->gob_sibling) {
            other->gob_parent = NULL;
        }
        obj->gob_child = NULL;
    }
    GOB_RemoveAnyObject(obj);
    if (iDebugLevel > 1) {
        DEBUG_Printf("REMOVING OBJECT\n");
    }
    return script;
}

/* 0x0CD44
   Script function 7 (b table, b index): linked: position = hot spot of the parent. Not linked: own position
   (the creator's, after CREATE) plus the hot spot of the creator. */
byte *SCRIPT_MoveToParentHotSpot(byte *script, GXObject *obj)
{
    int x;
    int y;

    if (obj->gob_parent == NULL) {
        if (GOB_GetHotSpot(pScriptCreator, script[0], script[1], &x, &y) != 0) {
            obj->gob_xpos += x;
            obj->gob_ypos += y;
        }
    }
    else if (GOB_GetHotSpot(obj->gob_parent, script[0], script[1], &x, &y) != 0) {
        obj->gob_xpos = x;
        obj->gob_ypos = y;
    }
    return script + 2;
}

/* 0x0CE38
   Script function 8 (no arguments): acc = player x - own x (of the root parent), 16.16: negative = Gex is on
   the left. */
byte *SCRIPT_TrackGXPositionX(byte *script, GXObject *obj)
{
    GXObject *root;

    for (root = obj; root->gob_parent != NULL; root = root->gob_parent) {
    }
    iScriptFuncValue = pPlayer->gob_xpos - root->gob_xpos;
    return script;
}

/* 0x0CEC0
   Script function 9 (i range): acc = UTL_Rand() % range. */
byte *SCRIPT_Random(byte *script, GXObject *obj)
{
    int range;

    range = SCRIPT_ReadInt32(&script);
    iScriptFuncValue = UTL_Rand() % range;
    return script;
}

/* 0x0CF20
   Script function 10 (no arguments): acc = player y - own y (of the root parent). */
byte *SCRIPT_TrackGXPositionY(byte *script, GXObject *obj)
{
    GXObject *root;

    for (root = obj; root->gob_parent != NULL; root = root->gob_parent) {
    }
    iScriptFuncValue = pPlayer->gob_ypos - root->gob_ypos;
    return script;
}

/* 0x0CFA4
   Script function 11 (b field): copies the field to all children. */
byte *SCRIPT_CopyFieldToChildren(byte *script, GXObject *obj)
{
    GXObject *child;
    byte field;
    int value;

    field = *script;
    value = GOB_GetField(obj, field);
    for (child = obj->gob_child; child != NULL; child = child->gob_sibling) {
        GOB_SetField(child, field, value);
    }
    return script + 1;
}

/* 0x0D010
   Script function 12 (no arguments): becomes a child of the creator, at offset 0, 0. The position of a child
   is relative to its parent. */
byte *SCRIPT_LinkObject(byte *script, GXObject *obj)
{
    GXObject *last;

    obj->gob_xpos = 0;
    obj->gob_ypos = 0;
    obj->gob_parent = pScriptCreator;
    last = pScriptCreator->gob_child;
    if (last == NULL) {
        pScriptCreator->gob_child = obj;
        return script;
    }
    for (; last->gob_sibling != NULL; last = last->gob_sibling) {
    }
    last->gob_sibling = obj;
    obj->gob_sibling = NULL;
    return script;
}

/* 0x0D0AC
   Script function 13 (b field): copies the field to the topmost parent. */
byte *SCRIPT_CopyFieldToRoot(byte *script, GXObject *obj)
{
    GXObject *root;

    for (root = obj; root->gob_parent != NULL; root = root->gob_parent) {
    }
    GOB_SetField(root, *script, GOB_GetField(obj, *script));
    return script + 1;
}

/* 0x0D118
   Script function 14 (b field): copies the field to the parent. */
byte *SCRIPT_CopyFieldToParent(byte *script, GXObject *obj)
{
    if (obj->gob_parent != NULL) {
        GOB_SetField(obj->gob_parent, *script, GOB_GetField(obj, *script));
    }
    return script + 1;
}

/* 0x0D17C
   Script function 15 (no arguments): leaves the parent; the position becomes absolute. */
byte *SCRIPT_UnlinkObject(byte *script, GXObject *obj)
{
    GXObject *child;
    GXObject *parent;

    if (obj->gob_parent != NULL) {
        child = obj->gob_parent->gob_child;
        if (iDebugLevel > 1) {
            DEBUG_Printf("UNLINK OBJECT\n");
        }
        if (child == obj) {
            obj->gob_parent->gob_child = obj->gob_sibling;
        }
        else {
            for (; child->gob_sibling != obj; child = child->gob_sibling) {
            }
            child->gob_sibling = obj->gob_sibling;
        }
        for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
            obj->gob_xpos += parent->gob_xpos;
            obj->gob_ypos += parent->gob_ypos;
        }
        obj->gob_parent = NULL;
    }
    return script;
}

/* 0x0D294
   Script function 16 (no arguments): dissolves into static with children and siblings, then removes them
   (unless OB2_REZ_KEEP); the usual death of enemies. */
byte *SCRIPT_RezOut(byte *script, GXObject *obj)
{
    RezOutAll(obj);
    return script;
}

/* 0x0D2E0
   Script function 17 (b n): 0 ScriptObjDoit, 1 PowerUpDoit, 2 PlatformDoit, 3 ScriptPathObjDoit. */
byte *SCRIPT_SetDoitRoutine(byte *script, GXObject *obj)
{
    obj->gob_doitFunc = apfnScriptDoits[*script];
    return script + 1;
}

/* 0x0D334
   Script function 18 (b n): 0 ScriptObjClid, 1 PowerUpClid (can be eaten), 2 PlatformClid, 3
   ScriptPlatformClid. */
byte *SCRIPT_SetClidRoutine(byte *script, GXObject *obj)
{
    obj->gob_clidFunc = apfnScriptClids[*script];
    return script + 1;
}

/* 0x0D388
   Script function 22 (b n): 0 ScriptObjDraw, 1 GOB_DrawWithParentOffset (scaled and turned), 2 BurningObjDraw. */
byte *SCRIPT_SetDrawRoutine(byte *script, GXObject *obj)
{
    obj->gob_drawFunc = apfnScriptDraws[*script];
    return script + 1;
}

/* 0x0D3DC
   Script function 19 (no arguments): flips block switch acc (1-3): all tiles of that group in the map become
   their alternate block. */
byte *SCRIPT_SwitchBlocks(byte *script, GXObject *obj)
{
    RM_Map *map;
    RM_Screen *screen;
    M1Block *block;
    ushort *plot;
    int switchNo;
    int s;
    int row;
    int column;

    switchNo = iScriptFuncValue;
    switch (switchNo) {
    case 1:
        bBlockSwitch1 = !bBlockSwitch1;
        nBlockSwitch1Flips++;
        break;
    case 2:
        bBlockSwitch2 = !bBlockSwitch2;
        nBlockSwitch2Flips++;
        break;
    case 3:
        bBlockSwitch3 = !bBlockSwitch3;
        nBlockSwitch3Flips++;
        break;
    default:
        DEBUG_Printf("ERROR:Bad Switch Number #%d\n", switchNo);
        return script;
    }
    /* All cells of every map screen */
    map = pLevData->lvl_map;
    for (s = 0; s < map->rmp_screensAcross * map->rmp_screensDown; s++) {
        screen = map->rmp_screens[s];
        if (screen == NULL) {
            continue;
        }
        for (row = 0; row < SCREEN_TILES; row++) {
            for (column = 0; column < SCREEN_TILES; column++) {
                plot = &screen->rms_Rows[row].rmr_plots[column];
                block = BLOCK_AT(pLevData->lvl_blocks, *plot);
                if ((int)TIL_SWITCH(aTileAttributes[block->blk_attributeID].til_flags) == switchNo) {
                    *plot = block->blk_alternateID;
                }
            }
        }
    }
    return script;
}

/* 0x0D618
   Script function 20 (no arguments): acc = 1 / -1 when Gex is below and within 16 px of the diagonal to the
   right / left, else 0. */
byte *SCRIPT_TrackGXDiag(byte *script, GXObject *obj)
{
    int dx;
    int dy;

    dx = pPlayer->gob_xpos - obj->gob_xpos;
    dy = pPlayer->gob_ypos - obj->gob_ypos;
    iScriptFuncValue = 0;
    if (dy > 0) {
        if (dx - dy > GEX_POS(-16) && dx - dy < GEX_POS(16)) {
            iScriptFuncValue = 1;
        }
        else if (dx + dy > GEX_POS(-16) && dx + dy < GEX_POS(16)) {
            iScriptFuncValue = -1;
        }
    }
    return script;
}

/* 0x0D6E8
   Script function 21 (b layer): moves the object to another draw layer. */
byte *SCRIPT_SetDisplayPriority(byte *script, GXObject *obj)
{
    GOB_SetObjectDisplayPriority(obj, *script);
    return script + 1;
}

/* 0x0D748
   Script function 23 (b type): collision type (OB_CLD_xxx >> 8); 0 = none. */
byte *SCRIPT_SetCollisionType(byte *script, GXObject *obj)
{
    CLD_SetObjectCollisionType(obj, *script);
    obj->gob_flags &= ~OB_CLDTYPE_MASK;
    obj->gob_flags |= OB_CLDTYPE(*script);
    return script + 1;
}

/* 0x0D7B4
   Script function 24 (no arguments): acc = x movement of this tick. */
byte *SCRIPT_GetXDir(byte *script, GXObject *obj)
{
    iScriptFuncValue = obj->gob_xpos - obj->gob_xold;
    return script;
}

/* 0x0D800
   Script function 25 (no arguments): acc = type of the object that hit this one, -1 if none. */
byte *SCRIPT_GetCLIDObjType(byte *script, GXObject *obj)
{
    if (obj->gob_pgobClidWith == NULL) {
        iScriptFuncValue = -1;
        return script;
    }
    iScriptFuncValue = obj->gob_pgobClidWith->gob_type;
    return script;
}

/* 0x0D868
   Script function 26 (b field): acc = field of the object that hit this one. */
byte *SCRIPT_GetCLIDObjField(byte *script, GXObject *obj)
{
    iScriptFuncValue = GOB_GetField(obj->gob_pgobClidWith, *script);
    return script + 1;
}

/* 0x0D8C0
   Script function 27 (no arguments): draws the object behind its parent (or creator). */
byte *SCRIPT_DisplayBehindParent(byte *script, GXObject *obj)
{
    if (obj->gob_parent == NULL) {
        GOB_PutObjectBehindObject(obj, pScriptCreator);
        return script;
    }
    GOB_PutObjectBehindObject(obj, obj->gob_parent);
    return script;
}

/* 0x0D93C
   Script function 28 (no arguments): debug output of acc. */
byte *SCRIPT_PrintWorkRegister(byte *script, GXObject *obj)
{
    if (iDebugLevel > 1) {
        DEBUG_Printf("Work Register : 0x%x\n", iScriptFuncValue);
    }
    return script;
}

/* 0x0D9C4
   Script function 29 (no arguments): score popup with acc points (negative = lives). Unused. */
byte *SCRIPT_AddVisualScore(byte *script, GXObject *obj)
{
    GOB_AddScorePopup(obj, iScriptFuncValue, 0, 0);
    return script;
}

/* 0x0DA28
   Script function 45 (no arguments): score popup with the points of the object type (gdat_points). */
byte *SCRIPT_AddScoreFromTable(byte *script, GXObject *obj)
{
    GOB_AddObjectScore(obj, 0, 0);
    return script;
}

/* 0x0DA8C
   Script function 30 (no arguments): starts following the path in the start values. */
byte *SCRIPT_InitPath(byte *script, GXObject *obj)
{
    GOB_InitPath((Platform *)obj);
    return script;
}

/* 0x0DAD8
   Script function 31 (no arguments): appears out of static. */
byte *SCRIPT_RezIn(byte *script, GXObject *obj)
{
    RezInObject(obj);
    return script;
}

/* 0x0DB24
   Script function 32 (b n): 0 normal boxes, 1 turned by gob_angle, 2 funky angle. */
byte *SCRIPT_SetCLIDCheckRoutine(byte *script, GXObject *obj)
{
    obj->gob_pCheckClidFunc = apfnScriptClidChecks[*script];
    return script + 1;
}

/* 0x0DB7C
   Script function 33 (no arguments): puts the foot hot spot on the nearest ground within 32 px. Unused. */
byte *SCRIPT_SnapToContour(byte *script, GXObject *obj)
{
    int dist;
    int spotX;
    int spotY;

    if (GOB_GetHotSpot(obj, HS_ATTACK, 0, &spotX, &spotY) != 0) {
        obj->gob_xpos += spotX;
        obj->gob_ypos += spotY;
        dist = GOB_GetNearestContourDist(pLevData, obj);
        if (dist > -TILE_SIZE && dist < TILE_SIZE) {
            obj->gob_ypos += dist;
        }
        obj->gob_xpos -= spotX;
        obj->gob_ypos -= spotY;
        obj->gob_oldContourDist = GEX_POS(0x7fff);
    }
    return script;
}

/* 0x0DC78
   Script function 34 (b a, b b): acc = field a - field b. */
byte *SCRIPT_SubFields(byte *script, GXObject *obj)
{
    iScriptFuncValue = GOB_GetField(obj, *script) - GOB_GetField(obj, script[1]);
    return script + 2;
}

/* 0x0DCD8
   Script function 35 (no arguments): Toxic Turtle: one tick of the cut neck attack, used by no level. */
byte *SCRIPT_TurtleHeadAttack(byte *script, GXObject *obj)
{
    iScriptFuncValue = TurtleHeadAttack(obj);
    return script;
}

/* 0x0DD34
   Script function 36 (no arguments): breaks the 3x3 block at the position. */
byte *SCRIPT_BreakTiles(byte *script, GXObject *obj)
{
    M1_BreakTilesAt(obj->gob_xpos, obj->gob_ypos);
    return script;
}

/* 0x0DD88
   Script function 37 (i hue, i saturation, i value): recolours the object: hue shift in degrees, saturation
   and value in percent (+ or -). */
byte *SCRIPT_AdjustPlut(byte *script, GXObject *obj)
{
    int hue;
    int saturation;
    int value;
    GXObFrame *frame;
    hue = SCRIPT_ReadInt32(&script);
    saturation = SCRIPT_ReadInt32(&script);
    value = SCRIPT_ReadInt32(&script);
    frame = GOB_GetFrameNoFallback(obj);
    if (frame != NULL && frame->gxfrm_images != NULL && frame->gxfrm_images[0] != NULL) {
        obj->gob_plut = obj->gob_workPLUT;
        UTL_AdjustPLUT(frame->gxfrm_images[0]->gximg_plut, obj->gob_plut, hue, saturation, value);
    }
    return script;
}

/* 0x0DE44
   Script function 38 (b n): acc >>= n (signed). */
byte *SCRIPT_ShiftRight(byte *script, GXObject *obj)
{
    iScriptFuncValue >>= *script;
    return script + 1;
}

/* 0x0DE9C
   Script function 39 (i dx, i dy): acc = tile attribute number at an offset in pixels. */
byte *SCRIPT_GetTileAttribute(byte *script, GXObject *obj)
{
    int dx;
    int dy;

    dx = SCRIPT_ReadInt32(&script);
    dy = SCRIPT_ReadInt32(&script);
    iScriptFuncValue = M1_GetAttributeAt(pLevData, obj->gob_xpos + GEX_POS(dx), obj->gob_ypos + GEX_POS(dy));
    return script;
}

/* 0x0DF2C
   Script function 40 (b level): acc = abLevelProgress of the level: bit 1 open, bit 2 finished. */
byte *SCRIPT_GetLevelStatus(byte *script, GXObject *obj)
{
    iScriptFuncValue = (uint)abLevelProgress[*script];
    return script + 1;
}

/* 0x0DF88
   Script function 41 (no arguments): splash at the water surface above the object. */
byte *SCRIPT_MakeSplash(byte *script, GXObject *obj)
{
    GOB_MakeSplash(obj);
    return script;
}

/* 0x0DFD8
   Script function 42 (w sound): sound at the object, volume 96. */
byte *SCRIPT_PlaySound(byte *script, GXObject *obj)
{
    GOB_MakeSoundDefault(obj, SCRIPT_ReadUInt16(&script));
    return script;
}

/* 0x0E030
   Script function 43 (w sound, b volume): sound at the object at volume/4 (halved here and again in
   GOB_MakeSoundHalfVolume). */
byte *SCRIPT_PlaySoundWithVolume(byte *script, GXObject *obj)
{
    int snd;

    snd = SCRIPT_ReadUInt16(&script);
    GOB_MakeSoundHalfVolume(obj, snd, *script / 2);
    return script + 1;
}

/* 0x0E0A0
   Script function 44 (w sound, b volume): sound at volume/2, same loudness everywhere. */
byte *SCRIPT_PlaySoundNoPosition(byte *script, GXObject *obj)
{
    int snd;

    snd = SCRIPT_ReadUInt16(&script);
    SND_PlaySound2D(snd, *script / 2);
    return script + 1;
}

/* 0x0E10C
   Script function 46 (b field): stores a pointer to the creator in the field, for GetLinkField / PutLinkField. */
byte *SCRIPT_LinkObject2(byte *script, GXObject *obj)
{
    GOB_SetField(obj, *script, SCRIPT_NumberOfObject(pScriptCreator));
    return script + 1;
}

/* 0x0E160
   Script function 47 (no arguments): draws the object now; a script can draw itself several times a tick
   (menus, bonus stage texts). */
byte *SCRIPT_DrawObject(byte *script, GXObject *obj)
{
    GOB_DisplayObjectScaleAndRotate(obj);
    return script;
}

/* 0x0E1B0
   Script function 48 (no arguments): whack star between the two objects of the current collision event.
   Unused. */
byte *SCRIPT_WhackWhack(byte *script, GXObject *obj)
{
    EFECT_AddWhackBetween(obj, pScriptClidArg);
    return script;
}

/* 0x0E20C
   Script function 49 (b field): acc %= field. */
byte *SCRIPT_ModWorkField(byte *script, GXObject *obj)
{
    iScriptFuncValue %= GOB_GetField(obj, *script);
    return script + 1;
}

/* 0x0E278
   Script function 50 (b field): acc += field. */
byte *SCRIPT_AddWorkField(byte *script, GXObject *obj)
{
    iScriptFuncValue += GOB_GetField(obj, *script);
    return script + 1;
}

/* 0x0E2D4
   Script function 51 (b field): acc -= field. */
byte *SCRIPT_SubWorkField(byte *script, GXObject *obj)
{
    iScriptFuncValue -= GOB_GetField(obj, *script);
    return script + 1;
}

/* 0x0E330
   Script function 52 (no arguments): acc = own graphics pointer. */
byte *SCRIPT_GetObjectLoadData(byte *script, GXObject *obj)
{
    iScriptFuncValue = SCRIPT_NumberOfGraphics(obj->gob_objectLoadData);
    return script;
}

/* 0x0E380
   Script function 78 (no arguments): numbers 78-85: prints an error. */
byte *SCRIPT_notImplemented(byte *script, GXObject *obj)
{
    DEBUG_Printf("ERROR: Attempt to call non-implemented script function.\nProbably need new code\n");
    return script;
}

/* 0x0E424
   Script function 53 (b situation): lets Gex talk about a voice situation (SND_VoiceAddSituation). */
byte *SCRIPT_AddVoiceEntries(byte *script, GXObject *obj)
{
    SND_VoiceAddSituation(*script);
    return script + 1;
}

/* 0x0E47C
   Script function 54 (b situation): SND_VoicePlay. */
byte *SCRIPT_PlayVoice(byte *script, GXObject *obj)
{
    SND_VoicePlay(*script);
    return script + 1;
}

/* 0x0E4D0
   Script function 55 (b situation): only this situation may speak from now on. */
byte *SCRIPT_ForceVoiceSituation(byte *script, GXObject *obj)
{
    SND_VoiceSetSituation(*script);
    return script + 1;
}

/* 0x0E52C
   Script function 56 (no arguments): acc = 1 when the forced situation is loaded. */
byte *SCRIPT_ForcedVoiceSituationReady(byte *script, GXObject *obj)
{
    iScriptFuncValue = SND_VoiceSituationReady();
    return script;
}

/* 0x0E590
   Script function 57 (no arguments): acc = 1 when no voice plays. Unused. */
byte *SCRIPT_VoiceFinished(byte *script, GXObject *obj)
{
    iScriptFuncValue = SND_VoiceIsIdle();
    return script;
}

/* 0x0E5E8
   Script function 58 (b situation): voice line when Gex is within 60 x 40 px on the side the object does not
   look at. */
byte *SCRIPT_PlayVoiceIfGexSeesMe(byte *script, GXObject *obj)
{
    GXObject *parent;
    int origX;
    int origY;

    /* Position relative to the parents -> position in the level */
    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    for (parent = obj->gob_parent; parent != NULL; parent = parent->gob_parent) {
        obj->gob_xpos += parent->gob_xpos;
        obj->gob_ypos += parent->gob_ypos;
    }
    GOB_PlayVoiceIfGexSeesMe(obj, *script);
    if (obj->gob_parent != NULL) {
        obj->gob_xpos = origX;
        obj->gob_ypos = origY;
    }
    return script + 1;
}

/* 0x0E6B8
   Script function 59 (no arguments): forgets the camera checkpoint of this level. */
byte *SCRIPT_ClearMidPoint(byte *script, GXObject *obj)
{
    M1_ClearPlayingLevelCheckpoint();
    return script;
}

/* 0x0E708
   Script function 60 (no arguments): ends ForceVoiceSituation. */
byte *SCRIPT_UnforceVoiceSituation(byte *script, GXObject *obj)
{
    SND_VoiceClearSituation();
    return script;
}

/* 0x0E760
   Script function 61 (w ticks, b r0, b r1, b g0, b g1, b b0, b b1): fades the screen (PAL_StartFade); 0,255 =
   normal, 0,0 = black. */
byte *SCRIPT_AdjustScreenPalette(byte *script, GXObject *obj)
{
    int ticks;

    ticks = SCRIPT_ReadUInt16(&script);
    PAL_StartFade(ticks, script[0], script[1], script[2], script[3], script[4], script[5]);
    return script + 6;
}

/* 0x0E830
   Script function 62 (w global): acc = element acc of a global array. */
byte *SCRIPT_GetGlobalArrayValue(byte *script, GXObject *obj)
{
    iScriptFuncValue = SCRIPT_GetArrayElement(SCRIPT_ReadUInt16(&script), iScriptFuncValue);
    return script;
}

/* 0x0E8A4
   Script function 63 (no arguments): frame group = acc. */
byte *SCRIPT_SetFrameGroup(byte *script, GXObject *obj)
{
    obj->gob_currentFrameGroup = iScriptFuncValue;
    return script;
}

/* 0x0E8F0
   Script function 64 (no arguments): frame index = acc. */
byte *SCRIPT_SetFrameIndex(byte *script, GXObject *obj)
{
    obj->gob_currentFrameIndex = iScriptFuncValue;
    return script;
}

/* The object whose address is in a field, stored by SCRIPT_LinkObject2 */
static GXObject *SCRIPT_GetLinkedObject(GXObject *obj, int field)
{
    return SCRIPT_ObjectWithNumber(GOB_GetField(obj, field));
}

/* 0x0E93C
   Script function 65 (b link, b field, i value): field of the object whose pointer is in field link = value.
   Unused. */
byte *SCRIPT_SetLinkField(byte *script, GXObject *obj)
{
    GXObject *linked;
    int field;

    linked = SCRIPT_GetLinkedObject(obj, script[0]);
    field = script[1];
    script += 2;
    GOB_SetField(linked, field, SCRIPT_ReadInt32(&script));
    return script;
}

/* 0x0E9B4
   Script function 66 (b link, b field): acc = field of the linked object. */
byte *SCRIPT_GetLinkField(byte *script, GXObject *obj)
{
    iScriptFuncValue = GOB_GetField(SCRIPT_GetLinkedObject(obj, script[0]), script[1]);
    return script + 2;
}

/* 0x0EA10
   Script function 67 (b link, b field): field of the linked object = acc. */
byte *SCRIPT_PutLinkField(byte *script, GXObject *obj)
{
    GOB_SetField(SCRIPT_GetLinkedObject(obj, script[0]), script[1], iScriptFuncValue);
    return script + 2;
}

/* 0x0EA6C
   Script function 68 (b offset, b field): prints the text whose address is in the field, with this object as
   font. Unused. */
byte *SCRIPT_PrintWithFont(byte *script, GXObject *obj)
{
    TXT_DrawObjectFontString(obj->gob_xpos, obj->gob_ypos, *script, 0, OBT_SCENERY, -1,
                             obj->mb_text != NULL ? obj->mb_text : "", (MenuItem *)obj, TEXT_COLOUR_NORMAL);
    return script + 2;
}

/* 0x0EAF4
   Script function 69 (no arguments): PlayerKill. */
byte *SCRIPT_KillPlayer(byte *script, GXObject *obj)
{
    PlayerKill();
    return script;
}

/* 0x0EB44
   Script function 70 (no arguments): gives Gex the remote in acc (level << 8 | kind). */
byte *SCRIPT_CollectAnItem(byte *script, GXObject *obj)
{
    PlayerAddHeldRemote(iScriptFuncValue);
    return script;
}

/* 0x0EB9C
   Script function 71 (b pad): forgets the buttons of a pad. Unused. */
byte *SCRIPT_ClearController(byte *script, GXObject *obj)
{
    byte *held;
    byte *pressed;
    int n;

    /* This version has the buttons of one pad only. The last three buttons stay */
    held = (byte *)&abPadHeld + script[0] * PAD_BUTTONS_SIZE;
    pressed = (byte *)&abPadPressed + script[0] * PAD_BUTTONS_SIZE;
    for (n = 0; n < (int)sizeof(PadButtons); n++) {
        held[n] = 0;
        pressed[n] = 0;
    }
    uPadState = 0;
    return script + 1;
}

/* 0x0EDD8
   Script function 72 (b offset): prints acc with 3 digits, with this object as font. */
byte *SCRIPT_PrintNumWithFont(byte *script, GXObject *obj)
{
    char hundreds;
    char tens;
    char text[4];

    /* Spaces in place of leading zeros */
    hundreds = iScriptFuncValue / 100;
    tens = iScriptFuncValue / 10 % 10;
    text[0] = hundreds != 0 ? hundreds + '0' : ' ';
    text[1] = tens != 0 || text[0] != ' ' ? tens + '0' : ' ';
    text[2] = iScriptFuncValue % 10 + '0';
    text[3] = '\0';
    TXT_DrawObjectFontString(obj->gob_xpos, obj->gob_ypos, script[0], 0, OBT_SCENERY, -1, text, (MenuItem *)obj,
                             TEXT_COLOUR_NORMAL);
    return script + 1;
}

/* 0x0EF08
   Script function 73 (no arguments): acc = level -> state of its remote: 0 not taken, 1 taken, 2 carried. */
byte *SCRIPT_GetRemoteStatus(byte *script, GXObject *obj)
{
    iScriptFuncValue = M1_GetLevelRemoteState(iScriptFuncValue);
    return script;
}

/* 0x0EF68
   Script function 74 (b group, b index, i minX, i minY, i maxX, i maxY, b spot x4, b unused): stretches a
   frame between four hot spots. Unused. */
byte *SCRIPT_CelToQuad(byte *script, GXObject *obj)
{
    GXObject *base;
    int quadX[4];
    int quadY[4];
    int minX;
    int minY;
    int maxX;
    int maxY;
    int spotX;
    int spotY;
    int group;
    int index;
    int oldGroup;
    int oldIndex;
    int i;

    group = script[0];
    index = script[1];
    script += 2;
    minX = SCRIPT_ReadInt32(&script);
    minY = SCRIPT_ReadInt32(&script);
    maxX = SCRIPT_ReadInt32(&script);
    maxY = SCRIPT_ReadInt32(&script);
    for (i = 0; i < 4; i++) {
        if (GOB_GetHotSpot(obj, script[i], 0, &spotX, &spotY) != 0) {
            base = obj->gob_parent != NULL ? obj->gob_parent : obj;
            quadX[i] = min(max(base->gob_xpos + spotX, minX), maxX) - iCameraX;
            quadY[i] = min(max(base->gob_ypos + spotY, minY), maxY) - iCameraY;
        }
    }
    oldGroup = obj->gob_currentFrameGroup;
    oldIndex = obj->gob_currentFrameIndex;
    obj->gob_currentFrameGroup = group;
    obj->gob_currentFrameIndex = index;
    GOB_DisplayCelToQuad(obj, 0, quadX[0], quadY[0], quadX[1], quadY[1], quadX[2], quadY[2], quadX[3], quadY[3]);
    obj->gob_currentFrameGroup = oldGroup;
    obj->gob_currentFrameIndex = oldIndex;
    return script + 5;
}

/* 0x0F234
   Script function 75 (no arguments): acc = frame group of the parent, -1 without. Unused. */
byte *SCRIPT_GetParentGroup(byte *script, GXObject *obj)
{
    if (obj->gob_parent == NULL) {
        iScriptFuncValue = -1;
        return script;
    }
    iScriptFuncValue = obj->gob_parent->gob_currentFrameGroup;
    return script;
}

/* 0x0F2A0
   Script function 76 (no arguments): acc = frame index of the parent, -1 without. Unused. */
byte *SCRIPT_GetParentIndex(byte *script, GXObject *obj)
{
    if (obj->gob_parent == NULL) {
        iScriptFuncValue = -1;
        return script;
    }
    iScriptFuncValue = obj->gob_parent->gob_currentFrameIndex;
    return script;
}

/* 0x0F30C
   Script function 77 (i dx, i dy): acc = 1 when there is ground in the tile at an offset in pixels. */
byte *SCRIPT_CheckContour(byte *script, GXObject *obj)
{
    int x;
    int y;
    M1Block *block;

    x = obj->gob_xpos + GEX_POS(SCRIPT_ReadInt32(&script));
    y = obj->gob_ypos + GEX_POS(SCRIPT_ReadInt32(&script));
    block = GOB_GetBlockAddress(pLevData, x, y);
    iScriptFuncValue = HAS_SURFACE(block->blk_contourID) &&
                       M1_GetContourHeight(pLevData, block->blk_contourID, GEX_POS_IN_TILE(x)) != 0;
    return script;
}
