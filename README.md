# Gex decompilation

C source of the Windows 95 version of Gex (the exe of the GOG release), as a reference for modders.
It comes from the Ghidra project of the GexTrainer mod and builds into a program that runs with the
original data files.

The `pure` branch holds only what is in the original exe: no fixes, no features. Bugs of the game are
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

## Running

The game needs its data files (`LEV`, `MUS`, `SFX`, `AVI`...) in the current directory and checks for the
text that `Loader.exe` passes to it. From the game folder:

```
path\to\gex.exe XAchWieGutDasKeinerWeis
```

It uses the same registry settings as the original (`HKCU\Software\Microsoft\Games\GEX`).

## Layout

| Path | Content |
|---|---|
| `include/gex_base.h` | Windows headers, base types, helper macros |
| `include/gex_enums.h`, `gex_types.h` | enums, structures and function types |
| `include/gex_functions.h` | prototypes of all functions, by module |
| `include/gex_globals.h`, `src/globals.c` | all variables; `globals.c` has their initial values |
| `src/*.c` | the code, in the order of the exe |

Every function starts with its address in the original exe, and so does every variable in `gex_globals.h`,
so everything here can be found again in a disassembler or used for a hook.

The split into files is a guess from the order of the functions; the exe has no information about it.
Marks in the comments tell where a name comes from: `[OFFICIAL_ALPHA]` and `[OFFICIAL_RETAIL]` are names
from the 3DO versions. All other names were made up while reversing.

## Differences from the original

- The C runtime functions are those of your compiler.
- Loops and inlined string functions were rewritten to be readable, so the machine code does not match.
- The original finds the end of some arrays by the address of the next variable. Those places use the
  size of the array.
