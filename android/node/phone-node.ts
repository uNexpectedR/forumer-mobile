// The phone's local server. It holds the logos.dev connection (network.ts) and
// the unlocked Forumer account (the engine's session), and serves the page in
// the app's WebView. It listens on 127.0.0.1 only, and every request must
// carry the random token the app made for this launch.

import { createHmac, timingSafeEqual } from "node:crypto";
import { setServers } from "node:dns";
import { createReadStream, readFileSync, renameSync, statSync, writeFileSync } from "node:fs";
import { createServer, type IncomingMessage, type ServerResponse } from "node:http";
import { dirname, join } from "node:path";
import {
  type Me,
  accounts,
  changePassword,
  createAccount,
  createForum,
  currentAccount,
  finishRestore,
  followDomain,
  forumInvite,
  joinForum,
  leaveForum,
  loadPrivate,
  lockAccount,
  noteKeys,
  openAccounts,
  ownKeys,
  restoreAccount,
  rotatePersona,
  savePrivate,
  signForAccount,
  unlockAccount,
  updateSettings,
} from "@/lib/forumer/account";
import { ForumerError, FORUM, bytesToBase64, type Disclosure } from "@/lib/forumer/codec";
import {
  MAX_VIDEO_BYTES,
  attach,
  attachPreview,
  attachmentState,
  forgetMediaAccount,
  initMedia,
  loadOwnMedia,
  mediaFile,
  mediaForPost,
  mediaState,
  postedWithMedia,
  removeAttachment,
  startMediaFetch,
  storageStatus,
} from "@/lib/forumer/media";
import {
  askForPreviews,
  firstHistoryDone,
  forgetForum,
  getFeed,
  getRelayStatus,
  heldVersion,
  knownKeys,
  lastSendProblem,
  ownKeysSeen,
  pendingIds,
  previewOf,
  publishSigned,
  repliesToMe,
  restorePosts,
  setOwnKeys,
  setOwnPosts,
  setPrivateForums,
  snapshotPosts,
  startForumSync,
} from "@/lib/forumer/network";

try {
  setServers(["8.8.8.8", "1.1.1.1"]);
} catch (error) {
  console.error(error);
}

const port = 17331;
const token = process.argv[2] ?? "";
const projectDir = dirname(process.argv[1] ?? ".");
const htmlPath = join(projectDir, "phone.html");
const tokenReady = /^[0-9a-f]{64}$/.test(token);
if (!tokenReady) console.error("Forumer refused to start without a local access token.");

// Outside nodejs-project, which the app replaces on every update. Both stay in
// the app's private files folder, which Android backup and device transfer
// exclude (res/xml/data_extraction_rules.xml).
const filesDir = join(projectDir, "..");
const snapshotPath = join(filesDir, "forumer-posts.json");
const accountsDir = join(filesDir, "forumer", "accounts");
let savedVersion = -1;

function restoreSnapshot() {
  try {
    const parsed = JSON.parse(readFileSync(snapshotPath, "utf8")) as { v?: unknown; posts?: unknown; forums?: unknown };
    let restored = 0;
    if (parsed.v === 2 && parsed.forums && typeof parsed.forums === "object") {
      restored = restorePosts(parsed.forums as Record<string, string[]>);
    } else if (Array.isArray(parsed.posts)) {
      restored = restorePosts(parsed.posts.filter((item): item is string => typeof item === "string"));
    }
    console.log(`Forumer restored ${restored} saved posts`);
  } catch {
    return;
  }
  savedVersion = heldVersion();
}

function saveSnapshot() {
  const version = heldVersion();
  if (version === savedVersion) return;
  try {
    const temp = snapshotPath + ".tmp";
    writeFileSync(temp, JSON.stringify({ v: 2, savedAt: Date.now(), forums: snapshotPosts() }), { mode: 0o600 });
    renameSync(temp, snapshotPath);
    savedVersion = version;
  } catch (error) {
    console.error("Forumer could not save posts", error instanceof Error ? error.message : "");
  }
}

// ── The unlocked account ────────────────────────────────────────────────────

let notedOwn = new Set<string>();
let restoreFinishAt = 0;
// Ids of posts this account wrote on this phone, newest last (account file "own").
let ownPosts: string[] = [];
const OWN_POSTS_LIMIT = 5_000;

function loadOwnPosts() {
  try {
    const parsed = JSON.parse(loadPrivate("own") || "[]") as unknown;
    ownPosts = Array.isArray(parsed) ? parsed.filter((id): id is string => typeof id === "string" && /^[0-9a-f]{32}$/.test(id)) : [];
  } catch {
    ownPosts = [];
  }
  setOwnPosts(ownPosts);
}

function noteOwnPost(id: string) {
  ownPosts.push(id);
  if (ownPosts.length > OWN_POSTS_LIMIT) ownPosts = ownPosts.slice(-OWN_POSTS_LIMIT);
  setOwnPosts(ownPosts);
  try {
    savePrivate("own", JSON.stringify(ownPosts));
  } catch (error) {
    console.error("Forumer could not save the list of own posts", error instanceof Error ? error.message : "");
  }
}

function afterUnlock(me: Me): Me {
  setOwnKeys(ownKeys());
  loadOwnPosts();
  loadReadReplies();
  setPrivateForums(me.forums);
  loadOwnMedia();
  notedOwn = new Set();
  restoreFinishAt = 0;
  return noteOwnPosts() ?? me;
}

// Replies this account has seen (account file "read"), for the unread count.
let readReplies = new Set<string>();
const READ_LIMIT = 20_000;

function loadReadReplies() {
  try {
    const parsed = JSON.parse(loadPrivate("read") || "[]") as unknown;
    readReplies = new Set(Array.isArray(parsed) ? parsed.filter((id): id is string => typeof id === "string" && /^[0-9a-f]{32}$/.test(id)) : []);
  } catch {
    readReplies = new Set();
  }
}

function markRead(ids: string[]) {
  let changed = false;
  for (const id of ids) {
    if (/^[0-9a-f]{32}$/.test(id) && !readReplies.has(id)) {
      readReplies.add(id);
      changed = true;
    }
  }
  if (!changed) return;
  if (readReplies.size > READ_LIMIT) readReplies = new Set([...readReplies].slice(-READ_LIMIT));
  try {
    savePrivate("read", JSON.stringify([...readReplies]));
  } catch (error) {
    console.error("Forumer could not save read replies", error instanceof Error ? error.message : "");
  }
}

/** Unread replies to this account, in all and per forum. */
function unread(): { total: number; byForum: Record<string, number>; ids: string[] } {
  const byForum: Record<string, number> = {};
  const ids: string[] = [];
  if (!currentAccount()) return { total: 0, byForum, ids };
  for (const reply of repliesToMe()) {
    if (readReplies.has(reply.id)) continue;
    byForum[reply.forum] = (byForum[reply.forum] ?? 0) + 1;
    ids.push(reply.id);
  }
  return { total: ids.length, byForum, ids };
}

function afterLock() {
  forgetMediaAccount();
  readReplies = new Set();
  setOwnKeys([]);
  ownPosts = [];
  setOwnPosts([]);
  setPrivateForums([]);
  notedOwn = new Set();
}

// Posts by this account's personas that turned up (history after a restore,
// or another device with the same phrase): the engine never hands those
// personas out again.
function noteOwnPosts(): Me | null {
  const fresh = ownKeysSeen().filter((key) => !notedOwn.has(key));
  if (fresh.length === 0) return null;
  for (const key of fresh) notedOwn.add(key);
  try {
    const me = noteKeys(fresh);
    setOwnKeys(ownKeys());
    return me;
  } catch {
    return null;
  }
}

// After a restore, posting waits until history has had a chance to arrive -
// the first store answer plus a minute, as on desktop - so a persona already
// used on another device is never handed out again.
function tickAccount() {
  const me = currentAccount();
  if (!me) return;
  noteOwnPosts();
  if (!me.restoring) return;
  if (!firstHistoryDone()) return;
  if (restoreFinishAt === 0) restoreFinishAt = Date.now() + 60_000;
  if (Date.now() >= restoreFinishAt) {
    noteOwnPosts();
    finishRestore();
  }
}

function requireMe(): Me {
  const me = currentAccount();
  if (!me) throw new ForumerError("Unlock an account first.", 401);
  return me;
}

// ── HTTP ────────────────────────────────────────────────────────────────────

function send(response: ServerResponse, status: number, body: unknown, type = "application/json; charset=utf-8") {
  const payload = typeof body === "string" ? body : JSON.stringify(body);
  response.writeHead(status, {
    "content-type": type,
    "cache-control": "no-store",
    "x-content-type-options": "nosniff",
  });
  response.end(payload);
}

function readBody(request: IncomingMessage): Promise<string> {
  return new Promise((resolve, reject) => {
    const chunks: Buffer[] = [];
    let size = 0;
    request.on("data", (chunk: Buffer) => {
      size += chunk.length;
      if (size > 300_000) {
        reject(new ForumerError("That is too large."));
        request.destroy();
        return;
      }
      chunks.push(chunk);
    });
    request.on("end", () => resolve(Buffer.concat(chunks).toString("utf8")));
    request.on("error", reject);
  });
}

// A picture or video from the page: raw bytes, up to a video's limit.
function readRaw(request: IncomingMessage, limit: number): Promise<Buffer> {
  return new Promise((resolve, reject) => {
    const chunks: Buffer[] = [];
    let size = 0;
    request.on("data", (chunk: Buffer) => {
      size += chunk.length;
      if (size > limit) {
        reject(new ForumerError("Videos are at most 25 MB.", 413));
        request.destroy();
        return;
      }
      chunks.push(chunk);
    });
    request.on("end", () => resolve(Buffer.concat(chunks)));
    request.on("error", reject);
  });
}

function attachmentIds(value: unknown): string[] {
  if (value === undefined) return [];
  if (!Array.isArray(value) || value.length > 4 || !value.every((id) => typeof id === "string" && /^[0-9a-f]{24}$/.test(id))) {
    throw new ForumerError("Those attachments are not readable.");
  }
  return value as string[];
}

function mediaWhere(url: URL) {
  return {
    forum: forumOf(url.searchParams.get("forum") ?? undefined),
    post: url.searchParams.get("post") ?? "",
    index: Number(url.searchParams.get("i") ?? "0"),
  };
}

async function readJson(request: IncomingMessage): Promise<Record<string, unknown>> {
  try {
    const parsed = JSON.parse(await readBody(request)) as unknown;
    if (parsed && typeof parsed === "object" && !Array.isArray(parsed)) return parsed as Record<string, unknown>;
  } catch (error) {
    if (error instanceof ForumerError) throw error;
  }
  throw new ForumerError("That request is not readable.");
}

function text(value: unknown, what: string): string {
  if (typeof value !== "string") throw new ForumerError(`${what} is missing.`);
  return value;
}

function disclosureOf(value: unknown): Disclosure | undefined {
  if (value === undefined) return undefined;
  if (value === "alias" || value === "anonymous" || value === "persona") return value;
  throw new ForumerError("Choose persona, a name, or anonymous.");
}

function forumOf(value: unknown): string {
  if (value === undefined || value === FORUM) return FORUM;
  if (typeof value === "string" && /^[0-9a-f]{16}$/.test(value)) return value;
  throw new ForumerError("That is not a forum.");
}

function authorized(request: IncomingMessage): boolean {
  const header = request.headers["x-forumer-token"];
  const presented = Array.isArray(header) ? header[0] : header;
  if (!presented) return false;
  const given = Buffer.from(presented);
  const expected = Buffer.from(token);
  return given.length === expected.length && timingSafeEqual(given, expected);
}

const ASSETS: Record<string, string> = { ".png": "image/png", ".ttf": "font/ttf" };

function serveAsset(pathname: string, response: ServerResponse): boolean {
  const match = /^\/(logo\.png|fonts\/[A-Za-z0-9-]+\.ttf)$/.exec(pathname);
  if (!match) return false;
  try {
    const file = readFileSync(join(projectDir, match[1]));
    response.writeHead(200, { "content-type": ASSETS[match[1].slice(-4)], "cache-control": "public, max-age=86400" });
    response.end(file);
  } catch {
    send(response, 404, { error: "Not found." });
  }
  return true;
}

type Route = (body: Record<string, unknown>, url: URL) => unknown;

const getRoutes: Record<string, Route> = {
  "/api/status": () => getRelayStatus(),
  "/api/accounts": () => accounts(),
  "/api/me": () => ({ me: requireMe() }),
  "/api/feed": async (_body, url) => ({
    ...(await getFeed(url.searchParams.get("force") === "1", forumOf(url.searchParams.get("forum") ?? undefined))),
    pending: pendingIds(),
    sendProblem: pendingIds().length ? lastSendProblem() : "",
    unread: unread(),
  }),
  "/api/preview": (_body, url) => {
    const jpeg = previewOf(
      forumOf(url.searchParams.get("forum") ?? undefined),
      url.searchParams.get("post") ?? "",
      Number(url.searchParams.get("i") ?? "0"),
    );
    if (!jpeg) throw new ForumerError("That preview hasn't arrived.", 404);
    return { jpegBase64: bytesToBase64(jpeg) };
  },
  "/api/media/status": () => storageStatus(),
  "/api/media/state": (_body, url) => {
    requireMe();
    const m = mediaWhere(url);
    return mediaState(m.forum, m.post, m.index);
  },
  "/api/media/attachment": (_body, url) => {
    requireMe();
    return attachmentState(url.searchParams.get("id") ?? "");
  },
  "/api/forums/invite": (_body, url) => {
    requireMe();
    return { link: forumInvite(url.searchParams.get("id") ?? "") };
  },
  "/api/private": (_body, url) => {
    requireMe();
    const name = url.searchParams.get("name");
    if (name !== "mutes" && name !== "read") throw new ForumerError("Not found.", 404);
    return { text: loadPrivate(name) };
  },
};

const postRoutes: Record<string, Route> = {
  "/api/account/create": async (body) => {
    const created = await createAccount(typeof body.label === "string" ? body.label : "", text(body.password, "A password"));
    return { phrase: created.phrase, me: afterUnlock(created.me) };
  },
  "/api/account/unlock": async (body) => ({
    me: afterUnlock(await unlockAccount(text(body.id, "An account"), text(body.password, "A password"))),
  }),
  "/api/account/restore": async (body) => ({
    me: afterUnlock(
      await restoreAccount(
        text(body.phrase, "The recovery phrase"),
        typeof body.label === "string" ? body.label : "",
        text(body.password, "A password"),
        knownKeys(),
      ),
    ),
  }),
  "/api/account/lock": () => {
    const list = lockAccount();
    afterLock();
    return list;
  },
  "/api/account/password": async (body) => ({
    me: await changePassword(text(body.oldPassword, "The current password"), text(body.newPassword, "A new password")),
  }),
  "/api/settings": (body) => ({
    me: updateSettings({
      policy: body.policy === "keep" || body.policy === "manual" || body.policy === "auto" ? body.policy : undefined,
      disclosure: disclosureOf(body.disclosure),
      alias: typeof body.alias === "string" ? body.alias : undefined,
      label: typeof body.label === "string" ? body.label : undefined,
    }),
  }),
  "/api/rotate": () => ({ me: rotatePersona() }),
  "/api/follow": (body) => ({ me: followDomain(text(body.domain, "A domain"), body.on !== false) }),
  "/api/restore/finish": () => ({ me: finishRestore() }),
  "/api/forums/create": (body) => {
    const made = createForum(text(body.name, "A name"));
    setPrivateForums(made.me.forums);
    return made;
  },
  "/api/forums/join": (body) => {
    const joined = joinForum(text(body.key, "The invite"), typeof body.name === "string" ? body.name : "");
    setPrivateForums(joined.me.forums);
    return joined;
  },
  "/api/forums/leave": (body) => {
    const id = forumOf(body.id);
    const me = leaveForum(id);
    setPrivateForums(me.forums);
    forgetForum(id);
    return { me };
  },
  "/api/read": (body) => {
    requireMe();
    const ids = Array.isArray(body.ids) ? body.ids.filter((id): id is string => typeof id === "string").slice(0, 5_000) : [];
    markRead(ids);
    return { unread: unread() };
  },
  "/api/previews": async (body) => {
    const ids = Array.isArray(body.ids) ? body.ids.filter((id): id is string => typeof id === "string") : [];
    await askForPreviews(forumOf(body.forum), ids);
    return {};
  },
  "/api/private": (body) => {
    requireMe();
    const name = body.name;
    if (name !== "mutes" && name !== "read") throw new ForumerError("Not found.", 404);
    savePrivate(name, text(body.text, "The text"));
    return {};
  },
  "/api/media/fetch": (body) => {
    requireMe();
    return startMediaFetch(forumOf(body.forum), text(body.post, "The post"), Number(body.index ?? 0));
  },
  "/api/media/preview": (body) => {
    requireMe();
    const b64 = text(body.jpegBase64, "The preview");
    if (b64.length > 140_000) throw new ForumerError("A preview is a JPEG of at most 96 KB.");
    return attachPreview(text(body.id, "The attachment"), new Uint8Array(Buffer.from(b64, "base64")));
  },
  "/api/media/remove": (body) => {
    requireMe();
    removeAttachment(text(body.id, "The attachment"));
    return {};
  },
  "/api/topic": async (body) => {
    requireMe();
    const forum = forumOf(body.forum);
    const ids = attachmentIds(body.attachments);
    const signed = await signForAccount({
      ...mediaForPost(forum, ids),
      kind: "post",
      forum,
      title: text(body.title, "A title"),
      body: typeof body.body === "string" ? body.body : "",
      domains: typeof body.domains === "string" ? body.domains.split(",") : [],
      disclosure: disclosureOf(body.disclosure) ?? requireMe().disclosure,
      timestampMs: Date.now(),
      knownKeys: knownKeys(),
      evenWhileRestoring: body.evenWhileRestoring === true,
    });
    noteOwnPost(signed.id);
    const sent = await publishSigned(forum, signed.post, signed.wire);
    postedWithMedia(forum, ids, signed);
    return sent;
  },
  "/api/reply": async (body) => {
    requireMe();
    const forum = forumOf(body.forum);
    const ids = attachmentIds(body.attachments);
    const signed = await signForAccount({
      ...mediaForPost(forum, ids),
      kind: "reply",
      forum,
      body: text(body.body, "A comment"),
      root: text(body.root, "The topic"),
      parent: text(body.parent, "The comment it answers"),
      disclosure: disclosureOf(body.disclosure) ?? requireMe().disclosure,
      timestampMs: Date.now(),
      knownKeys: knownKeys(),
      evenWhileRestoring: body.evenWhileRestoring === true,
    });
    noteOwnPost(signed.id);
    const sent = await publishSigned(forum, signed.post, signed.wire);
    postedWithMedia(forum, ids, signed);
    return sent;
  },
};

async function handle(request: IncomingMessage, response: ServerResponse) {
  const url = new URL(request.url ?? "/", "http://127.0.0.1");
  if (request.method === "GET" && serveAsset(url.pathname, response)) return;
  // Lets the app check this server holds its token before handing the token over.
  if (request.method === "GET" && url.pathname === "/hello") {
    const nonce = url.searchParams.get("nonce") ?? "";
    if (!tokenReady || !/^[0-9a-f]{32}$/.test(nonce)) {
      send(response, 400, { error: "Not ready." });
      return;
    }
    send(response, 200, { proof: createHmac("sha256", token).update(nonce).digest("hex") });
    return;
  }
  if (!tokenReady) {
    send(response, 503, { error: "This phone did not prepare an access token." });
    return;
  }
  if (!authorized(request)) {
    send(response, 401, { error: "This phone did not authorize that request." });
    return;
  }
  if (request.method === "GET" && (url.pathname === "/" || url.pathname === "/phone.html")) {
    const page = readFileSync(htmlPath, "utf8").replaceAll("__FORUMER_TOKEN__", token);
    send(response, 200, page, "text/html; charset=utf-8");
    return;
  }
  // Binary in and out: a picture or video to attach, and an opened one.
  if (request.method === "POST" && url.pathname === "/api/media/attach") {
    requireMe();
    const bytes = await readRaw(request, MAX_VIDEO_BYTES + 1);
    send(response, 200, attach(forumOf(url.searchParams.get("forum") ?? undefined), new Uint8Array(bytes)));
    return;
  }
  if (request.method === "GET" && url.pathname === "/api/media/file") {
    requireMe();
    const m = mediaWhere(url);
    const file = mediaFile(m.forum, m.post, m.index);
    response.writeHead(200, {
      "content-type": file.mime,
      "content-length": String(statSync(file.path).size),
      "cache-control": "no-store",
      "x-content-type-options": "nosniff",
    });
    createReadStream(file.path).pipe(response);
    return;
  }
  const route = request.method === "GET" ? getRoutes[url.pathname] : request.method === "POST" ? postRoutes[url.pathname] : undefined;
  if (!route) {
    send(response, 404, { error: "Not found." });
    return;
  }
  const body = request.method === "POST" ? await readJson(request) : {};
  send(response, 200, await route(body, url));
}

const server = createServer((request, response) => {
  handle(request, response).catch((error: unknown) => {
    const message = error instanceof Error ? error.message : "The phone could not finish that.";
    const status = error instanceof ForumerError ? error.status : 500;
    if (!response.headersSent) send(response, status, { error: message });
    else response.end();
  });
});

server.on("clientError", (_error, socket) => {
  socket.destroy();
});
server.on("error", (error) => {
  console.error(error);
});

async function main() {
  await openAccounts(accountsDir);
  initMedia(filesDir);
  restoreSnapshot();
  setInterval(saveSnapshot, 10_000).unref?.();
  setInterval(tickAccount, 10_000).unref?.();
  process.on("SIGTERM", () => {
    saveSnapshot();
    process.exit(0);
  });
  server.listen(port, "127.0.0.1", () => {
    console.log(`Forumer listening on ${port}`);
    void startForumSync();
  });
}

main().catch((error: unknown) => {
  console.error("Forumer could not start", error instanceof Error ? error.message : "");
  process.exit(1);
});
