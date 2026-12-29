#include "gex.h"

/* 0x00660
   Starts the next picture: with the background colour, TV static or, during the pause, with the picture of the game */
void M1_DrawBackground(void)
{
    if (bGameDrawingDisabled != 0) {
        GFX_StartScreenCopy();
        return;
    }
    if (bBackgroundStatic == 1) {
        GFX_InitStaticNoise();
    }
    GFX_DrawBackground(uBackgroundColor);
}

/* 0x006CC
   Stops the music unless iCurrentLevel uses the same track and LVF_KEEP_MUSIC keeps it. bForce: always stop */
void M1_StopLevelMusic(int bForce)
{
    if (iMusicPlaying != 0) {
        if (bForce != 0 || aLevelInfo[iCurrentLevel].music != iMusicPlaying ||
            (aLevelInfo[iCurrentLevel].flags & LVF_KEEP_MUSIC) == 0) {
            SND_StopMusic();
            iMusicPlaying = 0;
        }
    }
}

/* 0x00768
   Sets the distance at which placed objects are created, in all object lists */
void OBI_SetIntroDistance(int distance)
{
    int i;

    for (i = 0; i < nObjIntroListsCnt; i++) {
        apObjIntroLists[i]->oit_dpixIntro = distance;
    }
}

/* Everything that scripts can change goes back to normal */
static void M1_ResetScriptSettings(void)
{
    int i;

    bTileDrawingDisabled = 0;
    bParallaxEnabled = 1;
    bObjDrawingEnabled = 1;
    bPauseAllowed = 1;
    bParallaxFollowsCamera = 1;
    iStaticPalette = 0;
    iCameraX = 0;
    iCameraY = 0;
    iParallaxX = 0;
    iParallaxY = 0;
    pPlayer = NULL;
    bBackgroundStatic = 0;
    bSkipLevelFadeIn = 0;
    eExitTransition = ET_TV_STATIC;
    iFreezeTime = 0;
    bGameDrawingDisabled = 0;
    iCameraShakeX = 0;
    iCameraShakeY = 0;
    iAutoscrollSpeedX = 0;
    iAutoscrollSpeedY = 0;
    bCameraFollowEnabled = 1;
    bWorldMapMode = 0;
    bPortalEffect = 0;
    iScriptVar1 = 0;
    iScriptVar2 = 0;
    iScriptVar3 = 0;
    iScriptVar4 = 0;
    bSceneUninitialized = 1;
    bInBonusLev = aLevelInfo[iCurrentLevel].flags & LVF_BONUS;
    bPlayerAutoWalk = 0;
    bResetPlayerScale = 1;
    bScriptNoCrawl = 0;
    for (i = 0; i < COUNT_OF(apBumperFlash); i++) {
        apBumperFlash[i] = NULL;
    }
}

/* One tracker per object list of the map. The first pass creates the objects marked OIN_AT_START: Gex, and the start
   door (CameraDoorInit, PortalDoorInit) */
static void M1_CreateObjectTrackers(void)
{
    ObjectIntroList *intros;
    int i;

    nObjIntroListsCnt = pLevData->lvl_map->rmp_nIntroLists;
    if (nObjIntroListsCnt != 0) {
        apObjIntroLists = RIMP_Malloc(nObjIntroListsCnt * sizeof(*apObjIntroLists));
        for (i = 0; i < nObjIntroListsCnt; i++) {
            intros = &pLevData->lvl_map->rmp_introLists[i];
            apObjIntroLists[i] = OBI_NewObjectIntroTracker(intros->oil_intros, intros->oil_nIntros, GOB_AddMapObject,
                                                           GEX_POS(SCREEN_WIDTH), GEX_POS(SCREEN_HEIGHT), 0, 0,
                                                           iObiIntroDistance, iObiRemoveDistance);
        }
    }
    for (i = 0; i < nObjIntroListsCnt; i++) {
        OBI_IntroduceAllImmediate(apObjIntroLists[i]);
    }
    GOB_FreeAllRemovedObjects();
}

/* Without a door the level starts afresh, else Gex comes out of the door that was found (iDoorPosX) */
static void M1_PutPlayerAtDoor(void)
{
    if (iDoorIdx <= 0) {
        bBlockSwitch1 = 0;
        bBlockSwitch2 = 0;
        bBlockSwitch3 = 0;
        nBlockSwitch1Flips = 0;
        nBlockSwitch2Flips = 0;
        nBlockSwitch3Flips = 0;
    }
    else if (iDoorPosX < 0) {
        /* Gex stays at the start of the map */
        DEBUG_Printf("Error: Couldn't find door id #%d\n", iDoorIdx);
    }
    else {
        pPlayer->gob_xpos = iDoorPosX;
        pPlayer->gob_ypos = iDoorPosY;
        pPlayer->gob_newState = PS_RezInFromPortal;
    }
}

/* Puts Gex near the middle of the screen, then lets the camera settle for 16 steps */
static void M1_PutCameraAtPlayer(int *startX, int *startY)
{
    RM_Map *map;
    int i;

    map = pLevData->lvl_map;
    iPreservedPlayerX = pPlayer->gob_xpos;
    iPreservedPlayerY = pPlayer->gob_ypos;
    iCameraX = max(iPreservedPlayerX - SCREEN_MIDDLE_X, 0);
    iCameraY = max(iPreservedPlayerY - GEX_POS(168), 0);
    if (iCameraX >= map->rmp_width - GEX_POS(SCREEN_WIDTH)) {
        iCameraX = map->rmp_width - GEX_POS(SCREEN_WIDTH + 1);
    }
    if (iCameraY >= map->rmp_height - GEX_POS(SCREEN_HEIGHT)) {
        iCameraY = map->rmp_height - GEX_POS(SCREEN_HEIGHT + 1);
    }
    *startX = iCameraX;
    *startY = iCameraY;
    for (i = 0; i < 16; i++) {
        CAM_FollowPlayer();
    }
}

static void M1_StartPlayer(void)
{
    pPlayer->gob_objectLoadData = pPlayerObjectLoadData;
    M1_PutPlayerAtDoor();
    /* Refill health, except in bonus levels, at the tally screen or after a portal */
    if ((bInBonusLev == 0 && iCurrentLevel != LV_TALLY && iDoorIdx <= 0) || iStartDoorType == DOOR_CAMERA) {
        DEBUG_Printf("reset player hitpoints\n");
        PlayerResetHealth();
        bInvincibilityCheatEnabled = 0;
    }
    iArrivalDoor = iDoorIdx;
    iExitDestLevel = LV_NONE;
    iDoorIdx = -1;
    iExitRequest = EXIT_NONE;
    iScriptExitLevel = LV_NONE;
    iScriptExitDoor = -1;
    iScriptExitType = EXIT_NONE;
}

/* The level music plays once, then the other track in a loop */
static void M1_StartMusic(void)
{
    if (iLevelMusic == 0) {
        return;
    }
    if (iLevelRespawnMusic == 0) {
        SND_StartLevelMusic();
    }
    else {
        SND_SetMusicTrack(iLevelRespawnMusic);
        SND_ResumeMusic();
    }
    SND_SetMusicVolume(iMusicVolume);
    iMusicPlaying = iLevelMusic;
    iLevelMusic = 0;
}

/* 0x007AC
   Start of a level: resets everything scripts can change, then sets camera, object lists and Gex to the start
   or the last checkpoint */
void M1_ResetCameraAndPlayerState(M1Level *lev)
{
    int startX;
    int startY;
    int i;

    pLevData = lev;
    pHudObject = NULL;
    uBackgroundColor = 0;
    SCRIPT_ForgetGraphics();
    M1_ResetScriptSettings();
    uTimer = 0;
    iDoorPosX = -1;
    GOB_ClearSharedLoadData();
    /* No door requested: start at the camera reached earlier */
    if (iDoorIdx <= 0 && abReachedCheckpoints[iCurrentLevel] != 0) {
        iDoorIdx = (byte)abReachedCheckpoints[iCurrentLevel];
    }
    M1_CreateObjectTrackers();
    DEBUG_Printf(">>>>>>>>>>>>>>>>>>>>>>>in level<<<<<<<<<<<<<<<<<<<<<<\n");
    startX = 0;
    startY = 0;
    if (bWorldMapMode == 0) {
        if (pPlayer == NULL) {
            DEBUG_Printf("Warning: No Player in this level\n");
        }
        else {
            M1_StartPlayer();
            M1_PutCameraAtPlayer(&startX, &startY);
        }
    }
    iCameraXFloored = iCameraX;
    iCameraYFloored = iCameraY;
    if (bIntroducingObjectsDisabled == 0) {
        /* Create the objects around the first position of the camera */
        bIntroducingObjectsLock = 1;
        for (i = 0; i < nObjIntroListsCnt; i++) {
            OBI_IntroduceObjects(apObjIntroLists[i], startX, startY, 1);
        }
        bIntroducingObjectsLock = 0;
    }
    M1_StartMusic();
    if (bPlayingDemo != 0) {
        StartInputPlayback(pDemoPlaybackBuffer, DEMO_FILE_SIZE);
    }
    /* M1_PlayLevel ends the level when either of these no longer matches */
    iLevelStartGameMode = iGameMode;
    iPlayingLevel = iCurrentLevel;
    M1_DrawBackground();
}

/* Turns and scales all cels of this tick around a point of the screen */
void M1_RotateAndScalePicture(int centreX, int centreY, int angle, int xScale, int yScale)
{
    int sine;
    int cosine;

    sine = UTL_Sin(angle);
    cosine = UTL_Cos(angle);
    UTL_RotateCelList(centreX, centreY, UTL_FixMul(xScale, cosine), UTL_FixMul(xScale, sine),
                      UTL_FixMul(yScale, cosine), UTL_FixMul(yScale, -sine));
}

/* Gex goes through a TV */
static void M1_ApplyPortalEffect(void)
{
    M1_RotateAndScalePicture(iPortalScreenX, iPortalScreenY, iPortalAngle, iPortalXScale, iPortalYScale);
    UTL_MoveCelList(iPortalOffsetX, iPortalOffsetY);
}

static void M1_UpdateObjects(void)
{
    ObjectFunc *pfnPlayerDoit;
    int i;

    /* Detach the player's doit so it runs after all other objects */
    pfnPlayerDoit = NULL;
    if (pPlayer != NULL) {
        pfnPlayerDoit = pPlayer->gob_doitFunc;
        pPlayer->gob_doitFunc = NULL;
    }
    for (i = 0; i < LAYER_FRONT; i++) {
        GOB_DoitObjectList((GXObject *)alstActiveObjs[i].lst_head);
    }
    if (pPlayer != NULL) {
        pPlayer->gob_doitFunc = pfnPlayerDoit;
        pfnPlayerDoit((GXObject *)pPlayer);
    }
    /* Collisions see positions after every object has moved */
    CLD_ProcessCollisions();
    CAM_FollowPlayer();
    /* The front layer (lives, message boxes) updates after the camera has moved */
    GOB_DoitObjectList((GXObject *)alstActiveObjs[LAYER_FRONT].lst_head);
    CAM_Clamp();
}

static void M1_DrawLayers(int firstLayer, int lastLayer)
{
    int i;

    if (bObjDrawingEnabled != 0) {
        for (i = firstLayer; i <= lastLayer; i++) {
            GOB_DrawObjectList((GXObject *)alstActiveObjs[i].lst_head);
        }
    }
}

/* Puts the cels of all objects and tiles into the list, from back to front */
static void M1_DrawObjectsAndTiles(void)
{
    M1_DrawLayers(0, 1);
    if (bTileDrawingDisabled == 0) {
        RM_DrawVisibleScreens(pLevData->lvl_map, pLevData->lvl_tiles, iCameraXFloored, iCameraYFloored);
        /* Tiles behind the objects */
        RM_LinkLoPriCels();
    }
    M1_DrawLayers(2, 7);
    if (bTileDrawingDisabled == 0) {
        /* Tiles in front of them */
        RM_LinkHiPriCels();
    }
    M1_DrawLayers(8, LAYER_FRONT);
}

/* Position for drawing: whole pixels, inside the map */
static void M1_FloorCamera(void)
{
    iCameraXFloored = max((int)GEX_POS_WHOLE(iCameraX), 0);
    iCameraYFloored = max((int)GEX_POS_WHOLE(iCameraY), 0);
    if (iCameraXFloored >= pLevData->lvl_map->rmp_width - GEX_POS(SCREEN_WIDTH)) {
        iCameraXFloored = pLevData->lvl_map->rmp_width - GEX_POS(SCREEN_WIDTH + 1);
    }
    if (iCameraYFloored >= pLevData->lvl_map->rmp_height - GEX_POS(SCREEN_HEIGHT)) {
        iCameraYFloored = pLevData->lvl_map->rmp_height - GEX_POS(SCREEN_HEIGHT + 1);
    }
    if (bParallaxFollowsCamera != 0) {
        iParallaxX = iCameraXFloored;
        iParallaxY = iCameraYFloored;
    }
    LOOK_PlaceCamera();
}

/* Objects, tiles and animations of one tick. Frozen: only the picture is drawn again */
static void M1_UpdateAndDrawLevel(void)
{
    int i;

    if (iFreezeTime == 0 && bIntroducingObjectsDisabled == 0) {
        /* Spawn/remove objects around the camera, not the player */
        for (i = 0; i < nObjIntroListsCnt; i++) {
            OBI_IntroduceObjects(apObjIntroLists[i], iCameraX, iCameraY, 0);
        }
    }
    if (bGameDrawingDisabled == 0) {
        M1_ProcessBlockAnims(pLevData);
        M1_ProcessTileAnims(pLevData);
    }
    if (iFreezeTime == 0) {
        M1_UpdateObjects();
    }
    M1_FloorCamera();
    if (bGameDrawingDisabled == 0) {
        M1_DrawObjectsAndTiles();
    }
    CAM_ApplyBufferedPosition();
    DEV_RotatePicture();
    if (bPortalEffect != 0) {
        LOOK_PlacePortal();
        M1_ApplyPortalEffect();
    }
}

/* The part of a tick that changes the game: buttons, objects, collisions, camera. Collects the cels of the picture. The look
   ahead plays it once more */
void M1_PlayTick(void)
{
    GXINP_ReadPads();
    if (bPlayingLoadScene == 0) {
        SND_VoiceUpdate();
    }
    M1_UpdateAndDrawLevel();
    if (pPlayer != NULL && bWorldMapMode == 0) {
        /* Pause button; also draws the player in some states */
        M1_CheckPauseAndDrawPlayer();
    }
    if (iFreezeTime != 0 && bWorldMapMode == 0 && bGameDrawingDisabled != 0) {
        M1_PauseScreen((GXObject *)pPlayer);
    }
}

/* Draws the collected cels and shows the picture */
static void M1_ShowFrame(void)
{
    DEV_DrawTexts();
    pCelsForPause = pNextCel;
    if (bPauseAllowed == 0) {
        /* The picture stays as it is */
        pNextCel = aCels;
    }
    else {
        DEV_StartCels();
        CEL_DrawCels();
        DEV_EndCels();
    }
    DEV_DrawOverlays();
    PAL_UpdateFade();
    GFX_PresentFrame();
    DEBUG_SaveScreenshot();
}

/* Real input ends the demo and the title comes. When the recording is over the videos start again */
static void M1_CheckDemoEnd(void)
{
    if ((WIN_PollKeyboardAndJoystick() & (PADBIT_A | PADBIT_START)) != 0) {
        iCurrentLevel = LV_TITLE;
        eExitTransition = ET_FADE;
    }
    if (!IsInputPlaying()) {
        iGameMode = GM_END;
        iAppState = APP_LOGO_VIDEO;
        eExitTransition = ET_FADE;
    }
}

/* "New game" of the menu bar: this level ends and the title comes. Other modes can come between them, so the wish stays
   until the title is there */
static void M1_CheckNewGame(void)
{
    if (!bNewGameRequested) {
        return;
    }
    if (iPlayingLevel == LV_TITLE && bPlayingLoadScene == 0) {
        bNewGameRequested = false;
        return;
    }
    if (bPlayingLoadScene != 0) {
        /* First the level that is being loaded */
        return;
    }
    if (bInLevelSequence != 0) {
        iGameMode = GM_END;
    }
    iCurrentLevel = LV_TITLE;
    iDoorIdx = -1;
    eExitTransition = ET_FADE;
    iScore = 0;
    bInBonusLev = 0;
    bLevelSelectMode = 0;
    /* The game can be on the pause screen or in a menu */
    bPauseScreenFirstFrame = 1;
    bPauseScreenExit = 0;
    MNU_LeaveMenu();
}

/* false: the level or the game mode changed, leave */
static bool M1_DoesLevelGoOn(void)
{
    return bQuitGame == 0 && (bInLevelSequence != 0 || iPlayingLevel == iCurrentLevel) &&
           iGameMode == iLevelStartGameMode;
}

/* 0x0108C
   Runs one frame, called in a loop. The 3DO alpha has it at 0x00ED0, without a name */
int M1_PlayLevel(M1Level *levDataPtr)
{
    uint startVblank;

    startVblank = WIN_GetVblanks();
    DEV_StartTick();
    pLevData = levDataPtr;
    M1_PlayTick();
    M1_ShowFrame();
    TRACE_Tick();
    GAME_WaitWhilePaused();
    if (iFreezeTime == 0) {
        uTimer++;
    }
    /* Background for the next frame */
    M1_DrawBackground();
    if (M1_DoesLevelGoOn()) {
        LOOK_ShowHalfwayPicture(startVblank + VBLANKS_PER_TICK / 2);
    }
    WIN_WaitUntilVblank(startVblank + VBLANKS_PER_TICK);
    if (bSceneUninitialized != 0) {
        bSceneUninitialized = 0;
        if (bSkipLevelFadeIn != 1) {
            /* First frame: fade in (start doors do their own fade) */
            PAL_StartFade(8, FADE_TO_NORMAL);
        }
    }
    if (bPlayingLoadScene == 0 && bPlayingDemo != 0) {
        M1_CheckDemoEnd();
    }
    M1_CheckNewGame();
    return M1_DoesLevelGoOn();
}

/* Waits until the speech is loaded and spoken */
static void M1_FinishSpeech(void)
{
    while (SND_VoicePollLoad() == 0) {
    }
    while (SND_VoiceIsIdle() == 0) {
        SYS_Wait();
    }
    SND_VoiceClearPool();
    SND_VoiceClearSituation();
    while (GOB_PollIdleAnimsLoad() == 0) {
    }
}

/* After a demo the videos start again, or the title comes */
static void M1_FinishDemo(void)
{
    bPlayingDemo = 0;
    bVoiceEnabled = bSavedVoiceEnabled;
    eExitTransition = ET_FADE;
    FinishInputPlayback();
    if (iCurrentLevel != LV_TITLE) {
        iGameMode = GM_END;
        iAppState = APP_LOGO_VIDEO;
    }
}

/* A bonus level remembers the door where Gex came in, and ends there */
static void M1_EnterOrLeaveBonusLevel(void)
{
    if (bInBonusLev != 0) {
        iCurrentLevel = iBonusFallbackLev;
        iDoorIdx = iBonusFallbackDoor;
        bInBonusLev = 0;
    }
    else if ((aLevelInfo[iCurrentLevel].flags & LVF_BONUS) != 0) {
        bInBonusLev = 1;
        iBonusFallbackLev = iPlayingLevel;
        iBonusFallbackDoor = iBonusReturnDoor;
        abBonusEntered[iCurrentLevel - LV_BONUS_JUNGLE] = 1;
    }
}

static void M1_RemoveObjects(void)
{
    int i;

    GOB_RemoveAllObjects();
    if (nObjIntroListsCnt != 0) {
        for (i = nObjIntroListsCnt - 1; i >= 0; i--) {
            RIMP_Free(apObjIntroLists[i]);
        }
        RIMP_Free(apObjIntroLists);
    }
}

/* 0x04864
   After the main loop of a level: waits for open loads, frees the idle animations and picks the next level */
void M1_ExitLevel(M1Level *lev)
{
    pLevData = lev;
    if (bQuitGame != 0) {
        return;
    }
    if (bPlayingLoadScene == 0) {
        M1_FinishSpeech();
        if (bPlayingDemo != 0) {
            M1_FinishDemo();
        }
        if ((iDoorIdx <= 0 || iCurrentLevel != iLoadedLevel) && bLevelSelectMode != 0) {
            /* Back to the level select menu */
            iGameMode = GM_LEVEL_SELECT;
            eExitTransition = ET_FADE;
            iLoadedLevel = LV_FORCE_RELOAD;
            iCurrentLevel = iPlayingLevel;
        }
        M1_EnterOrLeaveBonusLevel();
    }
    M1_RemoveObjects();
    if ((bPlayingLoadScene == 0 && iDoorIdx <= 0) || iCurrentLevel != iLoadedLevel) {
        M1_StopLevelMusic(0);
    }
    if (eExitTransition == ET_FADE) {
        PAL_StartFade(10, FADE_TO_BLACK);
        PAL_WaitForFade();
    }
    else if (eExitTransition != ET_NONE) {
        GFX_TilesFlyApart();
    }
    /* The original does this before the effect: the picture that flies apart can be one of these animations */
    if (bPlayingLoadScene == 0) {
        GOB_FreeIdleAnims();
    }
    if (eExitTransition != ET_FADE && eExitTransition != ET_NONE) {
        /* Default: TV static; this already starts loading the next level */
        M1_LevelTransition();
    }
    GFX_DrawBackground(1);
    /* Screens do not count as the previous level */
    if (bPlayingLoadScene == 0 && (aLevelInfo[iPlayingLevel].flags & LVF_SCREEN) == 0) {
        iPrevLevel = iPlayingLevel;
    }
}

/* 0x04C50
   Opens the directory of iCurrentLevel and that of its world in the bigfile. Some levels of the list have
   no directory or no map on the disc. The original crashes, here the title comes instead */
void M1_OpenLevelDirectories(void)
{
    if (bLevelDirOpen == 0) {
        if (CDIO_GetPartSize(pRootDirectory, aLevelInfo[iCurrentLevel].levelDir) == 0) {
            DEBUG_Printf("Level %d has no map\n", iCurrentLevel);
            iCurrentLevel = LV_TITLE;
            iDoorIdx = -1;
        }
        CDIO_OpenDirectory(pRootDirectory, pLevelDirectory, aLevelInfo[iCurrentLevel].levelDir);
        if (CDIO_GetPartSize(pLevelDirectory, LVFILE_MAP) == 0) {
            DEBUG_Printf("Level %d has no map\n", iCurrentLevel);
            iCurrentLevel = LV_TITLE;
            iDoorIdx = -1;
            CDIO_OpenDirectory(pRootDirectory, pLevelDirectory, aLevelInfo[iCurrentLevel].levelDir);
        }
        bLevelDirOpen = 1;
    }
    if (bWorldDirOpen == 0 && aLevelInfo[iCurrentLevel].worldDir != 0) {
        CDIO_OpenDirectory(pRootDirectory, pWorldDirectory, aLevelInfo[iCurrentLevel].worldDir);
        bWorldDirOpen = 1;
    }
}

/* 0x04D0C
   Closes both level directories */
void M1_CloseLevelDirectories(void)
{
    if (bWorldDirOpen != 0) {
        CDIO_CloseDirectory(pWorldDirectory);
        bWorldDirOpen = 0;
    }
    if (bLevelDirOpen != 0) {
        CDIO_CloseDirectory(pLevelDirectory);
        bLevelDirOpen = 0;
    }
}

/* 0x04D74
   Starts loading iCurrentLevel if no level is loaded; returns at once */
void M1_BeginLoadingLevel(void)
{
    if (iLoadedLevel < LV_GRAVE1) {
        GFX_DrawBackground(1);
        PAR_ClearParallaxs();
        bLevelLoaded = 0;
        M1_OpenLevelDirectories();
        iLoadedLevel = iCurrentLevel;
        DEBUG_Printf("Load Level #%d\n", iCurrentLevel);
        M1_LoadLevel(pLevelDirectory, pLevelBuffer, LVFILE_MAP);
    }
}

/* 0x04E18
   Waits until the level is loaded, then fixes its pointers */
void M1_FinishLoadingLevel(void)
{
    int bReady;

    if (bLevelLoaded == 0) {
        bLevelLoaded = 1;
        do {
            bReady = M1_LevelLoadStep(pLevelBuffer);
        } while (bReady == 0);
        M1_RelocateLevel(pLevelBuffer);
    }
}

/* 0x04E80
   Frees the loaded level and everything that belongs to it */
void M1_EndOfLevel(void)
{
    if (bLevelLoaded == 0 || iLoadedLevel < LV_GRAVE1) {
        return;
    }
    DEBUG_Printf("Free Parallax\n");
    PAR_ClearParallaxs();
    DEBUG_Printf("Free Level\n");
    M1_UnloadLevel(pLevelBuffer);
    DEBUG_Printf("----End of Level--------------\n");
    iLoadedLevel = LV_NONE;
    M1_CloseLevelDirectories();
}

/* 0x04F4C
   Plays the level in pLevelBuffer from set-up to exit */
void M1_RunLevel(void)
{
    iObiIntroDistance = OBJECT_INTRO_DISTANCE;
    iObiRemoveDistance = OBJECT_REMOVE_DISTANCE;
    M1_ResetCameraAndPlayerState(pLevelBuffer);
    TRACE_StartLevel();
    while (M1_PlayLevel(pLevelBuffer) != 0) {
        /* One frame per call until the level or the game mode changes */
    }
    M1_ExitLevel(pLevelBuffer);
}

/* 0x04FAC
   Mode GM_PLAY_LEVEL: loads iCurrentLevel if needed, plays it and unloads it */
void GAME_ModePlayLevel(void)
{
    /* Door inside the loaded level: keep it in memory, only set it up again */
    if (iDoorIdx <= 0 || iCurrentLevel != iLoadedLevel) {
        M1_BeginLoadingLevel();
    }
    M1_FinishLoadingLevel();
    M1_RunLevel();
    /* Same test: do not unload the level for an inside door */
    if (iDoorIdx <= 0 || iCurrentLevel != iLoadedLevel) {
        M1_EndOfLevel();
    }
}

/* 0x05024
   Mode GM_LOAD_SCENE: loads iCurrentLevel while its load scene plays; GM_PLAY_LEVEL then starts the level */
void GAME_ModeLoadScene(void)
{
    M1_EndOfLevel();
    M1_OpenLevelDirectories();
    if (bLoadScenesEnabled != 0 && (aLevelInfo[iCurrentLevel].flags & LVF_LOAD_SCENE) != 0 &&
        CDIO_GetPartSize(pLevelDirectory, LVFILE_LOAD_SCENE) != 0) {
        bPlayingLoadScene = 1;
        bLoadMapOnly = 1;
        M1_LoadLevel(pLevelDirectory, pLevel, LVFILE_LOAD_SCENE);
        M1_RelocateLevel(pLevel);
        bLoadMapOnly = 0;
    }
    /* Start loading the real level into pLevelBuffer */
    M1_BeginLoadingLevel();
    if (bPlayingLoadScene != 0) {
        iObiIntroDistance = OBJECT_INTRO_DISTANCE;
        iObiRemoveDistance = OBJECT_REMOVE_DISTANCE;
        M1_ResetCameraAndPlayerState(pLevel);
        TRACE_StartLevel();
        /* TV static behind the scene */
        bBackgroundStatic = 1;
        eExitTransition = ET_FADE;
        /* Play until it ends or tongue, jump or tail is pressed; one load step per frame */
        while (M1_PlayLevel(pLevel) != 0 && abPadPressed.tongue == 0 && abPadPressed.jump == 0 &&
               abPadPressed.tail == 0 && !bNewGameRequested) {
            M1_LevelLoadStep(pLevelBuffer);
        }
        M1_ExitLevel(pLevel);
    }
    while (M1_LevelLoadStep(pLevelBuffer) == 0) {
        /* Finish loading */
    }
    if (bPlayingLoadScene != 0) {
        M1_UnloadLevel(pLevel);
        bPlayingLoadScene = 0;
    }
    iGameMode = GM_PLAY_LEVEL;
}

static bool M1_IsPlanetXFinished(void)
{
    static const E_LEVEL aeLevels[] = {LV_SCIFI1,  LV_SCIFI2,     LV_SCIFI3,     LV_SCIFI4,
                                       LV_BONUS_7, LV_SCIFI_SL67, LV_SCIFI_SL68, LV_SCIFI_SL69};
    int i;

    for (i = 0; i < COUNT_OF(aeLevels); i++) {
        if ((abLevelProgress[aeLevels[i]] & LVP_FINISHED) == 0) {
            return false;
        }
    }
    return true;
}

/* 0x051D4
   After the end of the game: the gallery (abLevelSequence) if all levels of Planet X are done, otherwise the
   credits. While a screen of the gallery is shown, the next one is loaded */
void M1_PlayLevelSequence(void)
{
    M1Level *shown;
    M1Level *next;
    M1Level *swap;
    int savedVolume;
    int i;

    M1_StopLevelMusic(1);
    if (!M1_IsPlanetXFinished()) {
        iCurrentLevel = LV_CREDITS;
        iGameMode = GM_PLAY_LEVEL;
        return;
    }
    savedVolume = iMusicVolume;
    iMusicVolume = MUSIC_FULL_VOLUME;
    GOB_FreeGXData();
    M1_EndOfLevel();
    bInLevelSequence = 1;
    shown = pLevelBuffer;
    next = pLevel;
    i = 0;
    do {
        iPrevLevel = iCurrentLevel;
        if (abLevelSequence[i] != 0) {
            iCurrentLevel = abLevelSequence[i];
            M1_OpenLevelDirectories();
            M1_LoadLevel(pLevelDirectory, next, LVFILE_MAP);
        }
        /* Tall scrolling screens stream their objects; the others keep all of them */
        if (iPrevLevel == LV_SCREEN_134 || iPrevLevel == LV_SCREEN_139) {
            iObiIntroDistance = GEX_POS(120);
            iObiRemoveDistance = GEX_POS(120);
        }
        else {
            iObiIntroDistance = 0;
            iObiRemoveDistance = GEX_POS(1000);
        }
        iGameMode = GM_SEQUENCE;
        if (i > 0) {
            M1_ResetCameraAndPlayerState(shown);
            eExitTransition = ET_FADE;
            while (M1_PlayLevel(shown) != 0) {
                if (abLevelSequence[i] != 0) {
                    M1_LevelLoadStep(next);
                }
            }
            M1_ExitLevel(shown);
            M1_UnloadLevel(shown);
        }
        if (abLevelSequence[i] != 0) {
            while (M1_LevelLoadStep(next) == 0) {
            }
            M1_RelocateLevel(next);
            M1_CloseLevelDirectories();
            swap = shown;
            shown = next;
            next = swap;
        }
        i++;
    } while (abLevelSequence[i - 1] != 0 && bQuitGame == 0 && !bNewGameRequested);
    bInLevelSequence = 0;
    iMusicVolume = savedVolume;
    iGameMode = GM_END;
    iAppState = bNewGameRequested ? APP_GAME : APP_LOGO_VIDEO;
}
