# Gex, PC version

A decompilation of the Windows 95 version of Gex (GOG release), and a cross-platform port based on SDL2. It runs on Windows,
Linux and in web browsers.

No game files are included. You need your own copy of the game to play.

The 3DO version is in [`3do`](../3do), the reference decompilation of the original executable, including its bugs, in
[`pc-pure`](../pc-pure).

## Building

You need CMake 3.16 or newer and a compiler for C11 and C++11 (MSVC, GCC or Clang). If SDL2 or wxWidgets is not installed,
CMake downloads and builds it automatically. wxWidgets is only used for the options window; `-DGEX_WX=OFF` builds the game
without it.

### Linux (Debian, Ubuntu)

```
sudo apt install build-essential cmake libsdl2-dev libwxgtk3.2-dev
cmake -B build
cmake --build build
```

`sh tools/make_appimage.sh` makes an AppImage, a single file that runs on most distributions.

### Windows (Visual Studio)

```
cmake -B build -A x64
cmake --build build --config Release
```

For a 32-bit build, use `-A Win32` instead of `-A x64`.

### Web browser

Install and activate the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html), then run:

```
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
python -m http.server -d build-web 8000
```

Open `http://localhost:8000/gex.html` and select your Gex folder. The game files are only read by your browser and are not
uploaded anywhere.

## Running

Copy the program into your Gex folder and start it, or tell it where the game is with `--folder`:

```
gex [--folder <path to Gex>] [--skip-videos] [--level <number>] [--debug]
```

| Key | Xbox | PlayStation | Nintendo | Action |
|---|---|---|---|---|
| Arrow keys | D-pad or left stick | D-pad or left stick | D-pad or left stick | Move |
| X | A | Cross | B | Jump |
| Z | X | Square | Y | Tail whip |
| C | B | Circle | A | Tongue |
| V | RB | R1 | R | Run |
| F1 | | | | Options |
| F2 | | | | New game |
| F3 or Pause | Start | Options | Plus | Pause |
| F4 or Alt+Enter | | | | Toggle fullscreen |
| F5 / F6 | | | | Small / large window |
| Esc | | | | Back or quit |

Controls, sound, window size and integer scaling can be changed in the options (F1, on Windows also in the menu bar). If several
controllers are connected, you can choose one there. The game shows the names of the buttons on your controller (Xbox,
PlayStation or Nintendo); if it takes it for the wrong kind, choose the button layout yourself. Keyboard and controller work at
the same time, and the game shows the keys or the buttons, whichever you used last. If the game does not find its files, it asks
for their folder.

The Extra page of the options has changes that can be switched off:

- Draw all 240 lines: the original draws only 224, and in full screen it has black bars at the top and bottom.
- 60fps rendering: the original has 30fps. Movement gets smoother, the rules and the speed of the game stay the same.

## Differences from the original

The gameplay is meant to be identical, so minor bugs of the original are kept and marked with `BUG` in the source. The main
changes are:

- Fixed crashes, memory corruption and infinite loops.
- Levels 23 to 26, 38, 40 and 45, which crash the original, can now be loaded.
- Enemies in 16 unused levels work again.
- Screen transitions and fades run at a fixed speed instead of depending on the CPU.
- The unused options screen has been restored.
- Gex and the camera no longer stop for one frame when he starts to fall. The 3DO version does not stop either.
- Videos can be skipped with any key or button.

## Tests

The test script plays every level with generated input and compares the results with stored checksums:

```
python tests/play_levels.py build/gex "C:/GOG Games/Gex"
```

## Source code

Functions and variables from the original game have their address in `GEX.exe` in a comment, which makes them easy to find in a
disassembler. Names marked `[OFFICIAL_ALPHA]` or `[OFFICIAL_RETAIL]` come from the 3DO versions of the game. All other names
were chosen during reverse engineering.

## Credits

Special thanks to:

- [keeganator](https://github.com/keeganatorr)
- [hydrolox](https://github.com/hydroloxed)
- [Longestboi](https://github.com/Longestboi)
