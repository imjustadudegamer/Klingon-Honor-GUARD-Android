# Saves and config across Android and Linux

The Android and Linux builds use the same engine and the same retail packages. Save files are
UE1 packages, not a platform-specific format.

## Format

- Tag `0x9E2A83C1`, package version **61**, little-endian.
- `FCompactIndex` is byte-oriented; `INT`/`DWORD` fields are fixed-width.
- Package imports reference package/object names, not absolute paths.
- The same retail `Klingons.u`/`Engine.u`/`Core.u` must be used by both platforms.

There is **no conversion step**. Copy the `.usa` file between the Android OBB `Save/` and the
Linux user-root `Save/`.

## Locations

Android:

```
/storage/emulated/0/Android/obb/com.khg.android/Unreal/Save/Save0.usa
/storage/emulated/0/Android/obb/com.khg.android/Unreal/System/Unreal.ini
```

Linux:

```
$XDG_DATA_HOME/khg/Save/Save0.usa
$XDG_DATA_HOME/khg/System/Unreal.ini
```

Portable:

```
<AppImage directory>/khg-data/Save/
<AppImage directory>/khg-data/System/Unreal.ini
```

## Rules

- Close both games before copying.
- Do not copy `Unreal.log`, `KHG_CRASH.log`, `Cache/`, or `.vk_safe_mode`.
- Do not edit the retail data root; Linux writes only to the user root.
- Keep the on-disk `SavePath=../Save` / `CachePath=../Cache` rows portable. The Linux engine
  resolves them against the user root; it never writes an absolute host path.
- Android-only `Android*` config rows are preserved; Linux-only rows are set-if-absent. A config
  copied in either direction should boot on both.

## Manual test matrix

| Test | Steps | Pass |
|---|---|---|
| A→L | copy `Save0.usa` to Linux `Save/`; `khg --load-save 0` | level, inventory and HUD load |
| L→A | save on Linux to slot 1; copy `Save1.usa` to Android `Save/`; load slot 1 | Android loads the Linux-written save |
| All fixtures | load `Save0/1/2/3/8.usa` on Linux | each loads or fails cleanly |
| Config round-trip | copy Android `Unreal.ini` to Linux; launch; change a setting; copy back | both boot; no absolute host path in the file |
| Idempotence | launch three times without changing settings | normalized config hash stable after the first repair |
| Read-only data | `chmod -R a-w <DATA_ROOT>`; play/save/quit | no write succeeds in the data root |
| Corrupt save | truncate a copy; load | clear error, no crash, original untouched |
| Save header | `python3 tools/khg_save_header.py FILE` | tag/version/license printed, no write |

The helper is read-only:

```sh
python3 tools/khg_save_header.py \
  /path/to/Android/obb/com.khg.android/Unreal/Save/Save0.usa
```

Runtime results are **needs-runtime-test**; the implementation was verified by compiling,
static checks and host-side config/path tests only.
