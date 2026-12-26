#!/bin/sh
# Linux: builds the game and makes one file of it that runs on most distributions (AppImage)
#
#     sh tools/make_appimage.sh
#
# Everything ends up in build-appimage/. The file runs on distributions that are at least as new as the one it was built
# on, so take an old one. Needs besides the compiler and CMake: curl, file, patchelf, pkg-config and the development files
# of GTK 3, librsvg, X11, Wayland, ALSA and PulseAudio
set -e

cd "$(dirname "$0")/.."
build="$PWD/build-appimage"
tools=https://github.com/linuxdeploy
mkdir -p "$build"

cmake -B "$build/gex" -DCMAKE_BUILD_TYPE=Release -DGEX_BUNDLED_SDL=ON -DGEX_BUNDLED_WX=ON "$@"
cmake --build "$build/gex" --target gex -j "$(nproc)"

cd "$build"
if [ ! -e linuxdeploy ]; then
    curl -fsSL -o linuxdeploy.part $tools/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
    curl -fsSL -o linuxdeploy-plugin-gtk.sh $tools/linuxdeploy-plugin-gtk/raw/master/linuxdeploy-plugin-gtk.sh
    chmod +x linuxdeploy.part linuxdeploy-plugin-gtk.sh
    mv linuxdeploy.part linuxdeploy
fi

rm -rf "$build/AppDir"
# Works without FUSE, too
export APPIMAGE_EXTRACT_AND_RUN=1
export DEPLOY_GTK_VERSION=3
export LDAI_OUTPUT=Gex-3DO-x86_64.AppImage
./linuxdeploy --appdir AppDir --executable gex/gex --desktop-file ../tools/gex.desktop --icon-file ../icon/gex.png \
    --plugin gtk --output appimage
echo "Done: $build/$LDAI_OUTPUT"
