/* Start and end of the program, events, time and pause.

   The original has three threads: the game, the sound and the window. Here the game runs in the main thread. It asks
   for events whenever it reads the input or waits */
#include "gex.h"

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
/* A normal exit does not tell the page that the game is over */
#define exit emscripten_force_exit
#endif

static bool bShowDebugText;
static uint uTraceVblanks;
/* Time of the first vblank, in units of SDL_GetPerformanceCounter */
static Uint64 uClockStart;

/* Esc or the button of the window: asks, then ends the program */
void WIN_RequestClose(void)
{
    LOOK_GiveUp();
    if (bTrace != 0) {
        return;
    }
    WIN_PauseGame();
    if (VID_AskUser("Do you want to leave the game?")) {
        GAME_Exit();
    }
    WIN_ResumeGame();
}

/* F2: back to the title, where a new game begins. Asks first if a game would be lost, but not in a video, a demo or on
   a screen of the menus */
static void SYS_NewGame(void)
{
    bool bGameRuns;

    bGameRuns = (iAppState == APP_GAME && bPlayingDemo == 0) || iAppState == APP_BREAKOUT || iAppState == APP_SHOOTER;
    if (bGameRuns && iPlayingLevel == LV_TITLE) {
        return;
    }
    if (bGameRuns && (bPlayingLoadScene != 0 || (aLevelInfo[iPlayingLevel].flags & LVF_SCREEN) == 0)) {
        WIN_PauseGame();
        if (VID_AskUser("Do you want to end this game and start a new one?")) {
            bNewGameRequested = true;
        }
        WIN_ResumeGame();
        return;
    }
    bNewGameRequested = true;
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
        SYS_NewGame();
        break;
    case CMD_PAUSE:
        PAD_PressStart();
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

/* F1 options, F2 new game, F4 or Alt+Enter fullscreen, F5 window 320 x 240, F6 window 640 x 480, Esc quit */
static void SYS_KeyDown(const SDL_KeyboardEvent *event)
{
    if (event->repeat != 0) {
        return;
    }
    PAD_SetGamepadUsed(false);
    switch (event->keysym.sym) {
    case SDLK_F1:
        SYS_RunCommand(CMD_OPTIONS);
        break;
    case SDLK_F2:
        SYS_RunCommand(CMD_NEW_GAME);
        break;
    case SDLK_F4:
        VID_SetFullscreen(oSettings.set_bFullscreen == 0);
        break;
    case SDLK_F5:
        VID_SetWindowSize(SCREEN_WIDTH, SCREEN_HEIGHT);
        break;
    case SDLK_F6:
        VID_SetWindowSize(SCREEN_WIDTH * 2, SCREEN_HEIGHT * 2);
        break;
    case SDLK_RETURN:
        if ((event->keysym.mod & KMOD_ALT) != 0) {
            VID_SetFullscreen(oSettings.set_bFullscreen == 0);
        }
        break;
    case SDLK_ESCAPE:
        WIN_RequestClose();
        break;
    }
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
        break;
    case SDL_WINDOWEVENT:
        switch (event->window.event) {
        case SDL_WINDOWEVENT_FOCUS_GAINED:
            bInputActive = 1;
            WIN_ResumeGame();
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

/* Number of the picture that the TV of a 3DO would show now */
uint WIN_GetVblanks(void)
{
    Uint64 now;

    if (bTrace != 0) {
        return uTraceVblanks;
    }
    now = SDL_GetPerformanceCounter();
    if (uClockStart == 0) {
        /* A second ago: SYS_ShiftClock moves the start, and in the future it would give a huge number of vblanks */
        uClockStart = now - SDL_GetPerformanceFrequency();
    }
    return (uint)((now - uClockStart) * VBLANKS_PER_SECOND / SDL_GetPerformanceFrequency());
}

/* All vblanks from now on come later by that many units of SDL_GetPerformanceCounter, or earlier if it is negative */
void SYS_ShiftClock(int time)
{
    uClockStart += (Uint64)(Sint64)time;
}

/* For the times on the screen of the developers. A test always sees 0 */
uint SYS_GetMicroseconds(void)
{
    Uint64 now;
    Uint64 frequency;

    if (bTrace != 0) {
        return 0;
    }
    now = SDL_GetPerformanceCounter();
    frequency = SDL_GetPerformanceFrequency();
    return (uint)(now / frequency * 1000000 + now % frequency * 1000000 / frequency);
}

void WIN_WaitUntilVblank(uint vblank)
{
    LOOK_GiveUp();
    if (bTrace != 0) {
        /* No real time there: each test sees the same times */
        if ((int)(vblank - uTraceVblanks) > 0) {
            uTraceVblanks = vblank;
        }
        return;
    }
    while ((int)(vblank - WIN_GetVblanks()) > 0 && bQuitGame == 0) {
        SYS_Wait();
    }
}

void WIN_WaitVblanks(uint count)
{
    WIN_WaitUntilVblank(WIN_GetVblanks() + count);
}

bool WIN_IsPaused(void)
{
    return iPaused != 0;
}

/* Pauses game and sound: the window is in the background, or a question is open */
void WIN_PauseGame(void)
{
    if (iPaused == 0) {
        iPaused = 1;
        AUD_Pause(true);
    }
}

void WIN_ResumeGame(void)
{
    if (iPaused != 0) {
        iPaused = 0;
        AUD_Pause(false);
    }
}

/* 0x07B18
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

/* Saves the settings, frees everything and ends the program */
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
    exit(EXIT_SUCCESS);
}

/* The game in this folder: the files of the disc, or an image with a usual name */
static bool SYS_FindGameInFolder(const char *folder)
{
    static const char *const apszImages[] = {"gex.iso", "gex.bin", "gex.img", "Gex.iso",
                                             "Gex.bin", "GEX.ISO", "GEX.BIN"};
    char path[1100];
    int i;

    if (SYS_FindGameFiles(folder)) {
        return true;
    }
    for (i = 0; i < COUNT_OF(apszImages); i++) {
        snprintf(path, sizeof(path), "%s/%s", folder, apszImages[i]);
        if (SYS_FindGameFiles(path)) {
            return true;
        }
    }
    return false;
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
            if (SYS_FindGameInFolder(folder)) {
                return true;
            }
        }
    }
    programFolder = SDL_GetBasePath();
    bFound = programFolder != NULL && SYS_FindGameInFolder(programFolder);
    SDL_free(programFolder);
    return bFound;
}

/* Looks for the game: the path from the command line or the settings, the current folder, that of the program */
static void SYS_FindGame(const char *path)
{
    char chosen[GAME_PATH_SIZE];
    bool bFound;

    if (path != NULL) {
        if (!SYS_FindGameInFolder(path)) {
            ERR_Fatal("This is not the 3DO version of Gex: %s", path);
        }
        snprintf(oSettings.set_game, sizeof(oSettings.set_game), "%s", path);
        return;
    }
    if ((oSettings.set_game[0] != '\0' && SYS_FindGameInFolder(oSettings.set_game)) || SYS_FindGameInFolder(".")) {
        return;
    }
    bFound = SYS_FindGameNextToProgram();
    /* Not there: ask for it until it is right */
    while (!bFound && bTrace == 0) {
        if (!UI_ChooseGame(chosen, sizeof(chosen))) {
            break;
        }
        bFound = SYS_FindGameInFolder(chosen);
        if (bFound) {
            snprintf(oSettings.set_game, sizeof(oSettings.set_game), "%s", chosen);
        }
        else {
            VID_ShowError("This is not the 3DO version of Gex");
        }
    }
    if (!bFound) {
        ERR_Fatal(
            "The disc of Gex for the 3DO is missing. Start this program with an image of the disc: gex \"Gex.iso\"");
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
    const char *game;
    const char *trace;
    bool bSkipVideos;
    int level;
    int i;

    game = NULL;
    bSkipVideos = false;
    level = LV_TITLE;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--skip-videos") == 0) {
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
        else if (argv[i][0] != '-' && game == NULL) {
            game = argv[i];
        }
        else {
            printf("Usage: %s [<image of the disc, or folder with its files>] [--skip-videos] [--level <number>] "
                   "[--debug]\n",
                   argv[0]);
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
    SYS_FindGame(game);
    CDIO_OpenFileSystem();
    if (trace == NULL) {
        VID_Open();
        PAD_Open();
        AUD_Open();
        SND_Init();
    }
    SYS_LoadGameTexts();
    SAVE_Load();
    GAME_Main(bSkipVideos || oSettings.set_bVideos == 0, (E_LEVEL)level);
    GAME_Exit();
}
