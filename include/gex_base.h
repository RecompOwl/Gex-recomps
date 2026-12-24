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

/* "Keyboard" page */
#define IDC_KEY_DEFAULTS 1028
#define IDC_KEYBOARD_LOGO 1044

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
