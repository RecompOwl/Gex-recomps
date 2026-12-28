/* What the game needs from the computer: src/platform, with SDL2 */
#ifndef GEX_PLATFORM_H
#define GEX_PLATFORM_H

#include "gex_base.h"

#ifdef __cplusplus
extern "C" {
#endif

/* iPaused. An event asks for the pause, the game draws one more frame and waits */
enum E_PAUSE { PAUSE_OFF = 0, PAUSE_REQUESTED = 1, PAUSE_ACTIVE = 2 };

/* iLastKey: a letter, a digit, or one of these */
enum E_KEY {
    KEY_NONE = 0,
    KEY_BACKSPACE = 8,
    KEY_TAB = 9,
    KEY_ENTER = 13,
    KEY_ESCAPE = 27,
    KEY_LEFT = 0x100,
    KEY_RIGHT,
    KEY_UP,
    KEY_DOWN
};

/* aKeyBindings and aPadBindings. The gamepad has only the last four, its directions are fixed */
enum E_BINDING { BIND_UP, BIND_DOWN, BIND_LEFT, BIND_RIGHT, BIND_JUMP, BIND_WHIP, BIND_LASH, BIND_RUN, NUM_BINDINGS };
#define FIRST_PAD_BINDING BIND_JUMP

/* 30 frames per second, 60 ticks of the timer per second */
#define TIMER_TICK_MS 17

/* Samples per second in the sound files */
#define SFX_RATE 11025
#define STREAM_RATE 22050
#define PCM8_SILENCE 0x80
#define MUSIC_NO_LOOP (-1) /* iMusicLoopOffset */
/* Volumes in 1/100 dB: 0 = as in the file */
#define VOLUME_SILENT (-10000)

/* Channels of the mixer */
enum E_CHANNEL { CHN_MUSIC, CHN_VOICE, CHN_VIDEO_LEFT, CHN_VIDEO_RIGHT, CHN_SFX, NUM_SFX_CHANNELS = 8, NUM_CHANNELS = CHN_SFX + NUM_SFX_CHANNELS };

/* Texts of the original program: numbers in its string table */
enum E_TEXTNUMBER {
    IDS_UP_DOWN = 20,
    IDS_ENTER_PASSWORD = 21,
    IDS_ENTER = 22,
    IDS_USE_PASSWORD = 23,
    IDS_ESC = 24,
    IDS_CANCEL = 25,
    IDS_WRONG = 26,
    IDS_START = 27,
    IDS_PASSWORD = 28,
    IDS_EXIT = 29,
    IDS_DEMO = 30,
    IDS_PRESS_JUMP = 31,
    IDS_GUIDE_TURN_ON_TV = 32,
    IDS_GUIDE_CONTROLS = 33,
    IDS_GUIDE_ENTER_LEVEL = 34,
    IDS_PRESS_ANY_KEY = 35,
    IDS_EXIT_CONFIRMATION = 41,
    IDS_RESTART_CONFIRMATION = 42
};

/* system.c: start, events, time, pause, end */
void SYS_PumpEvents(void);
void SYS_Wait(void);
void SYS_RunCommand(int command);
void WIN_WaitVblank(void);
int WIN_FrameLimiter(void);
bool SYS_WaitForHalfFrame(void);
void SYS_ShiftClock(int time);
void WIN_PauseGame(void);
void WIN_ResumeGame(void);
bool WIN_IsPaused(void);
void WIN_RequestClose(void);
NORETURN void ERR_Fatal(const char *format, ...) PRINTF_LIKE(1, 2);
NORETURN void GAME_Exit(void);
void DEBUG_Printf(const char *format, ...) PRINTF_LIKE(1, 2);

/* files.c */
bool SYS_FindGameFolder(const char *folder);
byte *SYS_LoadFile(const char *name, uint *pSize);

/* texts.c */
void WIN_LoadGameStrings(void);
void SYS_LoadGameIcon(void);

/* settings.c */
void SYS_LoadSettings(void);
void SYS_SaveSettings(void);
void SYS_ResetSettings(int page);
char *SYS_GetGamePath(void);

/* video.c */
void VID_Open(void);
void VID_Close(void);
void VID_SetFullscreen(bool bFullscreen);
void VID_SetWindowSize(int width, int height);
void VID_FitWindow(void);
void VID_RememberWindow(void);
void VID_Show(const ushort *pixels, int width, int height, int lineLength);
void VID_ShowTrueColour(const uint *pixels, int width, int height);
void VID_Repaint(void);
/* refresh.c */
void VID_FollowScreen(void);
void VID_ShowOptions(int page);
void VID_ShowAbout(void);
void VID_SetIcon(const uint *pixels, int size);
const uint *VID_GetIcon(int *pSize);
bool VID_AskUser(const char *question);
void VID_ShowError(const char *text);

/* input.c */
#define PAD_ID_SIZE 48
#define PAD_NAME_SIZE 128
/* A connected gamepad */
typedef struct PadDevice {
    char pde_id[PAD_ID_SIZE]; /* finds it again at the next start */
    char pde_name[PAD_NAME_SIZE];
} PadDevice;
bool PAD_GetDevice(int device, PadDevice *info);
void PAD_Open(void);
void PAD_Close(void);
void PAD_DeviceAdded(int device);
void PAD_DeviceRemoved(int instance);
void PAD_SetGamepadUsed(bool bUsed);
void PAD_AxisMoved(int position);
bool PAD_IsGamepadUsed(void);
void KEY_Pressed(int key, int scancode);
void PAD_ButtonPressed(int button);
bool PAD_BindPressed(int binding);
char *PAD_GetBindingName(int binding);
uint PAD_GetBindingColour(int binding);
uint WIN_PollKeyboardAndJoystick(void);

bool PAD_CanBindKey(int scancode);
void PAD_BindKey(int binding, int scancode);
void PAD_BindButton(int binding, int button);
int PAD_GetHeldButton(void);
int PAD_DetectLayout(void);
const char *PAD_GetButtonName(int button);
const char *PAD_GetBindingLabel(int binding);

/* options_window.cpp: the window with the options, the menu bar on Windows. options_none.c without wxWidgets */
enum E_OPTIONSPAGE { PAGE_DISPLAY, PAGE_SOUND, PAGE_CONTROLLER, PAGE_KEYBOARD, PAGE_GAME, PAGE_EXTRA, NUM_OPTIONS_PAGES };
/* Lines of the menu bar */
enum E_COMMAND {
    CMD_NONE,
    CMD_NEW_GAME,
    CMD_PAUSE,
    CMD_EXIT,
    CMD_FULLSCREEN,
    CMD_INTEGER_SCALE,
    CMD_ABOUT,
    CMD_OPTIONS, /* + E_OPTIONSPAGE */
    NUM_COMMANDS = CMD_OPTIONS + NUM_OPTIONS_PAGES
};
void UI_AttachMenu(void *pSdlWindow);
void UI_ShowMenu(bool bShow);
int UI_TakeCommand(void);
void UI_ShowOptions(void *pSdlWindow, int page);
void UI_ShowAbout(void *pSdlWindow);
bool UI_ChooseGame(char *path, size_t size);
void UI_Close(void);

/* icon_data.c */
#define PROGRAM_ICON_SIZE 64
extern const uint auProgramIcon[PROGRAM_ICON_SIZE * PROGRAM_ICON_SIZE];

/* audio.c */
void AUD_Open(void);
void AUD_Close(void);
bool AUD_Play(int channel, const byte *samples, uint nSamples, int rate, int loopOffset, int volume, int pan);
void AUD_PlayStereo(int channel, const byte *left, const byte *right, uint nSamples, int rate);
void AUD_SetVolume(int channel, int volume);
void AUD_Stop(int channel);
bool AUD_IsPlaying(int channel);
void AUD_Pause(bool bPause);

/* indeo3.c, cinepak.c: decoders. The pictures have the colours 0xRRGGBB */
typedef struct Indeo3 Indeo3;
Indeo3 *IV3_Open(int width, int height);
void IV3_Close(Indeo3 *dec);
bool IV3_Decode(Indeo3 *dec, const byte *data, uint size, uint *picture);
typedef struct Cinepak Cinepak;
Cinepak *CVID_Open(int width, int height);
void CVID_Close(Cinepak *dec);
bool CVID_Decode(Cinepak *dec, const byte *data, uint size, uint *picture);

/* video_player.c */
void VID_PlayVideo(const char *fileName);

/* 1: a comparison with the reference program is running (trace.c) */
extern int bTrace;

/* set_eButtonLayout: the controller whose names the buttons have. LAYOUT_AUTO = the one that is connected */
enum E_BUTTONLAYOUT {
    LAYOUT_AUTO,
    LAYOUT_XBOX,
    LAYOUT_PLAYSTATION,
    LAYOUT_NINTENDO,
    NUM_BUTTON_LAYOUTS
};

/* Settings (settings.c) */
#define GAME_PATH_SIZE 1024
typedef struct Settings {
    char set_folder[GAME_PATH_SIZE]; /* the installed game, empty = look for it */
    int set_bFullscreen;
    int set_windowWidth;
    int set_windowHeight;
    int set_bIntegerScale; /* only whole multiples of the picture size */
    int set_bPauseInBackground;
    int set_bVideos;
    int set_bAllLines; /* 240 lines, not 224 */
    int set_b60FpsRendering; /* look_ahead.c */
    int set_bSfx;
    int set_bVoice;
    int set_bMusic;
    int set_nSfxVolume; /* percent */
    int set_nVoiceVolume;
    int set_nMusicVolume;
    int set_bGamepad;
    char set_gamepadId[PAD_ID_SIZE]; /* the chosen one, empty = the first one that is connected */
    char set_gamepadName[PAD_NAME_SIZE]; /* its name, for the options while it is not connected */
    int set_eButtonLayout;
    int set_aKeys[NUM_BINDINGS]; /* SDL_Scancode */
    int set_aPadButtons[NUM_BINDINGS]; /* SDL_GameControllerButton */
} Settings;

extern Settings oSettings;
extern const char *const apszButtonLayouts[NUM_BUTTON_LAYOUTS];

/* The installed game is a folder, the 3DO version has a file here */
#define GAME_IS_FOLDER 1
#define HAS_NEW_GAME_COMMAND 1
#define WINDOW_HEIGHT (oSettings.set_bAllLines != 0 ? SCREEN_HEIGHT : PICTURE_HEIGHT)


void SND_ApplySettings(void);
void SND_PlayTestSound(void);

#ifdef __cplusplus
}
#endif

#endif
