# Gex, 3DO version

A decompilation of the 3DO version of Gex, made into a cross-platform port based on SDL2. It runs on Windows, Linux and in
web browsers.

No game files are included. You need an image of your own 3DO disc to play.

The port of the Windows 95 version (GOG release) is in [`pc-sdl`](../pc-sdl).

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

Open `http://localhost:8000/gex.html` and select the image of your disc. Your browser only reads it, nothing is uploaded.

## Running

Start the program with the image of the disc (`.iso` or `.bin`) or a folder with its unpacked files:

```
gex <image or folder> [--skip-videos] [--level <number>] [--debug]
```

The game remembers the path. It also finds a file named `gex.iso` or `gex.bin` next to the program.

| Key | 3DO | Xbox | PlayStation | Nintendo | Action |
|---|---|---|---|---|---|
| Arrow keys | Control pad | D-pad or left stick | D-pad or left stick | D-pad or left stick | Move |
| X | C | A | Cross | B | Jump |
| Z | B | X | Square | Y | Tail whip |
| C | A | B | Circle | A | Tongue |
| V | L | LB | L1 | L | Run |
| B | R | RB | R1 | R | Hold it to enter cheat codes |
| Enter, F3 or Pause | P | Start | Options | Plus | Start, pause |
| Backspace | X | Back | Share | Minus | Back, in some menus |
| F1 | | | | | Options |
| F2 | | | | | New game |
| F4 or Alt+Enter | | | | | Toggle fullscreen |
| F5 / F6 | | | | | Small / large window |
| Esc | | | | | Quit |

Keys, buttons, volumes, window size and integer scaling can be changed in the options (F1, on Windows also in the menu bar).
If several controllers are connected, you can choose one there. The game shows the names of the buttons on your controller (Xbox,
PlayStation or Nintendo); if it takes it for the wrong kind, or if you prefer the names of the 3DO, choose the button layout
yourself. Keyboard and controller work at the same time, and the game shows the keys or the buttons, whichever you used last.

The Extra page of the options has "60fps rendering": the original has 30fps. Movement gets smoother, the rules and the speed of
the game stay the same.

The settings are saved in `gex3do.ini` in your user folder (`%APPDATA%\GexDecomp` on Windows, `~/.local/share/GexDecomp` on
Linux), next to the saved games. If the game does not find your disc image, it asks for it.

The developers' debug functions are still in the game. Most of them need a second gamepad; without one, hold Tab to use the
keyboard as the second pad. [`src/developer.c`](src/developer.c) lists them.

## Hidden games

The 3DO disc has two hidden games, a Breakout and a space shooter. To get there, collect all pieces of the Planet X remote and
look for the two secret portals in the level "The Project". Press up at the lower one for Breakout, at the upper one for the
shooter. `--level 47` starts Breakout directly, `--level 61` the shooter.

In Breakout, tongue, tail or jump throws the ball. Without the ball, Gex dives to catch it. Backspace starts a new round. In the
shooter you fly with the direction buttons and fire with the tongue button.

The original has no way back from these games to Gex; here, New game (F2) takes you to the title screen.

## Differences from the original

The gameplay is meant to be identical, so minor bugs of the original are kept and marked with `BUG` in the source. The main
changes are:

- Fixed crashes, memory corruption and infinite loops.
- Levels that are not on the disc lead back to the title screen instead of crashing the game.
- `grave5`, `jungle6`, `rez6` and `kungfu6` can be played from the hidden level select. The original hangs there.
- The Planet X levels in that list lead to the right places. In the original they all start `grave4`.
- There are no loading times.
- Breakout always runs at 20 pictures per second. On a 3DO the speed changes with the number of blocks.
- When the shooter is out of credits, its last screen stays. In the original it turns black after a few minutes.

## Tests

The test script plays every level with generated input and compares the results with stored checksums:

```
python tests/play_levels.py build/gex "Gex.iso"
```

## Source code

Functions and variables from the original game have their address in `LaunchMe`, the program on the 3DO disc, in a comment.
The hidden games are programs of their own: the addresses in `src/breakout*.c` belong to `gxextra`, those in
`src/shooter*.c` to `gxsupprt`.
The names come partly from debug messages of the 3DO versions; the others were chosen during reverse engineering.

## Credits

Special thanks to:

- [keeganator](https://github.com/keeganatorr)
- [hydrolox](https://github.com/hydroloxed)
- [Longestboi](https://github.com/Longestboi)
