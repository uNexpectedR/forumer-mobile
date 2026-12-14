// The phone's link to logos.dev: one js-waku light node, and one sync loop per
// forum - the public forum and each private forum the account has joined.
//
// It follows what Forumer 0.3.0 does on a desktop (src/forumer_backend.cpp):
// store history on joining, 48-hour digests, week-by-week history requests,
// the same checks and flood limits before a post is kept, refused sends kept
// pending and retried. The difference is the transport: a light client (store,
// light push, filter) instead of a relay node, so the phone never relays for
// others.
//
// A private forum's topic carries only sealed messages (forums.h): every one
// is opened with the forum's key in the engine before it is read, and every
// digest, range request and image question we send is sealed the same way.

import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { noise, pureJsCrypto } from "@chainsafe/libp2p-noise";
import { tcp } from "@libp2p/tcp";
import { Protocols, createDecoder, createEncoder, createLightNode, waitForRemotePeer, type LightNode } from "@waku/sdk";
import { createRoutingInfo } from "@waku/utils";
import { mediaAskWire, openForForum, openPreview, sealForForum } from "@/lib/forumer/account";
import {
  CLUSTER_ID,
  CONTENT_TOPIC,
  FORUM,
  ForumerError,
  type FeedMedia,
  type FeedResponse,
  type ForumerPost,
  type StoreArchive,
  acceptTimestamp,
  authorDisplay,
  base64ToBytes,
  bytesToBase64,
  decodePayload,
  encodeDigest,
  encodeRange,
  fingerprint,
  historyWindowStart,
  listsUnknown,
  makeDigest,
  missingFrom,
  parseWire,
  placementProblem,
  protocolConstants,
  verifyPost,
  withinLimit,
} from "@/lib/forumer/codec";

// The logos.dev store nodes of Logos Testnet v0.4, as Forumer 0.3.0 lists them
// (src/forumer_backend.cpp). The fleet was redeployed for v0.4, so the peer ids
// before it no longer answer.
const STORE_PEERS = [
  "/dns4/delivery-01.do-ams3.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAmQabBHENv6kgCHAT8Cic517WQqE6RRtrmKVRCDVfazVNj",
  "/dns4/delivery-02.do-ams3.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAmHCgyhHbfhoSdWcsU1ka7Dpx9ZEXfi2qDqSGL2RwnNv4t",
  "/dns4/delivery-01.gc-us-central1-a.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAkwEoBh8ALMQDQbK2augCbpc4Ex8mt4e2JWpP9xnSPetoi",
  "/dns4/delivery-02.gc-us-central1-a.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAm9FDUrL2iGDsEFYntjLAFrZEoENgEYjHvPvM14acFCZ3Z",
  "/dns4/delivery-01.ac-cn-hongkong-c.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAmGrh92YTu2UpCHeY8tWAfUhwCkzt48zcX2jjrimQrbEbq",
  "/dns4/delivery-02.ac-cn-hongkong-c.logos.dev.status.im/tcp/30303/p2p/16Uiu2HAm4e3iRT5XumvXDGy2Xa2XybTJsLtqkTiEQacjs2zq661K",
];

function storePeers(): string[] {
  try {
    const file = join(dirname(process.argv[1] ?? "."), "peers.json");
    const parsed = JSON.parse(readFileSync(file, "utf8")) as unknown;
    if (Array.isArray(parsed) && parsed.length > 0 && parsed.every((item) => typeof item === "string")) return parsed;
  } catch {
    // No override: the logos.dev nodes above.
  }
  return STORE_PEERS;
}

const protocol = protocolConstants();
const NETWORK = { clusterId: CLUSTER_ID, numShardsInCluster: 8 };
const STORE_LOOKBACK_MS = 24 * 60 * 60 * 1000 - 60_000;
const LIVE_WINDOW_MS = protocol.liveWindowMs;
const MAX_FUTURE_MS = protocol.maxFutureMs;
const MAX_PAST_MS = 15 * 60 * 1000;
const DIAL_TIMEOUT_MS = 12_000;
const SNAPSHOT_LIMIT = 1_500;
// Delivery 0.4 nodes can drop and re-take a connection while messages still
// flow. A peer that answered in the last five minutes counts as connected, as
// in Forumer 0.3.0.
const FLOWING_WINDOW_MS = 5 * 60 * 1000;

// ── Per-forum state ─────────────────────────────────────────────────────────

type Forum = {
  id: string; // "public" or a private forum's 16-hex id
  topic: string;
  sealed: boolean;
  held: Map<string, ForumerPost>;
  wires: Map<string, Uint8Array>; // as sent on the network: sealed in a private forum
  seenOnWire: Map<string, number>;
  lastDigestMs: number;
  lastRangeAnswerMs: number;
  lastRangeSendMs: number;
  historyFloor: number;
  historyTarget: number;
  historyFrom: number;
  historyTo: number;
  syncingUntil: number;
  archiveAttempts: number;
  querying: boolean;
  storeImport: boolean;
  archive: StoreArchive;
  storeLoaded: Promise<void> | null;
  resolveStoreLoaded: (() => void) | null;
  started: Promise<void> | null;
  timers: ReturnType<typeof setInterval>[];
  unsubscribe: (() => Promise<void>) | null;
  // Live posts: when the filter subscription was (re)made, and when anything
  // last came through it.
  liveSinceMs: number;
  lastLiveMs: number;
};

const forums = new Map<string, Forum>();
// Sealed posts saved for private forums this account hasn't opened yet
// (another account's, or before unlock): kept as they were, sealed.
const savedSealed = new Map<string, string[]>();

function newForum(id: string, topic: string): Forum {
  return {
    id,
    topic,
    sealed: id !== FORUM,
    held: new Map(),
    wires: new Map(),
    seenOnWire: new Map(),
    lastDigestMs: 0,
    lastRangeAnswerMs: 0,
    lastRangeSendMs: 0,
    historyFloor: 0,
    historyTarget: 0,
    historyFrom: 0,
    historyTo: 0,
    syncingUntil: 0,
    archiveAttempts: 0,
    querying: false,
    storeImport: false,
    archive: { state: "asking", messages: 0, posts: 0, peer: "" },
    storeLoaded: null,
    resolveStoreLoaded: null,
    started: null,
    timers: [],
    unsubscribe: null,
    liveSinceMs: 0,
    lastLiveMs: 0,
  };
}

forums.set(FORUM, newForum(FORUM, CONTENT_TOPIC));

function publicForum(): Forum {
  return forums.get(FORUM)!;
}

function forumOf(id: string): Forum {
  const forum = forums.get(id);
  if (!forum) throw new ForumerError("You are not in that forum.", 404);
  return forum;
}

let heldChanges = 0;

// ── Shared: authors, flood limits, contact ──────────────────────────────────

// Keys with at least one post held, hex: for the new-key budget, for mining a
// key's first post harder, and for never reusing a persona that was used.
const knownAuthors = new Set<string>();
// When each key's posts reached us (live only), for the arrival limit (flood.h 2a).
const arrivals = new Map<string, { kind: ForumerPost["kind"]; at: number }[]>();
// What this phone sent per persona in the last hour (flood.h layer 4).
const personaHits = new Map<string, { kind: ForumerPost["kind"]; at: number }[]>();
// This account's persona keys (public), and the posts it wrote on this phone
// (anonymous posts use one-time keys), to mark its own posts.
let ownKeySet = new Set<string>();
let ownPostIds = new Set<string>();
let lastContactMs = 0;

class Bucket {
  private tokens: number;
  private at = Date.now();
  constructor(
    private readonly perMinute: number,
    private readonly burst: number,
  ) {
    this.tokens = burst;
  }
  take(now = Date.now()): boolean {
    this.tokens = Math.min(this.burst, this.tokens + ((now - this.at) / 60_000) * this.perMinute);
    this.at = now;
    if (this.tokens < 1) return false;
    this.tokens -= 1;
    return true;
  }
}
const newKeyBudget = new Bucket(protocol.newKeyPerMinute, protocol.newKeyBurst);
const priorityKeyBudget = new Bucket(protocol.priorityPerMinute, protocol.priorityBurst);

function keyHex(key: Uint8Array): string {
  let out = "";
  for (const b of key) out += b.toString(16).padStart(2, "0");
  return out;
}

/** Whether any post held on this phone is signed by this key. */
export function hasAuthor(publicKey: Uint8Array): boolean {
  return knownAuthors.has(keyHex(publicKey));
}

/** Every author key held, hex: the engine never signs with one of its personas found here. */
export function knownKeys(): string[] {
  return [...knownAuthors];
}

/** This account's persona keys, to mark its own posts. */
export function setOwnKeys(keys: string[]) {
  ownKeySet = new Set(keys);
}

/** Posts this account wrote, kept in its encrypted files. */
export function setOwnPosts(ids: Iterable<string>) {
  ownPostIds = new Set(ids);
}

/**
 * Replies to this account in every forum it's in: answers to its posts, and
 * replies in threads it started. Its own replies don't count.
 */
export function repliesToMe(): { forum: string; id: string; root: string }[] {
  const out: { forum: string; id: string; root: string }[] = [];
  if (ownKeySet.size === 0 && ownPostIds.size === 0) return out;
  for (const forum of forums.values()) {
    const mine = new Set<string>();
    for (const post of forum.held.values()) {
      if (ownKeySet.has(keyHex(post.publicKey)) || ownPostIds.has(post.id)) mine.add(post.id);
    }
    if (mine.size === 0) continue;
    for (const post of forum.held.values()) {
      if (post.kind !== "reply" || mine.has(post.id)) continue;
      if (mine.has(post.parent) || mine.has(post.root)) out.push({ forum: forum.id, id: post.id, root: post.root });
    }
  }
  return out;
}

/** Held author keys that are this account's personas. */
export function ownKeysSeen(): string[] {
  return [...knownAuthors].filter((key) => ownKeySet.has(key));
}

function noteContact() {
  lastContactMs = Date.now();
}

function personaAllowed(author: string, kind: ForumerPost["kind"]): boolean {
  const now = Date.now();
  const recent = (personaHits.get(author) ?? []).filter((hit) => now - hit.at < protocol.floodWindowMs);
  personaHits.set(author, recent);
  return withinLimit(kind, recent.filter((hit) => hit.kind === kind).length);
}

function notePersona(author: string, kind: ForumerPost["kind"]) {
  const recent = personaHits.get(author) ?? [];
  recent.push({ kind, at: Date.now() });
  personaHits.set(author, recent);
}

function arrivedRecently(post: ForumerPost, now: number): number {
  const key = keyHex(post.publicKey);
  const recent = (arrivals.get(key) ?? []).filter((hit) => now - hit.at < protocol.floodWindowMs);
  arrivals.set(key, recent);
  return recent.filter((hit) => hit.kind === post.kind).length;
}

function noteArrival(post: ForumerPost, now: number) {
  const key = keyHex(post.publicKey);
  const recent = arrivals.get(key) ?? [];
  recent.push({ kind: post.kind, at: now });
  arrivals.set(key, recent);
}

// ── The light node ──────────────────────────────────────────────────────────

let booting: Promise<LightNode> | null = null;

async function boot(): Promise<LightNode> {
  const node = await createLightNode({
    defaultBootstrap: false,
    bootstrapPeers: storePeers(),
    store: { peers: storePeers() },
    // Send to two service nodes at once: a send counts once either takes it.
    // js-waku's own background retry is off: it kept re-sending after we had
    // been told the send failed, so a post arrived minutes later while the
    // phone still showed it as sending. The outbox below retries instead.
    lightPush: { numPeersToUse: 2, autoRetry: false },
    networkConfig: NETWORK,
    discovery: { dns: false, peerExchange: false, peerCache: false },
    // A phone's connections die quietly (Wi-Fi and mobile NAT drop idle TCP,
    // Delivery 0.4 nodes cycle connections), and js-waku keeps using a dead one
    // until it is closed. Ping often enough to keep NAT mappings open, keep all
    // six store nodes instead of js-waku's default three, and redial soon.
    connectionManager: { pingKeepAlive: 25, maxBootstrapPeers: STORE_PEERS.length, failedDialCooldown: 15, dialCooldown: 5 },
    // js-waku's default node only speaks WebSocket. logos.dev store nodes are TCP.
    // pureJsCrypto avoids OpenSSL X25519, which nodejs-mobile reports as "no crypto".
    libp2p: { transports: [tcp()], connectionEncrypters: [noise({ crypto: pureJsCrypto })] },
  });
  if (!node.isStarted()) await node.start();
  // A dead peer can leave dial() pending for minutes. Do not make the phone wait for every one.
  for (const addr of storePeers()) {
    void node.dial(addr).catch((error: unknown) => {
      console.warn("forumer peer did not connect", addr, error);
    });
  }
  await waitForRemotePeer(node, [Protocols.Store], DIAL_TIMEOUT_MS);
  startHealthChecks(node);
  return node;
}

// ── Keeping the connections alive ───────────────────────────────────────────
//
// js-waku's own ping doesn't close a connection whose ping fails, so a dead
// connection could stay "connected" while every send and store query on it
// failed - until the app was restarted. Every 30 s (and right after a failed
// send) each connected peer is pinged; one that doesn't answer is hung up, and
// store nodes we're not connected to are dialed again.

const HEALTH_EVERY_MS = 30_000;
const PING_TIMEOUT_MS = 8_000;
let checking = false;
let lastCheckMs = 0;

type Pingable = { services?: { ping?: { ping(peer: unknown, options?: { signal?: AbortSignal }): Promise<number> } } };

async function checkConnections(waku: LightNode) {
  if (checking) return;
  checking = true;
  lastCheckMs = Date.now();
  try {
    const ping = (waku.libp2p as unknown as Pingable).services?.ping;
    const peers = await waku.getConnectedPeers();
    if (ping) {
      await Promise.all(
        peers.map(async (peer) => {
          try {
            await ping.ping(peer.id, { signal: AbortSignal.timeout(PING_TIMEOUT_MS) });
          } catch {
            console.warn("forumer peer stopped answering, reconnecting", peer.id.toString().slice(-8));
            await waku.hangUp(peer.id).catch(() => false);
          }
        }),
      );
    }
    const connected = new Set((await waku.getConnectedPeers()).map((peer) => peer.id.toString()));
    for (const addr of storePeers()) {
      const id = addr.split("/p2p/")[1];
      if (id && !connected.has(id)) void waku.dial(addr).catch(() => undefined);
    }
  } catch (error) {
    console.warn("forumer connection check", error instanceof Error ? error.message : "");
  } finally {
    checking = false;
  }
}

function startHealthChecks(waku: LightNode) {
  const timer = setInterval(() => void checkConnections(waku), HEALTH_EVERY_MS);
  timer.unref?.();
}

/** Something just failed on the network: check the connections now (at most every 10 s). */
function suspectConnections() {
  if (Date.now() - lastCheckMs < 10_000 || !booting) return;
  void booting.then((waku) => checkConnections(waku)).catch(() => undefined);
}

function node(): Promise<LightNode> {
  if (!booting) {
    booting = boot().catch((error: unknown) => {
      booting = null;
      throw error;
    });
  }
  return booting;
}

function routing(forum: Forum) {
  return createRoutingInfo(NETWORK, { contentTopic: forum.topic });
}

export type RelayStatus = {
  state: "ready" | "limited" | "down";
  detail: string;
  peers: number;
  store: boolean;
  lightPush: boolean;
};

export async function getRelayStatus(): Promise<RelayStatus> {
  try {
    const waku = await node();
    const peers = await waku.getConnectedPeers();
    const [store, lightPush] = await Promise.all([peerReady(waku, Protocols.Store), peerReady(waku, Protocols.LightPush)]);
    const flowing = lastContactMs > 0 && Date.now() - lastContactMs < FLOWING_WINDOW_MS;
    const state = (store && lightPush) || flowing ? "ready" : store || lightPush ? "limited" : "down";
    const detail =
      store && lightPush
        ? statusDetail(store, lightPush)
        : flowing
          ? "A logos.dev peer answered in the last five minutes."
          : statusDetail(store, lightPush);
    return { state, peers: peers.length, store, lightPush, detail };
  } catch (error) {
    const raw = error instanceof Error ? error.message : "";
    const detail = /failed to fetch|fetch failed|getaddrinfo|ENOTFOUND|EAI_AGAIN/i.test(raw)
      ? "Could not look up logos.dev."
      : raw || "Could not reach logos.dev.";
    return { state: "down", detail, peers: 0, store: false, lightPush: false };
  }
}

function peerReady(waku: LightNode, wanted: Protocols): Promise<boolean> {
  return waitForRemotePeer(waku, [wanted], 4_000).then(
    () => true,
    () => false,
  );
}

function statusDetail(store: boolean, lightPush: boolean): string {
  if (store && lightPush) return "This phone can read the forum and send.";
  if (store) return "This phone can read the forum. Sending is not ready yet.";
  if (lightPush) return "This phone can send. Reading the forum is not ready yet.";
  return "No logos.dev peer is connected from this phone.";
}

// ── Holding posts ───────────────────────────────────────────────────────────

function remember(forum: Forum, post: ForumerPost, wire?: Uint8Array) {
  if (!forum.held.has(post.id)) heldChanges += 1;
  forum.held.set(post.id, post);
  knownAuthors.add(keyHex(post.publicKey));
  if (wire) forum.wires.set(post.id, wire);
  forum.seenOnWire.set(post.id, Date.now());
  previewsForPost(forum, post.id);
}

function sameKey(a: Uint8Array, b: Uint8Array): boolean {
  if (a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;
  return true;
}

function authorCountSince(forum: Forum, post: ForumerPost, spanMs: number): number {
  const from = post.timestampMs - spanMs;
  let count = 0;
  for (const other of forum.held.values()) {
    if (other.kind !== post.kind || other.id === post.id || !sameKey(other.publicKey, post.publicKey)) continue;
    if (other.timestampMs >= from && other.timestampMs < post.timestampMs) count += 1;
  }
  return count;
}

function fromHistory(forum: Forum, post: ForumerPost): boolean {
  return forum.storeImport || (forum.historyTo > 0 && post.timestampMs >= forum.historyFrom && post.timestampMs < forum.historyTo);
}

// The checks Forumer 0.3.0 makes before storing a post (ForumerBackend::checkPost).
function incomingOk(forum: Forum, post: ForumerPost, bulk: boolean, now: number): boolean {
  // A post names its forum inside what it signs; it must also have come on
  // that forum's topic, so nobody can move a post between forums.
  if (post.forum !== forum.id) return false;
  try {
    verifyPost(post);
  } catch {
    return false;
  }
  if (!acceptTimestamp(post.timestampMs, now)) return false;
  if (post.kind === "reply" && placementProblem(post, forum.held.get(post.parent))) return false;
  if (!withinLimit(post.kind, authorCountSince(forum, post, protocol.floodWindowMs))) return false;
  if (!bulk) {
    const max = post.kind === "post" ? protocol.maxTopicsPerArrival : protocol.maxRepliesPerArrival;
    if (arrivedRecently(post, now) >= max) return false;
  } else {
    const max = post.kind === "post" ? protocol.maxTopicsPerDay : protocol.maxRepliesPerDay;
    if (authorCountSince(forum, post, protocol.dayMs) >= max) return false;
  }
  return true;
}

function postsIn(forum: Forum, sinceMs: number, untilMs = 0): ForumerPost[] {
  return [...forum.held.values()]
    .filter((post) => post.timestampMs >= sinceMs && (untilMs === 0 || post.timestampMs < untilMs))
    .sort((a, b) => b.timestampMs - a.timestampMs);
}

function oldestTimestamp(forum: Forum): number {
  let oldest = 0;
  for (const post of forum.held.values()) {
    if (oldest === 0 || post.timestampMs < oldest) oldest = post.timestampMs;
  }
  return oldest;
}

type DigestMessage = { since: number; until: number; have: string[]; oldest: number };

function summarize(posts: ForumerPost[]) {
  return posts.map((post) => ({ id: post.id, timestampMs: post.timestampMs }));
}

// ── Sending ─────────────────────────────────────────────────────────────────

/** Bytes for the forum's topic: sealed in a private forum. */
function forWire(forum: Forum, payload: Uint8Array): Uint8Array {
  return forum.sealed ? sealForForum(forum.id, payload) : payload;
}

// js-waku waits on a light-push stream without a deadline, so a send over a
// dead connection could hang for minutes.
const SEND_TIMEOUT_MS = 12_000;
let lastSendError = "";

/** Why the last send failed, for the "waiting to send" screen. */
export function lastSendProblem(): string {
  return lastSendError;
}

type Peer = Parameters<LightNode["hangUp"]>[0];
type Encoder = ReturnType<typeof createEncoder>;
type PushOutcome = { ok: boolean; timedOut: boolean; reasons: string[]; refused: Peer[] };
// What js-waku's light push keeps inside: the service nodes it would use, and
// the one-node send. Used directly so each node can answer on its own.
type PushInternals = {
  peerManager?: { getPeers(params: { protocol: string; pubsubTopic: string }): Promise<Peer[]> };
  protocol?: {
    send(encoder: Encoder, message: { payload: Uint8Array }, peer: Peer): Promise<{ success?: unknown; failure?: { error?: unknown } | null }>;
  };
};

// js-waku's lightPush.send asks every node it picked and waits for all of
// them (Promise.all), so one dead connection held a send until our timeout,
// and a post a node had already taken was counted as failed and sent again
// minutes later. Here each node is asked on its own, and the first one that
// takes the post settles the send.
//
// Which nodes: js-waku's peer manager locks onto the same two and keeps them
// until a connection drops, and a node "takes" a post even when it relays it
// to nobody (light push v3 reports a relay count that js-waku drops). Two such
// nodes swallowed every post of a session until the app was restarted. So the
// phone picks from every connected node that speaks light push, starting at a
// different one each time: posts go to up to 4, digests and the like to 2.
const LIGHT_PUSH_CODECS = ["/vac/waku/lightpush/3.0.0", "/vac/waku/lightpush/2.0.0-beta1"];
let pushTurn = 0;
async function pushPeers(waku: LightNode, count: number): Promise<Peer[]> {
  const connected = await waku.getConnectedPeers();
  const able = connected.filter((peer) => (peer.protocols ?? []).some((codec) => LIGHT_PUSH_CODECS.includes(codec)));
  if (able.length === 0) return [];
  const start = pushTurn++ % able.length;
  const ordered = able.slice(start).concat(able.slice(0, start));
  return ordered.slice(0, count).map((peer) => peer.id as unknown as Peer);
}

async function pushToEach(waku: LightNode, encoder: Encoder, bytes: Uint8Array, wide: boolean): Promise<PushOutcome> {
  const message = { payload: bytes };
  const push = waku.lightPush as unknown as PushInternals;
  if (!push.peerManager?.getPeers || !push.protocol?.send) {
    // Another js-waku version: its own send, as before.
    let timer: ReturnType<typeof setTimeout> | undefined;
    const timeout = new Promise<null>((resolve) => {
      timer = setTimeout(() => resolve(null), SEND_TIMEOUT_MS);
    });
    try {
      const result = await Promise.race([waku.lightPush!.send(encoder, message), timeout]);
      if (!result) return { ok: false, timedOut: true, reasons: [], refused: [] };
      return {
        ok: result.successes.length > 0,
        timedOut: false,
        reasons: result.failures.map((failure) => String(failure.error)),
        refused: result.failures.map((failure) => failure.peerId).filter((peer): peer is NonNullable<typeof peer> => !!peer),
      };
    } finally {
      clearTimeout(timer);
    }
  }
  let peers = await pushPeers(waku, wide ? 4 : 2).catch(() => [] as Peer[]);
  if (peers.length === 0) peers = await push.peerManager.getPeers({ protocol: Protocols.LightPush, pubsubTopic: encoder.pubsubTopic });
  if (peers.length === 0) return { ok: false, timedOut: false, reasons: ["no logos.dev peer offers light push right now"], refused: [] };
  const send = push.protocol.send.bind(push.protocol);
  return new Promise<PushOutcome>((resolve) => {
    const reasons: string[] = [];
    const refused: Peer[] = [];
    let left = peers.length;
    let settled = false;
    const finish = (outcome: PushOutcome) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      resolve(outcome);
    };
    const timer = setTimeout(() => finish({ ok: false, timedOut: true, reasons, refused }), SEND_TIMEOUT_MS);
    for (const peer of peers) {
      send(encoder, message, peer)
        .then(
          (result) => {
            if (result && result.success) finish({ ok: true, timedOut: false, reasons, refused });
            else {
              reasons.push(String(result?.failure?.error ?? "refused"));
              refused.push(peer);
            }
          },
          (error: unknown) => {
            reasons.push(error instanceof Error ? error.message : "the send failed");
            refused.push(peer);
          },
        )
        .finally(() => {
          left -= 1;
          if (left === 0) finish({ ok: false, timedOut: false, reasons, refused });
        });
    }
  });
}

/** `wide`: a post (or a post sent again), which goes to more nodes than housekeeping does. */
async function publishBytes(waku: LightNode, forum: Forum, bytes: Uint8Array, wide = false): Promise<boolean> {
  if (!waku.lightPush) return false;
  try {
    await waitForRemotePeer(waku, [Protocols.LightPush], 4_000);
  } catch {
    lastSendError = "no logos.dev peer offers light push right now";
    return false;
  }
  const encoder = createEncoder({ contentTopic: forum.topic, routingInfo: routing(forum), ephemeral: false });
  const outcome = await pushToEach(waku, encoder, bytes, wide);
  if (outcome.ok) {
    lastSendError = "";
    return true;
  }
  // A node that refused or failed is hung up, so the next try goes to
  // another one and this one is dialed fresh.
  for (const peer of outcome.refused) void waku.hangUp(peer).catch(() => false);
  if (outcome.timedOut) {
    lastSendError = `no answer from logos.dev within ${SEND_TIMEOUT_MS / 1000} s`;
    suspectConnections();
  } else {
    lastSendError = [...new Set(outcome.reasons)].join(", ") || "logos.dev did not take it";
    console.warn("forumer send refused:", lastSendError);
  }
  return false;
}

async function resend(waku: LightNode, forum: Forum, post: ForumerPost) {
  const wire = forum.wires.get(post.id);
  if (!wire) return;
  const seen = forum.seenOnWire.get(post.id) ?? 0;
  if (Date.now() - seen < 30_000) return;
  forum.seenOnWire.set(post.id, Date.now());
  if (await publishBytes(waku, forum, wire, true).catch(() => false)) delivered(post.id);
}

async function sendDigest(waku: LightNode, forum: Forum) {
  const now = Date.now();
  if (now - forum.lastDigestMs < 5_000) return;
  const since = now - LIVE_WINDOW_MS;
  const digest = makeDigest(summarize(postsIn(forum, since)), since);
  const oldest = oldestTimestamp(forum);
  if (oldest > 0) digest.oldest = oldest;
  forum.lastDigestMs = now;
  await publishBytes(waku, forum, forWire(forum, encodeDigest(digest)));
}

async function sendRange(waku: LightNode, forum: Forum) {
  const now = Date.now();
  if (forum.historyTarget === 0 || forum.historyTarget >= forum.historyFloor || now - forum.lastRangeSendMs < 12_000) return;
  const until = forum.historyFloor;
  const since = historyWindowStart(until, forum.historyTarget, summarize([...forum.held.values()]));
  const digest = makeDigest(summarize(postsIn(forum, since, until)), since, until);
  forum.lastRangeSendMs = now;
  forum.historyFloor = since;
  forum.historyFrom = since;
  forum.historyTo = Math.max(forum.historyTo, until);
  await publishBytes(waku, forum, forWire(forum, encodeRange(digest)));
}

function answerDigest(waku: LightNode, forum: Forum, digest: DigestMessage, ranged: boolean) {
  const now = Date.now();
  // A peer that lists one of our pending or just-sent posts has it: it got
  // through. Digests list short ids (the first 16 characters, forumer_core
  // sync.h), so match on those; comparing full ids never matched.
  if (outbox.size > 0 || unconfirmed.size > 0) {
    const listed = new Set(digest.have);
    for (const id of [...outbox.keys(), ...unconfirmed.keys()]) if (listed.has(id.slice(0, 16))) confirmed(id);
  }
  const since = ranged ? digest.since : Math.max(digest.since, now - LIVE_WINDOW_MS);
  const until = ranged ? digest.until : 0;
  const asked = { ...digest, since, until };
  const missing = missingFrom(asked, summarize(postsIn(forum, since, until)));
  for (const id of missing) {
    const post = forum.held.get(id);
    if (post) void resend(waku, forum, post);
  }
  if (!ranged && digest.oldest > 0 && digest.oldest < now && (forum.historyTarget === 0 || digest.oldest < forum.historyTarget)) {
    forum.historyTarget = digest.oldest;
  }
  const known = summarize(postsIn(forum, Math.max(digest.since, now - 2 * LIVE_WINDOW_MS)));
  if (!ranged && listsUnknown(digest, known) && now - forum.lastDigestMs > 8_000) void sendDigest(waku, forum);
}

// ── Receiving ───────────────────────────────────────────────────────────────

function acceptWire(forum: Forum, received: Uint8Array, live: boolean) {
  const payload = forum.sealed ? openForForum(forum.id, received) : received;
  if (!payload) return; // not this forum's
  const decoded = decodePayload(payload);
  if (!decoded) return;
  noteContact();
  if (decoded.type === "post") {
    const post = decoded.post;
    if (forum.held.has(post.id)) {
      // Only a copy that verifies counts as seen, so a forged message carrying
      // a real post's id can't suppress its repair (review F8).
      try {
        verifyPost(post);
        forum.seenOnWire.set(post.id, Date.now());
        // Our own pending post came back from the network: it was sent.
        if (outbox.has(post.id)) delivered(post.id);
      } catch {
        // ignore
      }
      return;
    }
    const now = Date.now();
    const bulk = !live || fromHistory(forum, post);
    if (!incomingOk(forum, post, bulk, now)) return;
    // Keys we've never seen share a budget; posts with more work behind them
    // first draw from a lane of their own (review F7). Over budget, the post
    // isn't stored yet: the next digest offers it again.
    if (!bulk && !hasAuthor(post.publicKey)) {
      const costly = post.powBits >= protocol.powPriority;
      if (!(costly && priorityKeyBudget.take(now)) && !newKeyBudget.take(now)) return;
    }
    if (!bulk) noteArrival(post, now);
    remember(forum, post, received);
    return;
  }
  if (decoded.type === "preview") {
    previewPart(forum, decoded.preview);
    return;
  }
  // Who holds a picture or video (sync.h mask / mhere): for the storage node.
  if (decoded.type === "mask") {
    if (live) mediaHooks.onAsk(forum.id, decoded.cid);
    return;
  }
  if (decoded.type === "mhere") {
    if (live) mediaHooks.onHere(forum.id, { cid: decoded.cid, peer: decoded.peer, addrs: decoded.addrs });
    return;
  }
  if (decoded.type !== "digest" && decoded.type !== "range") return;
  if (!live) return;
  const ranged = decoded.type === "range";
  if (ranged && Date.now() - forum.lastRangeAnswerMs <= 3_000) return;
  if (ranged) forum.lastRangeAnswerMs = Date.now();
  const digest = decoded.digest;
  void node()
    .then((waku) => answerDigest(waku, forum, digest, ranged))
    .catch(() => undefined);
}

// ── Pictures and videos ─────────────────────────────────────────────────────
//
// The storage node (media.ts) answers who holds what; it registers here.

export type HolderHint = { cid: string; peer: string; addrs: string[] };
type MediaHooks = { onAsk: (forum: string, cid: string) => void; onHere: (forum: string, hint: HolderHint) => void };
const mediaHooks: MediaHooks = { onAsk: () => undefined, onHere: () => undefined };

export function setMediaHooks(hooks: MediaHooks) {
  mediaHooks.onAsk = hooks.onAsk;
  mediaHooks.onHere = hooks.onHere;
}

/** A post this phone holds, for opening its pictures. */
export function heldPost(forumId: string, postId: string): ForumerPost | null {
  return forums.get(forumId)?.held.get(postId) ?? null;
}

/**
 * Send messages that aren't posts on a forum's topic: holder questions and
 * answers, and previews. `sealed` says the engine already sealed them for a
 * private forum (previews); otherwise they are sealed here. Best effort.
 */
export async function sendOnForum(forumId: string, payloads: Uint8Array[], sealed = false): Promise<boolean> {
  const forum = forumOf(forumId);
  const waku = await node();
  let all = true;
  for (const payload of payloads) {
    const ok = await publishBytes(waku, forum, sealed ? payload : forWire(forum, payload)).catch(() => false);
    all = all && ok;
  }
  return all;
}

// ── Image previews ──────────────────────────────────────────────────────────
//
// A small JPEG of each image travels over Delivery right after its post
// (sync.h "mprev"), in up to four pieces, signed by the post's author and
// sealed for the image. They show at once; the full picture comes from a
// storage node when it's opened.

type Assembly = { signatureHex: string; pieces: (Uint8Array | null)[]; firstMs: number };
type Waiting = { forum: string; postId: string; index: number; blob: Uint8Array; signatureHex: string; at: number };
const assemblies = new Map<string, Assembly>();
const waitingPreviews: Waiting[] = [];
const previews = new Map<string, Uint8Array>(); // forum|post|index -> JPEG
const MAX_PREVIEWS = 300;
const askedAt = new Map<string, number>();

function previewKey(forum: string, postId: string, index: number) {
  return `${forum}|${postId}|${index}`;
}

function previewPart(forum: Forum, part: { postId: string; index: number; part: number; parts: number; signatureHex: string; data: Uint8Array }) {
  if (part.parts < 1 || part.parts > 4 || part.part >= part.parts) return;
  const key = previewKey(forum.id, part.postId, part.index);
  if (previews.has(key)) return;
  const now = Date.now();
  for (const [k, a] of assemblies) if (now - a.firstMs > 120_000) assemblies.delete(k);
  let a = assemblies.get(key);
  if (!a) {
    if (assemblies.size >= 32) return;
    a = { signatureHex: part.signatureHex, pieces: new Array<Uint8Array | null>(part.parts).fill(null), firstMs: now };
    assemblies.set(key, a);
  }
  if (a.pieces.length !== part.parts || a.signatureHex !== part.signatureHex) return; // another sending
  a.pieces[part.part] = part.data;
  if (a.pieces.some((piece) => piece === null)) return;
  assemblies.delete(key);
  const size = a.pieces.reduce((n, piece) => n + (piece?.length ?? 0), 0);
  const blob = new Uint8Array(size);
  let at = 0;
  for (const piece of a.pieces) {
    if (!piece) return;
    blob.set(piece, at);
    at += piece.length;
  }
  acceptPreview(forum, part.postId, part.index, blob, part.signatureHex);
}

function acceptPreview(forum: Forum, postId: string, index: number, blob: Uint8Array, signatureHex: string) {
  const post = forum.held.get(postId);
  if (!post) {
    // Arrived before its post: keep it a while.
    if (waitingPreviews.length < 32) waitingPreviews.push({ forum: forum.id, postId, index, blob, signatureHex, at: Date.now() });
    return;
  }
  const jpeg = openPreview(post, index, blob, signatureHex);
  if (!jpeg) return;
  if (previews.size >= MAX_PREVIEWS) {
    const oldest = previews.keys().next().value;
    if (oldest !== undefined) previews.delete(oldest);
  }
  previews.set(previewKey(forum.id, postId, index), jpeg);
  heldChanges += 1;
}

function previewsForPost(forum: Forum, postId: string) {
  const now = Date.now();
  for (let i = waitingPreviews.length - 1; i >= 0; i--) {
    const w = waitingPreviews[i];
    if (w.forum === forum.id && w.postId === postId) {
      waitingPreviews.splice(i, 1);
      acceptPreview(forum, w.postId, w.index, w.blob, w.signatureHex);
    } else if (now - w.at > 600_000) {
      waitingPreviews.splice(i, 1);
    }
  }
}

/** This phone's own preview of a picture it just posted. */
export function notePreview(forumId: string, postId: string, index: number, jpeg: Uint8Array) {
  if (previews.size >= MAX_PREVIEWS) {
    const oldest = previews.keys().next().value;
    if (oldest !== undefined) previews.delete(oldest);
  }
  previews.set(previewKey(forumId, postId, index), jpeg);
  heldChanges += 1;
}

/** The preview JPEG of image `index` of a post, if it has arrived. */
export function previewOf(forumId: string, postId: string, index: number): Uint8Array | null {
  return previews.get(previewKey(forumId, postId, index)) ?? null;
}

/**
 * A thread is on screen: ask the forum for previews it doesn't have yet.
 * Holders answer with the preview (mprev). Each image is asked about at most
 * every 30 seconds.
 */
export async function askForPreviews(forumId: string, postIds: string[]) {
  const forum = forumOf(forumId);
  const now = Date.now();
  const asks: Uint8Array[] = [];
  for (const id of postIds.slice(0, 40)) {
    const post = forum.held.get(id);
    if (!post) continue;
    post.media.forEach((ref, index) => {
      if (!ref.mime.startsWith("image/") || previews.has(previewKey(forum.id, id, index))) return;
      if (now - (askedAt.get(ref.cid) ?? 0) < 30_000) return;
      askedAt.set(ref.cid, now);
      const wire = mediaAskWire(ref.cid);
      if (wire) asks.push(forWire(forum, wire));
    });
  }
  if (asks.length === 0) return;
  const waku = await node();
  for (const wire of asks) await publishBytes(waku, forum, wire).catch(() => false);
}

// ── Store history ───────────────────────────────────────────────────────────

function topicCount(forum: Forum): number {
  let count = 0;
  for (const post of forum.held.values()) if (post.kind === "post") count += 1;
  return count;
}

async function queryPeer(
  waku: LightNode,
  forum: Forum,
  peerId: Awaited<ReturnType<LightNode["getConnectedPeers"]>>[number]["id"],
  timeStart: Date | undefined,
) {
  if (!waku.store) throw new ForumerError("The phone has no store client.", 503);
  const decoder = createDecoder(forum.topic, routing(forum));
  const deadline = Date.now() + 8_000;
  const before = forum.held.size;
  let messages = 0;
  let pages = 0;
  const pagesPromise = (async () => {
    try {
      for await (const batch of waku.store!.queryGenerator([decoder], {
        timeStart,
        paginationForward: false,
        paginationLimit: 100,
        peerId,
      })) {
        const page = await Promise.all(batch);
        for (const message of page) {
          if (!message?.payload) continue;
          messages += 1;
          acceptWire(forum, message.payload, false);
        }
        pages += 1;
        if (pages >= 4 || Date.now() > deadline || forum.held.size > before) break;
      }
    } catch (error) {
      if (Date.now() >= deadline) return;
      throw error;
    }
  })();
  await Promise.race([pagesPromise, new Promise((resolve) => setTimeout(resolve, 8_000))]);
  return { messages, posts: forum.held.size - before };
}

async function queryStore(waku: LightNode, forum: Forum) {
  if (forum.querying) return;
  forum.querying = true;
  forum.archive = { ...forum.archive, state: "asking", error: undefined };
  let lastError = "";
  let messages = 0;
  try {
    if (!waku.store) throw new ForumerError("The phone has no store client.", 503);
    const peers = await waku.getConnectedPeers();
    if (peers.length === 0) {
      forum.archive = { state: "unreachable", messages: 0, posts: forum.held.size, peer: "", error: "No logos.dev peer is connected." };
      return;
    }
    // Bulk history: held to the per-day limit instead of the live ones (flood.h 2b).
    forum.storeImport = true;
    for (const peer of peers.slice(0, 4)) {
      const label = peer.id.toString().slice(-8);
      forum.archive = { ...forum.archive, state: "asking", peer: label };
      try {
        const timed = await queryPeer(waku, forum, peer.id, new Date(Date.now() - STORE_LOOKBACK_MS));
        messages += timed.messages;
        forum.archive = { ...forum.archive, messages, posts: forum.held.size };
        if (timed.posts > 0) break;
        if (timed.messages === 0) {
          const open = await queryPeer(waku, forum, peer.id, undefined);
          messages += open.messages;
          forum.archive = { ...forum.archive, messages, posts: forum.held.size };
          if (open.posts > 0) break;
        }
      } catch (error) {
        lastError = error instanceof Error ? error.message : "The store query failed.";
        suspectConnections();
      }
    }
    forum.archive = {
      state: topicCount(forum) > 0 ? "done" : messages > 0 ? "empty" : "unreachable",
      messages,
      posts: forum.held.size,
      peer: forum.archive.peer,
      error: topicCount(forum) > 0 ? undefined : lastError || undefined,
    };
  } catch (error) {
    forum.archive = {
      state: "unreachable",
      messages,
      posts: forum.held.size,
      peer: forum.archive.peer,
      error: error instanceof Error ? error.message : "The store query failed.",
    };
  } finally {
    forum.storeImport = false;
    forum.querying = false;
    forum.archiveAttempts += 1;
  }
}

async function listen(waku: LightNode, forum: Forum) {
  if (!waku.filter || forum.unsubscribe) return;
  const decoder = createDecoder(forum.topic, routing(forum));
  // Subscribe even when no filter node has answered yet: js-waku keeps the
  // topic, subscribes as soon as one connects, and moves to another when one
  // drops. (Giving up here after 4 s left the phone without live posts for the
  // whole session: replies only turned up with a later store query.)
  await waitForRemotePeer(waku, [Protocols.Filter], 4_000).catch(() => undefined);
  forum.liveSinceMs = Date.now();
  forum.unsubscribe = async () => {
    await waku.filter?.unsubscribe(decoder).catch(() => undefined);
  };
  const subscribed = await waku.filter
    .subscribe(decoder, (message) => {
      if (forums.get(forum.id) !== forum) return;
      forum.lastLiveMs = Date.now();
      noteContact();
      if (message.payload) acceptWire(forum, message.payload, true);
    })
    .catch((error: unknown) => {
      console.warn("forumer filter subscribe", error instanceof Error ? error.message : "");
      return false;
    });
  if (!subscribed) console.warn("forumer filter: no node took the subscription yet, js-waku keeps trying");
}

// While the subscription works, the phone's own digest (sent at least every
// minute) comes back through it, and so does everyone else's. Nothing at all
// for a few minutes means a service node dropped the subscription without
// js-waku noticing (its keep-alive allows three missed minutes per node, and a
// phone's connections die quietly): subscribe afresh, on fresh connections.
const LIVE_SILENCE_MS = 3 * 60_000;
let relistening = false;
async function keepListening(waku: LightNode, forum: Forum) {
  if (relistening || !waku.filter) return;
  const quietSince = Math.max(forum.lastLiveMs, forum.liveSinceMs);
  if (forum.unsubscribe && Date.now() - quietSince < LIVE_SILENCE_MS) return;
  relistening = true;
  try {
    console.warn("forumer filter quiet, subscribing afresh:", forum.id);
    const unsubscribe = forum.unsubscribe;
    forum.unsubscribe = null;
    await unsubscribe?.();
    suspectConnections();
    await listen(waku, forum);
  } catch (error) {
    console.warn("forumer filter renew", error instanceof Error ? error.message : "");
  } finally {
    relistening = false;
  }
}

function forumWork(waku: LightNode, forum: Forum): Promise<void> {
  if (!forum.storeLoaded) {
    forum.storeLoaded = new Promise((resolve) => {
      forum.resolveStoreLoaded = resolve;
    });
  }
  if (forum.started) return forum.started;
  forum.syncingUntil = Date.now() + 90_000;
  forum.historyFloor = Date.now() - LIVE_WINDOW_MS;
  forum.started = (async () => {
    try {
      await queryStore(waku, forum);
    } catch (error) {
      console.warn("forumer store query", error);
    } finally {
      forum.resolveStoreLoaded?.();
    }
    await listen(waku, forum).catch(() => undefined);
    await sendDigest(waku, forum).catch(() => undefined);
    const followUp = setTimeout(() => {
      void sendDigest(waku, forum).catch(() => undefined);
    }, 8_000);
    const history = setInterval(() => {
      void keepListening(waku, forum);
      void sendRange(waku, forum).catch(() => undefined);
      if (Date.now() - forum.lastDigestMs > 60_000) void sendDigest(waku, forum).catch(() => undefined);
      if (topicCount(forum) === 0) void queryStore(waku, forum).catch(() => undefined);
    }, 15_000);
    followUp.unref?.();
    history.unref?.();
    forum.timers.push(history);
  })();
  return forum.started;
}

export function startForumSync(): Promise<void> {
  return node()
    .then((waku) => Promise.all([...forums.values()].map((forum) => forumWork(waku, forum))))
    .then(() => undefined)
    .catch((error: unknown) => {
      console.warn("forumer sync", error);
    });
}

/** Whether the public forum's first store query has finished. */
export function firstHistoryDone(): boolean {
  return publicForum().archiveAttempts > 0;
}

/**
 * The private forums of the unlocked account (none when locked). Forums no
 * longer in the list stop syncing and are dropped from memory; new ones
 * start, with their saved posts restored.
 */
export function setPrivateForums(list: { id: string; topic: string }[]) {
  const wanted = new Map(list.map((f) => [f.id, f.topic]));
  for (const [id, forum] of forums) {
    if (id === FORUM || wanted.has(id)) continue;
    for (const timer of forum.timers) clearInterval(timer);
    void forum.unsubscribe?.();
    // Keep what was saved for it, still sealed, in case the account comes back.
    savedSealed.set(id, [...forum.wires.values()].map((wire) => bytesToBase64(wire)).slice(0, SNAPSHOT_LIMIT));
    forums.delete(id);
    for (const entry of outbox.values()) if (entry.forum === id) outbox.delete(entry.post.id);
    heldChanges += 1;
  }
  for (const [id, topic] of wanted) {
    if (forums.has(id)) continue;
    const forum = newForum(id, topic);
    forums.set(id, forum);
    const saved = savedSealed.get(id);
    if (saved) {
      restoreInto(forum, saved, Date.now());
      savedSealed.delete(id);
    }
    void node()
      .then((waku) => forumWork(waku, forum))
      .catch(() => undefined);
  }
}

/** A forum the account left: forget its saved posts too. */
export function forgetForum(id: string) {
  savedSealed.delete(id);
  heldChanges += 1;
}

// ── Feed ────────────────────────────────────────────────────────────────────

function feedMedia(forum: Forum, post: ForumerPost): FeedMedia[] {
  return post.media.map((ref, index) => ({
    mime: ref.mime,
    size: ref.size,
    preview: previews.has(previewKey(forum.id, post.id, index)),
  }));
}

function feedFields(forum: Forum, post: ForumerPost) {
  return {
    author: authorDisplay(post),
    persona: post.disclosure === "anonymous" ? "" : fingerprint(post.publicKey),
    mine: ownKeySet.has(keyHex(post.publicKey)) || ownPostIds.has(post.id),
    media: feedMedia(forum, post),
  };
}

function toFeed(forum: Forum, nowMs: number, error?: string): FeedResponse {
  const posts = [...forum.held.values()];
  const topicIds = new Set<string>();
  const topics = posts
    .filter((post) => post.kind === "post")
    .sort((a, b) => b.timestampMs - a.timestampMs)
    .slice(0, 120)
    .map((post) => {
      topicIds.add(post.id);
      return { id: post.id, title: post.title, body: post.body, domains: post.domains, timestampMs: post.timestampMs, ...feedFields(forum, post) };
    });
  const replies = posts
    .filter((post) => post.kind === "reply" && (topicIds.size === 0 || topicIds.has(post.root)))
    .sort((a, b) => a.timestampMs - b.timestampMs)
    .slice(-800)
    .map((post) => ({ id: post.id, root: post.root, parent: post.parent, body: post.body, timestampMs: post.timestampMs, ...feedFields(forum, post) }));
  const status = error && topics.length === 0 && replies.length === 0 ? "unreachable" : topics.length === 0 && replies.length === 0 ? "empty" : "ok";
  const stillAsking = topics.length === 0 && (forum.archive.state === "asking" || forum.archiveAttempts < 2);
  return {
    forum: forum.id,
    status,
    error: status === "unreachable" ? error : undefined,
    syncing: stillAsking || Date.now() < forum.syncingUntil,
    archive: forum.archive,
    fetchedAt: nowMs,
    topics,
    replies,
  };
}

export function heldVersion(): number {
  return heldChanges;
}

export async function getFeed(force = false, forumId = FORUM): Promise<FeedResponse> {
  const forum = forumOf(forumId);
  const nowMs = Date.now();
  if (topicCount(forum) > 0) {
    void node()
      .then((waku) => {
        void forumWork(waku, forum);
        if (force && Date.now() - forum.lastDigestMs > 5_000) void sendDigest(waku, forum);
      })
      .catch(() => undefined);
    return toFeed(forum, nowMs);
  }
  try {
    const waku = await node();
    const work = forumWork(waku, forum);
    if (force && nowMs - forum.lastDigestMs > 5_000) void sendDigest(waku, forum);
    await Promise.race([forum.storeLoaded ?? work, new Promise((resolve) => setTimeout(resolve, 22_000))]);
    return toFeed(forum, Date.now());
  } catch (error) {
    const message =
      error instanceof ForumerError
        ? error.message
        : error instanceof Error && error.message
          ? `Could not reach a logos.dev store node. ${error.message}`
          : "Could not reach a logos.dev store node.";
    return toFeed(forum, nowMs, message);
  }
}

// ── Saving between launches ─────────────────────────────────────────────────

/**
 * What to save on the phone: per forum, the posts as they came over the
 * network - so a private forum's posts stay sealed with its key at rest.
 */
export function snapshotPosts(): Record<string, string[]> {
  const out: Record<string, string[]> = {};
  for (const forum of forums.values()) {
    out[forum.id] = [...forum.held.values()]
      .sort((a, b) => b.timestampMs - a.timestampMs)
      .slice(0, SNAPSHOT_LIMIT)
      .map((post) => forum.wires.get(post.id))
      .filter((wire): wire is Uint8Array => wire !== undefined)
      .map((wire) => bytesToBase64(wire));
  }
  for (const [id, wires] of savedSealed) if (!out[id]) out[id] = wires;
  return out;
}

function restoreInto(forum: Forum, saved: string[], nowMs: number): number {
  let restored = 0;
  for (const text of saved) {
    try {
      const received = base64ToBytes(text);
      const payload = forum.sealed ? openForForum(forum.id, received) : received;
      if (!payload) continue;
      const post = parseWire(payload);
      if (post.forum !== forum.id || !acceptTimestamp(post.timestampMs, nowMs) || forum.held.has(post.id)) continue;
      forum.held.set(post.id, post);
      forum.wires.set(post.id, received);
      knownAuthors.add(keyHex(post.publicKey));
      restored += 1;
    } catch {
      continue;
    }
  }
  if (restored > 0) {
    forum.syncingUntil = Math.max(forum.syncingUntil, nowMs + 90_000);
    heldChanges += 1;
  }
  return restored;
}

/**
 * Posts saved by an earlier launch. They came from this device's private
 * storage and were verified before they were saved. Private forums' posts
 * wait, sealed, until their forum is opened.
 */
export function restorePosts(saved: Record<string, string[]> | string[], nowMs = Date.now()): number {
  const byForum: Record<string, string[]> = Array.isArray(saved) ? { [FORUM]: saved } : saved;
  let restored = 0;
  for (const [id, wires] of Object.entries(byForum)) {
    if (!Array.isArray(wires)) continue;
    const texts = wires.filter((w): w is string => typeof w === "string").slice(0, SNAPSHOT_LIMIT);
    const forum = forums.get(id);
    if (forum) restored += restoreInto(forum, texts, nowMs);
    else if (/^[0-9a-f]{16}$/.test(id)) savedSealed.set(id, texts);
  }
  return restored;
}

// ── Publishing ──────────────────────────────────────────────────────────────

// Signed posts logos.dev hasn't taken yet. Delivery 0.4 can refuse a send up
// front (not connected, rate limited); like Forumer 0.3.0 the post stays
// pending and is retried with backoff while the app runs. Pending posts are in
// the saved snapshot too, so after a restart peers' digests ask for them.
type Pending = { forum: string; post: ForumerPost; bytes: Uint8Array; tries: number; nextMs: number; firstMs: number; sending: boolean };
const outbox = new Map<string, Pending>();
const RETRY_FIRST_MS = 5_000;
const RETRY_MAX_MS = 5 * 60_000;
const OUTBOX_GIVE_UP_MS = 24 * 60 * 60_000;
let outboxTimer: ReturnType<typeof setInterval> | null = null;

/** A pending post reached the network (sent, echoed back, or listed by a peer). */
function delivered(id: string) {
  if (outbox.delete(id)) heldChanges += 1;
}

// A node taking a post doesn't mean it went anywhere (see pushToEach). After
// it's taken, a post of ours is watched until another peer's digest lists it;
// if none does in time, it goes out again through the next nodes. It doesn't
// show as pending meanwhile: with nobody else online, nobody will list it.
type Unconfirmed = { forum: string; tries: number; nextMs: number };
const unconfirmed = new Map<string, Unconfirmed>();
const CONFIRM_AFTER_MS = 40_000;
const CONFIRM_TRIES = 4;
function watchDelivery(forumId: string, id: string) {
  unconfirmed.set(id, { forum: forumId, tries: 0, nextMs: Date.now() + CONFIRM_AFTER_MS });
}
/** Another peer's digest listed it: it really reached the network. */
function confirmed(id: string) {
  unconfirmed.delete(id);
  delivered(id);
}
function runUnconfirmed(now: number) {
  for (const [id, entry] of unconfirmed) {
    if (entry.nextMs > now) continue;
    const forum = forums.get(entry.forum);
    const wire = forum?.wires.get(id);
    if (!forum || !wire || entry.tries >= CONFIRM_TRIES) {
      unconfirmed.delete(id);
      continue;
    }
    entry.tries += 1;
    entry.nextMs = now + CONFIRM_AFTER_MS * 2 ** entry.tries;
    forum.seenOnWire.set(id, now);
    void node()
      .then((waku) => publishBytes(waku, forum, wire, true))
      .catch(() => false);
  }
}

async function trySend(entry: Pending): Promise<boolean> {
  const forum = forums.get(entry.forum);
  if (!forum) {
    outbox.delete(entry.post.id);
    return false;
  }
  // One send at a time per post: a slow one must not pile up behind the timer.
  if (entry.sending) return false;
  entry.sending = true;
  try {
    const waku = await node();
    if (await publishBytes(waku, forum, entry.bytes, true)) {
      delivered(entry.post.id);
      watchDelivery(forum.id, entry.post.id);
      forum.seenOnWire.set(entry.post.id, Date.now());
      noteContact();
      return true;
    }
  } catch (error) {
    lastSendError = error instanceof Error && error.message ? error.message : "could not reach logos.dev";
  } finally {
    entry.sending = false;
  }
  if (!outbox.has(entry.post.id)) return true; // confirmed another way meanwhile
  suspectConnections();
  entry.tries += 1;
  // Retry soon at first (a fresh connection is usually ready within seconds),
  // then back off.
  entry.nextMs = Date.now() + Math.min(RETRY_MAX_MS, RETRY_FIRST_MS * 2 ** Math.max(0, entry.tries - 2));
  return false;
}

function runOutbox() {
  const now = Date.now();
  runUnconfirmed(now);
  for (const entry of outbox.values()) {
    if (now - entry.firstMs > OUTBOX_GIVE_UP_MS) {
      outbox.delete(entry.post.id);
      continue;
    }
    if (entry.nextMs <= now) void trySend(entry);
  }
}

export function pendingIds(): string[] {
  return [...outbox.keys()];
}

function assertFresh(timestampMs: number, nowMs: number): void {
  if (timestampMs > nowMs + MAX_FUTURE_MS) {
    throw new ForumerError("That post is dated too far in the future. Forumer would drop it. Check this phone's clock.");
  }
  if (timestampMs < nowMs - MAX_PAST_MS) {
    throw new ForumerError("That post took too long to sign. Try sending it again.");
  }
}

/**
 * Send a post the engine signed (and, in a private forum, sealed). `post` is
 * the post itself; `wire` the bytes for the forum's topic.
 */
export async function publishSigned(
  forumId: string,
  post: ForumerPost,
  wire: Uint8Array,
  nowMs = Date.now(),
): Promise<{ id: string; author: string; pending: boolean }> {
  const forum = forumOf(forumId);
  if (post.forum !== forum.id) throw new ForumerError("That post belongs to another forum.");
  verifyPost(post);
  assertFresh(post.timestampMs, nowMs);
  if (post.kind === "reply") {
    const placement = placementProblem(post, forum.held.get(post.parent));
    if (placement) throw new ForumerError(placement);
  }
  const author = fingerprint(post.publicKey);
  if (!personaAllowed(author, post.kind)) {
    throw new ForumerError("That persona has sent as much through this phone as Forumer allows in an hour.", 429);
  }
  remember(forum, post, wire);
  notePersona(author, post.kind);
  const entry: Pending = { forum: forum.id, post, bytes: wire, tries: 0, nextMs: nowMs, firstMs: nowMs, sending: false };
  outbox.set(post.id, entry);
  if (!outboxTimer) {
    outboxTimer = setInterval(runOutbox, 5_000);
    outboxTimer.unref?.();
  }
  // Answer the page within a few seconds even when the network is slow; the
  // send carries on, and the outbox retries it.
  const sent = await Promise.race([trySend(entry), new Promise<boolean>((resolve) => setTimeout(() => resolve(false), 4_000))]);
  return { id: post.id, author: authorDisplay(post), pending: !sent && outbox.has(post.id) };
}

// The laptop relay (src/app/api/forumer) sends public posts signed in the browser.
async function publishPublicWire(wireBase64: string, kind: ForumerPost["kind"]) {
  const bytes = base64ToBytes(wireBase64);
  const post = parseWire(bytes);
  if (post.kind !== kind) throw new ForumerError(kind === "reply" ? "This page sends comments, not new topics." : "A topic needs a title.");
  if (post.forum !== FORUM) throw new ForumerError("This page posts to the public forum.");
  return publishSigned(FORUM, post, bytes);
}

export function publishReply(wireBase64: string) {
  return publishPublicWire(wireBase64, "reply");
}

export function publishTopic(wireBase64: string) {
  return publishPublicWire(wireBase64, "post");
}
