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
        /* Whole level: M1_LevelLoadStep loads parts 1-4; mapFileNo is not used */
        iLevelLoadStep = 0;
    }
    else {
        /* Map only: used for the load scene, part 5 */
        BLOC_LoadBlocks(dir, mapFileNo, &lev->lvl_mapBlk, &lev->lvl_map);
        iLevelLoadStep = 4;
    }
    pszLoadStatus = szEmpty;
    iLoadingLevel = iCurrentLevel;
    DEBUG_Printf("Load Map\n");
}

/* 0x41EC70
   Queues part fileNo of the directory; 0 if the part is missing (under 0x800 bytes) */
int M1_LoadLevelFileIfPresent(CDIO_Directory *dir, int fileNo, void ***pBlockList, void **pData)
{
    CDIO_File file;

    CDIO_LevFileOpen(dir, &file, fileNo);
    if (file.size < 2048) {
        DEBUG_Printf("No file %d for this level!\n", fileNo);
        return 0;
    }
    BLOC_LoadBlocks(dir, fileNo, pBlockList, pData);
    return 1;
}

/* 0x41ECD0
   One step of loading a level; call until it returns 1. Order: sounds, tiles, object textures, map, music,
   speech, Gex, idle animations */
int M1_LevelLoadStep(M1Level *lev)
{
    int bReady;
    uint item;
    int bFinished;
    void **doneBlocks;

    bFinished = 0;
    UTL_ReallyRandom(2);
    UTL_ReallyRandom32();
    switch (iLevelLoadStep) {
    case 0:
        /* start reading part 1 (sound effects); each later step finishes one part and starts the next */
        DEBUG_Printf("Loading SFX Samples\n");
        bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, 1, &ppLoadFileBlocks, &pLoadFileData);
        iLevelLoadStep++;
        return 0;
    case 1:
        /* part 1 read: register the sounds; start part 2 (tiles) */
        pszLoadStatus = "waiting for sound to load";
        DEBUG_Printf(szFmtLoadStatus, "waiting for sound to load");
        if (bLoadFilePending == 0) {
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, 2, &ppLoadFileBlocks, &pLoadFileData);
            iLevelLoadStep++;
            return 0;
        }
        if (pLoadFileData != NULL) {
            bLoadFilePending = 0;
            doneBlocks = *ppLoadFileBlocks;
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, 2, &ppLoadFileBlocks, &pLoadFileData);
            SND_FinishLoadSounds(doneBlocks);
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 2:
        /* part 2 read: upload tile textures; start part 3 (preloaded object graphics) */
        pszLoadStatus = "waiting for tiles to load";
        DEBUG_Printf(szFmtLoadStatus, "waiting for tiles to load");
        if (bLoadFilePending == 0) {
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, 3, &ppLoadFileBlocks, &pLoadFileData);
            iLevelLoadStep++;
            return 0;
        }
        if (pLoadFileData != NULL) {
            bLoadFilePending = 0;
            doneBlocks = *ppLoadFileBlocks;
            item = *(uint *)pLoadFileData;
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir, 3, &ppLoadFileBlocks, &pLoadFileData);
            RM_LoadTextures(doneBlocks, item);
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 3:
        /* part 3 read: upload object textures; start part 4 (map) */
        pszLoadStatus = "waiting for preloaded to load";
        if (bLoadFilePending == 0) {
            BLOC_LoadBlocks(lev->lvl_dir, 4, &lev->lvl_mapBlk, &lev->lvl_map);
            iLevelLoadStep++;
            return 0;
        }
        if (pLoadFileData != NULL) {
            bLoadFilePending = 0;
            GOB_LoadTextures(*ppLoadFileBlocks, *(uint *)pLoadFileData);
            BLOC_LoadBlocks(lev->lvl_dir, 4, &lev->lvl_mapBlk, &lev->lvl_map);
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 4:
        /* map loaded: choose the music */
        pszLoadStatus = "waiting for level to load";
        if (lev->lvl_map != NULL) {
            /* title screen forces sound, speech and music on; the saved settings return when it is left */
            if (iLoadingLevel == LV_TITLE) {
                bSavedSfxEnabled = bSfxEnabled;
                bSfxEnabled = 1;
                bSavedVoiceEnabled = bVoiceEnabled;
                bVoiceEnabled = 1;
                bSavedMusicEnabled = bMusicEnabled;
                bMusicEnabled = 1;
            }
            /* keep the track still playing from the previous level; game over (0x42) and tally (0x44) screens
   use the previous level's world */
            if (bLoadMapOnly == 0 && iMusicPlaying == 0) {
                if (iLoadingLevel == LV_GAME_OVER) {
                    item = aiGameOverMusicByWorld[aLevelInfo[iPrevLevel].flags & 0xf];
                }
                else if (iLoadingLevel == LV_TALLY) {
                    item = aiTallyMusicByWorld[aLevelInfo[iPrevLevel].flags & 0xf];
                }
                else {
                    item = (uint)aLevelInfo[iLoadingLevel].music;
                }
                if (item != 0) {
                    iLevelMusic = item;
                    SND_SetMusicTrack(item);
                    iLevelRespawnMusic = (int)aLevelInfo[iLoadingLevel].respawnMusic;
                }
            }
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 5:
        /* start the level's voice lines, or the demo recording when the title screen idled */
        pszLoadStatus = "waiting for music to load";
        if (iLevelMusic == 0 || SND_MusicReady() != 0) {
            if (bLoadMapOnly == 0) {
                if (bStartDemo == 0) {
                    /* tally screen: lines for the previous world, or one of 3 random sets after a boss (flag
   0x200) */
                    if (iLoadingLevel == LV_TALLY) {
                        if ((aLevelInfo[68].flags & LVF_BOSS) == 0) {
                            iLevelVoiceSituation = aiTallyVoiceByWorld[aLevelInfo[iPrevLevel].flags & 0xf];
                        }
                        else {
                            iBossTallyVariant = UTL_ReallyRandom(3);
                            iLevelVoiceSituation = aiBossTallyVoice[iBossTallyVariant];
                        }
                    }
                    else {
                        iLevelVoiceSituation = (int)aLevelInfo[iLoadingLevel].voiceSituation;
                    }
                    if (iLevelVoiceSituation != 0) {
                        SND_VoiceSetSituation(iLevelVoiceSituation);
                        SND_VoiceUpdate();
                    }
                }
                else {
                    /* demo: read recording file aiDemoFile[iDemoIndex] from the root directory */
                    ASYNC_LoadFileToMem(pRootDirectory, aiDemoFile[iDemoIndex], pDemoLoadCtx, pDemoPlaybackBuffer,
                                        0x3800);
                    bStartDemo = 0;
                    bPlayingDemo = 1;
                }
            }
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 6:
        /* wait for the speech (or demo file), then start the object GX data (flag 0x10) */
        pszLoadStatus = "waiting for speech to load";
        if (bPlayingDemo == 0) {
            bReady = 1;
            if (iLevelVoiceSituation != 0) {
                SND_VoiceUpdate();
                bReady = SND_VoiceSituationReady();
            }
        }
        else {
            bReady = ASYNC_DoneLoading(pDemoLoadCtx);
        }
        if (bReady != 0) {
            iLevelVoiceSituation = 0;
            if ((aLevelInfo[iLoadingLevel].flags & LVF_NEEDS_GX) != 0) {
                GOB_LoadGXData();
            }
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 7:
        /* GX data ready: load Gex's idle animations from the world directory (part aLevelInfo.idleAnims) */
        pszLoadStatus = "waiting for gx to load";
        if (GOB_ResolveLoadObject() != 0) {
            if (bLoadMapOnly == 0) {
                if (iLoadingLevel == LV_TALLY) {
                    if ((aLevelInfo[68].flags & LVF_BOSS) == 0) {
                        item = aiTallyIdleAnimsByWorld[aLevelInfo[iPrevLevel].flags & 0xf];
                    }
                    else {
                        item = aiBossTallyIdleAnims[iBossTallyVariant];
                    }
                }
                else {
                    item = (uint)aLevelInfo[iLoadingLevel].idleAnims;
                }
                /* load (override ? override : item) unless both are 0; "if (false)" is the compiler testing the
   override twice */
                if (iIdleAnimsOverride == 0) {
                    if (item == 0) {
                        iLevelLoadStep++;
                        return 0;
                    }
                }
                else {
                    item = iIdleAnimsOverride;
                }
                GOB_LoadIdleAnims(item);
            }
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 8:
        /* wait for the idle animations */
        pszLoadStatus = "waiting for GX idle to load";
        DEBUG_Printf(szFmtLoadStatus, "waiting for GX idle to load");
        if (GOB_PollIdleAnimsLoad() != 0) {
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 9:
        /* done; clear the tally screen's boss flag */
        bFinished = 1;
        pszLoadStatus = "finished loading!";
        DEBUG_Printf(szFmtLoadStatus, "finished loading!");
        aLevelInfo[68].flags &= ~LVF_BOSS;
    }
    return bFinished;
}

/* 0x41F2D0
   Turns the block pointers of a loaded map into addresses: screens, object lists, contours, blocks, tiles,
   animations, object graphics */
void M1_RelocateLevel(M1Level *lev)
{
    M1Tile *tile;
    RM_Map *map;
    RM_Screen *screen;
    void *ptr;
    void **ppList;
    int *introList;
    ObjectIntro_Wired *table;
    M1Contour **ppContour;
    M1Contour *contour;
    uint *local_EAX_360;
    M1Block **ppBlocks;
    M1BlockAnim *blockAnim;
    M1Block *blocks;
    uint *pNext;
    M1TileAnim *tileAnim;
    CD_UIMAGE *image;
    uint *pEntry;
    int n;
    RM_Screen **ppScreen;
    ObjectIntro *intro;
    M1TileAnim **ppTileAnim;
    uint value;
    int i;

    for (i = 0; i < 700; i++) {
        aLevelTiles[i].mt_image = NULL;
    }
    memset(apTileAnims, 0, sizeof(apTileAnims));
    /* Map header */
    map = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)lev->lvl_map->rmp_sounds);
    ppScreen = map->rmp_screens;
    lev->lvl_map = map;
    for (n = map->rmp_screensAcross * map->rmp_screensDown; n != 0; n--) {
        if (*ppScreen != NULL) {
            screen = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)*ppScreen);
            *ppScreen = screen;
            screen->rms_InitList = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)screen->rms_InitList);
        }
        ppScreen++;
    }
    /* Object lists and the start values of each object (bit 31 = the value is a pointer) */
    ppList = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)lev->lvl_map->rmp_objIntroLists);
    lev->lvl_map->rmp_objIntroLists = ppList;
    for (; *ppList != NULL; ppList++) {
        introList = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)*ppList);
        /* A list = number of objects, then the entries */
        intro = (ObjectIntro *)(introList + 1);
        *ppList = introList;
        for (n = *introList; n != 0; n--) {
            table = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)intro->oin_pWired);
            intro->oin_pWired = table;
            for (; table->type != 0; table++) {
                if ((table->type & 0x80000000) != 0) {
                    table->data = (uint)BLOC_ResolvePtr(lev->lvl_mapBlk, table->data);
                }
            }
            intro++;
        }
    }
    /* Contours (collision shapes), from index 1 */
    ppContour = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)lev->lvl_map->rmp_contours);
    lev->lvl_contours = ppContour;
    ppContour++;
    for (; *ppContour != NULL; ppContour++) {
        contour = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)*ppContour);
        *ppContour = contour;
    }
    /* Block table and block animations */
    local_EAX_360 = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)lev->lvl_map->rmp_blockTable);
    ppBlocks = BLOC_ResolvePtr(lev->lvl_mapBlk, *local_EAX_360);
    lev->lvl_blocks = ppBlocks;
    blockAnim = BLOC_ResolvePtr(lev->lvl_mapBlk, local_EAX_360[1]);
    lev->lvl_blockAnims = blockAnim;
    ppBlocks = lev->lvl_blocks;
    for (blocks = *lev->lvl_blocks; blocks != NULL; blocks = *ppBlocks) {
        blocks = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)*ppBlocks);
        *ppBlocks = blocks;
        ppBlocks++;
    }
    blockAnim = lev->lvl_blockAnims;
    for (blocks = lev->lvl_blockAnims->ban_blocks; blocks != NULL; blocks = blockAnim->ban_blocks) {
        blocks = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)blockAnim->ban_blocks);
        blockAnim->ban_blocks = blocks;
        blockAnim++;
    }
    /* Tilesets: fill aLevelTiles (max 700) and the tile animations */
    local_EAX_360 = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)lev->lvl_map->rmp_tilesetList);
    if (*local_EAX_360 != 0) {
        ppTileAnim = apTileAnims;
        for (; *local_EAX_360 != 0; local_EAX_360++) {
            pNext = BLOC_ResolvePtr(lev->lvl_mapBlk, *local_EAX_360);
            pEntry = pNext + 1;
            tileAnim = BLOC_ResolvePtr(lev->lvl_mapBlk, *pNext);
            *ppTileAnim = tileAnim;
            for (value = *pEntry; (int)value > 0; value = *pEntry) {
                value = *pEntry;
                if ((int)value >= 700) {
                    DEBUG_Printf("Tile out of range!! (%ld), max tiles = %ld\n", value, 700);
                    /* WARNING: Subroutine does not return */
                    exit(10);
                }
                if (aLevelTiles[value].mt_image != NULL) {
                    DEBUG_Printf("-----gTiles[%ld] already filled!\n", value);
                }
                image = BLOC_ResolvePtr(lev->lvl_mapBlk, pEntry[1]);
                aLevelTiles[*pEntry].mt_image = image;
                ptr = BLOC_ResolvePtr(lev->lvl_mapBlk, pEntry[2]);
                /* The palette starts behind a 4 byte header */
                aLevelTiles[*pEntry].mt_plut = (ushort *)((int)ptr + 4);
                aLevelTiles[*pEntry].mt_pixc = pEntry[3];
                RM_ExtraResolve(aLevelTiles[*pEntry].mt_image);
                pEntry += 4;
            }
            for (tileAnim = *ppTileAnim; tileAnim->tan_tiles != NULL; tileAnim++) {
                tile = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)tileAnim->tan_tiles);
                tileAnim->tan_tiles = tile;
                for (; tile->mt_image != NULL; tile++) {
                    image = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)tile->mt_image);
                    tile->mt_image = image;
                    ptr = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)tile->mt_plut);
                    /* The palette starts behind a 4 byte header */
                    tile->mt_plut = (ushort *)((int)ptr + 4);
                }
            }
            ppTileAnim++;
        }
    }
    /* Graphics and start values per object load id */
    ppList = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)lev->lvl_map->rmp_objectGroups);
    lev->lvl_map->rmp_objectGroups = ppList;
    for (; *ppList != NULL; ppList++) {
        local_EAX_360 = BLOC_ResolvePtr(lev->lvl_mapBlk, (uint)*ppList);
        *ppList = local_EAX_360;
        for (; *local_EAX_360 != 0; local_EAX_360 += 2) {
            *local_EAX_360 = (uint)GOB_ResolveObjectData(lev->lvl_mapBlk, *local_EAX_360);
            pEntry = BLOC_ResolvePtr(lev->lvl_mapBlk, local_EAX_360[1]);
            local_EAX_360[1] = (uint)pEntry;
            for (; *pEntry != 0; pEntry += 2) {
                if ((*pEntry & 0x80000000) != 0) {
                    pEntry[1] = (uint)BLOC_ResolvePtr(lev->lvl_mapBlk, pEntry[1]);
                }
            }
        }
    }
    paObjectLoadDataTable = *lev->lvl_map->rmp_objectGroups;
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
    int clock;
    M1BlockAnim *anim;
    M1Block *frame;
    M1Block *dst;
    ushort id2;

    for (anim = lev->lvl_blockAnims; anim->ban_blocks != NULL; anim++) {
        clock = anim->ban_speed + anim->ban_timer;
        anim->ban_timer = clock;
        if (clock > 0x10000) {
            anim->ban_timer = clock - 0x10000;
            anim->ban_index++;
            frame = anim->ban_blocks + anim->ban_index;
            /* 0xffff ends the list: wrap */
            if (frame->blk_tileID == 0xffff) {
                anim->ban_index = 0;
                frame = anim->ban_blocks;
            }
            /* Copy the frame over the block in the block table, so every use of it changes */
            id2 = frame->blk_contourID;
            /* ban_blockID: bits 5 and up = list of 32 blocks, bits 0-4 = block in it */
            dst = (M1Block *)(*(int *)(((int)(anim->ban_blockID & 0xffffffe7U) >> 3) + (int)lev->lvl_blocks) +
                              (anim->ban_blockID & 0x1fU) * 16);
            dst->blk_tileID = frame->blk_tileID;
            dst->blk_contourID = id2;
            id2 = frame->blk_attributeID;
            dst->blk_contour2ID = frame->blk_contour2ID;
            dst->blk_attributeID = id2;
            id2 = frame->blk_alternateID;
            dst->blk_tile2ID = frame->blk_tile2ID;
            dst->blk_alternateID = id2;
            id2 = frame->blk_junk1;
            dst->blk_junk0 = frame->blk_junk0;
            dst->blk_junk1 = id2;
        }
    }
}

/* 0x41F7A0
   Animated tiles: gives the tile the picture and palette of the next frame
   [OFFICIAL_ALPHA] evidence: call order in M1_PlayLevel and module order after M1_UnloadLevel
   3DO alpha (gex_alpha) address: 0x09948 */
void M1_ProcessTileAnims(M1Level *lev)
{
    int value;
    M1TileAnim *anim;
    M1Tile *tile;
    int i;

    for (i = 0; i < 64; i++) {
        anim = apTileAnims[i];
        if (anim != NULL) {
            for (; anim->tan_tiles != NULL; anim++) {
                value = anim->tan_speed + anim->tan_timer;
                anim->tan_timer = value;
                if (value > 0x10000) {
                    anim->tan_timer = value - 0x10000;
                    anim->tan_index++;
                    /* 0 ends the list: wrap */
                    if (anim->tan_tiles[anim->tan_index].mt_image == NULL) {
                        anim->tan_index = 0;
                    }
                    value = anim->tan_tileID;
                    tile = anim->tan_tiles + anim->tan_index;
                    /* Every use of the tile shows the new frame */
                    aLevelTiles[value].mt_image = tile->mt_image;
                    aLevelTiles[value].mt_plut = tile->mt_plut;
                    aLevelTiles[value].mt_pixc = tile->mt_pixc;
                }
            }
        }
    }
}
