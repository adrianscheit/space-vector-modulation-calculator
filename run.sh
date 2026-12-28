#!/bin/sh
# Build and run the SVM calculator. Uses CMake when available and falls back
# to a direct C++17 compilation otherwise. Extra arguments are forwarded
# to svm-calculator (e.g. ./run.sh --resolution 1024 --output-dir out).

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$SCRIPT_DIR"

BUILD_DIR=${BUILD_DIR:-build}
BIN="$BUILD_DIR/svm-calculator"

if command -v cmake >/dev/null 2>&1
then
    cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release >/dev/null
    cmake --build "$BUILD_DIR" --parallel
    exec "$BIN" "$@"
fi

CXX=${CXX:-g++}
mkdir -p "$BUILD_DIR"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion \
    -Wsign-conversion -Iinclude \
    src/svm.cpp src/cli.cpp src/main.cpp -o "$BIN"
exec "$BIN" "$@"
