#include "gex.h"

/* 0x0A640
   Starts loading a level and returns; call M1_LevelLoadStep until it returns 1, then M1_RelocateLevel */
void M1_LoadLevel(CDIO_Directory *dir, M1Level *lev, int mapFileNo)
{
    /* Clear *lev */
    memset(lev, 0, sizeof(*lev));
    lev->lvl_tiles = aLevelTiles;
    lev->lvl_dir = dir;
    lev->lvl_part = PART_Load(dir, mapFileNo);
    iLevelLoadStep = LLS_MAP;
    iLoadingLevel = iCurrentLevel;
    DEBUG_Printf("Load Map\n");
}

/* The screens after a level sound like the world that was left */
static int M1_ChooseMusic(void)
{
    switch (iLoadingLevel) {
    case LV_GAME_OVER:
        return aiGameOverMusicByWorld[LEVEL_WORLD(iPrevLevel)];
    case LV_TALLY:
        return aiTallyMusicByWorld[LEVEL_WORLD(iPrevLevel)];
    default:
        return aLevelInfo[iLoadingLevel].music;
    }
}

/* What Gex says at the start. Tally screen: lines for the world that was left, after a boss one of 3 random sets */
static int M1_ChooseVoice(void)
{
    if (iLoadingLevel != LV_TALLY) {
        return aLevelInfo[iLoadingLevel].voiceSituation;
    }
    if ((aLevelInfo[LV_TALLY].flags & LVF_BOSS) == 0) {
        return aiTallyVoiceByWorld[LEVEL_WORLD(iPrevLevel)];
    }
    iBossTallyVariant = UTL_ReallyRandom(3);
    return aiBossTallyVoice[iBossTallyVariant];
}

/* The idle animations that belong to the level, on the tally screen to the lines above */
static int M1_ChooseIdleAnims(void)
{
    if (iIdleAnimsOverride != 0) {
        return iIdleAnimsOverride;
    }
    if (iLoadingLevel != LV_TALLY) {
        return aLevelInfo[iLoadingLevel].idleAnims;
    }
    if ((aLevelInfo[LV_TALLY].flags & LVF_BOSS) == 0) {
        return aiTallyIdleAnimsByWorld[LEVEL_WORLD(iPrevLevel)];
    }
    return aiBossTallyIdleAnims[iBossTallyVariant];
}

/* Music that still plays from the last level goes on */
static void M1_LoadMusic(void)
{
    int track;

    if (bLoadMapOnly != 0 || iMusicPlaying != 0) {
        return;
    }
    track = M1_ChooseMusic();
    if (track != 0) {
        iLevelMusic = track;
        SND_SetMusicTrack(track);
        iLevelRespawnMusic = aLevelInfo[iLoadingLevel].respawnMusic;
    }
}

/* Loads what Gex says, or a recording when the title screen was left alone for a while */
static void M1_LoadSpeechOrDemo(void)
{
    if (bLoadMapOnly != 0) {
        return;
    }
    if (bStartDemo != 0) {
        PAD_LoadDemo(aiDemoFile[iDemoIndex]);
        bStartDemo = 0;
        bPlayingDemo = 1;
        return;
    }
    iLevelVoiceSituation = M1_ChooseVoice();
    if (iLevelVoiceSituation != 0) {
        SND_VoiceSetSituation(iLevelVoiceSituation);
        SND_VoiceUpdate();
    }
}

static bool M1_IsSpeechLoaded(void)
{
    if (bPlayingDemo != 0 || iLevelVoiceSituation == 0) {
        return true;
    }
    SND_VoiceUpdate();
    return SND_VoiceSituationReady() != 0;
}

/* 0x0A6E0
   One step of loading a level; call until it returns 1. Each step finishes one thing and starts the next one
   (E_LOADSTEP) */
int M1_LevelLoadStep(M1Level *lev)
{
    int idleAnims;

    UTL_ReallyRandom(2);
    UTL_ReallyRandom32();
    switch (iLevelLoadStep) {
    case LLS_MAP:
        if (lev->lvl_part == NULL) {
            ERR_Fatal("Level %d has no map", iLoadingLevel);
        }
        M1_LoadMusic();
        break;
    case LLS_MUSIC:
        if (iLevelMusic != 0 && SND_IsMusicQueued() == 0) {
            return 0;
        }
        M1_LoadSpeechOrDemo();
        break;
    case LLS_SPEECH:
        if (!M1_IsSpeechLoaded()) {
            return 0;
        }
        iLevelVoiceSituation = 0;
        if ((aLevelInfo[iLoadingLevel].flags & LVF_NEEDS_GX) != 0) {
            GOB_LoadGXData();
        }
        break;
    case LLS_GEX:
        if (GOB_ResolveLoadObject() == 0) {
            return 0;
        }
        if (bLoadMapOnly == 0) {
            idleAnims = M1_ChooseIdleAnims();
            if (idleAnims != 0) {
                GOB_LoadIdleAnims(idleAnims);
            }
        }
        break;
    case LLS_IDLE_ANIMS:
        DEBUG_Printf(szFmtLoadStatus, "waiting for GX idle to load");
        if (GOB_PollIdleAnimsLoad() == 0) {
            return 0;
        }
        break;
    case LLS_FINISHED:
        DEBUG_Printf(szFmtLoadStatus, "finished loading!");
        aLevelInfo[LV_TALLY].flags &= ~LVF_BOSS;
        return 1;
    default:
        return 0;
    }
    iLevelLoadStep++;
    return 0;
}

/* Sizes of the structures in the file */
#define FILE_START_VALUE_SIZE 8
#define FILE_INTRO_SIZE 16
#define FILE_BLOCK_SIZE 16
#define FILE_BLOCK_ANIM_SIZE 20
#define FILE_TILE_ANIM_SIZE 20
#define FILE_TILE_SIZE 12
#define FILE_TILESET_ENTRY_SIZE 16
#define FILE_OBJECT_SIZE 8

/* Start values of an object: a list that ends with type 0 */
static StartValue *M1_ConvertStartValues(LevelPart *part, uint pos)
{
    StartValue *values;
    StartValue *value;
    uint target;
    int n;
    int i;

    if (pos == 0) {
        return PART_Alloc(part, sizeof(StartValue));
    }
    values = PART_Find(part, PS_START_VALUES, pos);
    if (values != NULL) {
        return values;
    }
    for (n = 0; PART_GetU32(part, pos + n * FILE_START_VALUE_SIZE) != 0; n++) {
    }
    values = PART_AllocShared(part, PS_START_VALUES, pos, (n + 1) * sizeof(StartValue));
    for (i = 0; i < n; i++) {
        value = &values[i];
        value->svl_type = PART_GetU32(part, pos + i * FILE_START_VALUE_SIZE);
        if ((value->svl_type & VALUE_IS_POINTER) == 0) {
            value->svl_value = PART_GetU32(part, pos + i * FILE_START_VALUE_SIZE + 4);
            continue;
        }
        target = PART_Follow(part, pos + i * FILE_START_VALUE_SIZE + 4);
        if (GOB_FIELD_NUMBER(value->svl_type) == SFD_work3) {
            value->svl_path = PART_ConvertPath(part, target);
        }
        else {
            value->svl_text = PART_GetText(part, target);
        }
    }
    return values;
}

/* The objects of a map: number of objects, then the entries */
static void M1_ConvertIntroList(LevelPart *part, uint pos, ObjectIntroList *list)
{
    ObjectIntro *intro;
    uint introPos;
    int i;

    list->oil_nIntros = PART_GetU32(part, pos);
    PART_GetBytes(part, pos + 4, list->oil_nIntros * FILE_INTRO_SIZE);
    list->oil_intros = PART_Alloc(part, list->oil_nIntros * sizeof(ObjectIntro));
    for (i = 0; i < list->oil_nIntros; i++) {
        intro = &list->oil_intros[i];
        introPos = pos + 4 + i * FILE_INTRO_SIZE;
        intro->oin_InitPos = PART_GetU32(part, introPos);
        intro->oin_IndexByYNType = PART_GetU32(part, introPos + 4);
        intro->oin_FlagsNLoadID = PART_GetU32(part, introPos + 8);
        intro->oin_pWired = M1_ConvertStartValues(part, PART_Follow(part, introPos + 12));
    }
}

static void M1_ConvertScreens(LevelPart *part, RM_Map *map, uint pos)
{
    RM_Screen *screen;
    uint screenPos;
    int nScreens;
    int row;
    int col;
    int i;

    nScreens = map->rmp_screensAcross * map->rmp_screensDown;
    PART_GetBytes(part, pos, nScreens * 4);
    map->rmp_screens = PART_Alloc(part, nScreens * sizeof(RM_Screen *));
    for (i = 0; i < nScreens; i++) {
        screenPos = PART_Follow(part, pos + i * 4);
        if (screenPos == 0) {
            continue;
        }
        /* The same screen can be used at several places */
        screen = PART_Find(part, PS_SCREEN, screenPos);
        if (screen == NULL) {
            screen = PART_AllocShared(part, PS_SCREEN, screenPos, sizeof(*screen));
            for (row = 0; row < SCREEN_TILES; row++) {
                for (col = 0; col < SCREEN_TILES; col++) {
                    /* Behind two unused dwords */
                    screen->rms_Rows[row].rmr_plots[col] =
                        PART_GetU16(part, screenPos + 8 + (row * SCREEN_TILES + col) * 2);
                }
            }
        }
        map->rmp_screens[i] = screen;
    }
}

/* Blocks from pos on */
static M1Block *M1_ConvertBlocks(LevelPart *part, uint pos, int nBlocks)
{
    M1Block *blocks;
    byte *data;
    int i;

    blocks = PART_Find(part, PS_BLOCKS, pos);
    if (blocks != NULL) {
        return blocks;
    }
    blocks = PART_AllocShared(part, PS_BLOCKS, pos, nBlocks * sizeof(M1Block));
    for (i = 0; i < nBlocks; i++) {
        if (pos + (i + 1) * FILE_BLOCK_SIZE > part->lpt_size) {
            /* The last group of the level does not need to be full */
            break;
        }
        data = PART_GetBytes(part, pos + i * FILE_BLOCK_SIZE, FILE_BLOCK_SIZE);
        blocks[i].blk_tileID = UTL_ReadU16(data);
        blocks[i].blk_contourID = UTL_ReadU16(data + 2);
        blocks[i].blk_contour2ID = UTL_ReadU16(data + 4);
        blocks[i].blk_attributeID = UTL_ReadU16(data + 6);
        blocks[i].blk_tile2ID = UTL_ReadU16(data + 8);
        blocks[i].blk_alternateID = UTL_ReadU16(data + 10);
    }
    return blocks;
}

/* The block table: groups of 32 blocks, and the animated blocks */
static void M1_ConvertBlockTable(LevelPart *part, M1Level *lev, uint pos)
{
    M1BlockAnim *anim;
    uint blocksPos;
    uint listPos;
    int nAnims;
    int nFrames;
    int i;

    listPos = PART_Follow(part, pos);
    lev->lvl_nBlockGroups = PART_CountPointers(part, listPos);
    lev->lvl_blocks = PART_Alloc(part, lev->lvl_nBlockGroups * sizeof(M1Block *));
    for (i = 0; i < lev->lvl_nBlockGroups; i++) {
        lev->lvl_blocks[i] = M1_ConvertBlocks(part, PART_Follow(part, listPos + i * 4), BLOCKS_IN_GROUP);
    }
    listPos = PART_Follow(part, pos + 4);
    for (nAnims = 0; listPos != 0 && PART_Follow(part, listPos + nAnims * FILE_BLOCK_ANIM_SIZE) != 0; nAnims++) {
    }
    lev->lvl_nBlockAnims = nAnims;
    lev->lvl_blockAnims = PART_Alloc(part, nAnims * sizeof(M1BlockAnim));
    for (i = 0; i < nAnims; i++) {
        anim = &lev->lvl_blockAnims[i];
        blocksPos = PART_Follow(part, listPos);
        for (nFrames = 0; PART_GetU16(part, blocksPos + nFrames * FILE_BLOCK_SIZE) != BLOCK_ANIM_END; nFrames++) {
        }
        anim->ban_nBlocks = nFrames;
        anim->ban_blocks = M1_ConvertBlocks(part, blocksPos, nFrames);
        anim->ban_blockID = PART_GetU32(part, listPos + 4);
        anim->ban_index = PART_GetU32(part, listPos + 8);
        anim->ban_timer = PART_GetU32(part, listPos + 12);
        anim->ban_speed = PART_GetU32(part, listPos + 16);
        listPos += FILE_BLOCK_ANIM_SIZE;
    }
}

/* The animated tiles of a tileset */
static void M1_ConvertTileAnims(LevelPart *part, uint pos, M1TileAnims *anims)
{
    M1TileAnim *anim;
    M1Tile *tile;
    uint tilesPos;
    int n;
    int i;
    int k;

    for (n = 0; pos != 0 && PART_Follow(part, pos + n * FILE_TILE_ANIM_SIZE) != 0; n++) {
    }
    anims->tas_nAnims = n;
    anims->tas_anims = PART_Alloc(part, n * sizeof(M1TileAnim));
    for (i = 0; i < n; i++) {
        anim = &anims->tas_anims[i];
        tilesPos = PART_Follow(part, pos);
        while (PART_Follow(part, tilesPos + anim->tan_nTiles * FILE_TILE_SIZE) != 0) {
            anim->tan_nTiles++;
        }
        anim->tan_tiles = PART_Alloc(part, anim->tan_nTiles * sizeof(M1Tile));
        for (k = 0; k < anim->tan_nTiles; k++) {
            tile = &anim->tan_tiles[k];
            tile->mt_image = PART_ConvertImage(part, PART_Follow(part, tilesPos + k * FILE_TILE_SIZE));
            tile->mt_plut = PART_ConvertPalette(part, PART_Follow(part, tilesPos + k * FILE_TILE_SIZE + 4));
            tile->mt_pixc = PART_GetU32(part, tilesPos + k * FILE_TILE_SIZE + 8);
        }
        anim->tan_tileID = PART_GetU32(part, pos + 4);
        anim->tan_index = PART_GetU32(part, pos + 8);
        anim->tan_timer = PART_GetU32(part, pos + 12);
        anim->tan_speed = PART_GetU32(part, pos + 16);
        pos += FILE_TILE_ANIM_SIZE;
    }
}

/* A tileset: its animations, then number, image, palette and pixel mode of each tile */
static void M1_ConvertTileset(LevelPart *part, uint pos, M1TileAnims *anims)
{
    M1Tile *tile;
    uint entryPos;
    int tileNo;

    for (entryPos = pos + 4; (tileNo = (int)PART_GetU32(part, entryPos)) > 0; entryPos += FILE_TILESET_ENTRY_SIZE) {
        if (tileNo >= NUM_LEVEL_TILES) {
            ERR_Fatal("Tile out of range!! (%d), max tiles = %d", tileNo, NUM_LEVEL_TILES);
        }
        tile = &aLevelTiles[tileNo];
        if (tile->mt_image != NULL) {
            DEBUG_Printf("-----gTiles[%d] already filled!\n", tileNo);
        }
        tile->mt_image = PART_ConvertImage(part, PART_Follow(part, entryPos + 4));
        tile->mt_plut = PART_ConvertPalette(part, PART_Follow(part, entryPos + 8));
        tile->mt_pixc = PART_GetU32(part, entryPos + 12);
    }
    M1_ConvertTileAnims(part, PART_Follow(part, pos), anims);
}

/* The heights of all contours, from number 1 on */
static void M1_ConvertContours(LevelPart *part, M1Level *lev, uint pos)
{
    int i;

    /* Number 0 is no contour */
    lev->lvl_nContours = 1 + PART_CountPointers(part, pos + 4);
    lev->lvl_contours = PART_Alloc(part, lev->lvl_nContours * sizeof(M1Contour *));
    for (i = 1; i < lev->lvl_nContours; i++) {
        lev->lvl_contours[i] = (M1Contour *)PART_GetBytes(part, PART_Follow(part, pos + i * 4), sizeof(M1Contour));
    }
}

/* Graphics and start values for each number of an object */
static void M1_ConvertObjects(LevelPart *part, RM_Map *map, uint pos)
{
    int n;
    int i;

    for (n = 0; pos != 0 && PART_Follow(part, pos + n * FILE_OBJECT_SIZE) != 0; n++) {
    }
    map->rmp_nObjects = n;
    map->rmp_objects = PART_Alloc(part, n * sizeof(GXObjecTableEntry));
    for (i = 0; i < n; i++) {
        map->rmp_objects[i].gte_loadData = GOB_ResolveObjectData(part, PART_Follow(part, pos + i * FILE_OBJECT_SIZE));
        map->rmp_objects[i].gte_initData =
            M1_ConvertStartValues(part, PART_Follow(part, pos + i * FILE_OBJECT_SIZE + 4));
    }
}

/* 0x0ACC8
   Makes the structures of a loaded map: screens, object lists, contours, blocks, tiles, animations, object graphics */
void M1_RelocateLevel(M1Level *lev)
{
    LevelPart *part;
    RM_Map *map;
    uint pos;
    uint listPos;
    int i;

    for (i = 0; i < NUM_LEVEL_TILES; i++) {
        aLevelTiles[i].mt_image = NULL;
    }
    memset(aTileAnims, 0, sizeof(aTileAnims));
    part = lev->lvl_part;
    /* Map header */
    pos = part->lpt_root;
    map = PART_Alloc(part, sizeof(*map));
    lev->lvl_map = map;
    map->rmp_width = PART_GetU32(part, pos + 4);
    map->rmp_height = PART_GetU32(part, pos + 8);
    map->rmp_screensAcross = PART_GetU32(part, pos + 12);
    map->rmp_screensDown = PART_GetU32(part, pos + 16);
    map->rmp_flags = PART_GetU32(part, pos + 20);
    M1_ConvertScreens(part, map, pos + 44);
    /* Object lists with the start values of each object */
    listPos = PART_Follow(part, pos + 36);
    map->rmp_nIntroLists = PART_CountPointers(part, listPos);
    map->rmp_introLists = PART_Alloc(part, map->rmp_nIntroLists * sizeof(ObjectIntroList));
    for (i = 0; i < map->rmp_nIntroLists; i++) {
        M1_ConvertIntroList(part, PART_Follow(part, listPos + i * 4), &map->rmp_introLists[i]);
    }
    M1_ConvertContours(part, lev, PART_Follow(part, pos + 28));
    M1_ConvertBlockTable(part, lev, PART_Follow(part, pos + 24));
    listPos = PART_Follow(part, pos + 40);
    for (i = 0; i < PART_CountPointers(part, listPos); i++) {
        if (i >= (int)COUNT_OF(aTileAnims)) {
            ERR_Fatal("Too many tilesets");
        }
        M1_ConvertTileset(part, PART_Follow(part, listPos + i * 4), &aTileAnims[i]);
    }
    /* A list of object tables, but the game only uses the first one */
    listPos = PART_Follow(part, pos + 32);
    if (listPos != 0) {
        M1_ConvertObjects(part, map, PART_Follow(part, listPos));
    }
    pObjectMap = map;
    SND_ConnectSfx(part, PART_Follow(part, pos));
}

/* Graphics and start values of an object by its number, from 1 on. NULL = no such number */
GXObjecTableEntry *M1_GetObjectEntry(int number)
{
    if (number < 1 || number > pObjectMap->rmp_nObjects) {
        DEBUG_Printf("No graphics with number %d\n", number);
        return NULL;
    }
    return &pObjectMap->rmp_objects[number - 1];
}

/* 0x0B48C
   Frees the memory blocks of the level */
void M1_UnloadLevel(M1Level *lev)
{
    SND_FreeSfx();
    PART_Free(lev->lvl_part);
    lev->lvl_part = NULL;
}

/* 0x0B4B8
   Animated map blocks: copies the next block of each animation over the block in the map */
void M1_ProcessBlockAnims(M1Level *lev)
{
    M1BlockAnim *anim;
    int i;

    for (i = 0; i < lev->lvl_nBlockAnims; i++) {
        anim = &lev->lvl_blockAnims[i];
        anim->ban_timer += anim->ban_speed;
        if (anim->ban_timer > FIXED(1)) {
            anim->ban_timer -= FIXED(1);
            anim->ban_index++;
            if (anim->ban_index >= anim->ban_nBlocks) {
                anim->ban_index = 0;
            }
            /* Copy the frame over the block in the block table, so every use of it changes */
            *BLOCK_AT(lev->lvl_blocks, anim->ban_blockID) = anim->ban_blocks[anim->ban_index];
        }
    }
}

/* 0x0B574
   Animated tiles: gives the tile the picture and palette of the next frame */
void M1_ProcessTileAnims(M1Level *lev)
{
    M1TileAnim *anim;
    M1Tile *tile;
    M1Tile *newTile;
    int i;
    int n;

    for (i = 0; i < (int)COUNT_OF(aTileAnims); i++) {
        for (n = 0; n < aTileAnims[i].tas_nAnims; n++) {
            anim = &aTileAnims[i].tas_anims[n];
            anim->tan_timer += anim->tan_speed;
            if (anim->tan_timer > FIXED(1)) {
                anim->tan_timer -= FIXED(1);
                anim->tan_index++;
                /* End of the list */
                if (anim->tan_index >= anim->tan_nTiles) {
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
