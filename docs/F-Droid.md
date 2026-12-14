# Forumer on F-Droid

Forumer for Android ships through **its own F-Droid repository**. The main f-droid.org repository is a later step, and this note covers both.

## 1. Forumer's own repository

This is a "binary repo": F-Droid lists the APK that `android/build-apk.sh` builds and signs with Forumer's release key. Users add the repository once in the F-Droid app and get updates from it like any other app.

| | |
|---|---|
| Served at | `https://apps.bristinborah.com/fdroid/repo` (GitHub Pages of `bristin-catalog`, next to the Basecamp catalog) |
| Built in | `~/forumer-fdroid` on your machine: it holds the repo's signing key and `config.yml`, and is **never** published |
| Listing | `fastlane/metadata/android/en-US` in this repo (title, descriptions, icon, changelogs) |
| App signature | The APK keeps Forumer's own release signature, so copies from GitHub Releases, F-Droid or a direct share all update each other |

### First release

1. Install the tools: `brew install fdroidserver` (or `pipx install fdroidserver`). `android/build-apk.sh` has already installed the Android SDK in `~/android-sdk`.
2. Build the APK: `bash android/build-apk.sh`. Note the SHA-256 certificate fingerprint it prints.
3. Publish: `bash fdroid/publish.sh android/Forumer-0.17.0-android-arm64.apk ~/bristin-catalog`
   - On the first run, `fdroid init` makes the **repo's** signing key in `~/forumer-fdroid`. This key signs the index, and it is separate from the APK's release key. Back up the whole folder: if the key is lost, every user has to remove the repo and add it again.
   - The script copies `repo/` (and `archive/` later on) into `bristin-catalog/fdroid/` and prints the repo fingerprint and the add-repo link.
4. Check the diff in `bristin-catalog`, then commit and push. GitHub Pages serves it within a minute or two.
5. Put the repo fingerprint and the link `fdroidrepos://apps.bristinborah.com/fdroid/repo?fingerprint=<fingerprint>` in the README. Put the APK certificate fingerprint in the GitHub release notes.
6. Test it on a phone: open the link with F-Droid installed, install Forumer, then publish the next version and confirm it updates.

### Every release after that

Bump the version, add `changelogs/<versionCode>.txt`, build, and run `fdroid/publish.sh` again. The last three versions stay installable and older ones move to the archive (`archive_older` in `config.yml`).

### Keys at a glance

| Key | Where | Signs | If lost |
|---|---|---|---|
| APK release key | `android/release.keystore` | The APK | No update can install over the app; users must uninstall (and restore from their phrase) |
| Repo key | `~/forumer-fdroid/keystore.p12` | The repo index | Users must remove and re-add the repo |

Keep both out of git (`.gitignore` covers `*.keystore`, `*.jks` and `keystore.properties`) and backed up offline.

## 2. The main f-droid.org repository (later)

f-droid.org builds every app from source on its own servers and signs it with its own key, unless the build is reproducible. Before a merge request to `fdroiddata` can pass, this repo needs these changes:

| Item | Today | Needed |
|---|---|---|
| Node runtime | `build-apk.sh` downloads the prebuilt `libnode.so` from nodejs-mobile v18.20.4 | Build nodejs-mobile from source in the recipe (an NDK build of Node, long but done by other apps), or ask F-Droid whether that release's binary is acceptable |
| libsodium | `native/third_party/sodium-android/lib/libsodium.a` committed | Build from the libsodium source tag (a `srclib`), and delete the `.a` with `scandelete` |
| SQLite | `libsqlite3.a` committed next to `sqlite3.c` | Compile `sqlite3.c` in CMake and delete the `.a` |
| Laptop relay | `public/forumer-engine.js` (wasm) committed | Not in the APK; delete it in the recipe or move the relay to its own repo |
| npm packages | `npm ci` from `package-lock.json` | Allowed if they're all FLOSS. Check that no package ships prebuilt native code into the bundle |
| Signature | Forumer's key | F-Droid's key, unless the build reproduces byte for byte, so users would switch with one reinstall. A reproducible build keeps Forumer's signature: worth doing first |
| ABIs | arm64-v8a | Fine. armeabi-v7a and x86_64 are optional extras |
| Anti-features | none expected | No tracking, no non-free network: logos.dev is an open protocol anyone can run |
| Name | "Forumer", independent of Logos | Keep the disclaimer in the description |

Prebuilt binaries are the main blocker: F-Droid's inclusion policy wants binaries built from source, apart from a short list of trusted exceptions.
