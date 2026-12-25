/* What the game needs from the computer: src/platform, with SDL2 */
#ifndef GEX_PLATFORM_H
#define GEX_PLATFORM_H

#include "gex_base.h"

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
#define FRAME_TIME_MS 33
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
uint WIN_GetVblankCount(void);
void WIN_WaitVblank(void);
int WIN_FrameLimiter(void);
void WIN_PauseGame(void);
void WIN_ResumeGame(void);
void WIN_RequestClose(void);
NORETURN void ERR_Fatal(const char *format, ...) PRINTF_LIKE(1, 2);
NORETURN void GAME_Exit(void);
void DEBUG_Printf(const char *format, ...) PRINTF_LIKE(1, 2);

/* files.c */
bool SYS_FindGameFolder(const char *folder);
byte *SYS_LoadFile(const char *name, uint *pSize);

/* texts.c */
void WIN_LoadGameStrings(void);

/* settings.c */
void SYS_LoadSettings(void);
void SYS_SaveSettings(void);

/* video.c */
void VID_Open(void);
void VID_Close(void);
void VID_SetFullscreen(bool bFullscreen);
void VID_SetWindowSize(int width, int height);
void VID_RememberWindow(void);
void VID_Show(const ushort *pixels, int width, int height, int lineLength);
void VID_ShowTrueColour(const uint *pixels, int width, int height);
void VID_Repaint(void);
bool VID_AskUser(const char *question);
void VID_ShowError(const char *text);

/* input.c */
void PAD_Open(void);
void PAD_Close(void);
void PAD_DeviceAdded(int device);
void PAD_DeviceRemoved(int instance);
void KEY_Pressed(int key, int scancode);
void PAD_ButtonPressed(int button);
bool PAD_BindPressed(int binding);
char *PAD_GetBindingName(int binding);
int WIN_PollKeyboardAndJoystick(int nPad);

/* audio.c */
void AUD_Open(void);
void AUD_Close(void);
bool AUD_Play(int channel, const byte *samples, uint nSamples, int rate, int loopOffset, int volume, int pan);
void AUD_PlayStereo(int channel, const byte *left, const byte *right, uint nSamples, int rate);
void AUD_Stop(int channel);
void AUD_SetVolume(int channel, int volume);
bool AUD_IsPlaying(int channel);
uint AUD_GetPosition(int channel);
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

/* Settings (settings.c) */
typedef struct Settings {
    char set_folder[1024]; /* the installed game, empty = look for it */
    int set_bFullscreen;
    int set_windowWidth;
    int set_windowHeight;
    int set_bSmooth; /* scale the picture with soft edges */
    int set_bPauseInBackground;
    int set_bVideos;
    int set_bSfx;
    int set_bVoice;
    int set_bMusic;
    int set_nSfxVolume; /* percent */
    int set_nVoiceVolume;
    int set_nMusicVolume;
    int set_aKeys[NUM_BINDINGS]; /* SDL_Scancode */
    int set_aPadButtons[NUM_BINDINGS]; /* SDL_GameControllerButton */
} Settings;

extern Settings oSettings;

#endif
