# Building & Running

This project builds an Android APK from an Unreal Engine 1 C++ engine plus native platform,
renderer, audio, and video code. The build is driven by Gradle and CMake/NDK.

## Prerequisites

Install an Android SDK with the following components (the exact versions this project is built
against):

| Component | Version |
|---|---|
| Android SDK platform | `android-36` |
| Build-tools | `36.0.0` |
| NDK | `29.0.14206865` |
| CMake | `3.22.1` |
| JDK | `21` |
| Gradle | `8.13` |

You can install the SDK components from the command line:

```bash
sdkmanager "platforms;android-36" "build-tools;36.0.0" "ndk;29.0.14206865" "cmake;3.22.1"
```

You also need `adb` and an Android 6.0+ ARM device. The APK contains both
`armeabi-v7a` and `arm64-v8a`; Android installs the matching ABI.

## Configure the SDK location

Create a `local.properties` file in the project root pointing at your SDK:

```properties
sdk.dir=/path/to/Android/sdk
```

(Alternatively, export `ANDROID_HOME` / `ANDROID_SDK_ROOT`.)

## Build

From the project root:

```bash
./gradlew :app:assembleDebug
```

The build compiles the full native engine (the first clean build is slow; incremental rebuilds
are fast). The resulting APK is written to:

```
app/build/outputs/apk/debug/app-debug.apk
```

## Linux desktop (x86_64)

The same native tree builds a Linux target; only the configure-time target option differs:

```sh
cd app/src/main/cpp
cmake --preset linux-release
cmake --build --preset linux-release -j"$(nproc)"
./build/linux-release/UE1/Unreal/khg --version
```

Prerequisites: CMake/Ninja, a C++17 compiler, X11/Wayland and audio development headers, Vulkan
headers, and FFmpeg development libraries. The AppImage packaging script installs nothing into
the system and never runs the game:

```sh
packaging/appimage/package_appimage.sh --jobs "$(nproc)"
```

The retail data root is read-only and user supplied. See
[LINUX_DESKTOP.md](LINUX_DESKTOP.md) for data layout, save/config locations, AppImage checks and
manual verification. `KHG_TARGET_ANDROID` and `KHG_TARGET_LINUX` are mutually exclusive; Gradle
passes the Android one, and `CMakePresets.json` passes the Linux one.

## Deploy and run

> The steps below assume a generic Linux or macOS host with `adb` on your PATH and the device
> connected over USB with USB debugging enabled.

### 1. Install the APK

```bash
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

If `adb install -r` fails with `INSTALL_FAILED_UPDATE_INCOMPATIBLE` (a previously installed build
was signed with a different debug key), uninstall first and reinstall:

```bash
adb uninstall com.khg.android
adb install app/build/outputs/apk/debug/app-debug.apk
```

Game data and saves under `/sdcard/Unreal` survive an uninstall.

### 2. Stage your game data

This repository ships **no game assets**. Copy your own retail *Klingon Honor Guard* data onto
the device under `/sdcard/Unreal`, preserving the original layout:

```bash
# Core data: System, Maps, Textures, Sounds, Music
adb push "Klingon Honor Guard/System"   /sdcard/Unreal/System
adb push "Klingon Honor Guard/Maps"     /sdcard/Unreal/Maps
adb push "Klingon Honor Guard/Textures" /sdcard/Unreal/Textures
adb push "Klingon Honor Guard/Sounds"   /sdcard/Unreal/Sounds

# UMX music (used for the menu and in-game tracks)
adb push "Klingon Honor Guard/Music/."  /sdcard/Unreal/Music/

# Movie files for the intro, briefings, and comm cutscenes
adb push "Klingon Honor Guard/System/"*.avi /sdcard/Unreal/System/
```

Adjust the source paths to wherever your retail installation lives. The device filesystem under
`/sdcard` is case-insensitive, so casing differences in filenames are tolerated.

### 3. Select the renderer

The renderer is chosen by an ini key. Make sure the on-device ini files request the Vulkan
device:

```ini
; in /sdcard/Unreal/System/Unreal.ini  (and Default.ini)
[Engine.Engine]
GameRenderDevice=VulkanDrv.VulkanRenderDevice
WindowedRenderDevice=VulkanDrv.VulkanRenderDevice
```

Vulkan is the only renderer in this port; there is no OpenGL ES path.

### 4. Launch

```bash
adb shell am start -n com.khg.android/.MainActivity
```

### Logs

The engine writes its own log to `/sdcard/Unreal/System/Unreal.log`. Android-side diagnostics
can be viewed with `adb logcat`.

## Notes

- The build uses Gradle's daemon and caching for fast incremental rebuilds. If you change a
  `CMakeLists.txt` or need a clean native build, remove the native build cache
  (`app/.cxx`) and rebuild.
- A working Gradle wrapper is assumed; `./gradlew` will download the configured Gradle
  distribution on first run.
