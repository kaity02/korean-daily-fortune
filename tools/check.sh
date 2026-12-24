#!/bin/bash
# Run after editing the sentences or paintings: rebuilds the fonts and art, checks everything, redraws the previews.
# Needs PlatformIO (pio) on the PATH, or set PIO=/path/to/pio. Also python3 with Pillow, a C++ compiler and SDL2.
set -e
cd "$(dirname "$0")/.."
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
CXX="${CXX:-c++} -std=c++17 -O2 -w -Iinclude"
python3 tools/genfonts.py
$CXX tools/paint.cpp -o "$W/paint" && "$W/paint" src/art.h
$CXX tools/decor.cpp -o "$W/decor" && "$W/decor" src/decor_art.h
$CXX src/fortune.cpp sim/logic_test.cpp -o "$W/logic" && "$W/logic"
$CXX sim/slide_test.cpp -o "$W/slide" && "$W/slide"
"${PIO:-pio}" run -s -e sim
python3 tools/preview.py
.pio/build/sim/program preview 2026 1 1 letters | tail -1
