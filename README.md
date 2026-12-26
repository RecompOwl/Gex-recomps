# Gex Recompilations

Decompilations of Gex (1995), and cross-platform ports based on SDL2. They run on Windows, Linux and in web browsers.

No game files are included. You need your own copy of the game to play.

| Directory | Content |
|---|---|
| [`pc-sdl`](pc-sdl) | cross-platform port of the Windows 95 version (GOG release), with crash fixes |
| [`3do`](3do) | cross-platform port of the 3DO version, with crash fixes |
| [`pc-pure`](pc-pure) | reference decompilation of the original Windows executable, including its bugs. Windows only |

Each directory is a separate CMake project. Its README explains how to build and run it. For example, to build the PC version:

```
cd pc-sdl
cmake -B build
cmake --build build --config Release
```

## Credits

Special thanks to:

- [keeganator](https://github.com/keeganatorr)
- [hydrolox](https://github.com/hydroloxed)
- [Longestboi](https://github.com/Longestboi)
