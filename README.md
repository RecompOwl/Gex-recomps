# Gex for many systems

A port of the Windows 95 version of Gex (the release of GOG) in plain C with SDL2. It is made from the decompiled source on
the branch `pure` and runs with the original data files, which you need.

It plays like the original: the same speed, the same movement, the same picture. What crashed or could hang is fixed, see
"Differences from the original".

| Branch | Content |
|---|---|
| `pure`, `main` | reference: only what is in the original exe, with its bugs. Windows only |
| `sdl` | this port |

## Building

You need CMake 3.16 or newer and a C11 compiler. If SDL2 is not installed, CMake downloads version 2.32.10 and builds it into
the program.

Linux (Debian, Ubuntu):

```
sudo apt install build-essential cmake libsdl2-dev
cmake -B build
cmake --build build
```

Windows with Visual Studio, 64 or 32 bits with `-A x64` or `-A Win32`:

```
cmake -B build -A x64
cmake --build build --config Release
```

Options: `-DGEX_BUNDLED_SDL=ON` always downloads SDL2, `-DGEX_SANITIZE=ON` (gcc and clang) reports memory errors and undefined
behaviour while the game runs.

| Tested | How |
|---|---|
| Windows x64 and x86 with MSVC, x64 with clang and clang-cl | played, all recordings |
| Linux x64 with gcc and clang | played on a virtual display, all recordings |
| Linux ARM64, ARM32 and x86 with gcc | all recordings, in an emulator (QEMU) |
| Windows ARM64 with clang | compiled only |
| WebAssembly with Emscripten | all recordings in Node.js, started and tried in Firefox |

The processor has to be little-endian; all usual ones are.

### WebAssembly

With an active [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html):

```
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
python -m http.server -d build-web 8000
```

Open `http://localhost:8000/gex.html` and choose the folder of your game. The page reads the files in the browser and sends
nothing away; none of them are in the build. `gex.html?level=1` starts a level. The settings stay in the browser.

`-DGEX_NODE=ON` makes a program for Node.js instead, for the tests.

## Running

Start the program in the folder of Gex, or put it there. It needs `GEX.exe` (all texts of the game are read from it) and the
folders `LEV`, `MUS`, `SFX`, `VFX`, `IDL` and `AVI`. Upper and lower case of the names do not matter.

```
gex [--folder <folder of Gex>] [--skip-videos] [--level <number>] [--debug]
```

`--level` starts one of the 144 levels at once (`E_LEVEL` in `include/gex_enums.h`), `--debug` shows the debug texts of the
developers.

| Key | |
|---|---|
| arrows, X, Z, C, V | move, jump, tail, tongue, run |
| F2 | new game |
| F3, Pause | pause |
| F4, Alt+Enter | fullscreen |
| F5, F6 | small and large window |
| Esc | quit, or back |

Gamepads work with the usual layout. The title menu has a line for the options: sound, picture, and the keys and buttons. The
settings are in `%APPDATA%\GexDecomp\gex.ini` or `~/.local/share/GexDecomp/gex.ini`, a text file.

## Layout

| Path | Content |
|---|---|
| `include/gex_base.h` | base types, helper macros |
| `include/gex_units.h` | fixed point numbers, positions, tiles, angles, screen size (`FIXED`, `GEX_POS`, `GEX_ANGLE`...) |
| `include/gex_draw.h` | colours, palettes, primitives and the places of the video memory |
| `include/gex_ids.h` | sounds, voices, animations of Gex, tile attributes, hit areas |
| `include/gex_enums.h`, `gex_types.h` | all other enums, structures and function types |
| `include/gex_functions.h` | prototypes of all functions, by module |
| `include/gex_globals.h`, `src/globals.c` | all variables; `globals.c` has their initial values |
| `include/gex_inline.h` | small helpers that several files use |
| `include/gex_platform.h`, `src/platform/` | everything that needs SDL2 or the system: window, sound, input, files, settings, videos |
| `src/level_part.c`, `src/gob_data.c`, `src/level_load.c` | read the level files into C structures |
| `src/trace.c`, `tests/` | recordings for the tests |
| `src/*.c` | the game |

Formatted with clang-format (`.clang-format`), except the tables in `globals.c`.

Functions and variables of the original have their address in the exe in the comment, so they can be found again in a
disassembler or used for a hook. Everything without an address is new. Marks in the comments tell where a name comes from:
`[OFFICIAL_ALPHA]` and `[OFFICIAL_RETAIL]` are names from the 3DO versions. All other names were made up while reversing.

## Numbers

- Positions, speeds and scales are 16.16 fixed point: `GEX_POS(32)` is 32 pixels, `FIXED(1.5)` one and a half.
  Speeds are per tick, and there are 30 ticks in a second (`TICKS_PER_SECOND`).
- A turn has 256 steps. `GEX_ANGLE(90)` is an angle of an object, `DEGREES(90)` the number for `UTL_Sin` and
  `UTL_Cos`.
- On walls Gex has one of 16 orientations: `ORIENT(degrees)`, with `ORIENT_FLIPPED` when he is mirrored.
- Colours have 5 bits per part. The game mostly has red in the lowest bits (`MAKE_RGB555`).

## Files and memory

The original reads a level file as one block and uses it in place, with the addresses written into it. That only works with 32
bits. Here `PART_*` functions read the numbers from the file, with a check of the place, and make normal structures. Nothing in
the program depends on the size of a pointer.

Scripts are still the bytes from the file. They reach the members of an object by number (`E_SFIELD`), and keep objects and
graphics as numbers (`SCRIPT_NumberOfObject`).

## Differences from the original

Bugs that only change the game a little are kept and marked with `BUG` in the comments. These crashes and hangs are fixed:

| Where | Original | Here |
|---|---|---|
| Levels 23, 24, 26, 38, 40, 45 | crash: they have no textures for their objects | start, without these pictures |
| Levels 32 to 34, 43, 44, 48, 61, 141 to 143 | crash: they have no map | the title comes |
| Level 25 | crash: a platform has a path without points | the platform stays in its place |
| 16 unused levels with an older format of the scripts | scripts start one byte too late, so enemies do nothing or go wrong | work |
| All 100 objects are used | parts of bosses, bombs and so on use an object that was never made | they get one from a reserve of 50 |
| A map with a wrong TV or without the boss, collision classes 12 to 15 | writes or reads at wrong addresses | ignored |
| Scripts | can write outside of the object, call functions that do not exist and run forever | only the script stops |
| After 256 different graphics for scripts in one session | scripts get no graphics any more | the numbers start again in each level |
| `UTL_ReallyRandom(0)` | division by 0, for example for flames on an enemy with an empty picture | 0 |
| Toxic Turtle: the unused attack with the head | crash without a hot spot for the neck | no attack |
| Transitions and fades | as fast as the computer | 60 steps in a second |

There is also an options screen, any key or button skips a video, and functions and variables that nothing used are gone.

The original reads variables that were never set in some places. There the port uses a fixed value; the comments say so.

The videos have their own decoders for Cinepak and Indeo 3. Compared with the codecs of Windows, the colours differ by
0.3 of 255 on average.

## Tests

`src/trace.c` plays a level with generated input and writes a line for every tick: a checksum of the picture, of all objects
and of the sounds. `tests/play_levels.py` does this for all levels and compares the result:

```
python tests/play_levels.py build/gex "C:/GOG Games/Gex"
```

`tests/checksums.txt` belongs to the current source and is the same on all systems. It was compared with `pure` tick by tick:
only the levels with the fixes above differ.

## Credits

Thanks to:

- [keeganator](https://github.com/keeganatorr)
- [hydrolox](https://github.com/hydroloxed)
- [Longestboi](https://github.com/Longestboi)
