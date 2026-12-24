#include "gex.h"

/* 0x41EBE0
   Starts loading a level and returns; call M1_LevelLoadStep until it returns 1, then M1_RelocateLevel
   [OFFICIAL_ALPHA] name verified against alpha 0x8ff4
   3DO alpha (gex_alpha) address: 0x08FF4 */
void M1_LoadLevel(CDIO_Directory *dir, M1Level *lev, int mapFileNo)
{
    /* Clear *lev */
    DEBUG_Printf("M1_LoadLevel\n");
    memset(lev, 0, sizeof(*lev));
    lev->lvl_tiles = aLevelTiles;
    lev->lvl_dir = dir;
    if (bLoadMapOnly == 0) {
        /* Whole level: M1_LevelLoadStep loads the files; mapFileNo is not used */
        iLevelLoadStep = LLS_START;
    }
    else {
        /* Map only: used for the load scene */
        BLOC_LoadBlocks(dir, mapFileNo, &lev->lvl_mapBlk, (void **)&lev->lvl_map);
        iLevelLoadStep = LLS_MAP;
    }
    pszLoadStatus = szEmpty;
    iLoadingLevel = iCurrentLevel;
    DEBUG_Printf("Load Map\n");
}

/* 0x41EC70
   Queues a file of the level directory (E_LEVELFILE); 0 if it is missing: less than one sector */
int M1_LoadLevelFileIfPresent(CDIO_Directory *dir, int fileNo, void *PTR32 **pBlockList, void **pData)
{
    CDIO_File file;

    CDIO_LevFileOpen(dir, &file, fileNo);
    if (file.size < SECTOR_SIZE) {
        DEBUG_Printf("No file %d for this level!\n", fileNo);
        return 0;
    }
    BLOC_LoadBlocks(dir, fileNo, pBlockList, pData);
    return 1;
}

/* 0x41ECD0
   One step of loading a level; call until it returns 1. Each step finishes one thing and starts the next one
   (E_LOADSTEP) */
int M1_LevelLoadStep(M1Level *lev)
{
    void *PTR32 *doneBlocks;
    uint doneData;
    int bLoaded;
    int bReady;
    int track;
    int idleAnims;

    UTL_ReallyRandom(2);
    UTL_ReallyRandom32();
    switch (iLevelLoadStep) {
    case LLS_START:
        DEBUG_Printf("Loading SFX Samples\n");
        bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, LVFILE_SOUNDS, &ppLoadFileBlocks, &pLoadFileData);
        break;
    case LLS_SOUNDS:
        pszLoadStatus = "waiting for sound to load";
        DEBUG_Printf(szFmtLoadStatus, "waiting for sound to load");
        bLoaded = bLoadFilePending;
        if (bLoaded != 0) {
            if (pLoadFileData == NULL) {
                return 0;
            }
            doneBlocks = *ppLoadFileBlocks;
        }
        bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, LVFILE_TILES, &ppLoadFileBlocks, &pLoadFileData);
        if (bLoaded != 0) {
            SND_FinishLoadSounds(doneBlocks);
        }
        break;
    case LLS_TILES:
        pszLoadStatus = "waiting for tiles to load";
        DEBUG_Printf(szFmtLoadStatus, "waiting for tiles to load");
        bLoaded = bLoadFilePending;
        if (bLoaded != 0) {
            if (pLoadFileData == NULL) {
                return 0;
            }
            doneBlocks = *ppLoadFileBlocks;
            doneData = *(uint *)pLoadFileData;
        }
        bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, LVFILE_OBJECTS, &ppLoadFileBlocks, &pLoadFileData);
        if (bLoaded != 0) {
            RM_LoadTextures(doneBlocks, doneData);
        }
        break;
    case LLS_OBJECTS:
        pszLoadStatus = "waiting for preloaded to load";
        if (bLoadFilePending != 0) {
            if (pLoadFileData == NULL) {
                return 0;
            }
            bLoadFilePending = 0;
            GOB_LoadTextures(*ppLoadFileBlocks, *(uint *)pLoadFileData);
        }
        BLOC_LoadBlocks(lev->lvl_dir, LVFILE_MAP, &lev->lvl_mapBlk, (void **)&lev->lvl_map);
        break;
    case LLS_MAP:
        pszLoadStatus = "waiting for level to load";
        if (lev->lvl_map == NULL) {
            return 0;
        }
        /* The title screen forces sound, speech and music on; the saved settings return when it is left */
        if (iLoadingLevel == LV_TITLE) {
            bSavedSfxEnabled = bSfxEnabled;
            bSfxEnabled = 1;
            bSavedVoiceEnabled = bVoiceEnabled;
            bVoiceEnabled = 1;
            bSavedMusicEnabled = bMusicEnabled;
            bMusicEnabled = 1;
        }
        /* Keep the track still playing from the previous level; game over and tally screens use the previous level's
           world */
        if (bLoadMapOnly == 0 && iMusicPlaying == 0) {
            if (iLoadingLevel == LV_GAME_OVER) {
                track = aiGameOverMusicByWorld[LEVEL_WORLD(iPrevLevel)];
            }
            else if (iLoadingLevel == LV_TALLY) {
                track = aiTallyMusicByWorld[LEVEL_WORLD(iPrevLevel)];
            }
            else {
                track = aLevelInfo[iLoadingLevel].music;
            }
            if (track != 0) {
                iLevelMusic = track;
                SND_SetMusicTrack(track);
                iLevelRespawnMusic = aLevelInfo[iLoadingLevel].respawnMusic;
            }
        }
        break;
    case LLS_MUSIC:
        pszLoadStatus = "waiting for music to load";
        if (iLevelMusic != 0 && SND_MusicReady() == 0) {
            return 0;
        }
        if (bLoadMapOnly != 0) {
            break;
        }
        if (bStartDemo != 0) {
            /* The title screen idled: read a recording */
            ASYNC_LoadFileToMem(pRootDirectory, aiDemoFile[iDemoIndex], pDemoLoadCtx, pDemoPlaybackBuffer,
                                DEMO_FILE_SIZE);
            bStartDemo = 0;
            bPlayingDemo = 1;
            break;
        }
        /* Tally screen: lines for the previous world, or one of 3 random sets after a boss */
        if (iLoadingLevel != LV_TALLY) {
            iLevelVoiceSituation = aLevelInfo[iLoadingLevel].voiceSituation;
        }
        else if ((aLevelInfo[LV_TALLY].flags & LVF_BOSS) == 0) {
            iLevelVoiceSituation = aiTallyVoiceByWorld[LEVEL_WORLD(iPrevLevel)];
        }
        else {
            iBossTallyVariant = UTL_ReallyRandom(3);
            iLevelVoiceSituation = aiBossTallyVoice[iBossTallyVariant];
        }
        if (iLevelVoiceSituation != 0) {
            SND_VoiceSetSituation(iLevelVoiceSituation);
            SND_VoiceUpdate();
        }
        break;
    case LLS_SPEECH:
        /* The speech or the demo */
        pszLoadStatus = "waiting for speech to load";
        bReady = 1;
        if (bPlayingDemo != 0) {
            bReady = ASYNC_DoneLoading(pDemoLoadCtx);
        }
        else if (iLevelVoiceSituation != 0) {
            SND_VoiceUpdate();
            bReady = SND_VoiceSituationReady();
        }
        if (bReady == 0) {
            return 0;
        }
        iLevelVoiceSituation = 0;
        if ((aLevelInfo[iLoadingLevel].flags & LVF_NEEDS_GX) != 0) {
            GOB_LoadGXData();
        }
        break;
    case LLS_GEX:
        pszLoadStatus = "waiting for gx to load";
        if (GOB_ResolveLoadObject() == 0) {
            return 0;
        }
        if (bLoadMapOnly == 0) {
            if (iIdleAnimsOverride != 0) {
                idleAnims = iIdleAnimsOverride;
            }
            else if (iLoadingLevel != LV_TALLY) {
                idleAnims = aLevelInfo[iLoadingLevel].idleAnims;
            }
            else if ((aLevelInfo[LV_TALLY].flags & LVF_BOSS) == 0) {
                idleAnims = aiTallyIdleAnimsByWorld[LEVEL_WORLD(iPrevLevel)];
            }
            else {
                idleAnims = aiBossTallyIdleAnims[iBossTallyVariant];
            }
            if (idleAnims != 0) {
                GOB_LoadIdleAnims(idleAnims);
            }
        }
        break;
    case LLS_IDLE_ANIMS:
        pszLoadStatus = "waiting for GX idle to load";
        DEBUG_Printf(szFmtLoadStatus, "waiting for GX idle to load");
        if (GOB_PollIdleAnimsLoad() == 0) {
            return 0;
        }
        break;
    case LLS_FINISHED:
        pszLoadStatus = "finished loading!";
        DEBUG_Printf(szFmtLoadStatus, "finished loading!");
        aLevelInfo[LV_TALLY].flags &= ~LVF_BOSS;
        return 1;
    default:
        return 0;
    }
    iLevelLoadStep++;
    return 0;
}

/* 0x41F2D0
   Turns the block pointers of a loaded map into addresses: screens, object lists, contours, blocks, tiles,
   animations, object graphics */
void M1_RelocateLevel(M1Level *lev)
{
    void *PTR32 *blk;
    RM_Map *map;
    RM_Screen *screen;
    int *introList;
    ObjectIntro *intro;
    ObjectIntro_Wired *wired;
    uint *blockTable;
    void *PTR32 *tilesets;
    uint *tileset;
    uint *entry;
    M1Tile *tile;
    M1TileAnim *tileAnim;
    GXObjecTableEntry *object;
    GXObjectInitData *init;
    int tileNo;
    int i;
    int n;

    for (i = 0; i < NUM_LEVEL_TILES; i++) {
        aLevelTiles[i].mt_image = NULL;
    }
    memset(apTileAnims, 0, sizeof(apTileAnims));
    blk = lev->lvl_mapBlk;
    /* Map header */
    map = BLOC_ResolvePtr(blk, (uint)lev->lvl_map->rmp_sounds);
    lev->lvl_map = map;
    for (i = 0; i < map->rmp_screensAcross * map->rmp_screensDown; i++) {
        if (map->rmp_screens[i] != NULL) {
            screen = BLOC_ResolvePtr(blk, (uint)map->rmp_screens[i]);
            map->rmp_screens[i] = screen;
            screen->rms_InitList = BLOC_ResolvePtr(blk, (uint)screen->rms_InitList);
        }
    }
    /* Object lists and the start values of each object */
    map->rmp_objIntroLists = BLOC_ResolvePtr(blk, (uint)map->rmp_objIntroLists);
    for (i = 0; map->rmp_objIntroLists[i] != NULL; i++) {
        introList = BLOC_ResolvePtr(blk, (uint)map->rmp_objIntroLists[i]);
        map->rmp_objIntroLists[i] = introList;
        /* A list = number of objects, then the entries */
        intro = (ObjectIntro *)(introList + 1);
        for (n = 0; n < introList[0]; n++) {
            wired = BLOC_ResolvePtr(blk, (uint)intro[n].oin_pWired);
            intro[n].oin_pWired = wired;
            for (; wired->type != 0; wired++) {
                if ((wired->type & VALUE_IS_POINTER) != 0) {
                    wired->data = PtrToUint(BLOC_ResolvePtr(blk, wired->data));
                }
            }
        }
    }
    /* Contours (collision shapes), from index 1 */
    lev->lvl_contours = BLOC_ResolvePtr(blk, (uint)map->rmp_contours);
    for (i = 1; lev->lvl_contours[i] != NULL; i++) {
        lev->lvl_contours[i] = BLOC_ResolvePtr(blk, (uint)lev->lvl_contours[i]);
    }
    /* Block table and block animations */
    blockTable = BLOC_ResolvePtr(blk, (uint)map->rmp_blockTable);
    lev->lvl_blocks = BLOC_ResolvePtr(blk, blockTable[0]);
    lev->lvl_blockAnims = BLOC_ResolvePtr(blk, blockTable[1]);
    for (i = 0; lev->lvl_blocks[i] != NULL; i++) {
        lev->lvl_blocks[i] = BLOC_ResolvePtr(blk, (uint)lev->lvl_blocks[i]);
    }
    for (i = 0; lev->lvl_blockAnims[i].ban_blocks != NULL; i++) {
        lev->lvl_blockAnims[i].ban_blocks = BLOC_ResolvePtr(blk, (uint)lev->lvl_blockAnims[i].ban_blocks);
    }
    /* Tilesets: fill aLevelTiles and the tile animations */
    tilesets = BLOC_ResolvePtr(blk, (uint)map->rmp_tilesetList);
    for (i = 0; tilesets[i] != NULL; i++) {
        /* A tileset = pointer to its animations, then number, image, palette and pixel mode of each tile */
        tileset = BLOC_ResolvePtr(blk, (uint)tilesets[i]);
        apTileAnims[i] = BLOC_ResolvePtr(blk, tileset[0]);
        for (entry = tileset + 1; (int)entry[0] > 0; entry += 4) {
            tileNo = entry[0];
            if (tileNo >= NUM_LEVEL_TILES) {
                DEBUG_Printf("Tile out of range!! (%ld), max tiles = %ld\n", tileNo, NUM_LEVEL_TILES);
                exit(EXIT_LOAD_ERROR);
            }
            if (aLevelTiles[tileNo].mt_image != NULL) {
                DEBUG_Printf("-----gTiles[%ld] already filled!\n", tileNo);
            }
            aLevelTiles[tileNo].mt_image = BLOC_ResolvePtr(blk, entry[1]);
            aLevelTiles[tileNo].mt_plut = (ushort *)BLOC_ResolvePtr(blk, entry[2]) + PLUT_HEADER;
            aLevelTiles[tileNo].mt_pixc = entry[3];
            RM_ExtraResolve(aLevelTiles[tileNo].mt_image);
        }
        for (tileAnim = apTileAnims[i]; tileAnim->tan_tiles != NULL; tileAnim++) {
            tileAnim->tan_tiles = BLOC_ResolvePtr(blk, (uint)tileAnim->tan_tiles);
            for (tile = tileAnim->tan_tiles; tile->mt_image != NULL; tile++) {
                tile->mt_image = BLOC_ResolvePtr(blk, (uint)tile->mt_image);
                tile->mt_plut = (ushort *)BLOC_ResolvePtr(blk, (uint)tile->mt_plut) + PLUT_HEADER;
            }
        }
    }
    /* Graphics and start values per object load id */
    map->rmp_objectGroups = BLOC_ResolvePtr(blk, (uint)map->rmp_objectGroups);
    for (i = 0; map->rmp_objectGroups[i] != NULL; i++) {
        map->rmp_objectGroups[i] = BLOC_ResolvePtr(blk, (uint)map->rmp_objectGroups[i]);
        for (object = map->rmp_objectGroups[i]; object->gte_loadData != NULL; object++) {
            object->gte_loadData = GOB_ResolveObjectData(blk, (uint)object->gte_loadData);
            object->gte_initData = BLOC_ResolvePtr(blk, (uint)object->gte_initData);
            for (init = object->gte_initData; init->goid_gobPropertyOffset != 0; init++) {
                if ((init->goid_gobPropertyOffset & VALUE_IS_POINTER) != 0) {
                    init->goid_gobPropertyValue = PtrToUint(BLOC_ResolvePtr(blk, init->goid_gobPropertyValue));
                }
            }
        }
    }
    paObjectLoadDataTable = map->rmp_objectGroups[0];
}

/* 0x41F6F0
   Frees the memory blocks of the level
   [OFFICIAL_ALPHA] alpha 0x9820 = BLOC_FreeBlocks(+CDIO_CloseDirectory); same call slot in end-of-level code
   3DO alpha (gex_alpha) address: 0x09820 */
void M1_UnloadLevel(M1Level *lev)
{
    BLOC_FreeBlocks(lev->lvl_mapBlk);
}

/* 0x41F710
   Animated map blocks: copies the next block of each animation over the block in the map
   [OFFICIAL_ALPHA] evidence: call order in M1_PlayLevel and module order after M1_UnloadLevel
   3DO alpha (gex_alpha) address: 0x09868 */
void M1_ProcessBlockAnims(M1Level *lev)
{
    M1BlockAnim *anim;
    int i;

    for (i = 0; lev->lvl_blockAnims[i].ban_blocks != NULL; i++) {
        anim = &lev->lvl_blockAnims[i];
        anim->ban_timer += anim->ban_speed;
        if (anim->ban_timer > FIXED(1)) {
            anim->ban_timer -= FIXED(1);
            anim->ban_index++;
            if (anim->ban_blocks[anim->ban_index].blk_tileID == BLOCK_ANIM_END) {
                anim->ban_index = 0;
            }
            /* Copy the frame over the block in the block table, so every use of it changes */
            *BLOCK_AT(lev->lvl_blocks, anim->ban_blockID) = anim->ban_blocks[anim->ban_index];
        }
    }
}

/* 0x41F7A0
   Animated tiles: gives the tile the picture and palette of the next frame
   [OFFICIAL_ALPHA] evidence: call order in M1_PlayLevel and module order after M1_UnloadLevel
   3DO alpha (gex_alpha) address: 0x09948 */
void M1_ProcessTileAnims(M1Level *lev)
{
    M1TileAnim *anim;
    M1Tile *tile;
    M1Tile *newTile;
    int i;

    for (i = 0; i < _countof(apTileAnims); i++) {
        if (apTileAnims[i] == NULL) {
            continue;
        }
        for (anim = apTileAnims[i]; anim->tan_tiles != NULL; anim++) {
            anim->tan_timer += anim->tan_speed;
            if (anim->tan_timer > FIXED(1)) {
                anim->tan_timer -= FIXED(1);
                anim->tan_index++;
                /* End of the list */
                if (anim->tan_tiles[anim->tan_index].mt_image == NULL) {
                    anim->tan_index = 0;
                }
                /* Every use of the tile shows the new frame */
                tile = &aLevelTiles[anim->tan_tileID];
                newTile = &anim->tan_tiles[anim->tan_index];
                tile->mt_image = newTile->mt_image;
                tile->mt_plut = newTile->mt_plut;
                tile->mt_pixc = newTile->mt_pixc;
            }
        }
    }
}
