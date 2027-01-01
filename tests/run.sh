#!/bin/bash
# Runs the shared code on a PC against a throwaway fake SD card.
# Needs g++, SDL2, SDL2_image, FreeType and /usr/share/fonts/noto/NotoSans-Regular.ttf.
# usage: tests/run.sh <folder laid out like an SD card> [seed]
# The folder is copied first: the tests really delete files, but only in the copy.
# It must contain emuMMC/RAW1/Nintendo/{Contents,save,Album}, atmosphere, bootloader, config,
# switch/DBI/ and switch/sys-clk-manager.nro (used to check names and icons).
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cp -r --sparse=always "$1" "$T/fuzzsd"; mkdir "$T/shots"
g++ -std=c++20 -Wall -Wextra -Wno-misleading-indentation -DAPP_VER='"test"' -g -O1 -fsanitize=address,undefined \
    tests/pc.cpp source/{core,app,gfx,i18n}.cpp -o "$T/pc" $(pkg-config --cflags --libs SDL2_image sdl2 freetype2) -pthread
SDL_VIDEODRIVER=dummy ASAN_OPTIONS=detect_leaks=0 "$T/pc" "$T/fuzzsd" "$T/shots" "" "${2:-1}"
if [ -n "$SHOTS" ]; then mkdir -p "$SHOTS"; cp "$T"/shots/*.png "$SHOTS/"; fi
