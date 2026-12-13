#!/usr/bin/env bash
# Build and run the native engine tests on-device.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
SRC="$ROOT/native/src"
OUT="$ROOT/build"
mkdir -p "$OUT"
TARGET=aarch64-linux-android26
clang++ -std=c++20 -O2 -g --target=$TARGET -Wall -Wextra -Wno-unused-parameter \
  -I"$ROOT/native/include" -I"$SRC" \
  "$SRC/engine.cpp" "$SRC/effects.cpp" "$SRC/instruments.cpp" "$SRC/wav.cpp" \
  "$ROOT/native/tests/test_main.cpp" \
  -L"$PREFIX/lib" -lc++_shared -lm -Wl,-rpath,"$PREFIX/lib" -o "$OUT/faliz_tests"
cp -f "$PREFIX/lib/libc++_shared.so" "$OUT/libc++_shared.so"
cd "$OUT"
LD_LIBRARY_PATH="$OUT:$PREFIX/lib" ./faliz_tests
