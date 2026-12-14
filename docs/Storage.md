# Pictures and videos: the phone's Logos Storage node

Forumer posts carry pictures and videos by reference: a Logos Storage CID, the
type, the size and a SHA-256 of the file. The bytes travel between storage
nodes, sealed (`forumer_core/media.h`). A small JPEG preview of each picture
travels over Delivery right after the post.

On a desktop the storage node is Basecamp's `storage_module`. On the phone it
is `libstorage.so` itself: logos-storage-nim **v0.6.0** (the version
`storage_module` v3.1.0 runs), built for Android arm64 from Václav Pavlín's
fork, branch `android/v0.6.0`
([vpavlin/nim-codex](https://github.com/vpavlin/nim-codex/tree/android/v0.6.0)).
Pavlín runs the same library on phones in Backpack
([vpavlin/backpack](https://github.com/vpavlin/backpack), `mobile/native/logosstorage`).

## Build

```bash
native/storage/build-libstorage.sh     # build-apk.sh runs it when the library is missing
```

- Clones the fork at a pinned commit into `~/.cache/forumer-storage`, fetches
  its dependencies with Nimble, applies `native/storage/patches/`, and builds
  with the NDK's clang for API 28 (Android 9, the app's minimum), aligned for 16 KB pages.
- Needs Nim 2.2.14 or a later 2.2.x; builds it from source when it's missing.
- Writes `native/storage/lib/arm64-v8a/libstorage.so` (not committed) and
  `native/storage/PROVENANCE`.
- `native/storage/include/` holds the C header the build generates (nim-ffi)
  and TinyCBOR, which the engine compiles against. If the script warns that the
  header differs, copy `library/generated/*.h` from the cache over it.

Without the library the app builds and runs: previews show, and full pictures,
videos and attaching say that this build has no storage node.

## How it works on the phone

| Step | What happens |
| --- | --- |
| Attach | The page draws each picture again (no location or camera details), at most 2048 px, JPEG unless see-through, and makes a preview of at most 96 KB. Videos (MP4, WebM, 25 MB) go as they are. The engine seals the file (`session.mediaSeal`), the storage node stores it and announces it (`storage.upload`). |
| Post | The post is signed with the references; each preview is sealed and signed by the post's key (an anonymous post's one-time key too) and sent right after the post. The account remembers its own CIDs (encrypted file `media`). |
| Open | The storage node already has it? Read locally. Otherwise the phone asks the forum who holds it (`mask`) while the node looks the CID up in the DHT. A holder answers with its storage peer id and addresses (`mhere`); the phone dials it and looks again. The blob is downloaded, opened and checked against the signed hash (`session.mediaOpen`), and cached until the account is locked. |
| Answer | Someone asks about a CID this account posted: the phone resends its preview and, after a random delay unless another holder answered first, says it holds it, with its storage peer id and addresses. |

The engine drives libstorage from one thread with a 16 MB stack; every call is
a job that Node polls (`storage.*` in `native/storage.cpp`).

## What to test

Phones are usually behind NAT. Another device reaches the phone's node directly
only on the same network, or through what the Storage network offers (its DHT,
relays). That's what decides whether media from a phone works away from home.

1. **Same Wi-Fi.** Phone and desktop on one network.
   - Desktop posts a picture → open it full size on the phone.
   - Phone posts a picture and a video → open both on the desktop.
   - The same in a private forum.
2. **Phone on mobile data**, desktop on home Wi-Fi.
   - Desktop → phone: the phone dials out, so this has a chance.
   - Phone → desktop: the desktop has to reach the phone. Expect this to fail
     unless the Storage network relays; the desktop then says nobody holding it
     answered.
3. Keep the app open while the other side opens what you posted: the node runs
   only while Forumer is open.

Useful when something fails: Profile → Account → *Pictures and videos* shows
the node's state, peer id and how many addresses it announces.
