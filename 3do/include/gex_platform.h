/* What the game needs from the computer: src/platform, with SDL2 */
#ifndef GEX_PLATFORM_H
#define GEX_PLATFORM_H

#include "gex_base.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The buttons of the 3DO pad. The directions of a gamepad are fixed */
enum E_BINDING {
    BIND_UP,
    BIND_DOWN,
    BIND_LEFT,
    BIND_RIGHT,
    BIND_A,
    BIND_B,
    BIND_C,
    BIND_X,
    BIND_P,
    BIND_L,
    BIND_R,
    NUM_BINDINGS
};
#define FIRST_PAD_BINDING BIND_A

/* A sound in memory: signed samples with 8 bits, the ones of the videos with 16 bits */
typedef struct SoundData {
    const signed char *snd_samples;
    const short *snd_wideSamples;
    uint snd_nSamples;
    int snd_rate; /* samples per second */
    int snd_loopStart; /* -1 = no loop */
    int snd_loopEnd;
} SoundData;

/* Volume of one side: as in the file */
#define VOLUME_FULL 0x10000

/* Channels of the mixer */
enum E_CHANNEL {
    CHN_MUSIC,
    CHN_VOICE,
    CHN_VIDEO_LEFT,
    CHN_VIDEO_RIGHT,
    CHN_SFX,
    NUM_SFX_CHANNELS = 6,
    NUM_CHANNELS = CHN_SFX + NUM_SFX_CHANNELS
};

/* system.c: start, events, time, pause, end */
void SYS_PumpEvents(void);
void SYS_Wait(void);
void SYS_RunCommand(int command);
uint WIN_GetVblanks(void);
uint SYS_GetMicroseconds(void);
void WIN_WaitVblanks(uint count);
void WIN_WaitUntilVblank(uint vblank);
void SYS_ShiftClock(int time);
void WIN_PauseGame(void);
void WIN_ResumeGame(void);
bool WIN_IsPaused(void);
void WIN_RequestClose(void);
NORETURN void ERR_Fatal(const char *format, ...) PRINTF_LIKE(1, 2);
NORETURN void GAME_Exit(void);
void DEBUG_Printf(const char *format, ...) PRINTF_LIKE(1, 2);

/* files.c */
typedef struct GameFile {
    FILE *gmf_file; /* NULL = on the image of the disc */
    uint gmf_pos; /* in the image */
    uint gmf_size;
} GameFile;
FILE *SYS_OpenPath(const char *path, const char *mode);
bool SYS_FindGameFiles(const char *path);
bool SYS_OpenFile(GameFile *file, const char *name);
void SYS_CloseFile(GameFile *file);
bool SYS_ReadFile(GameFile *file, uint pos, void *buffer, uint size);
byte *SYS_LoadFile(const char *name, uint *pSize);

/* settings.c */
void SYS_LoadSettings(void);
void SYS_SaveSettings(void);
void SYS_ResetSettings(int page);
char *SYS_GetGamePath(void);
bool SYS_GetUserPath(const char *name, char *path, size_t size);
FILE *SYS_OpenUserFile(const char *name, const char *mode);
void SYS_UserFilesChanged(void);

/* texts.c */
void SYS_LoadGameTexts(void);
char *SYS_NameButtons(char *text);

/* video.c */
void VID_Open(void);
void VID_Close(void);
void VID_SetFullscreen(bool bFullscreen);
void VID_SetWindowSize(int width, int height);
void VID_RememberWindow(void);
void VID_ShowTrueColour(const uint *pixels, int width, int height);
void VID_Repaint(void);
/* refresh.c */
void VID_FollowScreen(void);
void VID_SavePicture(const uint *pixels, int width, int height);
void VID_ShowOptions(int page);
void VID_ShowAbout(void);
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
bool PAD_Is3doPadShown(void);
uint WIN_PollKeyboardAndJoystick(void);
uint WIN_PollSecondPad(void);

bool PAD_CanBindKey(int scancode);
void PAD_BindKey(int binding, int scancode);
void PAD_BindButton(int binding, int button);
int PAD_GetHeldButton(void);
int PAD_DetectLayout(void);
const char *PAD_GetButtonName(int button);
const char *PAD_GetBindingName(int binding);
uint PAD_GetBindingColour(int binding);
const char *PAD_GetBindingLabel(int binding);
void PAD_PressStart(void);

/* options_window.cpp: the window with the options, the menu bar on Windows. options_none.c without wxWidgets */
enum E_OPTIONSPAGE {
    PAGE_DISPLAY,
    PAGE_SOUND,
    PAGE_CONTROLLER,
    PAGE_KEYBOARD,
    PAGE_GAME,
    PAGE_EXTRA,
    NUM_OPTIONS_PAGES
};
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
bool AUD_Play(int channel, const SoundData *sound, int left, int right);
void AUD_SetNext(int channel, const SoundData *sound);
void AUD_SetVolume(int channel, int left, int right);
void AUD_KeepLoop(int channel);
void AUD_Stop(int channel);
bool AUD_IsPlaying(int channel);
void AUD_Pause(bool bPause);

/* video_player.c */
void VID_PlayVideo(const char *name);

/* 1: a comparison with the reference program is running (trace.c) */
extern int bTrace;

/* set_eButtonLayout: the controller whose names the buttons have. LAYOUT_AUTO = the one that is connected */
enum E_BUTTONLAYOUT {
    LAYOUT_AUTO,
    LAYOUT_XBOX,
    LAYOUT_PLAYSTATION,
    LAYOUT_NINTENDO,
    LAYOUT_3DO,
    NUM_BUTTON_LAYOUTS
};

/* Settings (settings.c) */
#define GAME_PATH_SIZE 1024
typedef struct Settings {
    char set_game[GAME_PATH_SIZE]; /* image of the disc or folder with its files, empty = look for it */
    int set_bFullscreen;
    int set_windowWidth;
    int set_windowHeight;
    int set_bIntegerScale; /* only whole multiples of the picture size */
    int set_bPauseInBackground;
    int set_bVideos;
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

/* The disc: a file. The PC version: the folder with the installed game */
#define GAME_IS_FOLDER 0
#define HAS_NEW_GAME_COMMAND 1
#define WINDOW_HEIGHT SCREEN_HEIGHT


void SND_ApplySettings(void);
void SND_PlayTestSound(void);

#ifdef __cplusplus
}
#endif

#endif
