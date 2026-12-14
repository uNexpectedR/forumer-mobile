// Full-size pictures and videos on the phone: its Logos Storage node
// (native/storage.cpp, libstorage from logos-storage-nim v0.6.0) and the
// Forumer protocol around it, as Forumer on a desktop does it
// (forumer_backend.cpp):
//
//   - A post names each picture or video by its Storage CID, with its size and
//     hash. The bytes are sealed (forumer_core media.h): a public post's with a
//     key derived from the picture itself, a private forum's with the forum key.
//   - To open one, the phone asks the forum who holds it (mask) while its
//     storage node also looks the CID up in the DHT. A holder answers with its
//     storage node's id and addresses (mhere); the phone dials it directly,
//     downloads the blob, and the engine opens it and checks the hash.
//   - To post one, the phone seals it, puts it into its own storage node, signs
//     the post with the reference, and sends a small preview of each picture
//     right after the post. When someone asks who holds it, the phone answers.
//
// Phones are usually behind NAT, so another device reaches the phone's node
// only when they share a network, or through what the Storage network itself
// offers. That's the part to test.

import { createHash, randomBytes } from "node:crypto";
import {
  existsSync,
  mkdirSync,
  readdirSync,
  renameSync,
  rmSync,
  statSync,
  unlinkSync,
  writeFileSync,
} from "node:fs";
import { networkInterfaces } from "node:os";
import { join } from "node:path";
import {
  type MediaRefInput,
  type SignedForNetwork,
  loadPrivate,
  mediaAskWire,
  mediaHereWire,
  openMedia,
  savePrivate,
  sealMedia,
} from "./account.ts";
import { bytesToBase64 } from "./bytes.ts";
import { call } from "./engine-node.ts";
import { ForumerError } from "./errors.ts";
import { type HolderHint, heldPost, notePreview, sendOnForum, setMediaHooks } from "./network.ts";

// The storage network Basecamp's storage_module joins by default (v3.1.0,
// network-presets.json "logos.test"). A node without bootstrap nodes can't
// work out whether it is reachable.
const LOGOS_TEST_BOOTSTRAP = [
  "spr:CiUIAhIhA7UtihCBBJeqGrXgdakMwFq6zKED3cWgWjhlBqTfllcQEgIDARqNAQonACUIAhIhA7UtihCBBJeqGrXgdakMwFq6zKED3cWgWjhlBqTfllcQEI6At9gGGgoKCASygIzOBh-GGlAKTgSygIzOBh-GgYDAAUEDtS2KEIEEl6oateB1qQzAWrrMoQPdxaBaOGUGpN-WVxAHlMr9Swbv-6PvVxgz--Ngf3YMTm62hrmgGbKlyJ6kbipGMEQCIFodSyOWsQCqibYHIHQIpeSks6p-UlQy4_eSsT_pbA9YAiAl6OG1MUOG2Dnpbp6H4H6HMjHrbmWv-F7PJWapwN4Jnw",
  "spr:CiUIAhIhAwixRoHN4RLnR62fcWIRcpybD54gjg0vfxA7G-muSvtgEgIDARqNAQonACUIAhIhAwixRoHN4RLnR62fcWIRcpybD54gjg0vfxA7G-muSvtgEIqAt9gGGgoKCASB1N0sBh-GGlAKTgSB1N0sBh-GgYDAAUEDCLFGgc3hEudHrZ9xYhFynJsPniCODS9_EDsb6a5K-2BhxgSmCarbeqjQTOGirHr4t9BpcqBZRsSMI3m65-yTaCpGMEQCIAdRMBZlosdMYKW0sgcdSJtOo_NBF_Nh9N7EwSO7wZJmAiBjJ_j2yYtVc6Mx5aCfJ6q90yupDNi2s1BCrn3f9vgotw",
  "spr:CiUIAhIhA7aM0sHSsXhCvRvl28m1WvcZ2KGQimKrgAh8iEMIPa2REgIDARqNAQonACUIAhIhA7aM0sHSsXhCvRvl28m1WvcZ2KGQimKrgAh8iEMIPa2REPv_ttgGGgoKCAQiRjzJBh-GGlAKTgQiRjzJBh-GgYDAAUEDtozSwdKxeEK9G-XbybVa9xnYoZCKYquACHyIQwg9rZGeRXjq33IIpAIH465YSZxtLVPyw1ef-fVSiyAuK3BERSpGMEQCIGq5zkLTV3ljli2YdnD_eSmdukI66mm3OmobcD8gdNPiAiBBADz01gsae4MhC5H9illRkjpk9SCux5-xLLVzD8M0sg",
  "spr:CiUIAhIhAoapQCLFC5jeoMjpAjh-wqVTnsLppe8O05uw1exCvOztEgIDARqNAQonACUIAhIhAoapQCLFC5jeoMjpAjh-wqVTnsLppe8O05uw1exCvOztEIGAt9gGGgoKCAQie7b-Bh-GGlAKTgQie7b-Bh-GgYDAAUEChqlAIsULmN6gyOkCOH7CpVOewuml7w7Tm7DV7EK87O0O0YXeKwVYG9pC_a8Ub06EPH1U-C9Nxl5uXZH34IDpdSpGMEQCIBJaA3ey_GAv7PY8cJ1Xb0qCTOs4ttCwEOMPE_OMW4WhAiBDDbb9CXZmi999JcFQsA782SCc8MGwwwOYqs_JH_lOTQ",
  "spr:CiUIAhIhA9teslW2Lpx3o4Rncwhw5mXDTGw8Q6eKgbKZB1rM6p4SEgIDARqNAQonACUIAhIhA9teslW2Lpx3o4Rncwhw5mXDTGw8Q6eKgbKZB1rM6p4SEKKAt9gGGgoKCAQvTKi6Bh-GGlAKTgQvTKi6Bh-GgYDAAUED216yVbYunHejhGdzCHDmZcNMbDxDp4qBspkHWszqnhLiB-qr1bIG843CKoGX-O2nENuP8FeRGwUW02OqtHdCSypHMEUCIQDwwUpnXtK-q27BpT-ovsVLzYrne6dWnYeb9qB4h907TwIgISa9i1GiOPX1YUjE8i1benJbppA8revxftCs_oypA3Y",
  "spr:CiUIAhIhAhBfO86F6lK4ptIezkvT9y1R4ZYHiEY-VkEr6kccm1mnEgIDARqNAQonACUIAhIhAhBfO86F6lK4ptIezkvT9y1R4ZYHiEY-VkEr6kccm1mnEJ2At9gGGgoKCAQvTLKkBh-GGlAKTgQvTLKkBh-GgYDAAUECEF87zoXqUrim0h7OS9P3LVHhlgeIRj5WQSvqRxybWadgXyMj_y3X5OPnblU0abCdjchrnTlHpnHY1SrkuvkIDCpGMEQCIDvQ73yUzYFxdNcKB64fusDyHFCEb-WvHQPu-aOG0d25AiB3astyiJ41iiXzCBWU5p3QylVt4KwiWU-FtUjAxFMOLg",
];

const IMAGE_TYPES = new Set(["image/jpeg", "image/png"]);
const VIDEO_TYPES = new Set(["video/mp4", "video/webm"]);
export const MAX_IMAGE_BYTES = 5 * 1024 * 1024;
export const MAX_VIDEO_BYTES = 25 * 1024 * 1024;
const MAX_PREVIEW_BYTES = 96 * 1024;
const BLOB_OVERHEAD = 4 + 16;
const CACHE_LIMIT_BYTES = 300 * 1024 * 1024;
const LOOKUP_TIMEOUT_MS = 180_000;
const STALL_MS = 60_000;
const DOWNLOAD_LIMIT_MS = 6 * 60_000;

let mediaDir = "";
let storageDir = "";

// ── Storage node ────────────────────────────────────────────────────────────

type NodeState = "off" | "starting" | "running" | "failed" | "unavailable";
const storage = {
  state: "off" as NodeState,
  error: "",
  peer: "",
  addrs: [] as string[],
  port: 0,
  localIps: "",
  starting: null as Promise<void> | null,
  timer: null as ReturnType<typeof setInterval> | null,
};

function sleep(ms: number) {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

export function storageAvailable(): boolean {
  try {
    return call("storage.available").available === true;
  } catch {
    return false;
  }
}

type JobOptions = { timeoutMs: number; onBytes?: (bytes: number) => void; stallMs?: number };

/** Run one storage call to its end and answer its value. */
async function job(op: string, args: Record<string, unknown>, options: JobOptions): Promise<string> {
  const id = Number(call(op, args).job);
  const started = Date.now();
  let lastBytes = -1;
  let lastMove = started;
  let wait = 100;
  for (;;) {
    const s = call("storage.job", { job: id, forget: true });
    if (s.state === "done") return String(s.value ?? "");
    if (s.state === "failed") throw new ForumerError(String(s.error || "Storage refused that."), 502);
    const bytes = Number(s.bytes ?? 0);
    const now = Date.now();
    if (bytes !== lastBytes) {
      lastBytes = bytes;
      lastMove = now;
      options.onBytes?.(bytes);
    }
    if (now - started > options.timeoutMs) throw new ForumerError("Storage took too long.", 504);
    if (options.stallMs && now - lastMove > options.stallMs) throw new ForumerError("stalled", 504);
    await sleep(wait);
    wait = Math.min(1_000, wait * 2);
  }
}

function localAddrs(port: number): string[] {
  const out: string[] = [];
  for (const list of Object.values(networkInterfaces())) {
    for (const a of list ?? []) {
      if (a.family === "IPv4" && !a.internal) out.push(`/ip4/${a.address}/tcp/${port}`);
    }
  }
  return out;
}

async function refreshAddrs() {
  if (storage.state !== "running") return;
  const local = localAddrs(storage.port);
  // The phone moved networks (Wi-Fi <-> mobile data): its old connections
  // look open but lead nowhere. Drop them so the next request dials afresh.
  const ips = local.join(",");
  if (storage.localIps && ips !== storage.localIps) {
    await job("storage.disconnectAll", {}, { timeoutMs: 15_000 }).catch(() => "");
  }
  storage.localIps = ips;
  let announced: string[] = [];
  try {
    const info = JSON.parse(await job("storage.debug", {}, { timeoutMs: 15_000 })) as { addrs?: unknown };
    if (Array.isArray(info.addrs)) announced = info.addrs.filter((a): a is string => typeof a === "string");
  } catch {
    // keep the local ones
  }
  const addrs = [...announced];
  for (const a of local) if (!addrs.includes(a)) addrs.push(a);
  storage.addrs = addrs.filter((a) => !a.includes("/ip4/127.") && !a.includes("/ip4/0.0.0.0")).slice(0, 8);
}

async function startNode(wipe: boolean) {
  if (wipe) rmSync(storageDir, { recursive: true, force: true });
  mkdirSync(storageDir, { recursive: true, mode: 0o700 });
  storage.port = 30_000 + Math.floor(Math.random() * 20_000);
  await job(
    "storage.start",
    {
      config: {
        "data-dir": storageDir,
        "listen-port": storage.port,
        // The Android build logs errors only (build-libstorage.sh).
        "log-level": "error",
        "bootstrap-node": LOGOS_TEST_BOOTSTRAP,
      },
    },
    { timeoutMs: 120_000 },
  );
}

/** Start the storage node (once), or wait for it. */
export function ensureStorage(): Promise<void> {
  if (storage.state === "running") return Promise.resolve();
  if (storage.state === "unavailable") return Promise.reject(new ForumerError(unavailableText(), 503));
  if (storage.starting) return storage.starting;
  if (!storageAvailable()) {
    storage.state = "unavailable";
    return Promise.reject(new ForumerError(unavailableText(), 503));
  }
  storage.state = "starting";
  storage.starting = (async () => {
    try {
      try {
        await startNode(false);
      } catch {
        // A repository damaged when the app was killed: start over with an
        // empty one (this phone's own uploads are then gone from it).
        await startNode(true);
      }
      storage.peer = await job("storage.peerId", {}, { timeoutMs: 15_000 });
      storage.state = "running";
      storage.error = "";
      await refreshAddrs();
      if (!storage.timer) {
        storage.timer = setInterval(() => void refreshAddrs().catch(() => undefined), 30_000);
        storage.timer.unref?.();
      }
    } catch (error) {
      storage.state = "failed";
      storage.error = error instanceof Error ? error.message : "The storage node didn't start.";
      throw new ForumerError(storage.error, 503);
    } finally {
      storage.starting = null;
    }
  })();
  return storage.starting;
}

function unavailableText() {
  return "This build of Forumer has no storage node, so full pictures and videos can't be fetched or sent from this phone.";
}

export function storageStatus() {
  return { state: storage.state, error: storage.error, peer: storage.peer, addrs: storage.addrs, available: storageAvailable() };
}

// ── Files ───────────────────────────────────────────────────────────────────

export function initMedia(filesDir: string) {
  mediaDir = join(filesDir, "forumer", "media");
  storageDir = join(filesDir, "forumer", "storage");
  // Attachments and half-finished downloads don't outlive the app.
  for (const sub of ["out", "tmp"]) rmSync(join(mediaDir, sub), { recursive: true, force: true });
  for (const sub of ["out", "tmp", "cache"]) mkdirSync(join(mediaDir, sub), { recursive: true, mode: 0o700 });
  setMediaHooks({ onAsk: answerAsk, onHere: noteHolder });
}

function cacheFile(forum: string, ref: MediaRefInput) {
  const name = createHash("sha256").update(`${forum}|${ref.cid}|${ref.sha256}`).digest("hex").slice(0, 40);
  return join(mediaDir, "cache", name);
}

function trimCache() {
  const dir = join(mediaDir, "cache");
  const files = readdirSync(dir)
    .map((name) => {
      const path = join(dir, name);
      const s = statSync(path);
      return { path, size: s.size, at: s.mtimeMs };
    })
    .sort((a, b) => b.at - a.at);
  let total = 0;
  for (const f of files) {
    total += f.size;
    if (total > CACHE_LIMIT_BYTES) unlinkSync(f.path);
  }
}

// ── Opening a picture or video ──────────────────────────────────────────────

type Fetch = {
  forum: string;
  postId: string;
  index: number;
  ref: MediaRefInput;
  state: "lookup" | "download" | "opening" | "ready" | "failed";
  bytes: number;
  error: string;
  hints: HolderHint[];
  startedMs: number;
};

const fetches = new Map<string, Fetch>(); // forum|post|index
const fetchingCids = new Map<string, Fetch>(); // cid -> the fetch waiting for holders
const hintSeenAt = new Map<string, number>();

function fetchKey(forum: string, postId: string, index: number) {
  return `${forum}|${postId}|${index}`;
}

function refOf(forum: string, postId: string, index: number): MediaRefInput {
  const post = heldPost(forum, postId);
  if (!post) throw new ForumerError("That post isn't on this phone.", 404);
  const ref = post.media[index];
  if (!ref) throw new ForumerError("That post has no such attachment.", 404);
  return { cid: ref.cid, mime: ref.mime, size: Number(ref.size), sha256: ref.sha256 };
}

function fetchState(f: Fetch | undefined) {
  if (!f) return { state: "none" as const };
  return {
    state: f.state,
    error: f.error,
    bytes: f.state === "download" ? f.bytes : f.state === "ready" ? f.ref.size : 0,
    total: f.ref.size + BLOB_OVERHEAD,
    mime: f.ref.mime,
    holders: f.hints.length,
  };
}

/** How opening attachment `index` of a post is going. Ready when it's cached. */
export function mediaState(forum: string, postId: string, index: number) {
  const key = fetchKey(forum, postId, index);
  const f = fetches.get(key);
  if (f) return fetchState(f);
  const ref = refOf(forum, postId, index);
  if (existsSync(cacheFile(forum, ref))) {
    const ready: Fetch = { forum, postId, index, ref, state: "ready", bytes: ref.size, error: "", hints: [], startedMs: Date.now() };
    fetches.set(key, ready);
    return fetchState(ready);
  }
  return fetchState(undefined);
}

/** Start opening attachment `index` of a post (or retry a failed attempt). */
export function startMediaFetch(forum: string, postId: string, index: number) {
  const key = fetchKey(forum, postId, index);
  const existing = fetches.get(key);
  if (existing && existing.state !== "failed") return fetchState(existing);
  const ref = refOf(forum, postId, index);
  const f: Fetch = { forum, postId, index, ref, state: "lookup", bytes: 0, error: "", hints: [], startedMs: Date.now() };
  fetches.set(key, f);
  if (existsSync(cacheFile(forum, ref))) {
    f.state = "ready";
    return fetchState(f);
  }
  void runFetch(f).catch((error: unknown) => {
    f.state = "failed";
    f.error = error instanceof Error ? error.message : "Couldn't fetch it.";
  }).finally(() => {
    if (fetchingCids.get(f.ref.cid) === f) fetchingCids.delete(f.ref.cid);
  });
  return fetchState(f);
}

/** The opened file, once ready. */
export function mediaFile(forum: string, postId: string, index: number): { path: string; mime: string } {
  const ref = refOf(forum, postId, index);
  const path = cacheFile(forum, ref);
  if (!existsSync(path)) throw new ForumerError("That hasn't been fetched yet.", 404);
  return { path, mime: ref.mime };
}

async function runFetch(f: Fetch) {
  await ensureStorage();
  const post = heldPost(f.forum, f.postId);
  if (!post) throw new ForumerError("That post isn't on this phone any more.", 404);
  const blobPath = join(mediaDir, "tmp", `in-${randomBytes(8).toString("hex")}.bin`);
  try {
    const held = (await job("storage.exists", { cid: f.ref.cid }, { timeoutMs: 15_000 }).catch(() => "false")) === "true";
    if (held) {
      await download(f, blobPath, true).catch(async () => {
        await findAndDownload(f, blobPath);
      });
    } else {
      await findAndDownload(f, blobPath);
    }
    f.state = "opening";
    await openMedia(post, f.index, blobPath, cacheFile(f.forum, f.ref));
    f.state = "ready";
    trimCache();
  } finally {
    rmSync(blobPath, { force: true });
  }
}

async function findAndDownload(f: Fetch, blobPath: string) {
  f.state = "lookup";
  fetchingCids.set(f.ref.cid, f);
  // Ask the forum who holds it; holders that answer are dialled (noteHolder).
  const ask = mediaAskWire(f.ref.cid);
  if (ask) void sendOnForum(f.forum, [ask]).catch(() => false);
  for (const hint of f.hints) void dial(f, hint);
  // Meanwhile the DHT lookup, again and again until the deadline: a holder
  // we dialled becomes one of our DHT peers, and the next round finds it.
  const manifest = await lookup(f);
  try {
    const declared = Number((JSON.parse(manifest) as { datasetSize?: unknown }).datasetSize ?? 0);
    if (declared > 0 && declared !== f.ref.size + BLOB_OVERHEAD) {
      throw new ForumerError("The stored file isn't the one the post names.", 422);
    }
  } catch (error) {
    if (error instanceof ForumerError) throw error;
  }
  try {
    await download(f, blobPath, false);
  } catch (error) {
    if (!(error instanceof ForumerError) || error.message !== "stalled") throw error;
    // Stopped moving: cancel and start once more.
    await job("storage.cancel", { cid: f.ref.cid }, { timeoutMs: 15_000 }).catch(() => "");
    await sleep(3_000);
    await download(f, blobPath, false).catch((again: unknown) => {
      if (again instanceof ForumerError && again.message === "stalled") {
        throw new ForumerError("The download stopped moving. Try again later.", 504);
      }
      throw again;
    });
  }
}

async function lookup(f: Fetch): Promise<string> {
  const deadline = Date.now() + LOOKUP_TIMEOUT_MS;
  for (;;) {
    const left = deadline - Date.now();
    if (left <= 0) {
      throw new ForumerError(
        "Nobody holding this answered within 3 minutes - its holders may be offline, or not reachable from this network. Try again later.",
        504,
      );
    }
    try {
      return await job("storage.manifest", { cid: f.ref.cid, advertise: false }, { timeoutMs: left });
    } catch {
      await sleep(2_000);
    }
  }
}

async function dial(f: Fetch, hint: HolderHint) {
  // Not reachable from here: the DHT lookup carries on either way.
  await job("storage.connect", { peer: hint.peer, addrs: hint.addrs }, { timeoutMs: 30_000 }).catch(() => "");
  void f;
}

async function download(f: Fetch, blobPath: string, local: boolean) {
  f.state = "download";
  f.bytes = 0;
  rmSync(blobPath, { force: true });
  await job(
    "storage.download",
    { cid: f.ref.cid, path: blobPath, local, advertise: false },
    { timeoutMs: DOWNLOAD_LIMIT_MS, stallMs: STALL_MS, onBytes: (b) => (f.bytes = b) },
  );
}

function noteHolder(forum: string, hint: HolderHint) {
  hintSeenAt.set(hint.cid, Date.now());
  const f = fetchingCids.get(hint.cid);
  if (!f || f.forum !== forum || f.state !== "lookup") return;
  if (hint.peer === storage.peer || hint.addrs.length === 0) return;
  if (f.hints.some((h) => h.peer === hint.peer) || f.hints.length >= 3) return;
  f.hints.push(hint);
  if (storage.state === "running") void dial(f, hint);
}

// ── Answering who holds what ────────────────────────────────────────────────

type Own = { cid: string; forum: string };
let ownMedia = new Map<string, Own>(); // cid -> where it was posted
const ownPreviewParts = new Map<string, { forum: string; parts: Uint8Array[] }[]>(); // cid -> previews
const answeredAt = new Map<string, number>();
const answerTimes: number[] = [];
const OWN_LIMIT = 2_000;

/** This account's own pictures and videos (account file "media"). */
export function loadOwnMedia() {
  ownMedia = new Map();
  try {
    const list = JSON.parse(loadPrivate("media") || "[]") as unknown;
    if (Array.isArray(list)) {
      for (const item of list.slice(-OWN_LIMIT)) {
        if (item && typeof item.cid === "string" && typeof item.forum === "string") ownMedia.set(item.cid, { cid: item.cid, forum: item.forum });
      }
    }
  } catch {
    // start empty
  }
  // Someone may ask for them: be ready to answer.
  if (ownMedia.size > 0 && storageAvailable()) void ensureStorage().catch(() => undefined);
}

function saveOwnMedia() {
  savePrivate("media", JSON.stringify([...ownMedia.values()].slice(-OWN_LIMIT)));
}

/** The account was locked: nothing of it stays in memory or in the cache. */
export function forgetMediaAccount() {
  ownMedia = new Map();
  ownPreviewParts.clear();
  for (const id of [...attachments.keys()]) dropAttachment(id);
  fetches.clear();
  rmSync(join(mediaDir, "cache"), { recursive: true, force: true });
  mkdirSync(join(mediaDir, "cache"), { recursive: true, mode: 0o700 });
}

function answerAsk(forum: string, cid: string) {
  if (fetchingCids.has(cid)) return; // our own question coming back
  const now = Date.now();
  // A flood of questions can't make the phone send a flood of answers.
  while (answerTimes.length && now - answerTimes[0] > 60_000) answerTimes.shift();
  if (answerTimes.length >= 20) return;
  if (now - (answeredAt.get(`${forum}|${cid}`) ?? 0) < 30_000) return;
  const previews = (ownPreviewParts.get(cid) ?? []).filter((p) => p.forum === forum);
  const own = ownMedia.get(cid);
  if (!own && previews.length === 0) return;
  answeredAt.set(`${forum}|${cid}`, now);
  answerTimes.push(now);
  // Its preview again, if this phone posted it this session.
  for (const p of previews) {
    setTimeout(() => void sendOnForum(forum, p.parts, true).catch(() => false), 200 + Math.random() * 2_000);
  }
  if (!own || own.forum !== forum) return;
  if (storage.state !== "running") {
    if (storage.state === "off") void ensureStorage().catch(() => undefined);
    return;
  }
  // A moment's random delay: if another holder answers first, stay quiet.
  setTimeout(() => {
    if ((hintSeenAt.get(cid) ?? 0) >= now) return;
    if (!storage.peer || storage.addrs.length === 0) return;
    const wire = mediaHereWire(cid, storage.peer, storage.addrs);
    if (!wire) return;
    hintSeenAt.set(cid, Date.now());
    void sendOnForum(forum, [wire]).catch(() => false);
  }, 300 + Math.random() * 2_500);
}

// ── Attaching pictures and videos ───────────────────────────────────────────

type Attachment = {
  id: string;
  forum: string;
  mime: string;
  size: number;
  sha256: string;
  cid: string;
  blobPath: string;
  state: "sealing" | "uploading" | "ready" | "failed";
  bytes: number;
  blobSize: number;
  error: string;
  preview: Uint8Array | null;
  createdMs: number;
};

const attachments = new Map<string, Attachment>();

function attachmentView(a: Attachment) {
  return {
    id: a.id,
    state: a.state,
    mime: a.mime,
    size: a.size,
    bytes: a.bytes,
    total: a.blobSize,
    error: a.error,
  };
}

export function sniffMime(bytes: Uint8Array): string {
  if (bytes.length >= 3 && bytes[0] === 0xff && bytes[1] === 0xd8 && bytes[2] === 0xff) return "image/jpeg";
  if (bytes.length >= 8 && bytes[0] === 0x89 && bytes[1] === 0x50 && bytes[2] === 0x4e && bytes[3] === 0x47) return "image/png";
  if (bytes.length >= 12 && bytes[4] === 0x66 && bytes[5] === 0x74 && bytes[6] === 0x79 && bytes[7] === 0x70) return "video/mp4";
  if (bytes.length >= 4 && bytes[0] === 0x1a && bytes[1] === 0x45 && bytes[2] === 0xdf && bytes[3] === 0xa3) return "video/webm";
  return "";
}

/** A picture (re-encoded by the page) or video to attach to a post in `forum`. */
export function attach(forum: string, bytes: Uint8Array) {
  const mime = sniffMime(bytes);
  if (!IMAGE_TYPES.has(mime) && !VIDEO_TYPES.has(mime)) {
    throw new ForumerError("Forumer sends JPEG and PNG pictures and MP4 and WebM videos.", 415);
  }
  const limit = VIDEO_TYPES.has(mime) ? MAX_VIDEO_BYTES : MAX_IMAGE_BYTES;
  if (bytes.length === 0 || bytes.length > limit) {
    throw new ForumerError(VIDEO_TYPES.has(mime) ? "Videos are at most 25 MB." : "Pictures are at most 5 MB.", 413);
  }
  if (attachments.size >= 8) throw new ForumerError("Remove an attachment first.", 429);
  const id = randomBytes(12).toString("hex");
  const plainPath = join(mediaDir, "out", `${id}.plain`);
  const a: Attachment = {
    id,
    forum,
    mime,
    size: bytes.length,
    sha256: "",
    cid: "",
    // The name goes into the Storage manifest: the same for everyone, as on a desktop.
    blobPath: join(mediaDir, "out", id, "forumer-media.bin"),
    state: "sealing",
    bytes: 0,
    blobSize: bytes.length + BLOB_OVERHEAD,
    error: "",
    preview: null,
    createdMs: Date.now(),
  };
  mkdirSync(join(mediaDir, "out", id), { recursive: true, mode: 0o700 });
  writeFileSync(plainPath, bytes, { mode: 0o600 });
  attachments.set(id, a);
  void (async () => {
    try {
      const sealed = await sealMedia(forum, mime, plainPath, a.blobPath);
      a.sha256 = sealed.sha256;
      a.size = sealed.size;
      a.blobSize = sealed.blobSize;
      a.state = "uploading";
      await ensureStorage();
      a.cid = await job(
        "storage.upload",
        { path: a.blobPath, advertise: true },
        { timeoutMs: 10 * 60_000, onBytes: (b) => (a.bytes = b) },
      );
      if (!attachments.has(id)) return;
      a.state = "ready";
      a.bytes = a.blobSize;
    } catch (error) {
      a.state = "failed";
      a.error = error instanceof Error ? error.message : "Couldn't prepare that file.";
      rmSync(plainPath, { force: true });
    }
  })();
  return attachmentView(a);
}

/** The small JPEG the page made of a picture, sent over Delivery with the post. */
export function attachPreview(id: string, jpeg: Uint8Array) {
  const a = attachments.get(id);
  if (!a) throw new ForumerError("That attachment is gone.", 404);
  if (!IMAGE_TYPES.has(a.mime)) return attachmentView(a);
  if (jpeg.length === 0 || jpeg.length > MAX_PREVIEW_BYTES || sniffMime(jpeg) !== "image/jpeg") {
    throw new ForumerError("A preview is a JPEG of at most 96 KB.");
  }
  a.preview = jpeg;
  return attachmentView(a);
}

export function attachmentState(id: string) {
  const a = attachments.get(id);
  if (!a) throw new ForumerError("That attachment is gone.", 404);
  return attachmentView(a);
}

function dropAttachment(id: string) {
  const a = attachments.get(id);
  if (!a) return;
  attachments.delete(id);
  rmSync(join(mediaDir, "out", id), { recursive: true, force: true });
  rmSync(join(mediaDir, "out", `${id}.plain`), { force: true });
}

/** Removed from the composer before posting: out of the storage node too. */
export function removeAttachment(id: string) {
  const a = attachments.get(id);
  if (!a) return;
  dropAttachment(id);
  if (a.cid && !ownMedia.has(a.cid) && storage.state === "running") {
    void job("storage.delete", { cid: a.cid }, { timeoutMs: 30_000 }).catch(() => "");
  }
}

/** The references and previews to sign into a post, from its attachments. */
export function mediaForPost(forum: string, ids: string[]): { media: MediaRefInput[]; previews: { index: number; jpegBase64: string }[] } {
  if (ids.length === 0) return { media: [], previews: [] };
  const list = ids.map((id) => {
    const a = attachments.get(id);
    if (!a) throw new ForumerError("An attachment is gone: attach it again.", 409);
    if (a.forum !== forum) throw new ForumerError("An attachment was prepared for another forum: attach it again.", 409);
    if (a.state === "failed") throw new ForumerError(`An attachment failed: ${a.error}`, 409);
    if (a.state !== "ready") throw new ForumerError("Wait until the attachments are ready.", 409);
    return a;
  });
  const videos = list.filter((a) => VIDEO_TYPES.has(a.mime)).length;
  if (list.length > 4 || (videos > 0 && list.length > 1)) {
    throw new ForumerError("A post carries up to four pictures, or one video.");
  }
  return {
    media: list.map((a) => ({ cid: a.cid, mime: a.mime, size: a.size, sha256: a.sha256 })),
    previews: list.flatMap((a, index) => (a.preview ? [{ index, jpegBase64: bytesToBase64(a.preview) }] : [])),
  };
}

/** The post went out: its attachments are this account's now; send the previews. */
export function postedWithMedia(forum: string, ids: string[], signed: SignedForNetwork) {
  if (ids.length === 0) return;
  ids.forEach((id, index) => {
    const a = attachments.get(id);
    if (!a) return;
    ownMedia.set(a.cid, { cid: a.cid, forum });
    if (a.preview) notePreview(forum, signed.id, index, a.preview);
    // The picture itself is here already: it opens without a fetch.
    try {
      renameSync(join(mediaDir, "out", `${id}.plain`), cacheFile(forum, { cid: a.cid, mime: a.mime, size: a.size, sha256: a.sha256 }));
    } catch {
      // the storage node has it either way
    }
    dropAttachment(id);
  });
  saveOwnMedia();
  for (const w of signed.previewWires) {
    const ref = signed.post.media[w.index];
    if (!ref) continue;
    const list = ownPreviewParts.get(ref.cid) ?? [];
    list.push({ forum, parts: w.parts });
    ownPreviewParts.set(ref.cid, list.slice(-2));
  }
  // Right after the post, as Forumer on a desktop does.
  setTimeout(() => {
    for (const w of signed.previewWires) void sendOnForum(forum, w.parts, true).catch(() => false);
  }, 600);
}
