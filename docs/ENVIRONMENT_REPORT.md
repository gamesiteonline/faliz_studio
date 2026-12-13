# FALIZ STUDIO — Environment Report

_Generated: 2026-12-12 · Author: build environment inspection (Phase 1)_

All facts below were measured on the actual device with shell commands; nothing is assumed.

## 1. Device

| Item | Measured value |
|---|---|
| Model / vendor | SM-A356E (Samsung Galaxy A35 5G) |
| Android release | 17 (API level 37) |
| Kernel | 5.15.197-android13-3-34492332 (aarch64 SMP PREEMPT) |
| CPU | 8 cores, arm64-v8a (also lists armeabi-v7a, armeabi) |
| RAM | 7.4 GiB total, ~2.3–2.6 GiB available during work, 8 GiB swap (zram) |
| Free storage | 6.9 GiB on `/data` (was 4.8 GiB before caches were reclaimed) — **tight** |
| Filesystem | ext4/f2fs on `/data`, FUSE for `/storage/emulated` |

Storage is the single most important constraint: a full Flutter + Android SDK + Gradle
toolchain needs 2.5–3.5 GiB. There is no room for the Android NDK (≈2.5 GiB) on top of that,
so the native engine is compiled with the **Termux clang toolchain** (which targets
`aarch64-linux-android` directly) and shipped as a prebuilt `jniLibs` library.

## 2. Execution environment

* Not stock Termux: the app is **AntiGem** (`ai.antigem`), which ships a Termux-derived
  prefix at `/data/user/0/ai.antigem/files/usr`.
* Running as app uid `u0_a104`, SELinux context `untrusted_app_27`. **No root, no sudo.**
  `/tmp`, `/usr`, `/etc` of desktop Linux do not exist; use `$TMPDIR`.
* Shell: `zsh`. Prefix package manager: `pkg` / `apt` with the Termux `main` repo
  (mirror: `mirrors.aliyun.com/termux/termux-main`).
* Network: outbound HTTPS works (~0.6 MB/s observed, storage.googleapis.com and github.com reachable).

## 3. Tool inventory (before setup)

| Tool | Status |
|---|---|
| git | 2.56.1 ✅ |
| node / npm / pnpm | v26.13.1 / 12.2.3 / present ✅ (npm works, no broken libs found) |
| python | 3.14.10 ✅ |
| clang / clang++ | 21.1.8, "NDK r30" bionic target, produces Android-24 ELF ✅ |
| make | 4.4.1 ✅ |
| curl / wget / zip / unzip | ✅ |
| java / javac / gradle | ❌ missing |
| flutter / dart | ❌ missing |
| cmake / ninja | ❌ missing (`pkg` has them; not needed — see build strategy) |
| Android SDK / NDK / adb | ❌ missing |

## 4. Key finding: native C++ compilation works

A test program was compiled and **executed on the device**:

```
$ clang t.c -o t && ./t
hi android
$ file t
ELF shared object, 64-bit LSB arm64, dynamic (/system/bin/linker64),
for Android 24, built by NDK r30
```

So the real-time audio engine, instruments, DSP and their unit tests can be built and
**run/tested on this phone** with the same ABI (`arm64-v8a`) and the same bionic libc that
the APK will use. This is genuine on-device verification, not a simulation.

## 5. Flutter on arm64 Android — the hard part

* Google publishes Flutter SDK tarballs for **linux-x64 only**; there is no official
  `linux-arm64` SDK archive.
* However the Flutter engine **does** publish host artifacts for `linux-arm64`
  (`.../flutter/<engine-hash>/linux-arm64/artifacts.zip`, HTTP 206 confirmed) and target
  artifacts for `android-arm64`.
* Therefore the plan is to assemble an arm64 Flutter SDK by hand:
  1. Flutter framework source at stable tag **3.50.3** (git, shallow).
  2. Dart SDK **3.14.3** for `linux-arm64` from `dart-archive` (confirmed downloadable).
  3. Engine artifacts fetched by `flutter precache` once the tool boots.
* Java 17 (Termux `openjdk-17`) + Android platform `android-37` + build-tools `37.0.0`
  (aarch64 `aapt2` comes from the Termux `aapt2` package because Google's binaries are x86_64).
* The NDK is **not** installed. `CMakeLists.txt`/`externalNativeBuild` are avoided; the `.so`
  is built by `scripts/build_native.sh` with clang and copied into `android/app/src/main/jniLibs/arm64-v8a/`.

### Fallback
If the hand-assembled arm64 Flutter toolchain fails, the repository ships a
GitHub Actions workflow (`.github/workflows/build-apk.yml`) that builds the very same
sources on a free `ubuntu-latest` runner and uploads the APK artifact. No paid service is
required and no secrets are committed.

## 6. Build strategy (decided)

1. **Native engine** — built locally, always. `scripts/build_native.sh` (clang, C++20,
   `-O3`, `--target=aarch64-linux-android24`, links `-landroid -llog -lOpenSLES`).
   Unit tests (`native/tests`) are compiled and run on the device.
2. **Dart layer** — analysed and tested locally with the arm64 Dart SDK
   (`dart analyze`, `dart test` for pure-Dart logic such as the project file format,
   timeline maths and export settings).
3. **APK** — `flutter build apk --release --target-platform android-arm64`,
   debug-keystore-signed, installable with `adb install` / file manager.
4. **CI** — same command on GitHub Actions as a reproducible secondary path.

## 7. Limits we must accept (and communicate in the app)

* 48 kHz is the default; the engine asks AAudio/OpenSL ES for the device's native rate and
  falls back gracefully.
* Voice/track caps are enforced to keep audio glitch-free on a mid-range phone
  (soft cap 32 tracks, 64 sampler voices, 16 synth voices per instrument).
* On-device `flutter build` is possible but slow and leaves <1.5 GiB free; heavy steps are run
  one at a time and caches are pruned afterwards.
* No Play Store upload, no cloud backup, no desktop VST — the app is offline-first.
