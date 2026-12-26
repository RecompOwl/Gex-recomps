/* Basic types and system headers */
#ifndef GEX_BASE_H
#define GEX_BASE_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#define DIRECTDRAW_VERSION 0x0100
#define DIRECTSOUND_VERSION 0x0100

#include <windows.h>
#include <mmsystem.h>
#include <digitalv.h>
#include <mciavi.h>
#include <commctrl.h>
#include <prsht.h>
#include <ddraw.h>
#include <dsound.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* A pointer that has 32 bits in the 64-bit program too. The game uses the level files in place and writes the addresses
   into them, and the scripts reach the members of an object by their number: these structures must not change.
   The program is linked with /LARGEADDRESSAWARE:NO, so all of its memory is below 2 GB and such a pointer can hold
   every address.
   Never call a function directly through such a member, MSVC reads 8 bytes then: copy it to a variable first */
#ifdef _WIN64
#ifndef _M_X64
#error "Only x86 and x64 are supported"
#endif
#define PTR32 __ptr32
#pragma warning(disable : 4244) /* MSVC: "possible loss of data" for every assignment to such a pointer */
#else
#define PTR32
#endif

/* These names are used by enums of the game */
#undef RC_NONE

/* Private messages of the main window */
#define WM_GEX_JOY_BUTTON 1424
#define WM_GEX_HIDE_CURSOR 1624
#define WM_GEX_PLAY_AVI 1625
#define WM_GEX_FULLSCREEN 1626
#define WM_GEX_STOP_AVI 1627

/* Resources: menu, icon, dialogs, pictures */
#define IDR_MAIN_MENU 101
#define IDI_GEX 108
#define IDD_ABOUT 109
#define IDD_SOUND_PAGE 110
#define IDD_DISPLAY_PAGE 111
#define IDD_KEYBOARD_PAGE 112
#define IDD_CONTROLLER_PAGE 113
#define IDD_CREDITS 126
#define IDB_DISPLAY_PAGE 119
#define IDB_SOUND_PAGE 120
#define IDB_CONTROLLER_PAGE 121
#define IDB_KEYBOARD_PAGE 122
#define IDB_ABOUT 123
#define IDB_CREDITS 125

/* About box */
#define IDC_ABOUT_CREDITS 3
#define IDC_ABOUT_VERSION 1040
#define IDC_ABOUT_PRODUCT_ID 1041
#define IDC_ABOUT_LOGO 1047

/* "Display" page */
#define IDC_SIZE_CURRENT 1017
#define IDC_SIZE_SMALL 1018
#define IDC_SIZE_LARGE 1019
#define IDC_SIZE_FULLSCREEN 1020
#define IDC_DISPLAY_LOGO 1045
#define IDC_FULLSCREEN_PICTURE 1052

/* "Sound" page */
#define IDC_MUSIC_SLIDER 1018
#define IDC_SFX_SLIDER 1019
#define IDC_VOICE_SLIDER 1020
#define IDC_SFX_CHECK 1021
#define IDC_VOICE_CHECK 1022
#define IDC_MUSIC_CHECK 1023
#define IDC_DEFAULTS 1027
#define IDC_SOUND_LOGO 1046
#define IDC_VOLUME_WEDGE1 1049
#define IDC_VOLUME_WEDGE2 1050
#define IDC_VOLUME_WEDGE3 1051

/* "Controller" page */
#define IDC_JOY_DEFAULTS 1016
#define IDC_JOY_CONTROL_PANEL 1026
#define IDC_CONTROLLER_LOGO 1043
#define IDC_USE_JOYSTICK 1048
#define IDC_JOY_JUMP 1034
#define IDC_JOY_WHIP 1035
#define IDC_JOY_LASH 1036
#define IDC_JOY_RUN 1037

/* "Keyboard" page */
#define IDC_KEY_DEFAULTS 1028
#define IDC_KEY_JUMP 1033
#define IDC_KEY_WHIP 1034
#define IDC_KEY_LASH 1035
#define IDC_KEY_RUN 1036
#define IDC_KEY_UP 1037
#define IDC_KEY_LEFT 1038
#define IDC_KEY_RIGHT 1039
#define IDC_KEY_DOWN 1040
#define IDC_KEYBOARD_LOGO 1044

/* Texts in the string table */
#define IDS_WINDOW_TITLE 1
#define IDS_WINDOW_CLASS 2
#define IDS_HELP_FILE 3
#define IDS_60HZ_TIMER_ERROR 6
#define IDS_DISPLAY_PAGE 7
#define IDS_SOUND_PAGE 8
#define IDS_CONTROLLER_PAGE 9
#define IDS_KEYBOARD_PAGE 10
#define IDS_OPTIONS_TITLE 11
#define IDS_UNUSED_12 12
#define IDS_BUTTON_NAME 13
#define IDS_DIRECTDRAW_REQUIRED 17
#define IDS_NO_MEMORY 19
#define IDS_UP_DOWN 20
#define IDS_ENTER_PASSWORD 21
#define IDS_ENTER 22
#define IDS_USE_PASSWORD 23
#define IDS_ESC 24
#define IDS_CANCEL 25
#define IDS_WRONG 26
#define IDS_START 27
#define IDS_PASSWORD 28
#define IDS_EXIT 29
#define IDS_DEMO 30
#define IDS_PRESS_JUMP 31
#define IDS_GUIDE_TURN_ON_TV 32
#define IDS_GUIDE_CONTROLS 33
#define IDS_GUIDE_ENTER_LEVEL 34
#define IDS_PRESS_ANY_KEY 35
#define IDS_FILE_ERROR 36
#define IDS_NO_BROWSER 38
#define IDS_README_ERROR 39
#define IDS_RUN_LOADER 40
#define IDS_EXIT_CONFIRMATION 41
#define IDS_RESTART_CONFIRMATION 42
#define IDS_SOUND_DEVICE_IN_USE 43

/* Pages of the help file */
#define HELP_TOPIC_CONTENTS 100
#define HELP_TOPIC_DISPLAY 101
#define HELP_TOPIC_SOUND 102
#define HELP_TOPIC_CONTROLLER 103
#define HELP_TOPIC_KEYBOARD 104

/* Pages of the options window */
enum E_SETTINGSPAGE { PAGE_DISPLAY, PAGE_SOUND, PAGE_CONTROLLER, PAGE_KEYBOARD, NUM_SETTINGS_PAGES };

/* iDlgDisplayMode: the four choices of the "Display" page */
enum E_WINDOWSIZE { SIZE_CURRENT, SIZE_SMALL, SIZE_LARGE, SIZE_FULLSCREEN };

/* iScreenMode */
enum E_SCREENMODE {
    SCM_WINDOW = 0,
    /* While the game is paused, or the menu bar could not be reached */
    SCM_FULLSCREEN_MENU = 1,
    SCM_FULLSCREEN = 2
};

/* iDisplayModeCode: resolution of the monitor */
#define DISPLAY_DESKTOP 0
#define DISPLAY_320X240 0x320240
#define DISPLAY_640X480 0x640480

/* iPaused. The window thread asks for the pause, the game thread draws one more frame and waits */
enum E_PAUSE { PAUSE_OFF = 0, PAUSE_REQUESTED = 1, PAUSE_ACTIVE = 2 };

/* ERR_SpawnErrorBox */
enum E_ERRORBOX {
    ERB_MESSAGE = 0,
    ERB_RETRY = 1, /* Cancel ends the program */
    ERB_FATAL = 2
};

/* aKeyBindings and aJoyBindings: up, down, left, right, jump, whip, lash (tongue), run. The joystick has only the last four */
#define NUM_KEY_BINDINGS 8
/* kb_uKey as in WM_KEYDOWN: the scan code in the upper half (bit 11 is always set here) */
#define DEFAULT_KEY(scanCode, key) (((0x800 | (scanCode)) << 16) | (key))
#define NUM_JOY_BINDINGS 4
#define NO_JOYSTICK (-1)
/* kb_uKey of a key: virtual key code, the upper half is the scan code as in the messages of Windows */
#define KEY_SCAN_CODE(key) ((key) & 0xffff0000)
#define KEY_IS_DOWN(key) ((GetAsyncKeyState(key) & 0x8000) != 0)
#define KEY_WAS_PRESSED(key) ((GetAsyncKeyState(key) & 1) != 0)

#define IS_WINDOWS_NT() ((GetVersion() & 0x80000000) == 0)
#define ROUND_DOWN(x, step) ((x) & ~((step) - 1))
#define ROUND_UP(x, step) ROUND_DOWN((x) + (step) - 1, step)

/* The launcher starts the game with this many letters. The first one tells if there is a joystick */
#define LAUNCHER_ARG_LENGTH 23
#define LAUNCHER_USE_JOYSTICK 'J'

/* 30 frames per second, 60 ticks of the timer per second */
#define FRAME_TIME_MS 33
#define TIMER_TICK_MS 17

/* Sound: samples per second, sizes of the music buffers */
#define SFX_RATE 11025
#define STREAM_RATE 22050
#define MUSIC_HALF 11025
#define MUSIC_RING_SIZE 65536
#define MUSIC_READ_SIZE 0x2000 /* bytes per ReadFile */
#define MUSIC_READ_AHEAD 0xe000 /* that much is always read before it is played */
#define PCM8_SILENCE 0x80
#define MUSIC_NO_LOOP (-1) /* iMusicLoopOffset */
#define MUSIC_STOP (-1) /* iStreamMusicRequest */

/* CDIO_Directory.cdd_hFile when it is no open file: the root (loose LEV files) or the idle animation file in memory */
#define CDIO_ROOT ((HANDLE)1)
#define CDIO_IN_MEMORY ((HANDLE)2)

typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned int uint;

/* Part of a larger variable, at a byte offset */
#define BYTE_AT(x, offset) (*((byte *)&(x) + (offset)))
#define WORD_AT(x, offset) (*(ushort *)((byte *)&(x) + (offset)))
#define SHORT_AT(x, offset) (*(short *)((byte *)&(x) + (offset)))
#define DWORD_AT(x, offset) (*(uint *)((byte *)&(x) + (offset)))

/* Structure around a pointer to one of its fields */
#define CONTAINER_OF(ptr, type, field) ((type *)((byte *)(ptr) - offsetof(type, field)))

#define CONCAT11(hi, lo) ((ushort)(((ushort)(byte)(hi) << 8) | (byte)(lo)))
#define CONCAT21(hi, lo) (((uint)(ushort)(hi) << 8) | (byte)(lo))
#define CONCAT22(hi, lo) (((uint)(ushort)(hi) << 16) | (ushort)(lo))
#define CONCAT31(hi, lo) (((uint)(hi) << 8) | (byte)(lo))

/* True if a + b does not fit in 32 bits */
#define CARRY4(a, b) ((uint)(a) + (uint)(b) < (uint)(a))
#define SCARRY4(a, b) (((~((int)(a) ^ (int)(b)) & ((int)(a) ^ (int)((uint)(a) + (uint)(b)))) < 0))

#endif
