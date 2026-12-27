#include "gex.h"

/* 0x40AF60
   Main loop of a game: runs game modes until one of them sets GM_END or the program quits */
void GAME_RunLevelLoop(void)
{
    E_LEVEL savedLevel;
    bool bDone;

    bDone = false;
    do {
        /* Runs the mode that the previous one asked for in iGameMode */
        savedLevel = iCurrentLevel;
        if (bQuitGame != 0) {
            break;
        }
        switch (iGameMode) {
        case GM_LEVEL_SELECT:
            GAME_ModeLevelSelect();
            break;
        case GM_PLAY_LEVEL:
            GAME_ModePlayLevel();
            break;
        case GM_LOAD_SCENE:
            GAME_ModeLoadScene();
            break;
        case GM_SEQUENCE:
            M1_PlayLevelSequence();
            break;
        case GM_TALLY:
            /* Tally: play its level, then go on to the level chosen before it */
            iCurrentLevel = LV_TALLY;
            GAME_ModePlayLevel();
        case GM_CHANGE_LEVEL:
            iGameMode = GM_PLAY_LEVEL;
            iCurrentLevel = savedLevel;
            break;
        default:
            bDone = true;
            iCurrentLevel = savedLevel;
        }
    } while (!bDone);
    M1_StopLevelMusic(1);
}

/* 0x40B000
   The whole game from start to end: starts all modules, runs GAME_RunLevelLoop, closes all modules */
void GAME_Run(void)
{
    FONTType font;

    GFX_InitCelLists();
    RIMP_Init();
    SND_Init();
    GFX_OpenGraphics();
    GFX_ShowBannerOnce();
    CDIO_LoadIdleFile();
    pDemoPlaybackBuffer = RIMP_Malloc(DEMO_FILE_SIZE);
    PAL_ResetFade();
    TXT_LoadFont(&font, pRootDirectory, GFILE_FONT);
    GOB_InitObjects();
    CLD_InitCollides();
    BLOC_OpenBlockSupport();
    PlayerInitData();
    GAME_RunLevelLoop();
    GOB_FreeGXData();
    BLOC_CloseBlockSupport();
    TXT_UnloadFont(&font);
    CDIO_CloseFileSystem();
    GFX_CloseGraphics();
    SND_Shutdown();
    /* BUG: also frees the tables of level files that are still open, but bLevelDirOpen and bWorldDirOpen stay 1.
       The next level reads the freed tables then */
    RIMP_FreeAll();
}

/* The window thread shows a video; waits for its end, any button stops it */
static void GAME_ShowVideo(char *fileName, int sleepMs)
{
    int bDone;

    bDone = 0;
    WIN_PostPlayAvi(fileName, &bDone);
    while (bDone == 0 && bQuitGame == 0) {
        Sleep(sleepMs);
        if (WIN_PollKeyboardAndJoystick(0) != 0 && bGameActive != 0) {
            WIN_PostStopAvi();
        }
    }
}

/* 0x40B0A0
   Game thread: starts the modules that are only needed once, then runs the parts of the program (iAppState) */
int GAME_Main(int bSkipIntro)
{
    bGameThreadRunning = 1;
    DRAW_InitPrimBuffer();
    GFX_InitCelLists();
    GFX_Init();
    iLevelSelectMenu = 0;
    iMsgBoxStyle = 0;
    GXINP_InitPads();
    if (bSkipIntro != 0) {
        iAppState = APP_GAME;
    }
    while ((uint)bQuitGame < 2) {
        /* 1 = only back to the title, 2 = end of the program */
        if (bQuitGame == 1) {
            bQuitGame = 0;
            iAppState = APP_GAME;
        }
        switch (iAppState) {
        case APP_LOGO_VIDEO:
            GAME_ShowVideo("AVI\\GEX000.AVI", 0);
            iAppState = APP_INTRO_VIDEO;
            break;
        case APP_INTRO_VIDEO:
            if (bNewGameRequested == 0) {
                GAME_ShowVideo("AVI\\GEX001.AVI", 0);
            }
            bNewGameRequested = 0;
            iAppState = APP_GAME;
            break;
        case APP_GAME:
            iCurrentLevel = LV_TITLE;
            iGameMode = GM_PLAY_LEVEL;
            GAME_Run();
            iCurrentLevel = LV_TITLE;
            iGameMode = GM_PLAY_LEVEL;
            break;
        case APP_PREVIEW_VIDEO:
            iAppState = APP_GAME;
            break;
        case APP_END_VIDEO:
            GAME_ShowVideo("AVI\\GEX002.AVI", 100);
            iAppState = APP_END_SEQUENCE;
            break;
        case APP_END_SEQUENCE:
            /* Ending gallery or credits */
            iGameMode = GM_SEQUENCE;
            GAME_Run();
        }
    }
    bGameThreadRunning = 0;
    return 0;
}

/* 0x40B2D0
   Game thread: waits here while the window is paused */
void GAME_WaitWhilePaused(void)
{
    if (iPaused == PAUSE_ACTIVE) {
        bGameThreadRunning = 0;
        do {
            if (bQuitGame != 0) {
                break;
            }
            Sleep(0);
            WIN_PollKeyboardAndJoystick(0);
        } while (iPaused != PAUSE_OFF);
        bGameThreadRunning = 1;
    }
}

/* 0x40B320
   Window thread: asks for a pause and waits until the game thread stands still; 0 = no game running */
int GAME_RequestPause(void)
{
    if (iAppState != APP_GAME && iAppState != APP_END_SEQUENCE) {
        return 0;
    }
    iPaused = PAUSE_REQUESTED;
    while (bGameThreadRunning != 0 && bQuitGame == 0) {
        Sleep(0);
        if (bBannerShown != 0) {
            WIN_RepaintIfNeeded();
        }
    }
    return 1;
}

/* 0x40B380
   Lets the game thread go on */
void GAME_ClearPause(void)
{
    iPaused = PAUSE_OFF;
}
