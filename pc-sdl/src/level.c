#include "gex.h"

/* 0x409970
   Starts the frame with the background colour, static or nothing */
void M1_DrawBackground(void)
{
    if (bGameDrawingDisabled != 0) {
        return;
    }
    if (bBackgroundStatic == 1) {
        GFX_InitStaticNoise();
        GFX_DrawBackground(uBackgroundColor);
        return;
    }
    GFX_DrawBackground(uBackgroundColor);
}

/* 0x4099B0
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

/* 0x409A00
   Sets the distance at which placed objects are created, in all object lists */
void OBI_SetIntroDistance(int distance)
{
    int i;

    for (i = 0; i < nObjIntroListsCnt; i++) {
        apObjIntroLists[i]->oit_dpixIntro = distance;
    }
}

/* 0x409A30
   Start of a level: resets everything scripts can change, then sets camera, object lists and Gex to the start
   or the last checkpoint */
void M1_ResetCameraAndPlayerState(M1Level *lev)
{
    ObjectIntroList *intros;
    int camX;
    int camY;
    int i;

    camX = 0;
    camY = 0;
    pLevData = lev;
    pHudObject = NULL;
    uBackgroundColor = 0;
    SCRIPT_ForgetGraphics();
    /* Reset everything scripts can change */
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
    uTimer = 4;
    iDoorPosX = -1;
    GOB_ClearSharedLoadData();
    /* No door requested: start at the camera reached earlier */
    if (iDoorIdx <= 0 && abReachedCheckpoints[iCurrentLevel] != 0) {
        iDoorIdx = (byte)abReachedCheckpoints[iCurrentLevel];
    }
    /* One spawn tracker per object list of the map */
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
    /* First pass over objects marked OIN_AT_START: creates Gex and finds the start door (CameraDoorInit, PortalDoorInit) */
    for (i = 0; i < nObjIntroListsCnt; i++) {
        OBI_IntroduceAllImmediate(apObjIntroLists[i]);
    }
    GOB_FreeAllRemovedObjects();
    DEBUG_Printf(">>>>>>>>>>>>>>>>>>>>>>>in level<<<<<<<<<<<<<<<<<<<<<<\n");
    if (bWorldMapMode == 0) {
        if (pPlayer == NULL) {
            DEBUG_Printf("Warning: No Player in this level\n");
        }
        else {
            pPlayer->gob_objectLoadData = pPlayerObjectLoadData;
            /* Fresh start: reset the block switches */
            if (iDoorIdx <= 0) {
                bBlockSwitch1 = 0;
                bBlockSwitch2 = 0;
                bBlockSwitch3 = 0;
                nBlockSwitch1Flips = 0;
                nBlockSwitch2Flips = 0;
                nBlockSwitch3Flips = 0;
            }
            else {
                /* Unknown door id: Gex stays at the map start */
                if (iDoorPosX < 0) {
                    DEBUG_Printf("Error: Couldn't find door id #%d\n", iDoorIdx);
                }
                else {
                    pPlayer->gob_xpos = iDoorPosX;
                    pPlayer->gob_ypos = iDoorPosY;
                    pPlayer->gob_newState = PS_RezInFromPortal;
                }
            }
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
            /* Put Gex near the screen centre, clamp to the map, then let the camera settle for 16 steps */
            iPreservedPlayerX = pPlayer->gob_xpos;
            iPreservedPlayerY = pPlayer->gob_ypos;
            camX = max(iPreservedPlayerX - SCREEN_MIDDLE_X, 0);
            camY = max(iPreservedPlayerY - GEX_POS(168), 0);
            if (camX >= pLevData->lvl_map->rmp_width - GEX_POS(SCREEN_WIDTH)) {
                camX = pLevData->lvl_map->rmp_width - GEX_POS(SCREEN_WIDTH + 1);
            }
            if (camY >= pLevData->lvl_map->rmp_height - GEX_POS(SCREEN_HEIGHT)) {
                camY = pLevData->lvl_map->rmp_height - GEX_POS(SCREEN_HEIGHT + 1);
            }
            iCameraX = camX;
            iCameraY = camY;
            for (i = 0; i < 16; i++) {
                CAM_FollowPlayer();
            }
        }
    }
    i16CamHalfDY = 0;
    iCameraXFloored = iCameraX;
    i16CamHalfDX = 0;
    iCameraYFloored = iCameraY;
    if (bIntroducingObjectsDisabled == 0) {
        /* Spawn what is around the camera */
        bIntroducingObjectsLock = 1;
        for (i = 0; i < nObjIntroListsCnt; i++) {
            OBI_IntroduceObjects(apObjIntroLists[i], camX, camY, 1);
        }
        bIntroducingObjectsLock = 0;
    }
    if (iLevelMusic != 0) {
        /* Start the level music: the respawn track, looped; only levels without one play the level track, once */
        if (iLevelRespawnMusic == 0) {
            SND_StartLevelMusic();
        }
        else {
            SND_SetMusicTrack(iLevelRespawnMusic);
            SND_ResumeMusic();
        }
        iMusicPlaying = iLevelMusic;
        iLevelMusic = 0;
    }
    if (bPlayingDemo != 0) {
        StartInputPlayback(pDemoPlaybackBuffer, DEMO_FILE_SIZE);
    }
    /* M1_PlayLevel ends the level when either of these no longer matches */
    iLevelStartGameMode = iGameMode;
    iPlayingLevel = iCurrentLevel;
    M1_DrawBackground();
}

/* 0x409F00
   Runs the cheat that the pause menu code or the hot keys have put into u8CheatToActivate */
void M1_HandleCheatCodes(void)
{
    if (iCurrentLevel != LV_TALLY && bInBonusLev == 0) {
        switch (u8CheatToActivate) {
        case CHEAT_99_LIVES:
            u8CheatToActivate = CHEAT_NONE;
            nFixedLivesCnt = 1;
            nLives = MAX_LIVES;
            return;
        case CHEAT_FIRE_BREATH:
            u8CheatToActivate = CHEAT_NONE;
            iPowerUp = PU_FIRE_BREATH;
            return;
        case CHEAT_ICE_BREATH:
            u8CheatToActivate = CHEAT_NONE;
            iPowerUp = PU_ICE_BREATH;
            return;
        case CHEAT_ELECTRIC_BREATH:
            u8CheatToActivate = CHEAT_NONE;
            iPowerUp = PU_ELECTRIC_BREATH;
            return;
        case CHEAT_SPEED:
            u8CheatToActivate = CHEAT_NONE;
            iPowerUp = PU_SPEED;
            return;
        case CHEAT_SUPER_JUMP:
            u8CheatToActivate = CHEAT_NONE;
            iPowerUp = PU_SUPER_JUMP;
            return;
        case CHEAT_INVINCIBILITY:
            u8CheatToActivate = CHEAT_NONE;
            bInvincibilityCheatEnabled = 1;
        }
    }
}

/* 0x409FE0
   Blanks the frame and allows the loading banner again */
void GFX_ClearFrame(void)
{
    bBannerShown = 0;
    GFX_FillFrameBlack();
}

/* The part of a tick that changes the game: buttons, objects, collisions, camera. Collects the picture in the cel lists. The
   look ahead plays it once more */
void M1_UpdateAndDrawLevel(void)
{
    ObjectFunc *pfnPlayerDoit;
    int prevCamX;
    int prevCamY;
    int i;

    GXINP_ReadPads();
    if (bPlayingLoadScene == 0) {
        SND_VoiceUpdate();
    }
    pfnObjectUpdate = GOB_DoitObjectList;
    pfnObjectDraw = GOB_DrawObjectList;
    DEBUG_Printf("Intro Objects\n");
    if (iFreezeTime == 0 && bIntroducingObjectsDisabled == 0) {
        /* Spawn/remove objects around the camera, not the player */
        for (i = 0; i < nObjIntroListsCnt; i++) {
            OBI_IntroduceObjects(apObjIntroLists[i], iCameraX, iCameraY, 0);
        }
    }
    if (bGameDrawingDisabled == 0) {
        DEBUG_Printf("ProcessBlockAnims\n");
        M1_ProcessBlockAnims(pLevData);
        DEBUG_Printf("ProcessTileAnims\n");
        M1_ProcessTileAnims(pLevData);
    }
    DEBUG_Printf("Process Objects\n");
    M1_HandleCheatCodes();
    if (iFreezeTime == 0) {
        /* Detach the player's doit so it runs after all other objects */
        pfnPlayerDoit = NULL;
        if (pPlayer != NULL) {
            pfnPlayerDoit = pPlayer->gob_doitFunc;
            pPlayer->gob_doitFunc = NULL;
        }
        for (i = 0; i < LAYER_FRONT; i++) {
            pfnObjectUpdate((GXObject *)alstActiveObjs[i].lst_head);
        }
        if (pPlayer != NULL) {
            pPlayer->gob_doitFunc = pfnPlayerDoit;
            pfnPlayerDoit((GXObject *)pPlayer);
        }
        DEBUG_Printf("Process Collisions\n");
        /* Collisions see positions after every object has moved */
        CLD_ProcessCollisions();
        DEBUG_Printf("Set Scroll Position\n");
        CAM_FollowPlayer();
        /* The front layer (lives, message boxes) updates after the camera has moved */
        pfnObjectUpdate((GXObject *)alstActiveObjs[LAYER_FRONT].lst_head);
        CAM_Clamp();
    }
    /* Snap the camera to whole pixels inside the map */
    prevCamX = GEX_POS_PIXEL(iCameraXFloored);
    prevCamY = GEX_POS_PIXEL(iCameraYFloored);
    iCameraXFloored = max((int)GEX_POS_WHOLE(iCameraX), 0);
    iCameraYFloored = max((int)GEX_POS_WHOLE(iCameraY), 0);
    if (iCameraXFloored >= pLevData->lvl_map->rmp_width - GEX_POS(SCREEN_WIDTH)) {
        iCameraXFloored = pLevData->lvl_map->rmp_width - GEX_POS(SCREEN_WIDTH + 1);
    }
    if (iCameraYFloored >= pLevData->lvl_map->rmp_height - GEX_POS(SCREEN_HEIGHT)) {
        iCameraYFloored = pLevData->lvl_map->rmp_height - GEX_POS(SCREEN_HEIGHT + 1);
    }
    /* Half the movement scrolls the parallax */
    i16CamHalfDX = (short)((GEX_POS_PIXEL(iCameraXFloored) - prevCamX) / 2);
    i16CamHalfDY = (short)((GEX_POS_PIXEL(iCameraYFloored) - prevCamY) / 2);
    if (bParallaxFollowsCamera != 0) {
        iParallaxX = iCameraXFloored;
        iParallaxY = iCameraYFloored;
    }
    LOOK_PlaceCamera();
    /* Draw back to front: layers 0 and 1 are behind the tiles */
    if (bObjDrawingEnabled != 0 && bGameDrawingDisabled == 0) {
        for (i = 0; i <= 1; i++) {
            pfnObjectDraw((GXObject *)alstActiveObjs[i].lst_head);
        }
    }
    pDrawBlockList = pLevData->lvl_blocks;
    DEBUG_Printf("Draw Tiles\n");
    if (bTileDrawingDisabled == 0 && bGameDrawingDisabled == 0) {
        /* Tiles behind objects */
        RM_DrawTiles(pLevData->lvl_map, pLevData->lvl_tiles, iCameraXFloored, iCameraYFloored);
        RM_LinkLoPriCels();
    }
    DEBUG_Printf("Draw Objects Mid\n");
    if (bObjDrawingEnabled != 0 && bGameDrawingDisabled == 0) {
        for (i = 2; i <= 7; i++) {
            pfnObjectDraw((GXObject *)alstActiveObjs[i].lst_head);
        }
    }
    if (bTileDrawingDisabled == 0 && bGameDrawingDisabled == 0) {
        /* Tiles in front of lists 2-7 */
        RM_LinkHiPriCels();
    }
    DEBUG_Printf("Draw Objects Hi\n");
    if (bObjDrawingEnabled != 0 && bGameDrawingDisabled == 0) {
        /* Lists 8-9 in front of everything */
        for (i = 8; i <= 9; i++) {
            pfnObjectDraw((GXObject *)alstActiveObjs[i].lst_head);
        }
    }
    CAM_ApplyBufferedPosition();
    if (pPlayer != NULL && bWorldMapMode == 0) {
        /* Pause button; also draws the player in some states */
        M1_CheckPauseAndDrawPlayer();
    }
    if (iFreezeTime != 0 && bWorldMapMode == 0 && bGameDrawingDisabled != 0) {
        M1_PauseScreen((GXObject *)pPlayer);
    }
    if (bPlayingDemo != 0 && uTimer % 32 >= 16) {
        TXT_DrawPrintFP(SCREEN_MIDDLE_X - TXT_PixelLength(pszDemo) / 2, GEX_POS(80), pszDemo);
        TXT_DrawPrintFP(SCREEN_MIDDLE_X - TXT_PixelLength(pszPressJump) / 2, GEX_POS(100), pszPressJump);
    }
    PAL_StepFade();
}

/* 0x40A010
   Runs one frame, called in a loop. The 3DO alpha has it at 0x00ED0, without a name */
int M1_PlayLevel(M1Level *levDataPtr)
{
    int bSkipDrawing;

    LOOK_ShowHalfwayPicture();
    /* 30 fps; a late frame is updated but not drawn. The original waits after the update, just before the picture is
       shown, so the player sees each key press a frame later */
    bSkipDrawing = WIN_FrameLimiter();
    pLevData = levDataPtr;
    if (bSceneUninitialized != 0) {
        bSceneUninitialized = 0;
        if (bSkipLevelFadeIn != 1) {
            /* First frame: fade in (start doors do their own fade) */
            PAL_StartFade(8, FADE_TO_NORMAL);
        }
    }
    /* F2 / New Game: go to the title */
    if (bNewGameRequested != 0) {
        if (bPlayingLoadScene == 0 && (iCurrentLevel < LV_TITLE || iCurrentLevel > LV_CREDITS)) {
            iCurrentLevel = LV_TITLE;
            eExitTransition = ET_FADE;
        }
        else {
            bNewGameRequested = 0;
        }
    }
    M1_UpdateAndDrawLevel();
    bSkipDrawing |= iPaused;
    GFX_RenderFrame(bSkipDrawing);
    TRACE_Tick();
    if (iPaused == PAUSE_REQUESTED) {
        /* Window lost focus: draw the overlay once, then block below */
        GFX_DrawPauseOverlay();
        iPaused = PAUSE_ACTIVE;
    }
    GFX_PresentFrame(bSkipDrawing);
    if (bSkipDrawing != 0) {
        VID_FollowScreen();
    }
    GAME_WaitWhilePaused();
    if (bPauseAllowed == 0) {
        GFX_CloseBackgroundCelList();
    }
    if (iFreezeTime == 0) {
        uTimer++;
    }
    /* Background for the next frame */
    M1_DrawBackground();
    /* Demo ends on real input or when the recording runs out */
    if (bPlayingLoadScene == 0 && bPlayingDemo != 0 && (WIN_PollKeyboardAndJoystick() != 0 || !IsInputPlaying())) {
        iCurrentLevel = LV_TITLE;
        eExitTransition = ET_FADE;
    }
    /* Leave when the level or game mode changed */
    return (bInLevelSequence != 0 || iPlayingLevel == iCurrentLevel) && iGameMode == iLevelStartGameMode;
}

/* 0x40A660
   After the main loop of a level: waits for open loads, frees the idle animations and picks the next level */
void M1_ExitLevel(M1Level *lev)
{
    int i;

    pLevData = lev;
    if (bQuitGame != 0) {
        return;
    }
    if (bPlayingLoadScene == 0) {
        /* Really leaving: finish loading and playing the speech, free the idle animations */
        if (iDoorIdx <= 0 || iCurrentLevel != iLoadedLevel) {
            while (SND_VoicePollLoad() == 0) {
            }
            while (SND_VoiceIsIdle() == 0) {
                SYS_Wait();
            }
            SND_VoiceClearPool();
            SND_VoiceClearSituation();
            while (GOB_PollIdleAnimsLoad() == 0) {
            }
            GOB_FreeIdleAnims();
        }
        /* A demo always ends at the title */
        if (bPlayingDemo != 0) {
            bPlayingDemo = 0;
            FinishInputPlayback();
            MNU_RestorePadMap();
            iCurrentLevel = LV_TITLE;
            eExitTransition = ET_FADE;
        }
        /* Level select mode: go back to the menu */
        if ((iDoorIdx <= 0 || iCurrentLevel != iLoadedLevel) && bLevelSelectMode != 0) {
            iGameMode = GM_LEVEL_SELECT;
            eExitTransition = ET_FADE;
            iLoadedLevel = LV_FORCE_RELOAD;
            iCurrentLevel = iPlayingLevel;
        }
        if (bInBonusLev == 0) {
            /* Entering a bonus level: remember where to come back */
            if ((aLevelInfo[iCurrentLevel].flags & LVF_BONUS) != 0) {
                bInBonusLev = 1;
                iBonusFallbackLev = iPlayingLevel;
                iBonusFallbackDoor = iBonusReturnDoor;
                abBonusEntered[iCurrentLevel - LV_BONUS_JUNGLE] = 1;
            }
        }
        else {
            /* Leaving a bonus level: back through the remembered door */
            if (bNewGameRequested == 0) {
                iCurrentLevel = iBonusFallbackLev;
                iDoorIdx = iBonusFallbackDoor;
            }
            bInBonusLev = 0;
        }
    }
    DEBUG_Printf("Exit Level\n");
    DEBUG_Printf("Max Cels = %d (%d)\n", nMaxCels, nMaxCelsLimit);
    /* Removes every object and frees the spawn trackers */
    GOB_RemoveAllObjects();
    if (nObjIntroListsCnt != 0) {
        for (i = nObjIntroListsCnt - 1; i >= 0; i--) {
            RIMP_Free(apObjIntroLists[i]);
        }
        RIMP_Free(apObjIntroLists);
    }
    if ((bPlayingLoadScene == 0 && iDoorIdx <= 0) || iCurrentLevel != iLoadedLevel) {
        M1_StopLevelMusic(0);
    }
    if (eExitTransition == ET_FADE) {
        PAL_StartFade(10, FADE_TO_BLACK);
        PAL_WaitForFade();
    }
    else if (eExitTransition != ET_NONE) {
        /* Default: TV static; this already starts loading the next level */
        M1_LevelTransition();
    }
    GFX_DrawBackground(1);
    /* Screens do not count as the previous level */
    if (bPlayingLoadScene == 0 && (aLevelInfo[iPlayingLevel].flags & LVF_SCREEN) == 0) {
        iPrevLevel = iPlayingLevel;
    }
    bNewGameRequested = 0;
}

/* 0x40A8C0
   Opens the level directory (LEV/GEXnnn.LEV) and the shared world directory of iCurrentLevel. Some levels of the list
   have an empty file (32 to 34, 43, 44, 48, 61, 141 to 143). The original crashes, here the title comes instead */
void M1_OpenLevelDirectories(void)
{
    uint size;

    if (bLevelDirOpen == 0) {
        CDIO_OpenDirectory(pLevelDirectory, (uint)aLevelInfo[iCurrentLevel].levelDir);
        if (CDIO_GetPart(pLevelDirectory, LVFILE_MAP, &size) == NULL || size < SECTOR_SIZE) {
            DEBUG_Printf("Level %d has no map\n", iCurrentLevel);
            iCurrentLevel = LV_TITLE;
            iDoorIdx = -1;
            CDIO_OpenDirectory(pLevelDirectory, (uint)aLevelInfo[LV_TITLE].levelDir);
        }
        bLevelDirOpen = 1;
    }
    if (bWorldDirOpen == 0 && aLevelInfo[iCurrentLevel].worldDir != 0) {
        CDIO_OpenDirectory(pWorldDirectory, (uint)aLevelInfo[iCurrentLevel].worldDir);
        bWorldDirOpen = 1;
    }
}

/* 0x40A940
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

/* 0x40A990
   Starts loading iCurrentLevel if no level is loaded; returns at once */
void M1_BeginLoadingLevel(void)
{
    if (iLoadedLevel < LV_GRAVE1) {
        DRAW_CacheClear(1);
        GFX_DrawBackground(1);
        PAR_ClearParallaxs();
        bLevelLoaded = 0;
        M1_OpenLevelDirectories();
        iLoadedLevel = iCurrentLevel;
        DEBUG_Printf("Load Level #%d\n", iCurrentLevel);
        M1_LoadLevel(pLevelDirectory, pLevelBuffer, LVFILE_MAP);
    }
}

/* 0x40AA10
   Waits until the level is loaded, then fixes its pointers */
void M1_FinishLoadingLevel(void)
{
    int bReady;

    if (bLevelLoaded == 0) {
        bLevelLoaded = 1;
        do {
            GFX_ShowBannerOnce();
            bReady = M1_LevelLoadStep(pLevelBuffer);
        } while (bReady == 0);
        M1_RelocateLevel(pLevelBuffer);
    }
}

/* 0x40AA60
   Frees the loaded level and everything that belongs to it */
void M1_EndOfLevel(void)
{
    if (bLevelLoaded == 0 || iLoadedLevel < LV_GRAVE1) {
        return;
    }
    DEBUG_Printf("Free Parallax\n");
    PAR_ClearParallaxs();
    GOB_ClearTexInfoTable();
    RM_ClearTexInfoTable();
    DEBUG_Printf("Free Level\n");
    M1_UnloadLevel(pLevelBuffer);
    DEBUG_Printf("----End of Level--------------\n");
    iLoadedLevel = LV_NONE;
    M1_CloseLevelDirectories();
}

/* 0x40AB00
   Plays the level in pLevelBuffer from set-up to exit */
void M1_RunLevel(void)
{
    iObiIntroDistance = OBJECT_INTRO_DISTANCE;
    iObiRemoveDistance = OBJECT_REMOVE_DISTANCE;
    M1_ResetCameraAndPlayerState(pLevelBuffer);
    GFX_ClearFrame();
    do {
        /* One frame per call until the level or the game mode changes */
        if (M1_PlayLevel(pLevelBuffer) == 0) {
            break;
        }
    } while (bQuitGame == 0);
    M1_ExitLevel(pLevelBuffer);
}

/* 0x40AB60
   Mode GM_PLAY_LEVEL: loads iCurrentLevel if needed, plays it and unloads it */
void GAME_ModePlayLevel(void)
{
    int bReady;

    if (pPlayerObjectLoadData == NULL) {
        GFX_ShowBannerOnce();
        GOB_LoadGXData();
        do {
            bReady = GOB_ResolveLoadObject();
        } while (bReady == 0);
    }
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

/* 0x40ABD0
   Mode GM_LOAD_SCENE: loads iCurrentLevel while its load scene plays; GM_PLAY_LEVEL then starts the level */
void GAME_ModeLoadScene(void)
{
    int result;

    M1_EndOfLevel();
    M1_OpenLevelDirectories();
    if (bLoadScenesEnabled != 0 && (aLevelInfo[iCurrentLevel].flags & LVF_LOAD_SCENE) != 0) {
        DRAW_CacheClear(0);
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
        /* TV static behind the scene */
        bBackgroundStatic = 1;
        eExitTransition = ET_FADE;
        GFX_ClearFrame();
        result = M1_PlayLevel(pLevel);
        /* Play until it ends or tongue, jump or tail is pressed; one load step per frame */
        while (result != 0 && abPadPressed.tongue == 0 && abPadPressed.jump == 0 && abPadPressed.tail == 0 &&
               bQuitGame == 0) {
            M1_LevelLoadStep(pLevelBuffer);
            result = M1_PlayLevel(pLevel);
        }
        M1_ExitLevel(pLevel);
    }
    do {
        /* Finish loading */
        result = M1_LevelLoadStep(pLevelBuffer);
    } while (result == 0);
    if (bPlayingLoadScene != 0) {
        M1_UnloadLevel(pLevel);
        bPlayingLoadScene = 0;
    }
    iGameMode = GM_PLAY_LEVEL;
    DRAW_CacheClear(0);
}

/* 0x40AD40
   Loops over a level list (abLevelSequence), loading and playing each until aborted */
void M1_PlayLevelSequence(void)
{
    M1Level *lev;
    E_LEVEL level;
    int bContinue;
    int bAbort;
    int i;

    M1_StopLevelMusic(1);
    lev = pLevelBuffer;
    /* All 8 Planet X levels done: gallery with 67 screens, otherwise only the credits */
    if ((abLevelProgress[LV_SCIFI1] & LVP_FINISHED) != 0 && (abLevelProgress[LV_SCIFI2] & LVP_FINISHED) != 0 &&
        (abLevelProgress[LV_SCIFI3] & LVP_FINISHED) != 0 && (abLevelProgress[LV_SCIFI4] & LVP_FINISHED) != 0 &&
        (abLevelProgress[LV_BONUS_7] & LVP_FINISHED) != 0 && (abLevelProgress[LV_SCIFI_SL67] & LVP_FINISHED) != 0 &&
        (abLevelProgress[LV_SCIFI_SL68] & LVP_FINISHED) != 0 && (abLevelProgress[LV_SCIFI_SL69] & LVP_FINISHED) != 0) {
        i = SEQUENCE_GALLERY;
    }
    else {
        i = SEQUENCE_CREDITS;
    }
    bAbort = 0;
    GOB_FreeGXData();
    M1_EndOfLevel();
    bInLevelSequence = 1;
    for (; bQuitGame == 0 && bAbort == 0; i++) {
        level = abLevelSequence[i];
        iPrevLevel = iCurrentLevel;
        if (level == 0) {
            break;
        }
        DRAW_CacheClear(1);
        DEBUG_Printf("Loading Level #%d\n", level);
        iCurrentLevel = level;
        M1_OpenLevelDirectories();
        M1_LoadLevel(pLevelDirectory, lev, LVFILE_SOUNDS);
        while (M1_LevelLoadStep(lev) == 0) {
        }
        M1_RelocateLevel(lev);
        M1_CloseLevelDirectories();
        /* Tall scrolling screens stream their objects; the others keep all of them */
        if (iCurrentLevel == LV_CREDITS || iCurrentLevel == LV_SCREEN_134 || iCurrentLevel == LV_SCREEN_139) {
            iObiIntroDistance = GEX_POS(120);
            iObiRemoveDistance = GEX_POS(120);
        }
        else {
            iObiIntroDistance = 0;
            iObiRemoveDistance = GEX_POS(1000);
        }
        iGameMode = GM_SEQUENCE;
        iAppState = APP_END_SEQUENCE;
        M1_ResetCameraAndPlayerState(lev);
        eExitTransition = ET_FADE;
        GFX_ClearFrame();
        do {
            bContinue = M1_PlayLevel(lev);
            bAbort = bNewGameRequested;
            /* Any action button goes to the next screen */
        } while (bContinue != 0 && abPadPressed.tongue == 0 && abPadPressed.jump == 0 && abPadPressed.tail == 0 &&
                 bQuitGame == 0 && bAbort == 0);
        M1_ExitLevel(lev);
        GOB_ClearTexInfoTable();
        RM_ClearTexInfoTable();
        M1_UnloadLevel(lev);
    }
    M1_StopLevelMusic(1);
    bInLevelSequence = 0;
    iGameMode = GM_END;
    iAppState = APP_GAME;
}
