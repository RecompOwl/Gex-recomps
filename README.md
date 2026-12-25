# Gex for many systems

A port of the Windows 95 version of Gex (the release of GOG) in plain C with SDL2. It is made from the decompiled source on
the branch `pure` and runs with the original data files, which you need.

| Branch | Content |
|---|---|
| `main`, `sdl` | this port |
| `pure` | reference: only what is in the original exe, with its bugs. Windows only |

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

### WebAssembly

With an active [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html):

```
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
python -m http.server -d build-web 8000
```

Open `http://localhost:8000/gex.html` and choose the folder of your game. The files stay on your
computer.

## Running

Start the program in the folder of Gex, or put it there. It needs `GEX.exe` (all texts of the game are read from it) and the
folders `LEV`, `MUS`, `SFX`, `VFX`, `IDL` and `AVI`.

```
gex [--folder <folder of Gex>] [--skip-videos] [--level <number>] [--debug]
```

| Key | |
|---|---|
| arrows, X, Z, C, V | move, jump, tail, tongue, run |
| F2 | new game |
| F3, Pause | pause |
| F4, Alt+Enter | fullscreen |
| F5, F6 | small and large window |
| Esc | quit, or back |

Gamepads work too. Keys, buttons, sound and picture can be changed in the options of the title menu. The settings are in `%APPDATA%\GexDecomp\gex.ini` or `~/.local/share/GexDecomp/gex.ini`.

## Differences from the original

Bugs that only change the game a little are kept and marked with `BUG` in the comments. Crashes and hangs are fixed:

- Levels 23 to 26, 38, 40 and 45 start. Levels without a map lead to the title.
- The enemies of 16 unused levels work.
- Too many objects, broken scripts and wrong data in a level do not crash the game.
- Transitions and fades do not depend on the speed of the computer.

There is also an options screen, and any key or button skips a video.

## Tests

Plays all levels with generated input and compares checksums, which are the same on all systems:

```
python tests/play_levels.py build/gex "C:/GOG Games/Gex"
```

## Source

Functions and variables of the original have their address in the exe in the comment. Everything without an address is new.
`[OFFICIAL_ALPHA]` and `[OFFICIAL_RETAIL]` mark names from the 3DO versions. All other names were made up while reversing.

## Credits

Thanks to:

- [keeganator](https://github.com/keeganatorr)
- [hydrolox](https://github.com/hydroloxed)
- [Longestboi](https://github.com/Longestboi)
