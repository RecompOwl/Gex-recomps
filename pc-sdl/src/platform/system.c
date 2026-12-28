/* Start and end of the program, events, time and pause.

   The original has three threads: the game, the sound and the window. Here the game runs in the main thread. It asks for
   events whenever it reads the input or waits */
#include "gex.h"

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
/* A normal exit does not tell the page that the game is over */
#define exit emscripten_force_exit
#endif

static bool bShowDebugText;
/* Begin of the next frame, in units of SDL_GetPerformanceCounter */
static Sint64 iNextFrameTime;

/* F2: ask, unless only a demo runs. Not during a load scene and on the title */
static void WIN_NewGameCommand(void)
{
    if (bPlayingLoadScene != 0 || iPlayingLevel == LV_TITLE || bPlayerAutoWalk != 0) {
        return;
    }
    if (bPlayingDemo == 0) {
        WIN_PauseGame();
        if (!VID_AskUser(pszRestartConfirmation)) {
            return;
        }
    }
    bNewGameRequested = 1;
    WIN_ResumeGame();
}

/* F3, Pause key, Start on the gamepad */
static void WIN_TogglePause(void)
{
    if (bGameActive == 0) {
        WIN_ResumeGame();
    }
    else {
        WIN_PauseGame();
    }
}

/* 0x404F70
   "Exit": asks, then ends the program */
void WIN_RequestClose(void)
{
    LOOK_GiveUp();
    if (bTrace != 0) {
        return;
    }
    WIN_PauseGame();
    if (VID_AskUser(pszExitConfirmation)) {
        GAME_Exit();
    }
}

/* A window of the program is open: the game waits, then goes on as before */
static void SYS_ShowWindow(int command)
{
    bool bWasPaused;

    bWasPaused = WIN_IsPaused();
    WIN_PauseGame();
    if (command == CMD_ABOUT) {
        VID_ShowAbout();
    }
    else {
        VID_ShowOptions(command - CMD_OPTIONS);
        SYS_SaveSettings();
    }
    /* The other window took the keys away from the game for a moment; this is no reason for a pause */
    SDL_PumpEvents();
    SDL_FlushEvent(SDL_WINDOWEVENT);
    SDL_FlushEvent(SDL_KEYDOWN);
    SDL_FlushEvent(SDL_CONTROLLERBUTTONDOWN);
    bInputActive = 1;
    VID_Repaint();
    if (!bWasPaused) {
        WIN_ResumeGame();
    }
}

/* The menu bar, and the keys for the same commands */
void SYS_RunCommand(int command)
{
    switch (command) {
    case CMD_NONE:
        break;
    case CMD_NEW_GAME:
        WIN_NewGameCommand();
        break;
    case CMD_PAUSE:
        WIN_TogglePause();
        break;
    case CMD_EXIT:
        WIN_RequestClose();
        break;
    case CMD_FULLSCREEN:
        VID_SetFullscreen(oSettings.set_bFullscreen == 0);
        break;
    case CMD_INTEGER_SCALE:
        oSettings.set_bIntegerScale = oSettings.set_bIntegerScale == 0;
        VID_Repaint();
        break;
    default:
        SYS_ShowWindow(command);
        break;
    }
}

/* The keys as the game sees them */
static int SYS_TranslateKey(SDL_Keycode key)
{
    switch (key) {
    case SDLK_BACKSPACE:
        return KEY_BACKSPACE;
    case SDLK_TAB:
        return KEY_TAB;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        return KEY_ENTER;
    case SDLK_ESCAPE:
        return KEY_ESCAPE;
    case SDLK_LEFT:
        return KEY_LEFT;
    case SDLK_RIGHT:
        return KEY_RIGHT;
    case SDLK_UP:
        return KEY_UP;
    case SDLK_DOWN:
        return KEY_DOWN;
    default:
        return key >= ' ' && key <= '~' ? (int)key : KEY_NONE;
    }
}

/* F1 options, F2 new game, F3 or Pause: pause, F4 or Alt+Enter fullscreen, F5 small window, F6 a window twice as large,
   Esc quit */
static void SYS_KeyDown(const SDL_KeyboardEvent *event)
{
    if (event->repeat == 0) {
        PAD_SetGamepadUsed(false);
        switch (event->keysym.sym) {
        case SDLK_F1:
            SYS_RunCommand(CMD_OPTIONS);
            return;
        case SDLK_F2:
            WIN_NewGameCommand();
            return;
        case SDLK_F3:
        case SDLK_PAUSE:
            WIN_TogglePause();
            return;
        case SDLK_F4:
            VID_SetFullscreen(oSettings.set_bFullscreen == 0);
            return;
        case SDLK_F5:
            VID_SetWindowSize(SCREEN_WIDTH, WINDOW_HEIGHT);
            return;
        case SDLK_F6:
            VID_SetWindowSize(SCREEN_WIDTH * 2, WINDOW_HEIGHT * 2);
            return;
        case SDLK_RETURN:
            if ((event->keysym.mod & KMOD_ALT) != 0) {
                VID_SetFullscreen(oSettings.set_bFullscreen == 0);
                return;
            }
            break;
        case SDLK_ESCAPE:
            /* On the password screen and in the options Esc goes back, in a video it ends the video */
            if (bPassScreenDrawn != 0 && iPlayingLevel == LV_TITLE) {
                WIN_ResumeGame();
            }
            else if (bVideoPlaying == 0 && iPlayingLevel != LV_OPTIONS_SCREEN) {
                WIN_RequestClose();
                return;
            }
            break;
        }
    }
    KEY_Pressed(SYS_TranslateKey(event->keysym.sym),
                event->repeat == 0 ? (int)event->keysym.scancode : SDL_SCANCODE_UNKNOWN);
}

static void SYS_HandleEvent(const SDL_Event *event)
{
    switch (event->type) {
    case SDL_QUIT:
        WIN_RequestClose();
        break;
    case SDL_KEYDOWN:
        SYS_KeyDown(&event->key);
        break;
    case SDL_KEYUP:
        /* Letters of the cheat codes. Any other key ends the word */
        M1_CheatKeyTyped(event->key.keysym.sym >= ' ' && event->key.keysym.sym <= '~' ? (char)event->key.keysym.sym
                                                                                      : '\0');
        break;
    case SDL_CONTROLLERDEVICEADDED:
        PAD_DeviceAdded(event->cdevice.which);
        break;
    case SDL_CONTROLLERDEVICEREMOVED:
        PAD_DeviceRemoved(event->cdevice.which);
        break;
    case SDL_CONTROLLERAXISMOTION:
        PAD_AxisMoved(event->caxis.value);
        break;
    case SDL_CONTROLLERBUTTONDOWN:
        PAD_SetGamepadUsed(true);
        if (event->cbutton.button == SDL_CONTROLLER_BUTTON_START) {
            WIN_TogglePause();
        }
        else {
            PAD_ButtonPressed(event->cbutton.button);
        }
        break;
    case SDL_WINDOWEVENT:
        switch (event->window.event) {
        case SDL_WINDOWEVENT_FOCUS_GAINED:
            bInputActive = 1;
            break;
        case SDL_WINDOWEVENT_FOCUS_LOST:
            bInputActive = 0;
            if (oSettings.set_bPauseInBackground != 0) {
                WIN_PauseGame();
            }
            break;
        case SDL_WINDOWEVENT_SIZE_CHANGED:
            VID_RememberWindow();
            VID_Repaint();
            break;
        case SDL_WINDOWEVENT_EXPOSED:
            VID_Repaint();
            break;
        }
        break;
    }
}

/* Handles all events that came since the last call */
void SYS_PumpEvents(void)
{
    SDL_Event event;

    if (bTrace != 0) {
        return;
    }
    while (SDL_PollEvent(&event)) {
        SYS_HandleEvent(&event);
    }
    SYS_RunCommand(UI_TakeCommand());
}

/* For loops that wait for something: events, then a short sleep */
void SYS_Wait(void)
{
    LOOK_GiveUp();
    if (bTrace == 0) {
        SYS_PumpEvents();
        SDL_Delay(1);
    }
}

/* For loops that show a picture in each round without WIN_FrameLimiter: 60 rounds per second. The original does not wait there and
   runs as fast as the computer can draw */
void WIN_WaitVblank(void)
{
    static Uint32 uNextTime;
    Uint32 now;
    int early;

    LOOK_GiveUp();
    if (bTrace != 0) {
        return;
    }
    now = SDL_GetTicks();
    uNextTime += TIMER_TICK_MS;
    early = (int)(uNextTime - now);
    if (early > 0 && early <= TIMER_TICK_MS) {
        SDL_Delay((Uint32)early);
    }
    else {
        /* Late, or the first round of a loop */
        uNextTime = now;
    }
}

static void SYS_WaitUntil(Sint64 time)
{
    Sint64 early;

    while ((early = time - (Sint64)SDL_GetPerformanceCounter()) > 0) {
        SDL_Delay(max((Uint32)(early * 1000 / (Sint64)SDL_GetPerformanceFrequency()), 1));
    }
}

/* Waits for the middle between two frames. false = it is over already, no time for a picture more */
bool SYS_WaitForHalfFrame(void)
{
    Sint64 frameTime;
    Sint64 middle;

    if (bTrace != 0) {
        return true;
    }
    frameTime = (Sint64)SDL_GetPerformanceFrequency() / TICKS_PER_SECOND;
    middle = iNextFrameTime + frameTime / 2;
    if (iNextFrameTime == 0 || (Sint64)SDL_GetPerformanceCounter() - middle > frameTime / 8) {
        return false;
    }
    SYS_WaitUntil(middle);
    return true;
}

/* 0x405120
   Waits until the next frame begins, 30 per second. 0 = this frame is late, do not draw it. The original counts in whole
   milliseconds, 33 for each frame, which does not fit a screen with 60 Hz */
int WIN_FrameLimiter(void)
{
    Sint64 frameTime;
    Sint64 now;
    Sint64 late;

    if (bTrace != 0) {
        return 1;
    }
    frameTime = (Sint64)SDL_GetPerformanceFrequency() / TICKS_PER_SECOND;
    now = (Sint64)SDL_GetPerformanceCounter();
    if (iNextFrameTime == 0) {
        iNextFrameTime = now;
        return 1;
    }
    iNextFrameTime += frameTime;
    late = now - iNextFrameTime;
    /* More than 10 frames late: start counting again */
    if (late > 10 * frameTime) {
        iNextFrameTime = now;
        return 1;
    }
    /* More than one frame late: skip drawing */
    if (late >= 0) {
        return late < frameTime;
    }
    SYS_WaitUntil(iNextFrameTime);
    return 1;
}

/* All frames from now on come later by that many units of SDL_GetPerformanceCounter, or earlier if it is negative */
void SYS_ShiftClock(int time)
{
    iNextFrameTime += time;
}

bool WIN_IsPaused(void)
{
    return bGameActive == 0;
}

/* 0x4051D0
   Pauses game and sound. The game draws one more frame, then GAME_WaitWhilePaused waits */
void WIN_PauseGame(void)
{
    if (bGameActive == 0) {
        return;
    }
    if (iAppState == APP_GAME || iAppState == APP_END_SEQUENCE) {
        iPaused = PAUSE_REQUESTED;
    }
    AUD_Pause(true);
    bGameActive = 0;
}

/* 0x405240
   Ends the pause */
void WIN_ResumeGame(void)
{
    if (bGameActive != 0) {
        return;
    }
    iPaused = PAUSE_OFF;
    AUD_Pause(false);
    bGameActive = 1;
}

/* 0x405390
   The original function is empty: 146 calls still pass their messages here. With --debug they are printed */
void DEBUG_Printf(const char *format, ...)
{
    va_list args;

    if (bShowDebugText && !bLookingAhead) {
        va_start(args, format);
        vfprintf(stderr, format, args);
        va_end(args);
    }
}

/* An error after which the game cannot go on */
void ERR_Fatal(const char *format, ...)
{
    char text[512];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (bTrace != 0) {
        fprintf(stderr, "%s\n", text);
    }
    else {
        VID_ShowError(text);
    }
    exit(EXIT_FAILURE);
}

/* 0x4064D0
   Saves the settings, frees everything and ends the program */
void GAME_Exit(void)
{
    if (bTrace == 0) {
        SYS_SaveSettings();
        SND_Shutdown();
        PAD_Close();
        UI_Close();
        VID_Close();
        SDL_Quit();
    }
    SND_FreeSfxFile();
    exit(EXIT_SUCCESS);
}

/* Looks in the folder of the program. An AppImage runs in a hidden folder, so first in the one with its file */
static bool SYS_FindGameNextToProgram(void)
{
    char folder[GAME_PATH_SIZE];
    const char *appImage;
    char *programFolder;
    char *end;
    bool bFound;

    appImage = SDL_getenv("APPIMAGE");
    if (appImage != NULL) {
        snprintf(folder, sizeof(folder), "%s", appImage);
        end = strrchr(folder, '/');
        if (end != NULL) {
            *end = '\0';
            if (SYS_FindGameFolder(folder)) {
                return true;
            }
        }
    }
    programFolder = SDL_GetBasePath();
    bFound = programFolder != NULL && SYS_FindGameFolder(programFolder);
    SDL_free(programFolder);
    return bFound;
}

/* Looks for the installed game: the folder from the command line or the settings, the current one, that of the program */
static void SYS_FindGame(const char *folder)
{
    char chosen[GAME_PATH_SIZE];
    bool bFound;

    if (folder != NULL) {
        if (!SYS_FindGameFolder(folder)) {
            ERR_Fatal("Gex is not installed in %s", folder);
        }
        snprintf(oSettings.set_folder, sizeof(oSettings.set_folder), "%s", folder);
        return;
    }
    if ((oSettings.set_folder[0] != '\0' && SYS_FindGameFolder(oSettings.set_folder)) || SYS_FindGameFolder(".")) {
        return;
    }
    bFound = SYS_FindGameNextToProgram();
    /* Not there: ask for it until it is right */
    while (!bFound && bTrace == 0) {
        if (!UI_ChooseGame(chosen, sizeof(chosen))) {
            break;
        }
        bFound = SYS_FindGameFolder(chosen);
        if (bFound) {
            snprintf(oSettings.set_folder, sizeof(oSettings.set_folder), "%s", chosen);
        }
        else {
            VID_ShowError("Gex is not installed in this folder");
        }
    }
    if (!bFound) {
        ERR_Fatal(
            "The files of the game are missing. Start this program in the folder of Gex, or with --folder and the "
            "folder of Gex");
    }
}

/* Returns the level to record */
static int SYS_StartTrace(const char *arguments)
{
    char fileName[300];
    int level;
    int seed;
    int nTicks;

    if (sscanf(arguments, "%d,%d,%d,%299[^\n]", &level, &seed, &nTicks, fileName) != 4) {
        ERR_Fatal("GEX_TRACE: level,seed of the input,number of ticks,file");
    }
    TRACE_Start(seed, nTicks, fileName);
    return level;
}

int main(int argc, char *argv[])
{
    const char *folder;
    const char *trace;
    bool bSkipVideos;
    int level;
    int i;

    folder = NULL;
    bSkipVideos = false;
    level = LV_TITLE;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--folder") == 0 && i + 1 < argc) {
            i++;
            folder = argv[i];
        }
        else if (strcmp(argv[i], "--skip-videos") == 0) {
            bSkipVideos = true;
        }
        else if (strcmp(argv[i], "--level") == 0 && i + 1 < argc) {
            i++;
            level = atoi(argv[i]);
            bSkipVideos = true;
        }
        else if (strcmp(argv[i], "--debug") == 0) {
            bShowDebugText = true;
        }
        else {
            printf("Usage: %s [--folder <folder of Gex>] [--skip-videos] [--level <number>] [--debug]\n", argv[0]);
            return strcmp(argv[i], "--help") == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
        }
    }
    trace = getenv("GEX_TRACE");
    if (trace != NULL) {
        level = SYS_StartTrace(trace);
        bSkipVideos = true;
    }
    else {
        /* Ctrl+C in a terminal ends the program without a question */
        SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
#ifdef SDL_HINT_WINDOWS_DPI_AWARENESS
        /* Else Windows enlarges the window itself, which blurs the picture */
        SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif
        /* On Nintendo controllers A and B, X and Y have changed places. The place of a button counts, not its letter */
        SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0", SDL_HINT_OVERRIDE);
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0 &&
            SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
            ERR_Fatal("SDL does not start: %s", SDL_GetError());
        }
        SYS_LoadSettings();
    }
    if (level < 0 || level >= NUM_LEVELS) {
        ERR_Fatal("The levels have the numbers 0 to %d", NUM_LEVELS - 1);
    }
    SYS_FindGame(folder);
    WIN_LoadGameStrings();
    SYS_LoadGameIcon();
    SND_LoadSfxFile();
    pVram = calloc((size_t)VRAM_WIDTH * VRAM_HEIGHT, sizeof(*pVram));
    if (pVram == NULL) {
        ERR_Fatal("Not enough memory");
    }
    pDibBits = pVram;
    if (trace == NULL) {
        VID_Open();
        PAD_Open();
        AUD_Open();
    }
    bGameActive = 1;
    GAME_Main(bSkipVideos || oSettings.set_bVideos == 0, (E_LEVEL)level);
    GAME_Exit();
}
