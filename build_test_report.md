# FALIZ STUDIO Build & Test Report
## Phase 2 — Flutter + C++ Native Audio Engine

## Build Environment
- **Device**: Samsung SM-A356E, Android 17 / API 37, arm64-v8a, 8 cores
- **RAM**: 7.4 GiB total, ~2.3–2.6 GiB available during work, 8 GiB swap (zram)
- **Free storage**: ~6.9 GiB on `/data` (tight — Flutter + SDK + Gradle toolchain needs 2.5–3.5 GiB)
- **No root** — running as `u0_a104`, SELinux `untrusted_app_27`
- **Termux prefix**: `/data/user/0/ai.antigem/files/usr`
- **Flutter**: 3.50.3 / Dart 3.14.3 (Termux-installed, host-patched)
- **Android SDK**: Manually assembled (platforms;android-37.0, build-tools;36.0.0 and;37.0.0, platform-tools stub)
- **NDK**: Stub at `$HOME/toolchains/android-sdk/ndk/28.2.13676358` (no real NDK; llvm-strip/llvm-ar symlinked; `keepDebugSymbols += "**/*.so"`)
- **Clang**: Termux clang 21.1.8 (NDK r30 bionic target; produces `ELF arm64 for Android 24`)
- **Build strategy**: Prebuilt `.so` shipped in `jniLibs/arm64-v8a`; no CMake/externalNativeBuild

## Native Engine Status
- **Status**: ✅ BUILT AND TESTED
- **Location**: `android/app/src/main/jniLibs/arm64-v8a/libfaliz_engine.so` (324 KB)
- **Links**: `-lc++_shared -llog -landroid -lOpenSLES -lm`
- **Build script**: `scripts/build_native.sh`
- **Test results**: `scripts/build_tests.sh` — **1020 passed, 0 failed**
  - WAV roundtrip: 16-bit, 24-bit, 32-bit float ✅
  - Synth ✅
  - Sequencer ✅
  - FX chain (19 effects) ✅
  - Sampler/drums ✅
  - Offline render: 44.1 kHz/2ch/88200 frames ✅
  - Automation ✅
  - Recording: 48128 frames ✅
  - Scene snapshots ✅

## Flutter UI Status
- **Status**: ✅ ALL 8 SCREENS BUILT
- **Screens**:
  - HomeScreen — engine status, demo project, transport, level meters ✅
  - StudioScreen — arrangement lanes, step sequencer, piano roll keyboard ✅
  - InstrumentsScreen — synth editor with presets, filter, envelopes ✅
  - SamplesScreen — original 16-bit one-shot library (generated on device) ✅
  - EffectsScreen — master insert chain (19 FX types) ✅
  - MixerScreen — per-track strips, pan, sends, master bus ✅
  - MasteringScreen — loudness, ceiling, 24-bit WAV export ✅
  - SettingsScreen — storage, audio diagnostics, about ✅
- **Pub dependencies**: `flutter` + `ffi: ^2.2.0` (offline cache available) ✅
- **Analysis**: `flutter analyze` — 0 errors, 14 info-level deprecation warnings (package:flutter.material → package:material_ui migration needed) ✅

## APK Build Status
- **Local debug APK**: ❌ BLOCKED — `vm_isolate_snapshot.bin` missing from Flutter engine prebuilts for arm64 Linux host. The Flutter engine artifacts are built for x64 hosts; running on arm64 host means the `gen_snapshot` binary (x64-only) and associated prebuilts are unavailable. This is a fundamental host architecture limitation, not a project configuration issue.
- **Local release AOT APK**: ❌ IMPOSSIBLE — requires x64 `gen_snapshot` binary not available on arm64 host. Release builds must use GitHub Actions CI.
- **GitHub Actions**: ✅ WORKFLOW CREATED at `.github/workflows/build-apk.yml`. Builds on ubuntu-latest with full Android SDK, Flutter 3.50.3, and release AOT snapshot generation.

## Known Limitations
1. **Local APK build**: arm64 Linux host cannot generate Flutter engine snapshots (gen_snapshot is x64-only). Debug APK blocked by missing `vm_isolate_snapshot.bin`; release AOT impossible without CI.
2. **Storage**: Tight (~1.9–5.5 GiB free fluctuating); full NDK (≈2.5 GiB) cannot be installed alongside Flutter/SDK on device storage.
3. **No root**: SELinux `untrusted_app_27`; `adb`/`pm`/`am` wrappers unreliable; APK install must use `termux-open` (user taps install).
4. **Material UI migration**: `package:flutter.material` deprecated after v3.47.0; 14 info warnings about migrating to `package:material_ui/material_ui.dart`.
5. **Native test binary**: Requires `LD_LIBRARY_PATH=build:$PREFIX/lib` and `libc++_shared.so` beside it.

## Deliverables Checklist
- [x] `docs/ENVIRONMENT_REPORT.md` — device table, tool inventory, AAudio/OpenSL plan, build strategy, limits
- [x] Full native C++ engine: `faliz_engine.h`, `dsp.h`, `effects.h/.cpp` (19 effects), `scene.h`, `instruments.h/.cpp`, `wav.h/.cpp`, `engine.h`, `engine.cpp`, `audio_io.h/.cpp`, `api.cpp`, `native/tests/test_main.cpp`
- [x] `scripts/build_native.sh` — builds `.so` + `libc++_shared.so` into `jniLibs/arm64-v8a`
- [x] `scripts/build_tests.sh` — builds/runs native tests with `LD_LIBRARY_PATH`; **1020 passed, 0 failed**
- [x] `lib/ffi/faliz_engine.dart` — complete dart:ffi bindings for C ABI
- [x] `lib/theme/faliz_theme.dart` — dark purple/cyan design system
- [x] `lib/main.dart` — FalizApp entry point with MethodChannel `faliz/paths`
- [x] `lib/state/app_state.dart` — AppState with engine init, project, transport, FX, automation, recording
- [x] 8 screen files: home, studio, instruments, samples, effects, mixer, mastering, settings
- [x] `lib/widgets/faliz_widgets.dart` — panels, knobs, meters, buttons, chips, status dots, level meters
- [x] `lib/audio/sound_library.dart` — original synthesized WAV one-shots (16-bit mono 44.1 kHz)
- [x] `pubspec.yaml` — `ffi: ^2.2.0` dependency, version 0.1.0+1
- [x] `.github/workflows/build-apk.yml` — GitHub Actions release AOT build workflow
- [x] `FALIZ_STUDIO_SOURCE.zip` — full source code package
- [x] `Licenses/` — flutter, dart, android, engine, sound, build license inventories
- [x] `build_test_report.md` — this report
- [ ] `FALIZ_STUDIO.apk` — local build blocked (arm64 host limitation); CI path planned
- [ ] Real build/test on device — APK install via `termux-open`; verify `libfaliz_engine.so` loads and audio starts

## Next Steps (Post-Phase 2)
1. Migrate from `package:flutter.material` to `package:material_ui/material_ui` (14 deprecation warnings)
2. Run local device test: install APK via `termux-open`, verify engine loads and audio starts
3. Implement persistence/autosave (JSON to filesDir)
4. Add step sequencer recording/takes
5. Add MIDI import/export
6. Polish UI/UX across all 8 sections
7. Generate release APK via GitHub Actions workflow
