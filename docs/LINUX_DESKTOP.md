# Linux desktop (AppImage)

The Linux port builds the same engine, game code, renderer and network stack as the
Android port from one source tree. The target is selected at configure time:

- Android: `-DKHG_TARGET_ANDROID=ON -DKHG_TARGET_LINUX=OFF` (Gradle does this)
- Linux:   `-DKHG_TARGET_LINUX=ON -DKHG_TARGET_ANDROID=OFF` (the preset does this)

There is no runtime target switch and no second engine copy.

## What ships

- `khg` — the engine, game modules and Vulkan device in one executable
- `libSDL2-2.0.so.0`, `libopenal.so.1`, and the FFmpeg libraries
- `usr/share/khg/Unreal.ini.default`
- the desktop file, icon, credits and third-party notices

**No retail game data is included.** You must own *Klingon Honor Guard* and supply its
`System/`, `Maps/`, `Textures/`, `Sounds/`, `Music/` and `System/*.avi` files.

## Build

Prerequisites on a Debian/Ubuntu-like host:

```sh
sudo apt-get install build-essential cmake ninja-build pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxi-dev libxfixes-dev \
  libxcursor-dev libxss-dev libasound2-dev libpulse-dev libvulkan-dev \
  libwayland-dev wayland-protocols libdecor-0-dev
```

FFmpeg development headers/libraries are required for cutscenes:

```sh
sudo apt-get install libavformat-dev libavcodec-dev libavutil-dev \
  libswscale-dev libswresample-dev
```

Build:

```sh
cd app/src/main/cpp
cmake --preset linux-release
cmake --build --preset linux-release -j"$(nproc)"
./build/linux-release/UE1/Unreal/khg --version
```

Build the AppImage (this never runs the game):

```sh
packaging/appimage/package_appimage.sh --jobs "$(nproc)"
# output: packaging/appimage/dist/KlingonHonorGuard-<version>-x86_64.AppImage
```

`--no-build` reuses `build/linux-release`. The packaging script pins its AppImage tools in
`packaging/appimage/tools.lock` and caches them outside the repository.

## Data root

The retail data root is **read-only**. Point at it with any of:

```sh
khg --data-root "$HOME/games/Klingon Honor Guard"
KHG_DATA_ROOT="$HOME/games/Klingon Honor Guard" khg
```

The AppImage installs `Unreal.ini.default` under `usr/share/khg`; a binary run directly from the
build tree needs `KHG_CONFIG_TEMPLATE=app/src/main/assets/ue1_config/Unreal.ini` (or an installed
copy) on first run. On first run the AppImage can ask for the directory with `zenity`/`kdialog`
and remembers it in `$XDG_CONFIG_HOME/khg/data-root.conf`. It is referenced in place, never copied. Set
`KHG_SKIP_PICKER=1` for scripted launches.

A valid root contains at least:

```
System/Core.u
System/Engine.u
System/Klingons.u
Maps/*.unr
```

`System/IpServer.u` and the `.avi` files are optional for boot (multiplayer and cutscenes use
them when present).

## Saves, config and logs

Writable state lives outside the data root:

```
$XDG_DATA_HOME/khg/          # default: ~/.local/share/khg
├── System/Unreal.ini        # one config
├── System/Unreal.log
├── System/KHG_CRASH.log     # only after a fatal signal
├── Save/                    # Save0.usa ... Save8.usa, GameN.usa
└── Cache/
```

`--user-root PATH` and `KHG_USER_ROOT` override the root. `--portable` (or `KHG_PORTABLE=1`, or
a file named `<AppImage>.portable`) puts the same layout under `khg-data/` next to the image.

Config writes are atomic (`Unreal.ini.tmp` → `fsync` → `.bak` → `rename`). The on-disk
`[Core.System]` rows always stay `SavePath=../Save` / `CachePath=../Cache`; host paths are never
written into the shared file. Android-only rows are preserved, Linux-only rows are added only
when absent.

### Copying saves between Android and Linux

The formats are the same UE1 package version 61. Close both games, then copy the `.usa` files:

```sh
# Android -> Linux
adb pull /sdcard/Android/obb/com.khg.android/Unreal/Save/Save0.usa .
mkdir -p "${XDG_DATA_HOME:-$HOME/.local/share}/khg/Save"
cp Save0.usa "${XDG_DATA_HOME:-$HOME/.local/share}/khg/Save/"

# Linux -> Android
adb push "${XDG_DATA_HOME:-$HOME/.local/share}/khg/Save/Save1.usa" \
  /sdcard/Android/obb/com.khg.android/Unreal/Save/Save1.usa
```

See [SAVES.md](SAVES.md) for the compatibility matrix and manual verification steps.

## Options

```
khg --data-root PATH     retail game data (read-only)
    --user-root PATH     config/save root
    --portable           user root next to the image/executable
    --load-save N        load SaveN.usa after engine init
    --windowed           start windowed
    --fullscreen         start fullscreen
    --resolution WxH     e.g. 1280x720
    --diagnose           print resolved paths and exit
    --version            version/target
    --help               usage
```

Environment: `KHG_DATA_ROOT`, `KHG_USER_ROOT`, `KHG_PORTABLE`, `KHG_SKIP_PICKER`,
`KHG_CONFIG_TEMPLATE`, `SDL_VIDEODRIVER`, `VK_ICD_FILENAMES`.

## Multiplayer

The Linux build uses the same `IpDrv`/`IpServer` code and ports as Android:

| Purpose | Protocol | Port |
|---|---|---|
| Game traffic | UDP | 7777 |
| Server LAN beacon | UDP | 7778 |
| Client beacon reply | UDP | 7776 |
| Server query | UDP | 7779 (next free) |

Open UDP 7777 (and 7778 for discovery) in the host firewall:

```sh
sudo ufw allow 7777/udp
sudo ufw allow 7778/udp
```

LAN discovery works in both directions between Android and Linux; direct IP
(`connect <ip>`) is the fallback when an access point blocks broadcast or client isolation is
enabled. The protocol version is the engine's (`1`), and both builds must use the same retail
data set. See [MULTIPLAYER.md](MULTIPLAYER.md).

## Manual verification (runtime)

The implementation agent did not run the game. These checks are for the owner/tester:

1. `khg --version` prints the version and `linux-x86_64 vulkan`.
2. With a valid data root, the main menu renders at 1280x720 and Alt+Enter toggles fullscreen.
3. Keyboard/mouse and a gamepad navigate the menu; a hot-plugged gamepad is picked up.
   Mouse look is enabled by default (`bAlwaysMouseLook=True` in
   `[Engine.PlayerPawn]`) and mouse capture is on (`CaptureMouse=True`).
   Weapon keys use the retail PC layout: `1`–`9`/`0` select weapons, mouse
   wheel, `/`, and keypad `+`/`-` cycle, `R` reloads, `;` throws. Linux presents
   with FIFO vsync by default to avoid tearing. Set
   `[VulkanDrv.VulkanRenderDevice] UseVSync=False` only if you intentionally
   want uncapped presentation.
4. New game, weapon fire, damage and HUD work.
5. Intro/briefing `.avi` cutscenes decode; audio is present.
6. `--load-save 0` loads an Android `Save0.usa`; a new save is loadable back on Android.
7. Linux hosts, Android joins (LAN and direct IP); Android hosts, Linux joins.
8. The AppImage runs on a clean Ubuntu 22.04 with a Vulkan driver, and on SteamOS/Steam Deck
   with Proton disabled. Use `--appimage-extract-and-run` if FUSE is unavailable.

## Troubleshooting

- **No Vulkan device**: install the host Vulkan loader and GPU ICD (`mesa-vulkan-drivers`,
  NVIDIA driver). The AppImage bundles only a loader fallback.
- **No audio**: OpenAL Soft uses ALSA/PulseAudio/PipeWire. Check the host audio server; the
  engine logs the OpenAL error and continues without audio.
- **AppImage does not start**: run with `--appimage-extract-and-run` to bypass FUSE. The
  locally built image in this worktree was linked on Ubuntu 24.04 and measures a
  `GLIBC_2.38` floor (see the build-info sidecar); it therefore needs Ubuntu 24.04+ or a
  current SteamOS. The CI workflow builds on `ubuntu-22.04` for a `GLIBC_2.35` floor, which
  is the intended release baseline.
- **Data root rejected**: the error names the missing file; the root must contain `System/` and
  `Maps/`, not just a folder with the same name.

## Cross-platform caveats

- `Unreal.ini` is shared: Android-only `Android*` rows and Linux-only `Linux*` rows are preserved
  by both builds. Do not hand-edit host-absolute paths into it.
- A save from a different KHG data version may fail to load; the game reports the missing
  package/class rather than silently converting.
- The Linux AppImage is x86_64 only in this milestone; aarch64, Flatpak, Snap and distro
  packages are out of scope.
