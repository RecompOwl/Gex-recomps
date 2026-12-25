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
            /* fall through */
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
    static FONTType font;

    GFX_InitCelLists();
    SND_Init();
    GFX_OpenGraphics();
    GFX_ShowBannerOnce();
    pDemoPlaybackBuffer = RIMP_Malloc(DEMO_FILE_SIZE);
    PAL_ResetFade();
    TXT_LoadFont(&font, GFILE_FONT);
    GOB_InitObjects();
    CLD_InitCollides();
    PlayerInitData();
    GAME_RunLevelLoop();
    /* The original does not free the level here: after the end of the game its files are still "open", and the next level
       reads tables that RIMP_FreeAll freed */
    M1_EndOfLevel();
    GOB_FreeIdleAnims();
    GOB_FreeGXData();
    GFX_CloseGraphics();
    M1_StopLevelMusic(1);
    RIMP_FreeAll();
}

/* 0x40B0A0
   Starts the modules that are only needed once, then runs the parts of the program (iAppState). The first game begins
   in startLevel, normally the title */
int GAME_Main(bool bSkipIntro, E_LEVEL startLevel)
{
    DRAW_InitPrimBuffer();
    GFX_InitCelLists();
    GFX_Init();
    iLevelSelectMenu = 0;
    iMsgBoxStyle = 0;
    GXINP_InitPads();
    if (bSkipIntro) {
        iAppState = APP_GAME;
    }
    while (bQuitGame == 0) {
        switch (iAppState) {
        case APP_LOGO_VIDEO:
            VID_PlayVideo("AVI/GEX000.AVI");
            iAppState = APP_INTRO_VIDEO;
            break;
        case APP_INTRO_VIDEO:
            if (bNewGameRequested == 0) {
                VID_PlayVideo("AVI/GEX001.AVI");
            }
            bNewGameRequested = 0;
            iAppState = APP_GAME;
            break;
        case APP_GAME:
            iCurrentLevel = startLevel;
            startLevel = LV_TITLE;
            iGameMode = GM_PLAY_LEVEL;
            GAME_Run();
            iCurrentLevel = LV_TITLE;
            iGameMode = GM_PLAY_LEVEL;
            break;
        case APP_3:
            iAppState = APP_GAME;
            break;
        case APP_END_VIDEO:
            VID_PlayVideo("AVI/GEX002.AVI");
            iAppState = APP_END_SEQUENCE;
            break;
        case APP_END_SEQUENCE:
            /* Ending gallery or credits */
            iGameMode = GM_SEQUENCE;
            GAME_Run();
            break;
        default:
            break;
        }
    }
    return 0;
}

/* 0x40B2D0
   Waits here while the window is paused */
void GAME_WaitWhilePaused(void)
{
    while (iPaused == PAUSE_ACTIVE && bQuitGame == 0) {
        SYS_Wait();
        /* Forget the keys */
        WIN_PollKeyboardAndJoystick(0);
    }
}
