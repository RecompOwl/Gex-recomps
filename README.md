# Gex, ported to SDL2

This is the Windows 95 version of Gex (the GOG release) as portable C with SDL2. It is based on the decompiled source in the
`pure` branch. You need the original game files to play.

Speed, movement and picture match the original. Crashes and hangs are fixed; they are listed under "Differences from the
original".

| Branch | Content |
|---|---|
| `main`, `sdl` | this port |
| `pure` | the reference: only what is in the original exe, bugs included. Windows only |

## Building

You need CMake 3.16 or newer and a C11 compiler. If CMake can't find SDL2, it downloads version 2.32.10 and links it into the
program.

Linux (Debian, Ubuntu):

```
sudo apt install build-essential cmake libsdl2-dev
cmake -B build
cmake --build build
```

Windows with Visual Studio (use `-A Win32` for a 32-bit build):

```
cmake -B build -A x64
cmake --build build --config Release
```

`-DGEX_BUNDLED_SDL=ON` downloads SDL2 even if you have it installed. With gcc and clang, `-DGEX_SANITIZE=ON` makes a build that
reports memory errors and undefined behaviour while the game runs.

"All recordings" in this table means the tests described at the end of this page.

| Tested | How |
|---|---|
| Windows x64 and x86 with MSVC, x64 with clang and clang-cl | played, all recordings |
| Linux x64 with gcc and clang | played on a virtual display, all recordings |
| Linux ARM64, ARM32 and x86 with gcc | all recordings, in an emulator (QEMU) |
| Windows ARM64 with clang | compiled only |
| WebAssembly with Emscripten | all recordings in Node.js, started and tried in Firefox |

Only little-endian processors are supported, which covers all common ones.

### WebAssembly

With the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) activated:

```
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
python -m http.server -d build-web 8000
```

Open `http://localhost:8000/gex.html` and choose your Gex folder. The page reads the files inside the browser and uploads
nothing, and the build contains no game files. Settings are stored in the browser. To start in a level, use
`gex.html?level=1`.

For the tests, `-DGEX_NODE=ON` builds a Node.js program instead of a page.

## Running

Run the program from your Gex folder, copy it there, or pass the folder with `--folder`. It needs the folders `LEV`, `MUS`,
`SFX`, `VFX`, `IDL` and `AVI`, and `GEX.exe`, because it reads the game's texts from there. The case of the names doesn't
matter.

```
gex [--folder <folder of Gex>] [--skip-videos] [--level <number>] [--debug]
```

`--level` goes straight to one of the 144 levels (numbers: `E_LEVEL` in `include/gex_enums.h`). `--debug` prints the
developers' debug messages.

| Key | Action |
|---|---|
| arrows, X, Z, C, V | move, jump, tail, tongue, run |
| F2 | new game |
| F3, Pause | pause |
| F4, Alt+Enter | fullscreen |
| F5, F6 | small and large window |
| Esc | quit, or back |

Gamepads work too. You can change sound, picture, keys and gamepad buttons under Options in the title menu. The settings are
saved in a text file: `%APPDATA%\GexDecomp\gex.ini` on Windows, `~/.local/share/GexDecomp/gex.ini` on Linux.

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

The code is formatted with clang-format, except for the tables in `globals.c`.

Functions and variables from the original have their address in the exe in a comment, so you can find them in a disassembler or
hook them. Anything without an address is new. `[OFFICIAL_ALPHA]` and `[OFFICIAL_RETAIL]` mark names taken from the 3DO
versions. We made up all other names while reversing.

## Numbers

- Positions, speeds and scales are 16.16 fixed point: `GEX_POS(32)` is 32 pixels, `FIXED(1.5)` one and a half.
  Speeds are per tick, and there are 30 ticks in a second (`TICKS_PER_SECOND`).
- A turn has 256 steps. `GEX_ANGLE(90)` is an angle of an object, `DEGREES(90)` the number for `UTL_Sin` and
  `UTL_Cos`.
- On walls Gex has one of 16 orientations: `ORIENT(degrees)`, with `ORIENT_FLIPPED` when he is mirrored.
- Colours have 5 bits per part. The game mostly has red in the lowest bits (`MAKE_RGB555`).

## Files and memory

The original loads a level file as one block, writes addresses into it and uses it in place, which only works in a 32-bit
program. The port reads the numbers with the `PART_*` functions, which check that the position is inside the file, and builds
normal structures from them. Nothing depends on the size of a pointer.

Scripts are still used as the bytes from the file. They access the members of an object by number (`E_SFIELD`) and refer to
objects and graphics by number too (`SCRIPT_NumberOfObject`).

## Differences from the original

Bugs that only affect gameplay slightly are still there, marked with `BUG` in the comments. These problems are fixed:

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

The port also has a working options screen, lets you skip videos with any key or button, and leaves out functions and variables
that nothing used.

In some places the original reads variables that were never set. The port uses a fixed value there, and a comment says so.

The Cinepak and Indeo 3 videos are played by decoders written for this port. Their colours differ from those of the Windows
codecs by at most 0.3 of 255 on average.

## Tests

`src/trace.c` plays a level with generated input. For every tick it writes a line with checksums of the picture, the objects and
the sounds. `tests/play_levels.py` does this for all levels and compares the results:

```
python tests/play_levels.py build/gex "C:/GOG Games/Gex"
```

The expected values are in `tests/checksums.txt` and are the same on every system. A tick-by-tick comparison with `pure` showed
differences only where the port changes something on purpose.

## Credits

Thanks to:

- [keeganator](https://github.com/keeganatorr)
- [hydrolox](https://github.com/hydroloxed)
- [Longestboi](https://github.com/Longestboi)
