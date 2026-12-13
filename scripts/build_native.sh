#!/usr/bin/env bash
# Build the FALIZ STUDIO native engine with the on-device clang (NDK r30 bionic target).
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
SRC="$ROOT/native/src"
OUT="$ROOT/android/app/src/main/jniLibs/arm64-v8a"
mkdir -p "$OUT"

CC=${CC:-clang++}
TARGET=${TARGET:-aarch64-linux-android26}
CXXFLAGS=(-std=c++20 -O3 -fPIC -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter
          -ffunction-sections -fdata-sections --target=$TARGET)
LDFLAGS=(-shared -Wl,--gc-sections -Wl,-z,max-page-size=16384)

SOURCES=("$SRC/engine.cpp" "$SRC/effects.cpp" "$SRC/instruments.cpp" "$SRC/wav.cpp" "$SRC/api.cpp" "$SRC/audio_io.cpp")

echo "[build_native] compiling ${#SOURCES[@]} translation units for $TARGET"
"$CC" "${CXXFLAGS[@]}" -I"$ROOT/native/include" -I"$SRC" "${SOURCES[@]}" \
  "${LDFLAGS[@]}" -o "$OUT/libfaliz_engine.so" \
  -L"$PREFIX/lib" -lc++_shared -llog -landroid -lOpenSLES -lm

# Bundle the C++ runtime the engine links against (Android bionic build).
cp -f "$PREFIX/lib/libc++_shared.so" "$OUT/libc++_shared.so"

ls -la "$OUT"
file "$OUT/libfaliz_engine.so" || true
echo "[build_native] OK"
