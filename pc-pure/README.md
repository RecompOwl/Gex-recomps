# Gex, reference decompilation

C source of the Windows 95 version of Gex (the exe of the GOG release), as a reference for modders.
It comes from the Ghidra project of the GexTrainer mod and builds into a program that runs with the
original data files.

This directory holds only what is in the original exe: no fixes, no features. Bugs of the game are
kept and marked with a comment.

## Building

You need Visual Studio (C++ desktop workload), CMake 3.20 or newer and, once, Python 3.

Dialogs, texts, icons and bitmaps belong to the game and are not in this repository. Copy them out of
your own `GEX.exe` first, or the program will not start:

```
python tools/extract_resources.py "C:\GOG Games\Gex\GEX.exe" resources/gex.res
cmake -B build -A Win32
cmake --build build --config Release
```

`-A x64` instead of `-A Win32` makes a 64-bit program (see "The 64-bit program").

## Running

The game needs its data files (`LEV`, `MUS`, `SFX`, `AVI`...) in the current directory and checks for the
text that `Loader.exe` passes to it. From the game folder:

```
path\to\gex.exe XAchWieGutDasKeinerWeis
```

It uses the same registry settings as the original (`HKCU\Software\Microsoft\Games\GEX`).

These entries of `aLevelInfo` do not start with the GOG data files, and not in the original either: 23 to 26, 32 to 34,
38, 40, 43 to 45, 48, 61 and 141 to 143.

## Layout

| Path | Content |
|---|---|
| `include/gex_base.h` | Windows headers, base types, helper macros |
| `include/gex_units.h` | fixed point numbers, positions, tiles, angles, screen size (`FIXED`, `GEX_POS`, `GEX_ANGLE`...) |
| `include/gex_draw.h` | colours, palettes, primitives and the places of the video memory |
| `include/gex_ids.h` | sounds, voices, animations of Gex, tile attributes, hit areas |
| `include/gex_enums.h`, `gex_types.h` | all other enums, structures and function types |
| `include/gex_functions.h` | prototypes of all functions, by module |
| `include/gex_globals.h`, `src/globals.c` | all variables; `globals.c` has their initial values |
| `include/gex_inline.h` | small helpers that several files use |
| `src/*.c` | the code, in the order of the exe |

Formatted with clang-format (`.clang-format`), except the tables in `globals.c`.

Every function starts with its address in the original exe, and so does every variable in `gex_globals.h`,
so everything here can be found again in a disassembler or used for a hook.

The split into files is a guess from the order of the functions; the exe has no information about it.
Marks in the comments tell where a name comes from: `[OFFICIAL_ALPHA]` and `[OFFICIAL_RETAIL]` are names
from the 3DO versions. All other names were made up while reversing.

## Numbers

- Positions, speeds and scales are 16.16 fixed point: `GEX_POS(32)` is 32 pixels, `FIXED(1.5)` one and a half.
  Speeds are per tick, and there are 30 ticks in a second (`TICKS_PER_SECOND`).
- A turn has 256 steps. `GEX_ANGLE(90)` is an angle of an object, `DEGREES(90)` the number for `UTL_Sin` and
  `UTL_Cos`.
- On walls Gex has one of 16 orientations: `ORIENT(degrees)`, with `ORIENT_FLIPPED` when he is mirrored.
- Colours have 5 bits per part. The game mostly has red in the lowest bits (`MAKE_RGB555`), Windows has it on top
  (`MAKE_WIN555`).

## The 64-bit program

The same source builds for x86 and x64. The data of the game stays 32-bit:

- The level files are used in place: their block pointers are replaced by addresses, and there is only room
  for 32 bits.
- Scripts reach the members of an object by number (`gob_field[n]`), and keep addresses of objects in them.

So all pointers in the structures of the level files, and in objects from `gob_field` on, are marked with `PTR32`
(`gex_base.h`) and have 32 bits in both programs. The 64-bit program is linked with `/LARGEADDRESSAWARE:NO`: Windows
then gives it only memory below 2 GB, and every address fits. All other pointers have the normal size.
`gex_types.h` checks the sizes when it is compiled.

Rules for changes:

- A new pointer in one of those structures needs `PTR32`, a pointer to a list of such pointers is `type *PTR32 *`.
- Do not call a function directly through a `PTR32` member. MSVC reads 8 bytes there and the program crashes.
  Copy it to a local variable first, as `CLD_CollideWithRest` does.
- An address in an `int` or `uint` goes through `PtrToInt`, `PtrToUint`, `IntToPtr` or `UIntToPtr`.
- The offsets of `GXObject` and other structures with normal pointers differ from the original in the 64-bit
  program. Hooks and tables of addresses for `GEX.exe` need the 32-bit one.

Other processors (ARM64) are not supported.

## Differences from the original

The program is meant to behave like the original, not to have the same machine code:

- The C runtime functions are those of your compiler.
- Loops, inlined string functions and inlined helpers were rewritten to be readable. Helpers that the
  original compiler copied into their callers are functions again (`gex_inline.h`, `static` functions).
  Everything without an address in the comment is such a helper.
- The original finds the end of some arrays by the address of the next variable. Those places use the
  size of the array.
- The software GPU (`gpu*.c`) draws pixel by pixel instead of with unrolled loops. Its scratch
  variables are gone (0x4A2F54, 0x4A2F68, 0x4A2B24 to 0x4A2B40, 0x4A33A4, 0x4A33A8, 0x4610C8, 0x4610D0).
- Coordinates and numbers of scripts are compared directly where the original subtracts them first. The result
  could differ only for places more than 32767 pixels apart, or numbers of that size.
- A call whose result is never used was left out (`M1_GetAttributeFlagsAt` in `PlayerJumpTongueLashUp`).

Some places of the original read a variable that was never set, or run into an error that the game never
reaches. There the source does something defined:

| Function | Original | Here |
|---|---|---|
| `TXT_DrawObjectFontString` | writes an unset value to `gob_last_y` at the end | leaves it alone |
| `PAR_DrawParallax` | uses an unset y until the first strip is visible | starts with the y of the window |
| `GAME_ModeLevelSelect` | the counter of the blinking text has no start value | starts with 0 |
| `DRAW_AddImageCels`, `RM_DrawScreen` | an unset palette number for 16-bit pictures, which have no palette | 0 |
| `ScriptObjStepY` | moves an object by unset values if it wants a foot hot spot and its frame has none | does not move it |
| `PAR_InitObject` | no start value for the free slot when all 8 slots are used | prints the error message that is meant for it |
| `GFX_DrawCelList` | also draws the head of the list, with a code read from the memory behind it | starts with the first primitive |
| `M1_NthBarRemoteLevel` | goes on practically forever for n = 0 | returns at once |
| `SND_SetAppActive` | keeps the old pointer if the music buffer cannot be made again | sets it to NULL |

## Credits

Thanks to:

- [keeganator](https://github.com/keeganatorr)
- [hydrolox](https://github.com/hydroloxed)
- [Longestboi](https://github.com/Longestboi)
