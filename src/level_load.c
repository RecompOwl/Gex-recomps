#include "gex.h"

/* 0x41EBE0
   Starts loading a level and returns; call M1_LevelLoadStep until it returns 1, then M1_RelocateLevel
   [OFFICIAL_ALPHA] name verified against alpha 0x8ff4
   3DO alpha (gex_alpha) address: 0x08FF4 */
void M1_LoadLevel(CDIO_Directory *dir, M1Level *lev, int mapFileNo)
{
    int nDwordsLeft;
    uint *pClear;

    /* Clear *lev */
    DEBUG_Printf("M1_LoadLevel\n");
    pClear = (uint *)lev;
    for (nDwordsLeft = 9; nDwordsLeft != 0; nDwordsLeft--) {
        *pClear = 0;
        pClear++;
    }
    lev->lvl_tiles = aLevelTiles;
    lev->lvl_dir = dir;
    if (bLoadMapOnly == 0) {
        /* Whole level: M1_LevelLoadStep loads parts 1-4; mapFileNo is not used */
        iLevelLoadStep = 0;
    }
    else {
        /* Map only: used for the load scene, part 5 */
        BLOC_LoadBlocks(dir,mapFileNo,&lev->lvl_mapBlk,&lev->lvl_map);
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

    CDIO_LevFileOpen(dir,&file,fileNo);
    if (file.size < 0x800) {
        DEBUG_Printf("No file %d for this level!\n",fileNo);
        return 0;
    }
    BLOC_LoadBlocks(dir,fileNo,pBlockList,pData);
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
    switch(iLevelLoadStep) {
    case 0:
        /* start reading part 1 (sound effects); each later step finishes one part and starts the next */
        DEBUG_Printf("Loading SFX Samples\n");
        bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir,1,&ppLoadFileBlocks,&pLoadFileData);
        iLevelLoadStep++;
        return 0;
    case 1:
        /* part 1 read: register the sounds; start part 2 (tiles) */
        pszLoadStatus = "waiting for sound to load";
        DEBUG_Printf(szFmtLoadStatus,"waiting for sound to load");
        if (bLoadFilePending == 0) {
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir,2,&ppLoadFileBlocks,&pLoadFileData);
            iLevelLoadStep++;
            return 0;
        }
        if (pLoadFileData != NULL) {
            bLoadFilePending = 0;
            doneBlocks = *ppLoadFileBlocks;
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir,2,&ppLoadFileBlocks,&pLoadFileData);
            SND_FinishLoadSounds(doneBlocks);
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 2:
        /* part 2 read: upload tile textures; start part 3 (preloaded object graphics) */
        pszLoadStatus = "waiting for tiles to load";
        DEBUG_Printf(szFmtLoadStatus,"waiting for tiles to load");
        if (bLoadFilePending == 0) {
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir,3,&ppLoadFileBlocks,&pLoadFileData);
            iLevelLoadStep++;
            return 0;
        }
        if (pLoadFileData != NULL) {
            bLoadFilePending = 0;
            doneBlocks = *ppLoadFileBlocks;
            item = *(uint *)pLoadFileData;
            bLoadFilePending = M1_LoadLevelFileIfPresent(lev->lvl_dir,3,&ppLoadFileBlocks,&pLoadFileData);
            RM_LoadTextures(doneBlocks,item);
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 3:
        /* part 3 read: upload object textures; start part 4 (map) */
        pszLoadStatus = "waiting for preloaded to load";
        if (bLoadFilePending == 0) {
            BLOC_LoadBlocks(lev->lvl_dir,4,&lev->lvl_mapBlk,&lev->lvl_map);
            iLevelLoadStep++;
            return 0;
        }
        if (pLoadFileData != NULL) {
            bLoadFilePending = 0;
            GOB_LoadTextures(*ppLoadFileBlocks,*(uint *)pLoadFileData);
            BLOC_LoadBlocks(lev->lvl_dir,4,&lev->lvl_mapBlk,&lev->lvl_map);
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
            if ((bLoadMapOnly == 0) && (iMusicPlaying == 0)) {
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
        if ((iLevelMusic == 0) || (bReady = SND_MusicReady(), bReady != 0)) {
            if (bLoadMapOnly == 0) {
                if (bStartDemo == 0) {
                    /* tally screen: lines for the previous world, or one of 3 random sets after a boss (flag
                       0x200) */
                    if (iLoadingLevel == LV_TALLY) {
                        if ((aLevelInfo[0x44].flags & LVF_BOSS) == 0) {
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
                    ASYNC_LoadFileToMem(pRootDirectory,aiDemoFile[iDemoIndex],pDemoLoadCtx,pDemoPlaybackBuffer ,0x3800);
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
        bReady = GOB_ResolveLoadObject();
        if (bReady != 0) {
            if (bLoadMapOnly == 0) {
                if (iLoadingLevel == LV_TALLY) {
                    if ((aLevelInfo[0x44].flags & LVF_BOSS) == 0) {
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
                    if (item == 0) goto LAB_0041f22b;
                }
                else {
                    item = iIdleAnimsOverride;
                }
                GOB_LoadIdleAnims(item);
            }
LAB_0041f22b:
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 8:
        /* wait for the idle animations */
        pszLoadStatus = "waiting for GX idle to load";
        DEBUG_Printf(szFmtLoadStatus,"waiting for GX idle to load");
        bReady = GOB_PollIdleAnimsLoad();
        if (bReady != 0) {
            iLevelLoadStep++;
            return 0;
        }
        break;
    case 9:
        /* done; clear the tally screen's boss flag */
        bFinished = 1;
        pszLoadStatus = "finished loading!";
        DEBUG_Printf(szFmtLoadStatus,"finished loading!");
        aLevelInfo[0x44].flags = aLevelInfo[0x44].flags & ~LVF_BOSS;
    }
    return bFinished;
}

/* 0x41F2D0
   Turns the block pointers of a loaded map into addresses: screens, object lists, contours, blocks, tiles,
   animations, object graphics */
void M1_RelocateLevel(M1Level *lev)
{
    ObjectIntro_Wired *pOVar1;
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
    GXLoadObject *entry;
    uint *pEntry;
    int n;
    M1TileAnim **pClear;
    RM_Screen **ppScreen;
    ObjectIntro *intro;
    M1TileAnim **ppTileAnim;
    M1TileAnim *nextTileAnim;
    void **ppNext;
    uint value;

    tile = aLevelTiles;
    do {
        tile->mt_image = NULL;
        tile++;
    } while (tile < aLevelTiles + 700);
    pClear = apTileAnims;
    for (n = 0x40; n != 0; n--) {
        *pClear = NULL;
        pClear++;
    }
    /* Map header */
    map = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)lev->lvl_map->rmp_sounds);
    ppScreen = map->rmp_screens;
    lev->lvl_map = map;
    for (n = map->rmp_screensAcross * map->rmp_screensDown; n != 0; n--) {
        if (*ppScreen != NULL) {
            screen = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)*ppScreen);
            *ppScreen = screen;
            ptr = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)screen->rms_InitList);
            screen->rms_InitList = ptr;
        }
        ppScreen++;
    }
    /* Object lists and the start values of each object (bit 31 = the value is a pointer) */
    ppList = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)lev->lvl_map->rmp_objIntroLists);
    lev->lvl_map->rmp_objIntroLists = ppList;
    ptr = *ppList;
    while (ptr != NULL) {
        introList = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)*ppList);
        /* A list = number of objects, then the entries */
        intro = (ObjectIntro *)(introList + 1);
        *ppList = introList;
        for (n = *introList; n != 0; n--) {
            table = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)intro->oin_pWired);
            intro->oin_pWired = table;
            value = table->type;
            while (value != 0) {
                if ((table->type & 0x80000000) != 0) {
                    ptr = BLOC_ResolvePtr(lev->lvl_mapBlk,table->data);
                    table->data = (uint)ptr;
                }
                pOVar1 = table + 1;
                table++;
                value = pOVar1->type;
            }
            intro++;
        }
        ppList++;
        ptr = *ppList;
    }
    /* Contours (collision shapes), from index 1 */
    ppContour = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)lev->lvl_map->rmp_contours);
    lev->lvl_contours = ppContour;
    contour = ppContour[1];
    ppContour++;
    while (contour != NULL) {
        contour = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)*ppContour);
        *ppContour = contour;
        contour = ppContour[1];
        ppContour++;
    }
    /* Block table and block animations */
    local_EAX_360 = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)lev->lvl_map->rmp_blockTable);
    ppBlocks = BLOC_ResolvePtr(lev->lvl_mapBlk,*local_EAX_360);
    lev->lvl_blocks = ppBlocks;
    blockAnim = BLOC_ResolvePtr(lev->lvl_mapBlk,local_EAX_360[1]);
    lev->lvl_blockAnims = blockAnim;
    blocks = *lev->lvl_blocks;
    ppBlocks = lev->lvl_blocks;
    while (blocks != NULL) {
        blocks = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)*ppBlocks);
        *ppBlocks = blocks;
        blocks = ppBlocks[1];
        ppBlocks++;
    }
    blocks = lev->lvl_blockAnims->ban_blocks;
    blockAnim = lev->lvl_blockAnims;
    while (blocks != NULL) {
        blocks = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)blockAnim->ban_blocks);
        blockAnim->ban_blocks = blocks;
        blocks = blockAnim[1].ban_blocks;
        blockAnim++;
    }
    /* Tilesets: fill aLevelTiles (max 700) and the tile animations */
    local_EAX_360 = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)lev->lvl_map->rmp_tilesetList);
    if (*local_EAX_360 != 0) {
        ppTileAnim = apTileAnims;
        do {
            pNext = BLOC_ResolvePtr(lev->lvl_mapBlk,*local_EAX_360);
            pEntry = pNext + 1;
            tileAnim = BLOC_ResolvePtr(lev->lvl_mapBlk,*pNext);
            *ppTileAnim = tileAnim;
            value = *pEntry;
            while (0 < (int)value) {
                value = *pEntry;
                if (699 < (int)value) {
                    DEBUG_Printf("Tile out of range!! (%ld), max tiles = %ld\n",value,700);
                    /* WARNING: Subroutine does not return */
                    exit(10);
                }
                if (aLevelTiles[value].mt_image != NULL) {
                    DEBUG_Printf("-----gTiles[%ld] already filled!\n",value);
                }
                image = BLOC_ResolvePtr(lev->lvl_mapBlk,pEntry[1]);
                aLevelTiles[*pEntry].mt_image = image;
                ptr = BLOC_ResolvePtr(lev->lvl_mapBlk,pEntry[2]);
                /* The palette starts behind a 4 byte header */
                aLevelTiles[*pEntry].mt_plut = (ushort *)((int)ptr + 4);
                aLevelTiles[*pEntry].mt_pixc = pEntry[3];
                RM_ExtraResolve(aLevelTiles[*pEntry].mt_image);
                pNext = pEntry + 4;
                pEntry += 4;
                value = *pNext;
            }
            tileAnim = *ppTileAnim;
            tile = tileAnim->tan_tiles;
            while (tile != NULL) {
                tile = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)tileAnim->tan_tiles);
                tileAnim->tan_tiles = tile;
                image = tile->mt_image;
                while (image != NULL) {
                    image = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)tile->mt_image);
                    tile->mt_image = image;
                    ptr = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)tile->mt_plut);
                    /* The palette starts behind a 4 byte header */
                    tile->mt_plut = (ushort *)((int)ptr + 4);
                    image = tile[1].mt_image;
                    tile++;
                }
                nextTileAnim = tileAnim + 1;
                tileAnim++;
                tile = nextTileAnim->tan_tiles;
            }
            pEntry = local_EAX_360 + 1;
            ppTileAnim++;
            local_EAX_360++;
        } while (*pEntry != 0);
    }
    /* Graphics and start values per object load id */
    ppList = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)lev->lvl_map->rmp_objectGroups);
    lev->lvl_map->rmp_objectGroups = ppList;
    ptr = *ppList;
    while (ptr != NULL) {
        local_EAX_360 = BLOC_ResolvePtr(lev->lvl_mapBlk,(uint)*ppList);
        *ppList = local_EAX_360;
        value = *local_EAX_360;
        while (value != 0) {
            entry = GOB_ResolveObjectData(lev->lvl_mapBlk,*local_EAX_360);
            *local_EAX_360 = (uint)entry;
            pEntry = BLOC_ResolvePtr(lev->lvl_mapBlk,local_EAX_360[1]);
            local_EAX_360[1] = (uint)pEntry;
            value = *pEntry;
            while (value != 0) {
                if ((*pEntry & 0x80000000) != 0) {
                    ptr = BLOC_ResolvePtr(lev->lvl_mapBlk,pEntry[1]);
                    pEntry[1] = (uint)ptr;
                }
                pNext = pEntry + 2;
                pEntry += 2;
                value = *pNext;
            }
            pEntry = local_EAX_360 + 2;
            local_EAX_360 += 2;
            value = *pEntry;
        }
        ppNext = ppList + 1;
        ppList++;
        ptr = *ppNext;
    }
    paObjectLoadDataTable = *lev->lvl_map->rmp_objectGroups;
}

/* 0x41F6F0
   Frees the memory blocks of the level
   [OFFICIAL_ALPHA] alpha 0x9820 = BLOC_FreeBlocks(+CDIO_CloseDirectory); same call slot in end-of-level code;
   IDC had LEV_FreeLevel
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
    M1BlockAnim *nextAnim;

    anim = lev->lvl_blockAnims;
    frame = anim->ban_blocks;
    while (frame != NULL) {
        clock = anim->ban_speed + anim->ban_timer;
        anim->ban_timer = clock;
        if (0x10000 < clock) {
            anim->ban_timer = clock + -0x10000;
            clock = anim->ban_index + 1;
            anim->ban_index = clock;
            frame = anim->ban_blocks + clock;
            /* 0xffff ends the list: wrap */
            if (frame->blk_tileID == 0xffff) {
                anim->ban_index = 0;
                frame = anim->ban_blocks;
            }
            /* Copy the frame over the block in the block table, so every use of it changes */
            id2 = frame->blk_contourID;
            /* ban_blockID: bits 5 and up = list of 32 blocks, bits 0-4 = block in it */
            dst = (M1Block *) (*(int *)(((int)(anim->ban_blockID & 0xffffffe7U) >> 3) + (int)lev->lvl_blocks) + (anim->ban_blockID & 0x1fU) * 0x10);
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
        nextAnim = anim + 1;
        anim++;
        frame = nextAnim->ban_blocks;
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
    M1TileAnim **ppAnims;
    M1TileAnim *nextAnim;
    M1Tile *tile;

    ppAnims = apTileAnims;
    do {
        anim = *ppAnims;
        if (anim != NULL) {
            tile = anim->tan_tiles;
            while (tile != NULL) {
                value = anim->tan_speed + anim->tan_timer;
                anim->tan_timer = value;
                if (0x10000 < value) {
                    anim->tan_timer = value + -0x10000;
                    value = anim->tan_index + 1;
                    anim->tan_index = value;
                    /* 0 ends the list: wrap */
                    if (anim->tan_tiles[value].mt_image == NULL) {
                        anim->tan_index = 0;
                    }
                    value = anim->tan_tileID;
                    tile = anim->tan_tiles + anim->tan_index;
                    /* Every use of the tile shows the new frame */
                    aLevelTiles[value].mt_image = tile->mt_image;
                    aLevelTiles[value].mt_plut = tile->mt_plut;
                    aLevelTiles[value].mt_pixc = tile->mt_pixc;
                }
                nextAnim = anim + 1;
                anim++;
                tile = nextAnim->tan_tiles;
            }
        }
        ppAnims++;
    } while (ppAnims < apTileAnims + 64);
}
