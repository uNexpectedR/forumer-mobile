import { base64ToBytes, bytesToBase64, fromHex, toHex } from "./bytes.ts";
import { call, callAsync } from "./engine-node.ts";
import { ForumerError } from "./errors.ts";
import type {
  DigestFields,
  Disclosure,
  ForumerPost,
  HeldSummary,
  MediaRef,
  PostKind,
  ProtocolConstants,
  SignedReply,
  SignReplyInput,
  SignTopicInput,
} from "./types.ts";

type EnginePost = {
  version: number;
  kind: PostKind;
  forum: string;
  root: string;
  parent: string;
  title: string;
  body: string;
  domains: string[];
  media?: MediaRef[];
  timestampMs: number;
  publicKeyHex: string;
  disclosure: Disclosure;
  alias: string;
  showFingerprint: boolean;
  powBits: number;
  nonceHex: string;
  signatureHex: string;
  id: string;
};

const ID_HEX_LENGTH = 32;

export function asEnginePost(value: unknown): EnginePost {
  if (!value || typeof value !== "object") throw new ForumerError("That message is not a Forumer post.");
  return value as EnginePost;
}

export function postFromEngine(raw: EnginePost): ForumerPost {
  return {
    version: raw.version,
    kind: raw.kind,
    forum: raw.forum,
    root: raw.root,
    parent: raw.parent,
    title: raw.title,
    body: raw.body,
    domains: raw.domains,
    media: raw.media ?? [],
    timestampMs: raw.timestampMs,
    publicKey: fromHex(raw.publicKeyHex),
    disclosure: raw.disclosure,
    alias: raw.alias,
    showFingerprint: raw.showFingerprint,
    powBits: raw.powBits,
    nonce: fromHex(raw.nonceHex),
    signature: fromHex(raw.signatureHex),
    id: raw.id,
  };
}

export function postToEngine(post: ForumerPost): EnginePost {
  return {
    version: post.version,
    kind: post.kind,
    forum: post.forum,
    root: post.root,
    parent: post.parent,
    title: post.title,
    body: post.body,
    domains: post.domains,
    media: post.media,
    timestampMs: post.timestampMs,
    publicKeyHex: toHex(post.publicKey),
    disclosure: post.disclosure,
    alias: post.alias,
    showFingerprint: post.showFingerprint,
    powBits: post.powBits,
    nonceHex: toHex(post.nonce),
    signatureHex: toHex(post.signature),
    id: post.id,
  };
}

function byteLength(text: string): number {
  return new TextEncoder().encode(text).length;
}

function isLowerHex(value: string, size: number): boolean {
  return value.length === size && /^[0-9a-f]+$/.test(value);
}

let cached: ProtocolConstants | null = null;

export function protocolConstants(): ProtocolConstants {
  if (!cached) cached = call("constants") as unknown as ProtocolConstants;
  return cached;
}

export function publicKeyFromSeed(seed: Uint8Array): Uint8Array {
  const result = call("publicKey", { seedHex: toHex(seed) });
  return fromHex(String(result.publicKeyHex));
}

export function fingerprint(publicKey: Uint8Array): string {
  return String(call("fingerprint", { publicKeyHex: toHex(publicKey) }).fingerprint);
}

export function toBase64Url(bytes: Uint8Array): string {
  return String(call("base64url", { hex: toHex(bytes) }).text);
}

export function signBytes(seed: Uint8Array, message: Uint8Array): Uint8Array {
  const result = call("signMessage", { seedHex: toHex(seed), messageHex: toHex(message) });
  return fromHex(String(result.signatureHex));
}

export function authorDisplay(post: Pick<ForumerPost, "publicKey" | "disclosure" | "alias" | "showFingerprint">): string {
  return String(
    call("author", {
      publicKeyHex: toHex(post.publicKey),
      disclosure: post.disclosure,
      alias: post.alias,
      showFingerprint: post.showFingerprint,
    }).author,
  );
}

export function canonicalJson(post: ForumerPost): string {
  return String(call("canonical", { post: postToEngine(post) }).canonical);
}

export function verifyPost(post: ForumerPost, minPowBits?: number): void {
  call("verify", {
    post: postToEngine(post),
    ...(minPowBits === undefined ? {} : { minPow: minPowBits }),
  });
}

export function workBits(post: ForumerPost): number {
  return Number(call("workBits", { post: postToEngine(post) }).bits);
}

export function parseWire(bytes: Uint8Array): ForumerPost {
  return postFromEngine(asEnginePost(call("parseWire", { wireBase64: bytesToBase64(bytes) }).post));
}

export function encodeWire(post: ForumerPost): Uint8Array {
  return base64ToBytes(String(call("encodeWire", { post: postToEngine(post) }).wireBase64));
}

export function placementProblem(reply: ForumerPost, parent: ForumerPost | undefined): string | null {
  const result = call("placement", {
    reply: { kind: reply.kind, forum: reply.forum, root: reply.root, parent: reply.parent, id: reply.id },
    parent: parent
      ? { kind: parent.kind, forum: parent.forum, root: parent.root, parent: parent.parent, id: parent.id }
      : null,
  });
  if (result.placement === "ok") return null;
  if (result.placement === "tooDeep") return "Forumer only nests comments two levels deep.";
  return "That comment's parent is in another thread.";
}

export function normalizeDomains(raw: string[]): string[] {
  const result = call("normalizeDomains", { domains: raw });
  return Array.isArray(result.domains) ? result.domains.filter((item): item is string => typeof item === "string") : [];
}

export function acceptTimestamp(postMs: number, nowMs: number): boolean {
  return call("acceptTimestamp", { postMs, nowMs }).accepted === true;
}

export function withinLimit(kind: PostKind, count: number): boolean {
  return call("withinLimit", { kind, count }).allowed === true;
}

export function makeDigest(held: HeldSummary[], since: number, until = 0): DigestFields {
  const result = call("makeDigest", { held, since, until });
  return {
    since: Number(result.since),
    until: Number(result.until),
    have: Array.isArray(result.have) ? result.have.filter((item): item is string => typeof item === "string") : [],
    oldest: Number(result.oldest ?? 0),
  };
}

export function missingFrom(digest: DigestFields, held: HeldSummary[]): string[] {
  const result = call("missingFrom", { since: digest.since, until: digest.until, have: digest.have, held });
  return Array.isArray(result.ids) ? result.ids.filter((item): item is string => typeof item === "string") : [];
}

export function listsUnknown(digest: DigestFields, held: HeldSummary[]): boolean {
  return call("listsUnknown", { since: digest.since, until: digest.until, have: digest.have, held }).unknown === true;
}

export function historyWindowStart(floorMs: number, targetMs: number, held: HeldSummary[]): number {
  return Number(call("historyStart", { floorMs, targetMs, held }).since);
}

export function encodeDigest(digest: DigestFields & { oldest?: number }): Uint8Array {
  return base64ToBytes(
    String(call("encodeDigest", { since: digest.since, until: digest.until, have: digest.have, oldest: digest.oldest ?? 0, range: false }).wireBase64),
  );
}

export function encodeRange(digest: DigestFields): Uint8Array {
  return base64ToBytes(
    String(call("encodeDigest", { since: digest.since, until: digest.until, have: digest.have, oldest: 0, range: true }).wireBase64),
  );
}

export type PreviewPart = {
  postId: string;
  index: number;
  part: number;
  parts: number;
  signatureHex: string;
  data: Uint8Array;
};

export type DecodedWire =
  | { type: "post"; post: ForumerPost }
  | { type: "digest" | "range"; digest: DigestFields }
  | { type: "preview"; preview: PreviewPart }
  | { type: "mask"; cid: string }
  | { type: "mhere"; cid: string; peer: string; addrs: string[] };

export function decodePayload(bytes: Uint8Array): DecodedWire | null {
  try {
    const result = call("decode", { wireBase64: bytesToBase64(bytes) });
    if (result.type === "post") return { type: "post", post: postFromEngine(asEnginePost(result.post)) };
    if (result.type === "preview") {
      return {
        type: "preview",
        preview: {
          postId: String(result.postId),
          index: Number(result.index),
          part: Number(result.part),
          parts: Number(result.parts),
          signatureHex: String(result.signatureHex),
          data: base64ToBytes(String(result.dataBase64)),
        },
      };
    }
    if (result.type === "mask") return { type: "mask", cid: String(result.cid) };
    if (result.type === "mhere") {
      const addrs = Array.isArray(result.addrs) ? result.addrs.filter((a): a is string => typeof a === "string") : [];
      return { type: "mhere", cid: String(result.cid), peer: String(result.peer ?? ""), addrs: addrs.slice(0, 8) };
    }
    if (result.type === "digest" || result.type === "range") {
      return {
        type: result.type,
        digest: {
          since: Number(result.since),
          until: Number(result.until ?? 0),
          have: Array.isArray(result.have) ? result.have.filter((item): item is string => typeof item === "string") : [],
          oldest: Number(result.oldest ?? 0),
        },
      };
    }
    return null;
  } catch {
    return null;
  }
}

function presentation(input: { disclosure?: Disclosure; alias?: string; showFingerprint?: boolean }): void {
  const disclosure = input.disclosure ?? "persona";
  if (disclosure === "alias") {
    const name = (input.alias ?? "").trim();
    if (!name || byteLength(name) > 32) throw new ForumerError("That name is empty or longer than Forumer allows.");
  }
}

async function seal(input: Record<string, unknown>): Promise<SignedReply> {
  const result = await callAsync("sign", input);
  const post = postFromEngine(asEnginePost(result.post));
  return {
    id: String(result.id || post.id),
    author: String(result.author || ""),
    wire: base64ToBytes(String(result.wireBase64)),
    post,
  };
}

export async function signPersonaReply(input: SignReplyInput): Promise<SignedReply> {
  const body = input.body.trim();
  if (!body) throw new ForumerError("Write a comment.");
  const limits = protocolConstants();
  if (byteLength(body) > limits.maxBodyBytes) throw new ForumerError("That comment is over Forumer's size limit.");
  if (!isLowerHex(input.root, ID_HEX_LENGTH) || !isLowerHex(input.parent, ID_HEX_LENGTH)) {
    throw new ForumerError("A comment has to name the topic it answers.");
  }
  presentation(input);
  return seal({
    kind: "reply",
    body,
    root: input.root,
    parent: input.parent,
    timestampMs: input.timestampMs,
    seedHex: toHex(input.seed),
    disclosure: input.disclosure ?? "persona",
    alias: input.alias ?? "",
    ...(input.powBits === undefined ? {} : { powBits: input.powBits }),
  });
}

export async function signPersonaTopic(input: SignTopicInput): Promise<SignedReply> {
  const title = input.title.trim();
  if (!title) throw new ForumerError("A topic needs a title.");
  if (byteLength(title) > 200) throw new ForumerError("That title is over Forumer's size limit.");
  const body = (input.body ?? "").trim();
  const limits = protocolConstants();
  if (byteLength(body) > limits.maxBodyBytes) throw new ForumerError("That topic is over Forumer's size limit.");
  presentation(input);
  return seal({
    kind: "post",
    title,
    body,
    domains: input.domains && input.domains.length > 0 ? input.domains : ["general"],
    timestampMs: input.timestampMs,
    seedHex: toHex(input.seed),
    disclosure: input.disclosure ?? "persona",
    alias: input.alias ?? "",
    ...(input.powBits === undefined ? {} : { powBits: input.powBits }),
  });
}

export function toFeedTopic(post: ForumerPost) {
  return {
    id: post.id,
    title: post.title,
    body: post.body,
    author: authorDisplay(post),
    domains: post.domains,
    timestampMs: post.timestampMs,
  };
}

export function toFeedReply(post: ForumerPost) {
  return {
    id: post.id,
    root: post.root,
    parent: post.parent,
    body: post.body,
    author: authorDisplay(post),
    timestampMs: post.timestampMs,
  };
}
