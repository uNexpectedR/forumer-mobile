#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
sdk="${ANDROID_HOME:-$HOME/android-sdk}"
mkdir -p "$sdk"
export ANDROID_HOME="$sdk"
export PATH="$sdk/cmdline-tools/latest/bin:$sdk/platform-tools:$PATH"

os="$(uname -s | tr '[:upper:]' '[:lower:]')"
case "$os" in
  darwin) tools_zip="commandlinetools-mac-13114758_latest.zip" ;;
  *) tools_zip="commandlinetools-linux-13114758_latest.zip" ;;
esac
if [[ ! -x "$sdk/cmdline-tools/latest/bin/sdkmanager" ]]; then
  tmp="$(mktemp -d)"
  curl -fsSL -o "$tmp/cmdtools.zip" "https://dl.google.com/android/repository/$tools_zip"
  unzip -q "$tmp/cmdtools.zip" -d "$tmp"
  mkdir -p "$sdk/cmdline-tools/latest"
  mv "$tmp/cmdline-tools/"* "$sdk/cmdline-tools/latest/"
  rm -rf "$tmp"
fi

yes | sdkmanager --licenses >/dev/null || true
sdkmanager "platforms;android-35" "build-tools;35.0.0" "platform-tools" "ndk;27.2.12479018" "cmake;3.22.1"

libnode="$root/android/app/libnode"
if [[ ! -f "$libnode/bin/arm64-v8a/libnode.so" || ! -f "$libnode/include/node/node.h" ]]; then
  tmp="$(mktemp -d)"
  curl -fsSL -o "$tmp/libnode.zip" https://github.com/nodejs-mobile/nodejs-mobile/releases/download/v18.20.4/nodejs-mobile-v18.20.4-android.zip
  unzip -q "$tmp/libnode.zip" -d "$tmp"
  mkdir -p "$libnode/bin/arm64-v8a" "$libnode/include"
  src="$(find "$tmp" -type d -name include | head -1)"
  bin="$(find "$tmp" -type d -path '*/bin/arm64-v8a' | head -1)"
  cp -a "$src" "$libnode/"
  cp -a "$bin/." "$libnode/bin/arm64-v8a/"
  rm -rf "$tmp"
fi

# The storage node for full pictures and videos (native/storage/). Built
# once, 10 to 20 minutes; FORUMER_STORAGE=0 builds the app without it.
storage_lib="$root/native/storage/lib/arm64-v8a/libstorage.so"
if [[ "${FORUMER_STORAGE:-1}" != "0" && ! -f "$storage_lib" ]]; then
  ANDROID_NDK_HOME="$sdk/ndk/27.2.12479018" "$root/native/storage/build-libstorage.sh"
fi
if [[ "${FORUMER_STORAGE:-1}" == "0" ]]; then
  mv "$storage_lib" "$storage_lib.off" 2>/dev/null || true
elif [[ -f "$storage_lib.off" && ! -f "$storage_lib" ]]; then
  mv "$storage_lib.off" "$storage_lib"
fi

node "$root/android/bundle.mjs"
python3 "$root/android/align-elf.py" "$libnode/bin/arm64-v8a/libnode.so"

if [[ ! -x "$HOME/gradle/bin/gradle" ]]; then
  tmp="$(mktemp -d)"
  curl -fsSL -o "$tmp/gradle.zip" https://services.gradle.org/distributions/gradle-8.11.1-bin.zip
  unzip -q "$tmp/gradle.zip" -d "$HOME/gradle-dist"
  rm -rf "$HOME/gradle"
  mv "$HOME/gradle-dist/gradle-8.11.1" "$HOME/gradle"
  rm -rf "$tmp" "$HOME/gradle-dist"
fi

printf 'sdk.dir=%s\n' "$sdk" > "$root/android/local.properties"
cd "$root/android"
props="$root/android/keystore.properties"
keystore="$root/android/release.keystore"
if [[ ! -f "$keystore" || ! -f "$props" ]]; then
  pass="$(openssl rand -base64 24 | tr -d '\n')"
  keytool -genkeypair -keystore "$keystore" -alias forumer -keyalg RSA -keysize 2048 -validity 10000 \
    -storepass "$pass" -keypass "$pass" -dname "CN=Forumer, O=Forumer"
  cat > "$props" <<EOF
storeFile=$keystore
storePassword=$pass
keyAlias=forumer
keyPassword=$pass
EOF
fi

"$HOME/gradle/bin/gradle" assembleRelease
version="$(sed -n 's/.*versionName "\(.*\)".*/\1/p' "$root/android/app/build.gradle")"
apk="$root/android/Forumer-$version-android-arm64.apk"
cp "$root/android/app/build/outputs/apk/release/app-release.apk" "$apk"
echo "APK: $apk"
if [[ -f "$storage_lib" ]]; then echo "Storage node: included (full pictures, videos, attaching)"; else echo "Storage node: not included (previews only)"; fi
# The certificate fingerprint people check a copy against (README, release notes).
keytool -printcert -jarfile "$apk" 2>/dev/null | grep -m1 'SHA256:' || true
