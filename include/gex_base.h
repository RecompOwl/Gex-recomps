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
#include <commctrl.h>
#include <prsht.h>
#include <ddraw.h>
#include <dsound.h>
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

/* Resources */
#define IDI_GEX 0x6c
#define IDB_CONTROLLER_PAGE 0x79
#define IDC_MUSIC_SLIDER 1018
#define IDC_SFX_SLIDER 1019
#define IDC_VOICE_SLIDER 1020
#define IDC_SFX_CHECK 1021
#define IDC_VOICE_CHECK 1022
#define IDC_MUSIC_CHECK 1023
#define IDC_DEFAULTS 1027

/* Sound: samples per second, sizes of the music buffers */
#define SFX_RATE 11025
#define STREAM_RATE 22050
#define MUSIC_HALF 11025
#define MUSIC_RING_SIZE 65536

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
