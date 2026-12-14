#!/usr/bin/env bash
# Builds the Logos Storage node for the phone: native/storage/lib/arm64-v8a/libstorage.so.
#
# The node is logos-storage-nim v0.6.0 (the version Basecamp's storage_module
# v3.1.0 runs on desktops), from Václav Pavlín's fork, which adds the Android
# arm64 build (branch android/v0.6.0). Pavlín's Backpack app runs the same
# library on phones; this script follows his recipe
# (github.com/vpavlin/backpack, mobile/native/logosstorage) with the macOS
# NDK toolchain and 16 KB page alignment.
#
# Without this library the app still builds and runs: posts, previews and
# everything else work, and the full-size pictures, videos and uploads say
# that this build has no storage node.
#
# Needs: git, the Android NDK (as for build-apk.sh), and Nim 2.2.14 or newer
# (built from source into the cache folder if it isn't installed).
# Takes 10 to 20 minutes the first time and about 2 GB of memory.
#
# Environment (all optional):
#   ANDROID_NDK_HOME  NDK root (default: the newest under ~/android-sdk/ndk or $ANDROID_HOME/ndk)
#   CACHE             where sources and Nim go (default ~/.cache/forumer-storage)
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
REPO_URL=https://github.com/vpavlin/nim-codex.git
REF=383ccbdd60a0f73e1e10e57332e7d5f7d5304ad5   # android/v0.6.0: logos-storage-nim v0.6.0 + libStorageAndroid
NIM_TAG=v2.2.14
CACHE=${CACHE:-$HOME/.cache/forumer-storage}
SRC=$CACHE/logos-storage-nim
OUT=$HERE/lib/arm64-v8a
API=28   # aligned_alloc, getrandom and getentropy arrived in API 28 (Android 9)

say() { printf '\n== %s\n' "$*"; }

# ── NDK ──────────────────────────────────────────────────────────────────────
find_ndk() {
  if [ -n "${ANDROID_NDK_HOME:-}" ] && [ -d "$ANDROID_NDK_HOME" ]; then echo "$ANDROID_NDK_HOME"; return; fi
  for base in "$HOME/android-sdk/ndk" "${ANDROID_HOME:-/nonexistent}/ndk" "${ANDROID_SDK_ROOT:-/nonexistent}/ndk" "$HOME/Library/Android/sdk/ndk"; do
    if [ -d "$base" ]; then
      local newest
      newest=$(ls -1 "$base" | sort -V | tail -1)
      if [ -n "$newest" ]; then echo "$base/$newest"; return; fi
    fi
  done
}
NDK=$(find_ndk)
[ -n "$NDK" ] || { echo "No Android NDK found: set ANDROID_NDK_HOME" >&2; exit 1; }
HOST_TAG=$(uname -s | tr '[:upper:]' '[:lower:]')-x86_64   # darwin-x86_64 also runs on Apple silicon
TC=$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin
NDK_CLANG=$TC/aarch64-linux-android$API-clang
NDK_CLANGXX=$TC/aarch64-linux-android$API-clang++
[ -x "$NDK_CLANG" ] || { echo "NDK clang not found at $NDK_CLANG" >&2; exit 1; }
say "NDK: $NDK"

# ── Nim ──────────────────────────────────────────────────────────────────────
nim_ok() {
  command -v nim >/dev/null 2>&1 || return 1
  local v
  v=$(nim -v 2>/dev/null | head -1 | sed -E 's/.*Version ([0-9.]+).*/\1/')
  [ "$(printf '%s\n2.2.14\n' "$v" | sort -V | head -1)" = "2.2.14" ] && [ "${v%.*}" = "2.2" ]
}
if [ -x "$CACHE/nim/bin/nim" ]; then export PATH="$CACHE/nim/bin:$PATH"; fi
if ! nim_ok; then
  say "Building Nim $NIM_TAG (once)"
  mkdir -p "$CACHE"
  rm -rf "$CACHE/nim"
  git clone --quiet --depth 1 --branch "$NIM_TAG" https://github.com/nim-lang/Nim.git "$CACHE/nim"
  (cd "$CACHE/nim" && sh build_all.sh)
  export PATH="$CACHE/nim/bin:$PATH"
fi
nim_ok || { echo "Nim 2.2.14+ (2.2.x) is needed" >&2; exit 1; }
say "$(nim -v | head -1)"

# ── Source at the pinned commit ──────────────────────────────────────────────
mkdir -p "$CACHE"
if [ ! -d "$SRC/.git" ]; then
  git clone --quiet "$REPO_URL" "$SRC"
fi
if ! git -C "$SRC" cat-file -e "$REF^{commit}" 2>/dev/null; then
  git -C "$SRC" fetch --quiet "$REPO_URL"
fi
git -C "$SRC" checkout --quiet --force --detach "$REF"
say "logos-storage-nim $(git -C "$SRC" rev-parse --short HEAD)"

# ── Dependencies (nimbledeps/) and patches ───────────────────────────────────
if [ ! -f "$SRC/nimble.paths" ]; then
  say "Fetching dependencies"
  (cd "$SRC" && nimble setup -l)
fi
PATCHES=()
for p in "$HERE"/patches/libp2p/*.patch; do
  [ -f "$p" ] || continue
  dir=$(ls -d "$SRC"/nimbledeps/pkgs2/libp2p-* | head -1)
  if patch -p1 -d "$dir" --dry-run --forward --silent < "$p" >/dev/null 2>&1; then
    patch -p1 -d "$dir" --forward --silent < "$p"; echo "applied  $(basename "$p")"
  elif patch -p1 -d "$dir" --dry-run --reverse --silent < "$p" >/dev/null 2>&1; then
    echo "present  $(basename "$p")"
  else
    echo "patch does not apply: $(basename "$p")" >&2; exit 1
  fi
  PATCHES+=("libp2p/$(basename "$p")")
done

# ── Build ────────────────────────────────────────────────────────────────────
# --debugger:off: the project's config.nims turns on native debug info when
# the target isn't macOS, and Nim running on a Mac then runs dsymutil on the
# result, which can't read an Android library. We strip debug info anyway.
say "Building libstorage.so for arm64 (5 to 15 minutes)"
BUILD=$SRC/build/android/arm64-v8a
mkdir -p "$BUILD"
(cd "$SRC" && nim c --out:"$BUILD/libstorage.so" \
  --threads:on --app:lib --opt:size --noMain --mm:refc --header --d:metrics \
  --nimMainPrefix:libstorage -d:noSignalHandler -d:release \
  -d:chronicles_runtime_filtering -d:chronicles_log_level=ERROR "-d:chronicles_sinks=textlines[dynamic]" \
  -d:chronosEventEngine=epoll --os:android -d:androidNDK --cpu:arm64 \
  --clang.exe:"$NDK_CLANG" --clang.linkerexe:"$NDK_CLANGXX" \
  --clang.cpp.exe:"$NDK_CLANGXX" --clang.cpp.linkerexe:"$NDK_CLANGXX" \
  --passL:-llog --passL:-Wl,-z,max-page-size=16384 --passL:-Wl,-z,common-page-size=16384 \
  --passL:-Wl,-soname,libstorage.so \
  -d:ffiGenBindings -d:targetLang=c -d:ffiOutputDir=generated -d:ffiSrcPath=../libstorage.nim \
  -d:disableMarchNative -d:disable_libbacktrace --hints:off \
  --debugger:off \
  library/libstorage.nim)

mkdir -p "$OUT"
"$TC/llvm-strip" --strip-debug -o "$OUT/libstorage.so" "$BUILD/libstorage.so"

# The C header the engine compiles against comes from the same build; the
# copy in include/ must match it.
if ! diff -q "$SRC/library/generated/storage.h" "$HERE/include/storage.h" >/dev/null 2>&1; then
  echo "warning: the generated storage.h differs from native/storage/include: copy it over" >&2
fi

sha() { shasum -a 256 "$1" 2>/dev/null | cut -c1-16 || sha256sum "$1" | cut -c1-16; }
cat > "$HERE/PROVENANCE" <<EOF
source   $REPO_URL $REF (android/v0.6.0: logos-storage-nim v0.6.0 + libStorageAndroid)
nim      $(nim -v | head -1)
ndk      $(basename "$NDK") (API $API, $HOST_TAG)
patches  ${PATCHES[*]:-none}
sha256   $(sha "$OUT/libstorage.so")  lib/arm64-v8a/libstorage.so
built    $(date -u +%Y-%m-%dT%H:%MZ)
EOF
say "Done: $OUT/libstorage.so ($(du -h "$OUT/libstorage.so" | cut -f1))"
cat "$HERE/PROVENANCE"
