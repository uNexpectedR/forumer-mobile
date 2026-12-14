# Forumer for Android

[Forumer](https://github.com/bristinWild/forumer), the private, serverless forum for Logos Basecamp, on Android. It's the same forum, with the same posts, accounts and private forums. The phone is one more peer on logos.dev, not a separate service.

The Android app was started by Nenad ([@_uNexpectedR](https://x.com/_uNexpectedR)), who forked Forumer and built the first phone client. This fork brings it up to Forumer 0.3.0 and Logos Testnet v0.4 and prepares it for F-Droid.

## Install

**From Forumer's F-Droid repository.** On the phone, open this link, which adds the repository to the F-Droid app, then install Forumer from it. You get updates through F-Droid as usual.

[fdroidrepos://apps.bristinborah.com/fdroid/repo?fingerprint=185a7ec50be5a77eee74e5af0da43f361069442b0f27f973d30eef5ed5b05237](fdroidrepos://apps.bristinborah.com/fdroid/repo?fingerprint=185a7ec50be5a77eee74e5af0da43f361069442b0f27f973d30eef5ed5b05237)

Or add it by hand in F-Droid: Settings → Repositories → **+**.

- URL: `https://apps.bristinborah.com/fdroid/repo`
- Fingerprint: `185a7ec50be5a77eee74e5af0da43f361069442b0f27f973d30eef5ed5b05237`

**As an APK.** Download `Forumer-<version>-android-arm64.apk` from [Releases](https://github.com/bristinWild/forumer-mobile/releases) and open it on the phone. Check the APK's signing certificate against the SHA-256 fingerprint in the release notes before you install it.

Every build is signed with the same key, so you can install updates over the old version from either source without losing your data. You need Android 9 or newer on a 64-bit ARM phone.

## What it does

| | |
|---|---|
| **Accounts** | Forumer's own accounts. The vault is Argon2id and XChaCha20-Poly1305, and the 24-word recovery phrase is the same as on desktop, so one phrase restores the same account on a phone or in Basecamp. There's no server account and no email. |
| **Personas** | Post as a persona, under an alias, or anonymously with a one-time key. Rotation can be *keep*, *manual* or *auto*. Nobody can link two personas to each other or to the account. |
| **Forums** | The public forum with #domains you can follow. You can create private forums and join them from an invite link: everything in a private forum is sealed with its key, on the network and on the phone. |
| **Media** | Picture previews, which travel over Delivery with each post. Attaching and opening full pictures and videos is in Forumer on a desktop for now; the phone's Logos Storage node is built but not switched on in the app yet (see [docs/Storage.md](docs/Storage.md)). |
| **Other** | Mute personas, copy and open Forumer links (`basecamp://intent/forumer.open?…`), copy post text, and retry posts the network hasn't taken yet. |

## How it works

```
┌─ Android app ──────────────────────────────────────────────────────────┐
│ WebView: phone.html (no secrets)                                       │
│   │  127.0.0.1:17331, random per-launch token                          │
│ Node (nodejs-mobile): android/node/phone-node.ts                       │
│   ├─ src/lib/forumer/network.ts ── js-waku light node ── logos.dev     │
│   │    store · light push · filter, one sync loop per forum            │
│   ├─ src/lib/forumer/media.ts ── who holds what (mask / mhere)         │
│   └─ libforumer_engine.so: native/bridge.cpp + session.cpp + storage   │
│        forumer_core from Forumer v0.3.0: accounts, signing, PoW,       │
│        sealed private forums, media sealing, previews, sync rules      │
│        └─ libstorage.so: Logos Storage v0.6.0 node ── storage peers    │
└────────────────────────────────────────────────────────────────────────┘
```

- **Same engine.** `native/forumer_core` is `lib/forumer_core` from Forumer v0.3.0 without changes, so the wire format, checks and flood limits match the desktop.
- **Keys stay in the engine.** The master secret, persona keys and forum keys stay in native memory. The page only ever gets public results. The one exception is the recovery phrase, shown once when you create an account.
- **Light client.** The phone doesn't relay for others. Store nodes serve its history, sends go through light push, and filter carries live posts. Those nodes can't forge or edit posts, because every post is signed. They can drop posts, though, and they see the phone's IP address and which forum topics it follows. They never see what's inside a private forum.

## Security

- **On the phone.** Accounts live in the app's private storage (`files/forumer/accounts`, folders 0700 and files 0600), encrypted with the password. Saved posts of private forums stay sealed with the forum's key. Android backup and device transfer exclude all app data, so a new phone restores from the recovery phrase.
- **Local server.** It listens on `127.0.0.1` only, and every request needs a random 256-bit token. Before the app hands the token over, it checks that the server can prove it holds the token, so another app can't pose as the server.
- **WebView.** The WebView can't navigate away from the local page. A content security policy blocks outside resources, and post text is always rendered as plain text.
- **Screens and clipboard.** The lock and recovery-phrase screens are kept out of screenshots and the recent-apps preview (`FLAG_SECURE`). Invite links are copied as sensitive, so Android 13+ doesn't preview them.
- **Network input.** Everything from the network is checked before it's shown: signature, proof-of-work, timestamp, size, thread placement, and the flood limits of Forumer 0.3.0.
- **Pictures and videos (when switched on).** Attached pictures are drawn again on the phone, so no location or camera details leave it. Each file is sealed before it goes into Storage (with a key from the file itself, or the private forum's key) and checked against the hash its author signed when it's opened. Opened files are kept in the app's private storage and deleted when you lock. The phone's storage node has one peer id for the whole app: when it says it holds a picture, anyone listening can link that picture's posts to this device, as with a desktop's node.
- **Permissions.** The app asks for network access only. Files reach it only through the system picker.

## Build

```bash
npm ci
bash android/build-apk.sh     # writes android/Forumer-<version>-android-arm64.apk
```

On its first run, the script downloads the Android SDK and NDK, the nodejs-mobile runtime and Gradle, and builds the Logos Storage node (`native/storage/build-libstorage.sh`, 10 to 20 minutes once, needs Nim 2.2.14+, which it builds if missing). `FORUMER_STORAGE=0` builds without it: previews still work, full pictures, videos and attaching don't. If `android/release.keystore` doesn't exist, it creates it. **Keep that keystore and back it up.** Every update has to be signed with it to install over the previous version, and the F-Droid repo serves APKs signed with it.

## Release

1. Bump `versionCode` and `versionName` in `android/app/build.gradle`, the `v…` label in `phone.html`, and `version` in `package.json`.
2. Add `fastlane/metadata/android/en-US/changelogs/<versionCode>.txt` (500 characters at most).
3. `bash android/build-apk.sh`, then attach the APK and its certificate fingerprint to a GitHub release.
4. `bash fdroid/publish.sh android/Forumer-<version>-android-arm64.apk ~/bristin-catalog`, then commit and push `bristin-catalog`.

See [docs/F-Droid.md](docs/F-Droid.md) for the repository setup and what the main F-Droid repository would need.

## Development

```bash
npm test                  # engine, session, codec, peers and host tests
npm run lint
node android/bundle.mjs   # rebuild the phone bundle only
cmake -S native -B native/build -DNODE_INCLUDE=<node>/include/node && cmake --build native/build
```

| Path | What it is |
| --- | --- |
| `native/forumer_core` | Forumer's engine (C++), copied from [bristinWild/forumer](https://github.com/bristinWild/forumer) `lib/forumer_core` at v0.3.0 |
| `native/bridge.cpp` | Stateless JSON calls into the engine: decode, verify, digests, limits |
| `native/session.cpp` | The unlocked account: vault, personas, signing, private forums, previews, sealing and opening media |
| `native/storage.cpp`, `native/storage/` | The phone's Logos Storage node: libstorage glue, its generated C header, build script |
| `src/lib/forumer/media.ts` | Opening, attaching and answering for pictures and videos |
| `src/lib/forumer/account.ts` | Node side of the session |
| `src/lib/forumer/network.ts` | logos.dev light push, store and filter, one sync loop per forum |
| `android/node/phone-node.ts` | The phone's local server |
| `android/app/src/main/assets/nodejs-project/phone.html` | The phone UI |
| `android/app/src/main/java/com/bristinborah/forumer/` | Android shell: starts Node, hosts the WebView, links, clipboard |
| `fastlane/metadata/android` | Store listing, used by F-Droid |
| `fdroid/` | Forumer's F-Droid repository: config, metadata, publish script |
| `src/app`, `src/components` | Laptop relay (Next.js, optional; not part of the APK) |

To update the engine, copy `lib/forumer_core` from a Forumer release tag over `native/forumer_core` and run the tests.

## License

Apache License 2.0, see [LICENSE](LICENSE). Third-party parts (Forumer logo, fonts, runtime, libraries) are listed in [NOTICE](NOTICE).

> This is an independent community project. It has not been built for, on behalf of, or as part of the work of Logos or the Institute of Free Technology, and has not been reviewed, audited, approved or endorsed by them.
