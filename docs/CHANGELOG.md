# Changelog

Release notes for the Android port. The GitHub Releases page has the signed APKs
and the per-release summaries; this file records the source-level changes.

## 0.9.7

- **Level transitions fixed for retail/PC saves.** The original game builds exit
  URLs with the `khg:` protocol. The port configured `unreal:`, so the engine
  classified `khg:M07B/...` as an external URL and launched it instead of loading
  the map, leaving the player stuck on the level-end screen. `khg:` and `unreal:`
  are now both accepted as internal, the loaded save's level URL is normalized to
  the configured protocol, and the shipped/repair config uses `Protocol=khg`.
- **64-bit script VM hardening.** Zero the result buffers in the object/context,
  cast, and struct expression paths before they are read as pointers/structs.
- **Clean bundled FFmpeg metadata.** Remove local build paths from the embedded
  FFmpeg configuration strings.
- **Clean-checkout build fix.** Track the libxmp `mod.h` loader header (it is
  ignored by libxmp's upstream `.gitignore` but required by the CMake build).
- **Signing key changed.** The original release key was lost; 0.9.7 is the
  first release signed with a new key. It requires a one-time
  uninstall/reinstall. Back up the OBB `Android/obb/com.khg.android/Unreal`
  folder (or at least `Unreal/Save`) before uninstalling, then copy it back
  after installing 0.9.7. Future updates install normally.
- Build with NDK `29.0.14206865`; APK `versionCode 11`, `versionName 0.9.7`.

## 0.9.6 and earlier

See the GitHub Releases page for the signed APKs and notes.
