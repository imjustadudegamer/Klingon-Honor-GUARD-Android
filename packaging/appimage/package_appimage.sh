#!/usr/bin/env bash
# Build the Klingon Honor Guard Linux AppImage.
#
# The retail game data is not included and is never downloaded. This pipeline
# never runs the game or the produced AppImage; runtime testing is manual.
set -euo pipefail

APP_NAME=KlingonHonorGuard
APP_ID=org.khg.KlingonHonorGuard
ARCH=x86_64
HERE="$(cd "$(dirname "$0")" && pwd -P)"
ROOT="$(cd "$HERE/../.." && pwd -P)"
CPP="$ROOT/app/src/main/cpp"
BUILD="$HERE/build"
ENGINE_BUILD="$CPP/build/linux-release"
SNAP="$BUILD/snapshot"
APPDIR="$BUILD/appdir/$APP_NAME.AppDir"
DIST="$HERE/dist"
LOGS="$BUILD/logs"
TOOLS="${APPIMAGE_TOOLS_DIR:-$HOME/.local/share/appimage-tools}"

DO_BUILD=1
DO_CLEAN=0
JOBS="$(nproc 2>/dev/null || echo 4)"
VERSION_OVERRIDE=""

usage() { sed -n '2,18p' "$0" | sed 's/^# \{0,1\}//'; exit 0; }
while [ $# -gt 0 ]; do
  case "$1" in
    --no-build) DO_BUILD=0 ;;
    --clean) DO_CLEAN=1 ;;
    --jobs) JOBS="$2"; shift ;;
    --version) VERSION_OVERRIDE="$2"; shift ;;
    -h|--help) usage ;;
    *) echo "unknown option: $1" >&2; usage ;;
  esac
  shift
done

log()  { printf '== %s\n' "$*"; }
info() { printf '   %s\n' "$*"; }
warn() { printf '!! %s\n' "$*" >&2; }
die()  { printf '!! error: %s\n' "$*" >&2; exit "${2:-1}"; }
sha256_of() { sha256sum "$1" | cut -d' ' -f1; }

detect_version() {
  if [ -n "$VERSION_OVERRIDE" ]; then printf '%s\n' "$VERSION_OVERRIDE"; return; fi
  tr -d ' \t\n' < "$CPP/VERSION"
}
VERSION="$(detect_version)"
case "$VERSION" in *[!0-9.]*|'') die "app/src/main/cpp/VERSION must be MAJOR.MINOR.PATCH" ;; esac
APPIMAGE_NAME="$APP_NAME-$VERSION-$ARCH.AppImage"
APPIMAGE="$DIST/$APPIMAGE_NAME"

if [ -n "${SOURCE_DATE_EPOCH:-}" ]; then EPOCH="$SOURCE_DATE_EPOCH"
elif git -C "$ROOT" rev-parse --git-dir >/dev/null 2>&1; then EPOCH="$(git -C "$ROOT" log -1 --format=%ct)"
else EPOCH=0; fi
BUILD_DATE="$(date -u -d "@$EPOCH" +%Y-%m-%d 2>/dev/null || date -u +%Y-%m-%d)"
GIT_SHA="$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo nogit)"

mkdir -p "$LOGS" "$DIST" "$TOOLS"
if [ "$DO_CLEAN" = 1 ]; then
  rm -rf "$SNAP" "$APPDIR" "$BUILD/verify-extract"
  rm -f "$DIST"/*
fi

ensure_tools() {
  log "pinned AppImage tools"
  . "$HERE/tools.lock"
  verify() { [ -f "$1" ] || die "missing $1"; [ "$(sha256_of "$1")" = "$2" ] || die "sha256 mismatch: $1"; }
  if [ ! -f "$TOOLS/appimagetool-x86_64.AppImage" ]; then
    info "downloading appimagetool $APPIMAGETOOL_VERSION"
    curl -fL --retry 3 -o "$TOOLS/appimagetool-x86_64.AppImage.part" "$APPIMAGETOOL_URL"
    mv "$TOOLS/appimagetool-x86_64.AppImage.part" "$TOOLS/appimagetool-x86_64.AppImage"
  fi
  verify "$TOOLS/appimagetool-x86_64.AppImage" "$APPIMAGETOOL_SHA256"
  chmod +x "$TOOLS/appimagetool-x86_64.AppImage"
  if [ ! -f "$TOOLS/runtime-x86_64" ]; then
    info "downloading type-2 runtime $RUNTIME_RELEASE"
    curl -fL --retry 3 -o "$TOOLS/runtime-x86_64.part" "$RUNTIME_URL"
    mv "$TOOLS/runtime-x86_64.part" "$TOOLS/runtime-x86_64"
  fi
  verify "$TOOLS/runtime-x86_64" "$RUNTIME_SHA256"
}

build_linux() {
  log "configuring Linux release"
  command -v cmake >/dev/null || die "cmake not found"
  command -v ninja >/dev/null || die "ninja not found"
  ( cd "$CPP" && cmake --preset linux-release > "$LOGS/configure.log" 2>&1 ) \
    || { tail -40 "$LOGS/configure.log" >&2; die "configure failed"; }
  log "building khg"
  ( cd "$CPP" && cmake --build --preset linux-release -j"$JOBS" > "$LOGS/build.log" 2>&1 ) \
    || { tail -60 "$LOGS/build.log" >&2; die "build failed"; }
  [ -x "$ENGINE_BUILD/UE1/Unreal/khg" ] || die "khg was not produced"
}

snapshot() {
  log "snapshotting khg"
  rm -rf "$SNAP"; mkdir -p "$SNAP"
  cp -L "$ENGINE_BUILD/UE1/Unreal/khg" "$SNAP/khg"
  chmod 0755 "$SNAP/khg"
  info "khg $(stat -c%s "$SNAP/khg") bytes"
}

is_host_lib() {
  case "$1" in
    libc.so.6|libm.so.6|libdl.so.2|libpthread.so.0|librt.so.1|libresolv.so.2|libutil.so.1|\
    libanl.so.1|libmvec.so.1|libthread_db.so.1|libBrokenLocale.so.1|ld-linux-x86-64.so.2|\
    libstdc++.so.6|libgcc_s.so.1|\
    libGL.so.1|libEGL.so.1|libGLX.so.0|libGLdispatch.so.0|libOpenGL.so.0|libgbm.so.1|\
    libdrm.so.2|libglapi.so.0|libvulkan.so.1|libvulkan.so|\
    libX11.so.6|libX11-xcb.so.1|libxcb*.so*|libXext.so.6|libXau.so.6|libXdmcp.so.6|\
    libXcursor.so.1|libXi.so.6|libXfixes.so.3|libXrandr.so.2|libXss.so.1|libXrender.so.1|\
    libwayland-*.so*|libxkbcommon*.so*|libdecor-*.so*|\
    libasound.so.2|libpulse*.so*|libpipewire-*.so*|libjack.so.0|\
    libudev.so.1|libdbus-1.so.3|libsystemd.so.0|libcap.so.2|\
    libfontconfig.so.1|libfreetype.so.6|libharfbuzz*.so*|libfribidi.so.0|\
    libz.so.1|libz.so|libexpat.so.1|libuuid.so.1|liblzma.so.5|libzstd.so.1|liblz4.so.1|\
    libbsd.so.0|libmd.so.0|libgpg-error.so.0|libgcrypt.so.20|libapparmor.so.1|\
    libffi.so.8|libsndfile.so.1|libasyncns.so.0|linux-vdso.so.1) return 0 ;;
  esac
  return 1
}

stage_libs() {
  log "staging library closure"
  local queue=() copied=() skipped=()
  queue=("$APPDIR/usr/bin/khg")
  local f name path dest ldd_out
  while [ ${#queue[@]} -gt 0 ]; do
    f="${queue[0]}"; queue=("${queue[@]:1}")
    ldd_out=$(ldd "$f" 2>/dev/null) || { warn "ldd failed on $f"; continue; }
    while read -r name path; do
      [ -n "$name" ] || continue
      case " ${copied[*]-} " in *" $name "*) continue ;; esac
      if is_host_lib "$name"; then skipped+=("$name"); continue; fi
      [ -e "$path" ] || { warn "$name -> $path missing"; continue; }
      dest="$APPDIR/usr/lib/$name"
      cp -L "$path" "$dest"; chmod 0644 "$dest"
      copied+=("$name"); info "bundled $name"
      queue+=("$dest")
    done < <(printf '%s\n' "$ldd_out" | awk '/=> \// {print $1, $3} /^\/.*\.so/ {print $1, $1}')
  done
  printf '%s\n' "${skipped[@]-}" | sort -u > "$BUILD/host-libs.txt"
}

stage_appdir() {
  log "staging AppDir"
  rm -rf "$APPDIR"
  mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/lib" \
           "$APPDIR/usr/share/applications" "$APPDIR/usr/share/metainfo" \
           "$APPDIR/usr/share/icons/hicolor/192x192/apps" \
           "$APPDIR/usr/share/doc/khg" "$APPDIR/usr/share/doc/khg/licenses" "$APPDIR/usr/share/khg" "$APPDIR/usr/lib/vulkan"

  install -m 0755 "$SNAP/khg" "$APPDIR/usr/bin/khg"
  sed "s/__KHG_VERSION__/$VERSION/g" "$HERE/AppRun" > "$APPDIR/AppRun"
  chmod 0755 "$APPDIR/AppRun"
  install -m 0644 "$HERE/$APP_ID.desktop" "$APPDIR/$APP_ID.desktop"
  install -m 0644 "$HERE/$APP_ID.desktop" "$APPDIR/usr/share/applications/$APP_ID.desktop"
  install -m 0644 "$HERE/$APP_ID.png" "$APPDIR/$APP_ID.png"
  ln -sf "$APP_ID.png" "$APPDIR/.DirIcon"
  install -m 0644 "$HERE/$APP_ID.png" "$APPDIR/usr/share/icons/hicolor/192x192/apps/$APP_ID.png"
  # AppStream metadata is intentionally not installed in the first image:
  # appimagetool hard-fails on appstreamcli warnings, and this fan port does
  # not yet claim a canonical upstream component id. The desktop file and icon
  # are sufficient for AppImage integration.

  install -m 0644 "$ROOT/CREDITS.md" "$APPDIR/usr/share/doc/khg/CREDITS.md"
  install -m 0644 "$ROOT/THIRDPARTY.md" "$APPDIR/usr/share/doc/khg/THIRDPARTY.md"
  cat > "$APPDIR/usr/share/doc/khg/LICENSE-NOTES.txt" <<'NOTES'
Klingon Honor Guard is an unofficial, non-commercial fan port. No retail game
data is included. Star Trek and Klingon Honor Guard are the property of their
respective rights holders; the engine baseline derives from publicly available
Unreal Engine 1 source with proprietary assets removed.

Bundled third-party libraries keep their own licenses:
  SDL2        zlib license
  OpenAL Soft LGPL-2.0-or-later
  libxmp      see the bundled libxmp license
  FFmpeg      LGPL-2.1-or-later, dynamically linked, no GPL/nonfree components
  ZVulkan/volk/VMA  MIT (see source headers)

The retail data (System/, Maps/, Textures/, Sounds/, Music/, *.avi, *.usa) is
not part of this image and must be supplied by the user.
NOTES
  for lic in "$ROOT/app/src/main/cpp/thirdparty/SDL2/LICENSE.txt:SDL.txt" \
             "$ROOT/app/src/main/cpp/thirdparty/openal-soft/COPYING:OpenAL.txt" \
             "$ROOT/app/src/main/cpp/thirdparty/libxmp/docs/COPYING:libxmp.txt"; do
    src="${lic%%:*}"; dst="${lic##*:}"
    [ -f "$src" ] && install -m 0644 "$src" "$APPDIR/usr/share/doc/khg/licenses/$dst" 2>/dev/null || true
  done

  install -m 0644 "$CPP/../assets/ue1_config/Unreal.ini" "$APPDIR/usr/share/khg/Unreal.ini.default"
  stage_libs

  local loader
  loader=$(ldconfig -p 2>/dev/null | awk '/libvulkan\.so\.1 /{print $NF; exit}') || true
  if [ -n "$loader" ] && [ -e "$loader" ]; then
    cp -L "$loader" "$APPDIR/usr/lib/vulkan/libvulkan.so.1"
    chmod 0644 "$APPDIR/usr/lib/vulkan/libvulkan.so.1"
  else
    rmdir "$APPDIR/usr/lib/vulkan" 2>/dev/null || true
    warn "no libvulkan.so.1 available for the fallback copy"
  fi

  log "stripping khg"
  strip --strip-unneeded "$APPDIR/usr/bin/khg" || true
  info "$(du -sh "$APPDIR" | cut -f1), $(find "$APPDIR" -type f | wc -l) files"
}

verify_static() {
  log "static verification (no execution)"
  local f
  for f in "$APPDIR/usr/bin/khg"; do
    readelf -d "$f" | awk '/RUNPATH|RPATH/{print "   RUNPATH: "$0}'
    if strings -a "$f" | grep -F "$HOME" >/dev/null; then warn "build path leaked into khg"; fi
    if env LD_LIBRARY_PATH="$APPDIR/usr/lib:$APPDIR/usr/bin" ldd -r "$f" 2>&1 | grep -q 'undefined symbol'; then
      warn "undefined symbols in khg"
    fi
  done
  local bad
  bad=$(find "$APPDIR" -type f \( -name '*.u' -o -name '*.unr' -o -name '*.utx' \
        -o -name '*.uax' -o -name '*.umx' -o -name '*.avi' -o -name '*.usa' \) -print)
  [ -z "$bad" ] || die "game data reached the AppDir: $bad"
  sh -n "$APPDIR/AppRun" || die "AppRun syntax error"
  [ -x "$APPDIR/AppRun" ] || die "AppRun is not executable"
  if command -v desktop-file-validate >/dev/null 2>&1; then
    desktop-file-validate "$APPDIR/$APP_ID.desktop" || warn "desktop-file-validate reported issues"
  fi
  if command -v appstreamcli >/dev/null 2>&1; then
    appstreamcli validate-tree "$APPDIR" > "$LOGS/appstream.log" 2>&1 || warn "appstream validation reported issues"
  fi
}

make_appimage() {
  log "packing AppImage"
  . "$HERE/tools.lock"
  ARCH=$ARCH VERSION="$VERSION" APPIMAGE_EXTRACT_AND_RUN=1 \
  "$TOOLS/appimagetool-x86_64.AppImage" \
    --runtime-file "$TOOLS/runtime-x86_64" --comp zstd \
    --mksquashfs-opt -Xcompression-level --mksquashfs-opt 19 \
    --mksquashfs-opt -all-time --mksquashfs-opt "$EPOCH" \
    "$APPDIR" "$APPIMAGE" > "$LOGS/appimagetool.log" 2>&1 \
    || { tail -40 "$LOGS/appimagetool.log" >&2; die "appimagetool failed"; }
  info "$APPIMAGE_NAME $(stat -c%s "$APPIMAGE") bytes"
}

verify_image() {
  log "verifying image without executing it"
  # Read the type-2 header and find the squashfs superblock. The AppImage is
  # never executed by this pipeline (no --appimage-extract / no launch).
  python3 - "$APPIMAGE" <<'PY'
import sys
path = sys.argv[1]
with open(path, "rb") as f:
    head = f.read(4 << 20)
assert head[:4] == b"\x7fELF", "not an ELF image"
assert head[8:11] == b"AI\x02", "not an AppImage type 2"
i = head.rfind(b"hsqs")
assert i > 0, "no squashfs superblock found"
print(f"   AppImage type 2, squashfs superblock at offset {i}")
PY
  [ -d "$APPDIR" ] || die "staged AppDir disappeared"
  sha256sum "$APPIMAGE" | sed "s|$DIST/||" > "$APPIMAGE.sha256"
}

write_info() {
  {
    printf '%s %s AppImage build information\n' "$APP_NAME" "$VERSION"
    printf 'packaged: %s\n' "$(date -u '+%Y-%m-%dT%H:%M:%SZ')"
    printf 'git: %s\n' "$GIT_SHA"
    local glibc
    glibc=$(for f in "$APPDIR/usr/bin/khg" "$APPDIR"/usr/lib/*.so*; do
      [ -f "$f" ] || continue
      objdump -T "$f" 2>/dev/null | grep -o 'GLIBC_[0-9.]*'
    done | sort -V | tail -1)
    printf 'max GLIBC required: %s (measured over khg and bundled libs)\n' "${glibc:-unknown}"
    printf 'host build: %s\n' "$( . /etc/os-release 2>/dev/null; echo "${PRETTY_NAME:-unknown}" )"
    printf 'payload: usr/bin/khg; SDL2/OpenAL/FFmpeg bundled; no game data\n'
    printf 'libraries bundled: %s\n' "$(find "$APPDIR/usr/lib" -maxdepth 1 -type f -printf '%f ' 2>/dev/null)"
    printf 'the AppImage was not executed by this pipeline\n'
  } > "$DIST/$APP_NAME-$VERSION-$ARCH.build-info.txt"
}

log "$APP_NAME $VERSION"
ensure_tools
if [ "$DO_BUILD" = 1 ]; then build_linux; else
  [ -x "$ENGINE_BUILD/UE1/Unreal/khg" ] || die "--no-build: khg not found"
fi
snapshot
stage_appdir
verify_static
make_appimage
verify_image
write_info
log "done: $APPIMAGE"
