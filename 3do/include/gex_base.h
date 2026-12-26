/* Basic types and macros. Only standard C, so the game compiles everywhere; everything that needs the operating
   system is in src/platform and uses SDL2 */
#ifndef GEX_BASE_H
#define GEX_BASE_H

#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The colours of the pictures and the palettes are copied from the files to the video memory as they are */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "Only computers with the lowest byte first are supported"
#endif
/* Positions are 16.16 numbers */
#if INT_MAX != 0x7fffffff
#error "int must have 32 bits"
#endif

typedef uint8_t byte;
typedef uint8_t uchar;
typedef uint16_t ushort;
/* glibc has its own uint, the same type */
#if !defined(__GLIBC__) || !defined(__USE_MISC)
typedef uint32_t uint;
#else
#include <sys/types.h>
#endif

/* The largest basic type, for memory that may hold anything. MSVC has no max_align_t in C */
typedef union MaxAlign {
    long long ma_integer;
    double ma_double;
    void *ma_pointer;
    void (*ma_function)(void);
} MaxAlign;

/* Checks the arguments of functions like printf */
#if defined(__GNUC__)
#define PRINTF_LIKE(formatArg, firstArg) __attribute__((format(printf, formatArg, firstArg)))
#define NORETURN __attribute__((noreturn))
#else
#define PRINTF_LIKE(formatArg, firstArg)
#define NORETURN __declspec(noreturn)
#endif

/* Number of elements of an array */
#define COUNT_OF(array) ((int)(sizeof(array) / sizeof((array)[0])))
#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif

#define ROUND_DOWN(x, step) ((x) & ~((step) - 1))
#define ROUND_UP(x, step) ROUND_DOWN((x) + (step) - 1, step)

/* 32-bit arithmetic that starts again at the other end when the result is too large. With int alone C leaves it open
   what happens */
#define WRAP_ADD(a, b) ((int)((uint)(a) + (uint)(b)))
#define WRAP_SUB(a, b) ((int)((uint)(a) - (uint)(b)))
#define WRAP_MUL(a, b) ((int)((uint)(a) * (uint)(b)))

/* True if a + b does not fit in 32 bits */
#define SCARRY4(a, b) ((int)(~((uint)(a) ^ (uint)(b)) & ((uint)(a) ^ ((uint)(a) + (uint)(b)))) < 0)

#endif
