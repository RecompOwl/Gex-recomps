/* The settings: a text file with "name = value" lines. They are separate from the options of the game, which are in
   the saved game */
#include "gex.h"

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define DEFAULT_SFX_VOLUME 100
#define DEFAULT_VOICE_VOLUME 100
#define DEFAULT_MUSIC_VOLUME 100

Settings oSettings = {
    .set_bFullscreen = 0,
    .set_windowWidth = SCREEN_WIDTH * 3,
    .set_windowHeight = SCREEN_HEIGHT * 3,
    .set_bIntegerScale = 0,
    .set_bPauseInBackground = 1,
    .set_bVideos = 1,
    .set_b60FpsRendering = 0,
    .set_bSfx = 1,
    .set_bVoice = 1,
    .set_bMusic = 1,
    .set_nSfxVolume = DEFAULT_SFX_VOLUME,
    .set_nVoiceVolume = DEFAULT_VOICE_VOLUME,
    .set_nMusicVolume = DEFAULT_MUSIC_VOLUME,
    .set_bGamepad = 1,
    .set_eButtonLayout = LAYOUT_AUTO,
    .set_aKeys = {[BIND_UP] = SDL_SCANCODE_UP,
                  [BIND_DOWN] = SDL_SCANCODE_DOWN,
                  [BIND_LEFT] = SDL_SCANCODE_LEFT,
                  [BIND_RIGHT] = SDL_SCANCODE_RIGHT,
                  [BIND_A] = SDL_SCANCODE_C,
                  [BIND_B] = SDL_SCANCODE_Z,
                  [BIND_C] = SDL_SCANCODE_X,
                  [BIND_X] = SDL_SCANCODE_BACKSPACE,
                  [BIND_P] = SDL_SCANCODE_RETURN,
                  [BIND_L] = SDL_SCANCODE_V,
                  [BIND_R] = SDL_SCANCODE_B},
    .set_aPadButtons = {[BIND_A] = SDL_CONTROLLER_BUTTON_B,
                        [BIND_B] = SDL_CONTROLLER_BUTTON_X,
                        [BIND_C] = SDL_CONTROLLER_BUTTON_A,
                        [BIND_X] = SDL_CONTROLLER_BUTTON_BACK,
                        [BIND_P] = SDL_CONTROLLER_BUTTON_START,
                        [BIND_L] = SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
                        [BIND_R] = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER},
};

/* As they are above, for "Set defaults" in the options window */
static Settings oDefaultSettings;

typedef struct NumberSetting {
    const char *nse_name;
    int *nse_value;
    int nse_min;
    int nse_max;
} NumberSetting;

static const NumberSetting aNumberSettings[] = {
    {"fullscreen", &oSettings.set_bFullscreen, 0, 1},
    {"window_width", &oSettings.set_windowWidth, SCREEN_WIDTH / 2, 16384},
    {"window_height", &oSettings.set_windowHeight, SCREEN_HEIGHT / 2, 16384},
    {"integer_scaling", &oSettings.set_bIntegerScale, 0, 1},
    {"gamepad", &oSettings.set_bGamepad, 0, 1},
    {"pause_in_background", &oSettings.set_bPauseInBackground, 0, 1},
    {"videos", &oSettings.set_bVideos, 0, 1},
    {"60fps_rendering", &oSettings.set_b60FpsRendering, 0, 1},
    {"sound_effects", &oSettings.set_bSfx, 0, 1},
    {"voice", &oSettings.set_bVoice, 0, 1},
    {"music", &oSettings.set_bMusic, 0, 1},
    {"sound_effects_volume", &oSettings.set_nSfxVolume, 0, 100},
    {"voice_volume", &oSettings.set_nVoiceVolume, 0, 100},
    {"music_volume", &oSettings.set_nMusicVolume, 0, 100},
};

#define SETTINGS_FILE_NAME "gex3do.ini"

static const char *const apszBindingNames[NUM_BINDINGS] = {"up", "down", "left", "right", "a", "b",
                                                           "c",  "x",    "p",    "l",     "r"};

/* Path of a file in the folder of the user for this program */
bool SYS_GetUserPath(const char *name, char *path, size_t size)
{
    char *folder;

    folder = SDL_GetPrefPath("", "GexDecomp");
    if (folder == NULL) {
        return false;
    }
    snprintf(path, size, "%s%s", folder, name);
    SDL_free(folder);
    return true;
}

/* A test does not touch the files of the user */
FILE *SYS_OpenUserFile(const char *name, const char *mode)
{
    char path[1100];

    LOOK_GiveUp();
    if (bTrace != 0) {
        return NULL;
    }
    return SYS_GetUserPath(name, path, sizeof(path)) ? SYS_OpenPath(path, mode) : NULL;
}

/* Call it after a file in the folder of the user has been written */
void SYS_UserFilesChanged(void)
{
#ifdef __EMSCRIPTEN__
    /* The page keeps this folder in the browser */
    EM_ASM(if (typeof IDBFS != "undefined") FS.syncfs(false, function(){}););
#endif
}

static const char *const apszLayoutSettings[NUM_BUTTON_LAYOUTS] = {"auto", "xbox", "playstation", "nintendo", "3do"};

/* For the options window */
const char *const apszButtonLayouts[NUM_BUTTON_LAYOUTS] = {"Automatic", "Xbox", "PlayStation", "Nintendo", "3DO"};

/* What a key or button does. The layout of the 3DO also shows the button of its pad */
const char *PAD_GetBindingLabel(int binding)
{
    static const char *const apszLabels[NUM_BINDINGS] = {"Up",   "Down", "Left",  "Right", "Tongue",     "Tail whip",
                                                         "Jump", "Back", "Pause", "Run",   "Cheat codes"};
    static const char *const apsz3doLabels[NUM_BINDINGS] = {"Up",         "Down",          "Left",           "Right",
                                                            "Tongue (A)", "Tail whip (B)", "Jump (C)",       "Back (X)",
                                                            "Pause (P)",  "Run (L)",       "Cheat codes (R)"};

    return oSettings.set_eButtonLayout == LAYOUT_3DO ? apsz3doLabels[binding] : apszLabels[binding];
}

/* Path of the game in the settings */
char *SYS_GetGamePath(void)
{
    return oSettings.set_game;
}

/* "Defaults" on a page of the options window */
void SYS_ResetSettings(int page)
{
    switch (page) {
    case PAGE_DISPLAY:
        oSettings.set_bIntegerScale = oDefaultSettings.set_bIntegerScale;
        break;
    case PAGE_SOUND:
        oSettings.set_bSfx = oDefaultSettings.set_bSfx;
        oSettings.set_bVoice = oDefaultSettings.set_bVoice;
        oSettings.set_bMusic = oDefaultSettings.set_bMusic;
        oSettings.set_nSfxVolume = oDefaultSettings.set_nSfxVolume;
        oSettings.set_nVoiceVolume = oDefaultSettings.set_nVoiceVolume;
        oSettings.set_nMusicVolume = oDefaultSettings.set_nMusicVolume;
        break;
    case PAGE_CONTROLLER:
        oSettings.set_bGamepad = oDefaultSettings.set_bGamepad;
        oSettings.set_gamepadId[0] = '\0';
        oSettings.set_gamepadName[0] = '\0';
        oSettings.set_eButtonLayout = oDefaultSettings.set_eButtonLayout;
        memcpy(oSettings.set_aPadButtons, oDefaultSettings.set_aPadButtons, sizeof(oSettings.set_aPadButtons));
        PAD_Open();
        break;
    case PAGE_KEYBOARD:
        memcpy(oSettings.set_aKeys, oDefaultSettings.set_aKeys, sizeof(oSettings.set_aKeys));
        break;
    case PAGE_GAME:
        oSettings.set_bVideos = oDefaultSettings.set_bVideos;
        oSettings.set_bPauseInBackground = oDefaultSettings.set_bPauseInBackground;
        break;
    case PAGE_EXTRA:
        oSettings.set_b60FpsRendering = oDefaultSettings.set_b60FpsRendering;
        break;
    }
}

/* Rest of the text behind the start, NULL when it starts with something else */
static const char *SYS_SkipStart(const char *text, const char *start)
{
    size_t length;

    length = strlen(start);
    return strncmp(text, start, length) == 0 ? text + length : NULL;
}

static void SYS_ApplySetting(const char *name, const char *value)
{
    const NumberSetting *setting;
    const char *action;
    int number;
    size_t i;

    if (strcmp(name, "game") == 0) {
        snprintf(oSettings.set_game, sizeof(oSettings.set_game), "%s", value);
        return;
    }
    if (strcmp(name, "controller") == 0) {
        snprintf(oSettings.set_gamepadId, sizeof(oSettings.set_gamepadId), "%s", value);
        return;
    }
    if (strcmp(name, "controller_name") == 0) {
        snprintf(oSettings.set_gamepadName, sizeof(oSettings.set_gamepadName), "%s", value);
        return;
    }
    for (i = 0; i < COUNT_OF(aNumberSettings); i++) {
        setting = &aNumberSettings[i];
        if (strcmp(name, setting->nse_name) == 0) {
            number = atoi(value);
            *setting->nse_value = min(max(number, setting->nse_min), setting->nse_max);
            return;
        }
    }
    for (i = 0; i < NUM_BUTTON_LAYOUTS; i++) {
        if (strcmp(name, "controller_layout") == 0 && strcmp(value, apszLayoutSettings[i]) == 0) {
            oSettings.set_eButtonLayout = (int)i;
            return;
        }
    }
    for (i = 0; i < NUM_BINDINGS; i++) {
        action = SYS_SkipStart(name, "key_");
        if (action != NULL && strcmp(action, apszBindingNames[i]) == 0) {
            number = SDL_GetScancodeFromName(value);
            if (number != SDL_SCANCODE_UNKNOWN) {
                oSettings.set_aKeys[i] = number;
            }
            return;
        }
        action = SYS_SkipStart(name, "pad_");
        if (action != NULL && i >= FIRST_PAD_BINDING && strcmp(action, apszBindingNames[i]) == 0) {
            number = SDL_GameControllerGetButtonFromString(value);
            if (number != SDL_CONTROLLER_BUTTON_INVALID) {
                oSettings.set_aPadButtons[i] = number;
            }
            return;
        }
    }
}

/* Cuts the spaces off both ends */
static char *SYS_Trim(char *text)
{
    size_t length;

    while (isspace((byte)*text)) {
        text++;
    }
    length = strlen(text);
    while (length > 0 && isspace((byte)text[length - 1])) {
        length--;
    }
    text[length] = '\0';
    return text;
}

void SYS_LoadSettings(void)
{
    char line[1200];
    char *value;
    FILE *file;

    oDefaultSettings = oSettings;
    file = SYS_OpenUserFile(SETTINGS_FILE_NAME, "r");
    if (file == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        value = strchr(line, '=');
        if (line[0] != '#' && value != NULL) {
            *value = '\0';
            SYS_ApplySetting(SYS_Trim(line), SYS_Trim(value + 1));
        }
    }
    fclose(file);
}

void SYS_SaveSettings(void)
{
    FILE *file;
    size_t i;

    file = SYS_OpenUserFile(SETTINGS_FILE_NAME, "w");
    if (file == NULL) {
        return;
    }
    fprintf(file, "# Settings of Gex. The names of keys and gamepad buttons are those of SDL\n");
    fprintf(file, "game = %s\n", oSettings.set_game);
    for (i = 0; i < COUNT_OF(aNumberSettings); i++) {
        fprintf(file, "%s = %d\n", aNumberSettings[i].nse_name, *aNumberSettings[i].nse_value);
    }
    fprintf(file, "controller = %s\n", oSettings.set_gamepadId);
    fprintf(file, "controller_name = %s\n", oSettings.set_gamepadName);
    fprintf(file, "controller_layout = %s\n", apszLayoutSettings[oSettings.set_eButtonLayout]);
    for (i = 0; i < NUM_BINDINGS; i++) {
        fprintf(file, "key_%s = %s\n", apszBindingNames[i], SDL_GetScancodeName((SDL_Scancode)oSettings.set_aKeys[i]));
    }
    for (i = FIRST_PAD_BINDING; i < NUM_BINDINGS; i++) {
        fprintf(file, "pad_%s = %s\n", apszBindingNames[i],
                SDL_GameControllerGetStringForButton((SDL_GameControllerButton)oSettings.set_aPadButtons[i]));
    }
    fclose(file);
    SYS_UserFilesChanged();
}
