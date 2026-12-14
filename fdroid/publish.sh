#!/usr/bin/env bash
# Publish a signed Forumer APK to Forumer's own F-Droid repository.
#
#   bash fdroid/publish.sh android/Forumer-0.17.0-android-arm64.apk [~/bristin-catalog]
#
# The repository is built in a private working folder (default
# ~/forumer-fdroid, or $FORUMER_FDROID_DIR) that holds the repo's signing key,
# then its public part is copied into bristin-catalog/fdroid/, which GitHub
# Pages serves at https://apps.bristinborah.com/fdroid/repo. Commit and push
# bristin-catalog yourself after checking the diff.
#
# Needs fdroidserver (brew install fdroidserver, or pipx install fdroidserver)
# and the Android SDK that android/build-apk.sh installs.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/.." && pwd)"
apk="${1:?usage: fdroid/publish.sh <signed apk> [path to bristin-catalog]}"
catalog="${2:-$HOME/bristin-catalog}"
work="${FORUMER_FDROID_DIR:-$HOME/forumer-fdroid}"
app_id="com.bristinborah.forumer"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/android-sdk}"

command -v fdroid >/dev/null || { echo "fdroid not found: brew install fdroidserver (or pipx install fdroidserver)" >&2; exit 1; }
[[ -f "$apk" ]] || { echo "no APK at $apk" >&2; exit 1; }
[[ -d "$catalog/.git" ]] || { echo "bristin-catalog checkout not found at $catalog" >&2; exit 1; }
apk="$(cd "$(dirname "$apk")" && pwd)/$(basename "$apk")"

mkdir -p "$work"
chmod 700 "$work"
cd "$work"

# First run: fdroid init makes the repo's signing key and config.yml (it
# refuses to run where a config.yml exists), then Forumer's settings are
# added to that file. A config.yml without a keystore is a first run that
# stopped half way: start it again.
if ! grep -q '^keystore:' config.yml 2>/dev/null; then
  rm -f config.yml
  fdroid init --android-home "$ANDROID_HOME"
  { echo; cat "$here/config.example.yml"; } >> config.yml
  chmod 600 config.yml
  echo
  echo "Made the repo's signing key in $work. Back up that folder somewhere safe:"
  echo "without the key, updates to this repo can't be signed and users must re-add it."
  echo
fi

# The app's listing comes from its own fastlane metadata, so the source repo
# and the F-Droid listing never drift apart.
mkdir -p repo metadata config
# A repo of its own declares the categories its apps use.
printf 'Internet:\n  name: Internet\n' > config/categories.yml
# The repo's icon (repo_icon in config.yml): fdroid update reads it from
# here and puts it into repo/icons.
cp "$root/fastlane/metadata/android/en-US/images/icon.png" icon.png
cp "$here/metadata/$app_id.yml" "metadata/$app_id.yml"
rm -rf "metadata/$app_id"
mkdir -p "metadata/$app_id"
cp -R "$root/fastlane/metadata/android/en-US" "metadata/$app_id/en-US"

cp "$apk" repo/
fdroid update --pretty
fdroid lint "$app_id" || true

# Only the public part goes to the website: repo/ and archive/, never
# config.yml or the keystore.
mkdir -p "$catalog/fdroid"
rsync -a --delete repo/ "$catalog/fdroid/repo/"
if [[ -d archive ]]; then rsync -a --delete archive/ "$catalog/fdroid/archive/"; fi
# fdroid update's status reports name this machine's paths and tools: not for the website.
rm -rf "$catalog/fdroid/repo/status" "$catalog/fdroid/archive/status"

# The repo key's fingerprint, from the keystore fdroid init made.
storepass="$(sed -n 's/^keystorepass: *//p' config.yml | head -1)"
keyalias="$(sed -n 's/^repo_keyalias: *//p' config.yml | head -1)"
keystore="$(sed -n 's/^keystore: *//p' config.yml | head -1)"
fingerprint="$(keytool -list -v -keystore "$keystore" -storetype PKCS12 -storepass "$storepass" -alias "$keyalias" 2>/dev/null \
  | sed -n 's/.*SHA256: *//p' | head -1 | tr -d ': ' | tr 'A-F' 'a-f' || true)"
if [[ -z "$fingerprint" ]]; then
  echo "(Couldn't read the fingerprint with keytool: it is the 'Creating signed index with this key (SHA256)' line above, without spaces, in lower case.)"
fi
echo
echo "Repo updated in $catalog/fdroid. Check it, then commit and push bristin-catalog."
echo
echo "Add-repo link (put it in the README):"
echo "  fdroidrepos://apps.bristinborah.com/fdroid/repo?fingerprint=$fingerprint"
echo "Repo URL:         https://apps.bristinborah.com/fdroid/repo"
echo "Repo fingerprint: $fingerprint"
