#include "gex_hidden.h"

/* 0x054A4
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

/* 0x0577C
   The whole game from start to end: starts all modules, runs GAME_RunLevelLoop, closes all modules */
void GAME_Run(void)
{
    static FONTType font;

    GFX_OpenGraphics();
    TXT_LoadFont(&font, GFILE_FONT);
    GOB_InitObjects();
    CLD_InitCollides();
    PlayerInitData();
    GAME_RunLevelLoop();
    /* The original does not free the level here: after the end of the game its directories are still "open", and the
       next level reads tables that are gone. A level that has only been started counts too */
    bLevelLoaded = 1;
    M1_EndOfLevel();
    GOB_FreeIdleAnims();
    GOB_FreeGXData();
    SND_StopMusic();
    SND_FreeVoice();
    RIMP_FreeAll();
}

/* 0x58E8 */
static byte *SPLASH_FadeInImage(int fileNo)
{
    byte *image;

    image = GFX_LoadBackImage(pRootDirectory, fileNo);
    GFX_CopyImageToScreen(image);
    GFX_PresentFrame();
    GFX_FadeFromBlack(15);
    return image;
}

/* 0x5A30
   Shows the pictures in front of the first video, 3 seconds each */
static void SPLASH_ShowAll(void)
{
    byte *image;
    int i;

    GFX_OpenGraphics();
    for (i = 0; aiSplashFiles[i] >= 0 && bQuitGame == 0 && !bNewGameRequested; i++) {
        image = SPLASH_FadeInImage(aiSplashFiles[i]);
        WIN_WaitVblanks(3 * VBLANKS_PER_SECOND);
        GFX_FadeToBlack(15);
        RIMP_Free(image);
    }
}

/* 0x6030
   Runs the parts of the program (iAppState). The first game begins in startLevel, normally the title */
int GAME_Main(bool bSkipIntro, E_LEVEL startLevel)
{
    if (bSkipIntro) {
        iAppState = APP_GAME;
    }
    if (GAME_ChooseHiddenGame(startLevel)) {
        startLevel = LV_TITLE;
    }
    while (bQuitGame == 0) {
        switch (iAppState) {
        case APP_LOGO_VIDEO:
            SPLASH_ShowAll();
            VID_PlayVideo("logothin");
            iAppState = APP_INTRO_VIDEO;
            break;
        case APP_INTRO_VIDEO:
            VID_PlayVideo("gexiall");
            iAppState = APP_GAME;
            break;
        case APP_GAME:
            iCurrentLevel = startLevel;
            startLevel = LV_TITLE;
            iGameMode = TRACE_GetStartMode();
            GAME_Run();
            iCurrentLevel = LV_TITLE;
            iGameMode = GM_PLAY_LEVEL;
            break;
        case APP_PREVIEW_VIDEO:
            VID_PlayVideo("bask");
            iAppState = APP_LOGO_VIDEO;
            break;
        case APP_END_VIDEO:
            VID_PlayVideo("gexoall");
            iAppState = APP_END_SEQUENCE;
            break;
        case APP_END_SEQUENCE:
            /* Ending gallery or credits */
            iGameMode = GM_SEQUENCE;
            GAME_Run();
            break;
        case APP_SHOOTER:
            GAME_RunShooter();
            break;
        case APP_BREAKOUT:
            GAME_RunBreakout();
            break;
        default:
            bQuitGame = 1;
            break;
        }
    }
    return 0;
}

/* Waits here while the window is in the background */
void GAME_WaitWhilePaused(void)
{
    while (iPaused != 0 && bQuitGame == 0) {
        SYS_Wait();
    }
}
