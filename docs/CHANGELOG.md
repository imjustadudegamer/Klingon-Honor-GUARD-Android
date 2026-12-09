# Changelog

Release notes for the Android port. The GitHub Releases page has the signed APKs
and the per-release summaries; this file records the source-level changes.

## 1.1.0

Performance release. No save-format or game-data-layout changes; saves and
imported data carry over from 1.0.x.

- **Render thread.** Scene traversal, command recording and submission run on a
  dedicated `KHGRender` thread. The producer simulates while the render thread
  runs the deferred postprocess/present tail; explicit request/done and
  tail-pending handoffs keep the producer out of renderer-owned state. Script
  VM state is per-thread and the OpenAL context is made current on the render
  thread.
- **Job pool.** The worker pool now uses bounded look-before-sleep, exact
  mutex-claimed chunk ownership, parked-only wakeups and a single done
  notification. Render ranges below the dispatch threshold run inline, so the
  per-frame job wakeups measured on device disappear from the steady path.
- **Sharded tables.** `FMemCache`, the object hash and the name table use
  sharded locks; script-phase ownership checks reject object/name mutation from
  a worker.
- **Level capability scan.** The loaded BSP is scanned once for single-zone,
  no-portal, no-fog-zone, no-render-bound and no-sky-zone properties; only the
  occlusion checks the level data proves inert are skipped. The cache is
  invalidated on model serialization and is save-neutral.
- **Vulkan submission.** Android presents with `IMMEDIATE` (no FIFO fallback);
  barrier/clear/submit storage is inline for the common case, cache/delete
  containers are pre-sized, and a direct-mapped texture front cache removes the
  hot hash lookup. The overlap tail's swapchain/present ownership is guarded.
- **Frame pacing.** The Android engine cap paces against one monotonic
  deadline (sleep plus a bounded spin tail) and re-anchors around compositor
  acquire blocks; vsync remains disabled and the swapchain stays `IMMEDIATE`.
- **Memory.** `FMemCache` is capped at 32 MB (retail asks for 50 MB) and asks
  for transparent huge pages; worker stacks are 512 KB and the render thread
  stack is 2 MB.
- **FXAA.** Optional final-pass FXAA, on by default (`FXAA=False` disables it,
  `FXAAQuality` 0–2 selects low/default/high).
- **Android UI.** The touch overlay no longer invalidates the view while it is
  hidden, and the 900 ms `Unreal.ini` touch-control poll only re-parses the file
  when its size or mtime changed.
- Build with NDK `29.0.14206865`; APK `versionCode 14`, `versionName 1.1.0`.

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
