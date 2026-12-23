#include "gex.h"

/* 0x409970
   Starts the frame with the background colour, static or nothing */
void M1_DrawBackground(void)
{
    if (bGameDrawingDisabled != 0) {
        GFX_SetNoBackground();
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
   Stops the music unless iCurrentLevel uses the same track and flag 0x100 keeps it. bForce: always stop */
void M1_StopLevelMusic(int bForce)
{
    if (iMusicPlaying != 0) {
        if (((bForce != 0) || ((uint)aLevelInfo[iCurrentLevel].music != iMusicPlaying)) || ((aLevelInfo[iCurrentLevel].flags & LVF_KEEP_MUSIC) == 0)) {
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
    int offset;

    i = 0;
    if (0 < nObjIntroListsCnt) {
        offset = 0;
        do {
            i++;
            /* oit_dpixIntro */
            *(int *)(*(int *)((int)apObjIntroLists + offset) + 0x34) = distance;
            offset += 4;
        } while (i < nObjIntroListsCnt);
    }
}

/* 0x409A30
   Start of a level: resets everything scripts can change, then sets camera, object lists and Gex to the start
   or the last checkpoint */
void M1_ResetCameraAndPlayerState(M1Level *lev)
{
    ObjectIntroTracker *tracker;
    int camX;
    void **ppList;
    int camY;
    int i;
    int n;
    int *introList;
    void *list;

    camX = 0;
    camY = 0;
    pLevData = lev;
    bUnusedBossState4 = 0;
    pHudObject = NULL;
    uBackgroundColor = 0;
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
    bInBonusLev = aLevelInfo[iCurrentLevel].flags & 0x80;
    bPlayerAutoWalk = 0;
    /* Flag 0x80 = bonus level */
    bResetPlayerScale = 1;
    bScriptNoCrawl = 0;
    apBumperFlash[3] = NULL;
    apBumperFlash[2] = NULL;
    apBumperFlash[1] = NULL;
    uTimer = 4;
    iDoorPosX = -1;
    apBumperFlash[0] = NULL;
    GOB_ClearSharedLoadData();
    /* No door requested: start at the camera reached earlier */
    if ((iDoorIdx < 1) && (abReachedCheckpoints[iCurrentLevel] != 0)) {
        iDoorIdx = (int)(byte)abReachedCheckpoints[iCurrentLevel];
    }
    nObjIntroListsCnt = 0;
    /* One spawn tracker per object list of the map */
    ppList = pLevData->lvl_map->rmp_objIntroLists;
    list = *ppList;
    while (list != NULL) {
        ppList++;
        nObjIntroListsCnt++;
        list = *ppList;
    }
    if (nObjIntroListsCnt != 0) {
        apObjIntroLists = RIMP_Malloc(nObjIntroListsCnt << 2);
        ppList = pLevData->lvl_map->rmp_objIntroLists;
        if (*ppList != NULL) {
            /* i counts in bytes: list number * 4 */
            i = 0;
            do {
                introList = *ppList;
                ppList++;
                tracker = OBI_NewObjectIntroTracker ((ObjectIntro *)(introList + 1),*introList,GOB_AddMapObject,0x1400000, 0xf00000,0,0,iObiIntroDistance,iObiRemoveDistance);
                *(ObjectIntroTracker **)((int)apObjIntroLists + i) = tracker;
                i += 4;
            } while (*ppList != NULL);
        }
    }
    i = 0;
    if (0 < nObjIntroListsCnt) {
        n = 0;
        do {
            i++;
            /* First pass over objects marked 0x4000: creates Gex and finds the start door (CameraDoorInit,
               PortalDoorInit) */
            OBI_IntroduceAllImmediate(*(ObjectIntroTracker **)((int)apObjIntroLists + n));
            n += 4;
        } while (i < nObjIntroListsCnt);
    }
    GOB_FreeAllRemovedObjects();
    DEBUG_Printf("freeblocks = %ld\n",nFreeBlocks);
    DEBUG_Printf(">>>>>>>>>>>>>>>>>>>>>>>in level<<<<<<<<<<<<<<<<<<<<<<\n");
    if (bWorldMapMode == 0) {
        if (pPlayer == NULL) {
            DEBUG_Printf("Warning: No Player in this level\n");
        }
        else {
            pPlayer->gob_objectLoadData = pPlayerObjectLoadData;
            /* Fresh start: reset the block switches */
            if (iDoorIdx < 1) {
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
                    DEBUG_PrintToDebugger("Error: Couldn't find door id #%ld\n",iDoorIdx);
                }
                else {
                    pPlayer->gob_xpos = iDoorPosX;
                    pPlayer->gob_ypos = iDoorPosY;
                    /* Arrive at the door: begin state 1 */
                    pPlayer->gob_newState = PS_RezInFromPortal;
                }
            }
            /* Refill health, except in bonus levels, at the tally screen or after a portal */
            if ((((bInBonusLev == 0) && (iCurrentLevel != LV_TALLY)) && (iDoorIdx < 1)) || (iStartDoorType == 1)) {
                DEBUG_Printf("reset player hitpoints\n");
                PlayerResetHealth();
                bInvincibilityCheatEnabled = 0;
            }
            iArrivalDoor = iDoorIdx;
            iExitDestLevel = LV_NONE;
            iDoorIdx = -1;
            iExitRequest = -1;
            iScriptExitLevel = LV_NONE;
            iScriptExitDoor = -1;
            iScriptExitType = -1;
            /* Put Gex near the screen centre, clamp to the map, then let the camera settle for 16 steps */
            iPreservedPlayerX = pPlayer->gob_xpos;
            camY = pPlayer->gob_ypos + -0xa80000;
            camX = iPreservedPlayerX + -0xa00000;
            iPreservedPlayerY = pPlayer->gob_ypos;
            if (camX < 0) {
                camX = 0;
            }
            if (camY < 0) {
                camY = 0;
            }
            i = pLevData->lvl_map->rmp_width;
            if (i + -0x1400000 <= camX) {
                camX = i + -0x1410000;
            }
            i = pLevData->lvl_map->rmp_height;
            if (i + -0xf00000 <= camY) {
                camY = i + -0xf10000;
            }
            i = 0x10;
            iCameraY = camY;
            iCameraX = camX;
            do {
                CAM_FollowPlayer();
                i--;
            } while (i != 0);
        }
    }
    i16CamHalfDY = 0;
    iCameraXFloored = iCameraX;
    i16CamHalfDX = 0;
    iCameraYFloored = iCameraY;
    if (bIntroducingObjectsDisabled == 0) {
        n = 0;
        bIntroducingObjectsLock = 1;
        /* Spawn what is around the camera */
        i = 0;
        if (0 < nObjIntroListsCnt) {
            do {
                n++;
                OBI_IntroduceObjects(*(ObjectIntroTracker **)((int)apObjIntroLists + i),camX,camY,1);
                i += 4;
            } while (n < nObjIntroListsCnt);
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
        SND_MusicStarted();
        iMusicPlaying = iLevelMusic;
        iLevelMusic = 0;
    }
    if (bPlayingDemo != 0) {
        StartInputPlayback(0,pDemoPlaybackBuffer,NULL);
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
    if ((iCurrentLevel != LV_TALLY) && (bInBonusLev == 0)) {
        switch(u8CheatToActivate) {
        case CHEAT_99_LIVES:
            u8CheatToActivate = CHEAT_NONE;
            nFixedLivesCnt = 1;
            nLives = 99;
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
   Blanks the 320x240 frame and allows the loading banner again */
void GFX_ClearFrame(void)
{
    int x;
    ushort *row;
    int nRows;
    ushort *pixels;

    nRows = 0xf0;
    bBannerShown = 0;
    row = pDibBits;
    do {
        pixels = row;
        /* 320 x 240 pixels, pitch 2048 bytes */
        for (x = 0xa0; x != 0; x--) {
            pixels[0] = 0;
            pixels[1] = 0;
            pixels += 2;
        }
        nRows--;
        row += 0x400;
    } while (nRows != 0);
}

/* 0x40A010
   Runs one frame, called in a loop; IDC's InitLevel does not fit. Alpha equivalent 0xed0 is unnamed */
BOOL M1_PlayLevel(M1Level *levDataPtr)
{
    int oitByteOff;
    uint prevCamXOrDraw;
    int iTmp;
    ObjectFunc *pfnPlayerDoit;
    ObjectIntroTracker **ppOit;
    char *demoTxt;
    uint prevCamY;
    int textY;

    /* One frame of gameplay. Returns 0 to leave the level. */
    pLevData = levDataPtr;
    if ((bSceneUninitialized != 0) && (bSceneUninitialized = 0, bSkipLevelFadeIn != 1)) {
        /* first frame: fade in (start doors do their own fade) */
        PAL_StartFade(8,0,0xff,0,0xff,0,0xff);
    }
    /* F2 / New Game: go to the title level (0x3F) */
    if (bNewGameRequested != 0) {
        if ((bPlayingLoadScene == 0) && ((iCurrentLevel < LV_TITLE || (LV_CREDITS < iCurrentLevel)))) {
            iCurrentLevel = LV_TITLE;
            eExitTransition = ET_FADE;
        }
        else {
            bNewGameRequested = 0;
        }
    }
    GXINP_ReadPads();
    if (bPlayingLoadScene == 0) {
        SND_VoiceUpdate();
    }
    iTmp = 0;
    pfnObjectUpdate = GOB_DoitObjectList;
    pfnObjectDraw = GOB_DrawObjectList;
    DEBUG_Printf("Intro Objects\n");
    if (((iFreezeTime == 0) && (bIntroducingObjectsDisabled == 0)) && (0 < nObjIntroListsCnt)) {
        oitByteOff = 0;
        do {
            ppOit = (ObjectIntroTracker **)((int)apObjIntroLists + oitByteOff);
            oitByteOff += 4;
            iTmp++;
            /* spawn/remove objects around the camera, not the player */
            OBI_IntroduceObjects(*ppOit,iCameraX,iCameraY,0);
        } while (iTmp < nObjIntroListsCnt);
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
        /* detach the player's doit so it runs after all other objects */
        if (pPlayer != NULL) {
            pfnPlayerDoit = pPlayer->gob_doitFunc;
            pPlayer->gob_doitFunc = NULL;
        }
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[0].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[1].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[2].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[3].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[4].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[5].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[6].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[7].lst_head);
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[8].lst_head);
        if (pPlayer != NULL) {
            pPlayer->gob_doitFunc = pfnPlayerDoit;
            (*pfnPlayerDoit)((GXObject *)pPlayer);
        }
        DEBUG_Printf("Process Collisions\n");
        /* collisions see positions after every object has moved */
        CLD_ProcessCollisions();
        DEBUG_Printf("Set Scroll Position\n");
        CAM_FollowPlayer();
        /* list 9 updates after the camera has moved */
        (*pfnObjectUpdate)((GXObject *)alstActiveObjs[9].lst_head);
        CAM_Clamp();
    }
    /* snap camera to whole pixels inside the map; half the movement scrolls parallax */
    prevCamXOrDraw = (uint)iCameraXFloored >> 0x10;
    prevCamY = (uint)iCameraYFloored >> 0x10;
    iCameraXFloored = iCameraX & 0xffff0000;
    iCameraYFloored = iCameraY & 0xffff0000;
    if (iCameraXFloored < 0) {
        iCameraXFloored = 0;
    }
    if (iCameraYFloored < 0) {
        iCameraYFloored = 0;
    }
    iTmp = pLevData->lvl_map->rmp_width;
    if (iTmp + -0x1400000 <= iCameraXFloored) {
        iCameraXFloored = iTmp + -0x1410000;
    }
    iTmp = pLevData->lvl_map->rmp_height;
    if (iTmp + -0xf00000 <= iCameraYFloored) {
        iCameraYFloored = iTmp + -0xf10000;
    }
    i16CamHalfDX = (short)(((iCameraXFloored >> 0x10) - (int)(short)prevCamXOrDraw) / 2);
    i16CamHalfDY = (short)(((iCameraYFloored >> 0x10) - (int)(short)prevCamY) / 2);
    if (bParallaxFollowsCamera != 0) {
        iParallaxX = iCameraXFloored;
        iParallaxY = iCameraYFloored;
    }
    if ((bObjDrawingEnabled != 0) && (bGameDrawingDisabled == 0)) {
        /* draw back to front: lists 0-1 behind the tiles */
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[0].lst_head);
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[1].lst_head);
    }
    pDrawBlockList = pLevData->lvl_blocks;
    DEBUG_Printf("Draw Tiles\n");
    if ((bTileDrawingDisabled == 0) && (bGameDrawingDisabled == 0)) {
        /* tiles behind objects */
        RM_DrawTiles(pLevData->lvl_map,pLevData->lvl_tiles,iCameraXFloored,iCameraYFloored);
        RM_LinkLoPriCels();
    }
    DEBUG_Printf("Draw Objects Mid\n");
    if ((bObjDrawingEnabled != 0) && (bGameDrawingDisabled == 0)) {
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[2].lst_head);
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[3].lst_head);
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[4].lst_head);
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[5].lst_head);
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[6].lst_head);
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[7].lst_head);
    }
    if ((bTileDrawingDisabled == 0) && (bGameDrawingDisabled == 0)) {
        /* tiles in front of lists 2-7 */
        RM_LinkHiPriCels();
    }
    DEBUG_Printf("Draw Objects Hi\n");
    if ((bObjDrawingEnabled != 0) && (bGameDrawingDisabled == 0)) {
        /* lists 8-9 in front of everything */
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[8].lst_head);
        (*pfnObjectDraw)((GXObject *)alstActiveObjs[9].lst_head);
    }
    CAM_ApplyBufferedPosition();
    if ((pPlayer != NULL) && (bWorldMapMode == 0)) {
        /* pause button; also draws the player in some states */
        M1_CheckPauseAndDrawPlayer();
    }
    if (((iFreezeTime != 0) && (bWorldMapMode == 0)) && (bGameDrawingDisabled != 0)) {
        M1_PauseScreen((GXObject *)pPlayer);
    }
    uFrameVblankCount = WIN_GetVblankCount();
    if ((bPlayingDemo != 0) && ((uTimer & 0x10) != 0)) {
        textY = 0x500000;
        demoTxt = pszDemo;
        iTmp = TXT_PixelLength(pszDemo);
        TXT_DrawPrintFP(0xa00000 - iTmp / 2,textY,demoTxt);
        textY = 0x640000;
        demoTxt = pszPressJump;
        iTmp = TXT_PixelLength(pszPressJump);
        TXT_DrawPrintFP(0xa00000 - iTmp / 2,textY,demoTxt);
    }
    PAL_StepFade();
    /* 30 fps; a late frame is updated but not drawn */
    prevCamXOrDraw = WIN_FrameLimiter();
    prevCamXOrDraw |= iPaused;
    GFX_RenderFrame(prevCamXOrDraw);
    if (iPaused == 1) {
        /* window lost focus: draw the overlay once, then block below */
        GFX_DrawPauseOverlay();
        iPaused++;
    }
    GFX_PresentFrame(prevCamXOrDraw);
    GAME_WaitWhilePaused();
    if (bPauseAllowed == 0) {
        GFX_CloseBackgroundCelList();
    }
    if (iFreezeTime == 0) {
        uTimer++;
    }
    /* background for the next frame */
    M1_DrawBackground();
    /* demo ends on real input or when the recording runs out */
    if (((bPlayingLoadScene == 0) && (bPlayingDemo != 0)) && ((prevCamXOrDraw = ReadControllerNoPlayback(0), prevCamXOrDraw != 0 || ((pControllers->ctl_recording).ir_active == 0)))) {
        iCurrentLevel = LV_TITLE;
        eExitTransition = ET_FADE;
    }
    /* leave when the level or game mode changed */
    if (((bInLevelSequence == 0) && (iPlayingLevel != iCurrentLevel)) || (iGameMode != iLevelStartGameMode)) {
        return 0;
    }
    return 1;
}

/* 0x40A660
   After the main loop of a level: waits for open loads, frees the idle animations and picks the next level */
void M1_ExitLevel(M1Level *lev)
{
    int value;
    BOOL bIdle;

    pLevData = lev;
    if (bQuitGame == 0) {
        if (bPlayingLoadScene == 0) {
            /* Really leaving: finish loading and playing the speech, free the idle animations */
            if ((iDoorIdx < 1) || (iCurrentLevel != iLoadedLevel)) {
                do {
                    value = SND_VoicePollLoad();
                } while (value == 0);
                do {
                    bIdle = SND_VoiceIsIdle();
                } while (bIdle == 0);
                SND_VoiceClearPool();
                SND_VoiceClearSituation();
                do {
                    value = GOB_PollIdleAnimsLoad();
                } while (value == 0);
                GOB_FreeIdleAnims();
            }
            /* A demo always ends at the title (0x3F) */
            if (bPlayingDemo != 0) {
                bPlayingDemo = 0;
                eExitTransition = ET_FADE;
                FinishInputPlayback(0);
                MNU_RestorePadMap();
                iCurrentLevel = LV_TITLE;
                eExitTransition = ET_FADE;
            }
            /* Level select mode: go back to the menu */
            if (((iDoorIdx < 1) || (iCurrentLevel != iLoadedLevel)) && (bLevelSelectMode != 0)) {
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
                    /* abBonusEntered[iCurrentLevel - 0x38] = 1 (compiler folded the index into the base) */
                    (&alstActiveObjs[2].lst_tailPred)[iCurrentLevel] = (NodeType *)0x1;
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
        DEBUG_Printf("Max Cels = %ld (%ld)\n",nMaxCels,nMaxCelsLimit);
        /* Removes every object and frees the spawn trackers */
        GOB_RemoveAllObjects();
        if (nObjIntroListsCnt != 0) {
            if (-1 < nObjIntroListsCnt + -1) {
                value = (nObjIntroListsCnt + -1) * 4;
                do {
                    RIMP_Free(*(void **)((int)apObjIntroLists + value));
                    value = value + -4;
                } while (-1 < value);
            }
            RIMP_Free(apObjIntroLists);
        }
        if (((bPlayingLoadScene == 0) && (iDoorIdx < 1)) || (iCurrentLevel != iLoadedLevel)) {
            M1_StopLevelMusic(0);
        }
        if (eExitTransition == ET_FADE) {
            PAL_StartFade(10,0,0,0,0,0,0);
            PAL_WaitForFade();
        }
        else {
            /* Default: TV static; this already starts loading the next level */
            if (eExitTransition != ET_NONE) {
                M1_LevelTransition();
            }
        }
        GFX_DrawBackground(1);
        /* Screens (flag 0x20) do not count as the previous level */
        if ((bPlayingLoadScene == 0) && ((aLevelInfo[iPlayingLevel].flags & LVF_SCREEN) == 0)) {
            iPrevLevel = iPlayingLevel;
        }
        if (bNewGameRequested != 0) {
            bNewGameRequested = 0;
        }
    }
}

/* 0x40A8C0
   Opens the level directory (LEV/GEXnnn.LEV) and the shared world directory of iCurrentLevel */
void M1_OpenLevelDirectories(void)
{
    if (bLevelDirOpen == 0) {
        CDIO_OpenDirectory(pRootDirectory,pLevelDirectory,(uint)aLevelInfo[iCurrentLevel].levelDir);
        bLevelDirOpen = 1;
    }
    if ((bWorldDirOpen == 0) && (aLevelInfo[iCurrentLevel].worldDir != 0)) {
        CDIO_OpenDirectory(pRootDirectory,pWorldDirectory,(uint)aLevelInfo[iCurrentLevel].worldDir);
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
        iLoadedLevel = iCurrentLevel;
        M1_OpenLevelDirectories();
        DEBUG_Printf("Load Level #%ld\n",iCurrentLevel);
        DEBUG_Printf("freeblocks = %ld\n",nFreeBlocks);
        M1_LoadLevel(pLevelDirectory,pLevelBuffer,4);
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
        DEBUG_Printf("freeblocks = %ld\n",nFreeBlocks);
    }
}

/* 0x40AA60
   Prints 'end of level': PAR_ClearParallaxs, M1_UnloadLevel, iLoadedLevel=-1 */
void M1_EndOfLevel(void)
{
    if ((bLevelLoaded == 0) || (iLoadedLevel < LV_GRAVE1)) {
        return;
    }
    DEBUG_Printf("Free Parallax\n");
    PAR_ClearParallaxs();
    DEBUG_Printf("freeblocks = %ld\n",nFreeBlocks);
    GOB_ClearTexInfoTable();
    RM_ClearTexInfoTable();
    SND_UnloadLevelSounds();
    DEBUG_Printf("Free Level\n");
    M1_UnloadLevel(pLevelBuffer);
    DEBUG_Printf("freeblocks = %ld\n",nFreeBlocks);
    DEBUG_Printf("----End of Level--------------\n");
    iLoadedLevel = LV_NONE;
    M1_CloseLevelDirectories();
}

/* 0x40AB00
   Plays the level in pLevelBuffer from set-up to exit */
void M1_RunLevel(void)
{
    BOOL bContinue;

    /* Objects spawn 160 px and despawn 192 px outside the screen */
    iObiIntroDistance = 0xa00000;
    iObiRemoveDistance = 0xc00000;
    M1_ResetCameraAndPlayerState(pLevelBuffer);
    GFX_ClearFrame();
    do {
        /* One frame per call until the level or the game mode changes */
        bContinue = M1_PlayLevel(pLevelBuffer);
        if (bContinue == 0) break;
    } while (bQuitGame == 0);
    M1_ExitLevel(pLevelBuffer);
}

/* 0x40AB60
   Mode 1: loads iCurrentLevel if needed, plays it and unloads it */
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
    if ((iDoorIdx < 1) || (iCurrentLevel != iLoadedLevel)) {
        M1_BeginLoadingLevel();
    }
    M1_FinishLoadingLevel();
    M1_RunLevel();
    /* Same test: do not unload the level for an inside door */
    if ((iDoorIdx < 1) || (iCurrentLevel != iLoadedLevel)) {
        M1_EndOfLevel();
        return;
    }
}

/* 0x40ABD0
   Mode 2: loads iCurrentLevel while its load scene (map part 5) plays; mode 1 then starts the level */
void GAME_ModeLoadScene(void)
{
    int result;

    M1_EndOfLevel();
    /* Flag 0x40: show the load scene (map part 5) while the level loads */
    if ((bLoadScenesEnabled != 0) && ((aLevelInfo[iCurrentLevel].flags & LVF_LOAD_SCENE) != 0)) {
        DRAW_CacheClear(0);
        M1_OpenLevelDirectories();
        bPlayingLoadScene = 1;
        bLoadMapOnly = 1;
        M1_LoadLevel(pLevelDirectory,pLevel,5);
        do {
        } while (pLevel->lvl_map == NULL);
        M1_RelocateLevel(pLevel);
        bLoadMapOnly = 0;
    }
    /* Start loading the real level into pLevelBuffer */
    M1_BeginLoadingLevel();
    if (bPlayingLoadScene != 0) {
        iObiIntroDistance = 0xa00000;
        iObiRemoveDistance = 0xc00000;
        M1_ResetCameraAndPlayerState(pLevel);
        /* TV static behind the scene */
        bBackgroundStatic = 1;
        eExitTransition = ET_FADE;
        GFX_ClearFrame();
        result = M1_PlayLevel(pLevel);
        /* Play until it ends or tongue, jump or tail is pressed; one load step per frame */
        while ((((result != 0 && (abPadPressed.tongue == '\0')) && (abPadPressed.jump == '\0')) && ((abPadPressed.tail == '\0' && (bQuitGame == 0))))) {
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
    int bReady;
    BOOL bContinue;
    byte bAbort;
    int seqIdx;

    M1_StopLevelMusic(1);
    lev = pLevelBuffer;
    /* All 8 Planet X levels done (progress bit 2): the 67-screen gallery, else only level 0x45 */
    if ((((((abLevelProgress[0x1c] & LVP_FINISHED) == 0) || ((abLevelProgress[0x1d] & LVP_FINISHED) == 0)) || ((abLevelProgress[0x1e] & LVP_FINISHED) == 0)) || (((abLevelProgress[0x1f] & LVP_FINISHED) == 0 || ((abLevelProgress[0x3e] & LVP_FINISHED) == 0) ))) || (((abLevelProgress[0x88] & LVP_FINISHED) == 0 || (((abLevelProgress[0x89] & LVP_FINISHED) == 0 || (seqIdx = 0, (abLevelProgress[0x8a] & LVP_FINISHED) == 0)))))) {
        seqIdx = 0x44;
    }
    bAbort = 0;
    GOB_FreeGXData();
    M1_EndOfLevel();
    bInLevelSequence = 1;
    while ((bQuitGame == 0 && (bAbort == 0))) {
        /* 0 ends the list */
        level = (E_LEVEL)abLevelSequence[seqIdx];
        iPrevLevel = iCurrentLevel;
        if (level == LV_GRAVE1) break;
        DRAW_CacheClear(1);
        DEBUG_PrintToDebugger("Loading Level #%ld\n",level);
        iCurrentLevel = level;
        M1_OpenLevelDirectories();
        M1_LoadLevel(pLevelDirectory,lev,1);
        do {
            bReady = M1_LevelLoadStep(lev);
        } while (bReady == 0);
        M1_RelocateLevel(lev);
        M1_CloseLevelDirectories();
        /* Tall scrolling screens stream their objects; the others keep all of them */
        if (((iCurrentLevel == LV_CREDITS) || (iCurrentLevel == LV_SCREEN_134)) || (iCurrentLevel == LV_SCREEN_139)) {
            iObiIntroDistance = 0x780000;
            iObiRemoveDistance = 0x780000;
        }
        else {
            iObiRemoveDistance = 0x3e80000;
            iObiIntroDistance = 0;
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
            if (((bContinue == 0) || (abPadPressed.tongue != '\0')) || ((abPadPressed.jump != '\0' || ((abPadPressed.tail != '\0' || (bQuitGame != 0)))))) break;
        } while (bNewGameRequested == 0);
        M1_ExitLevel(lev);
        GOB_ClearTexInfoTable();
        RM_ClearTexInfoTable();
        SND_UnloadLevelSounds();
        M1_UnloadLevel(lev);
        seqIdx++;
    }
    M1_StopLevelMusic(1);
    bInLevelSequence = 0;
    iGameMode = GM_END;
    iAppState = APP_GAME;
}
