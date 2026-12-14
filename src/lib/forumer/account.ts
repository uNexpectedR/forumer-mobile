// The phone's Forumer account, held by the engine (native/session.cpp).
// Nothing secret comes back here except the recovery phrase right after
// creating an account, and an invite link when the user asks to share one.

import { asEnginePost, postFromEngine, postToEngine } from "./bind.ts";
import { base64ToBytes, bytesToBase64, toHex } from "./bytes.ts";
import { call, callAsync } from "./engine-node.ts";
import type { Disclosure, ForumerPost } from "./types.ts";

export type Policy = "keep" | "manual" | "auto";

export type ForumInfo = { id: string; name: string; topic: string; joinedMs: number };

export type Me = {
  id: string;
  label: string;
  policy: Policy;
  disclosure: Disclosure;
  alias: string;
  persona: string;
  personaKeyHex: string;
  followed: string[];
  forums: ForumInfo[];
  restoring: boolean;
  restoredAtMs: number;
};

export type Accounts = {
  accounts: { id: string; label: string }[];
  selected: string;
  unlocked: string;
};

function me(result: Record<string, unknown>): Me {
  return result.me as Me;
}

export async function openAccounts(dir: string): Promise<Accounts> {
  return (await callAsync("session.open", { dir })) as unknown as Accounts;
}

export function accounts(): Accounts {
  return call("session.accounts") as unknown as Accounts;
}

export async function createAccount(label: string, password: string): Promise<{ me: Me; phrase: string }> {
  const result = await callAsync("session.create", { label, password });
  return { me: me(result), phrase: String(result.phrase) };
}

export async function unlockAccount(id: string, password: string): Promise<Me> {
  return me(await callAsync("session.unlock", { id, password }));
}

export async function restoreAccount(phrase: string, label: string, password: string, knownKeys: string[]): Promise<Me> {
  return me(await callAsync("session.restore", { phrase, label, password, knownKeys }));
}

export async function changePassword(oldPassword: string, newPassword: string): Promise<Me> {
  return me(await callAsync("session.changePassword", { oldPassword, newPassword }));
}

export function lockAccount(): Accounts {
  return call("session.lock") as unknown as Accounts;
}

export function currentAccount(): Me | null {
  try {
    return me(call("session.me"));
  } catch {
    return null;
  }
}

export function updateSettings(changes: { policy?: Policy; disclosure?: Disclosure; alias?: string; label?: string }): Me {
  return me(call("session.settings", changes));
}

export function rotatePersona(): Me {
  return me(call("session.rotate"));
}

export function followDomain(domain: string, on: boolean): Me {
  return me(call("session.follow", { domain, on }));
}

export function ownKeys(): string[] {
  const result = call("session.ownKeys");
  return Array.isArray(result.keys) ? (result.keys as string[]) : [];
}

export function noteKeys(keys: string[]): Me {
  return me(call("session.noteKeys", { keys }));
}

export function finishRestore(): Me {
  return me(call("session.finishRestore"));
}

export type PrivateFile = "mutes" | "read" | "own" | "media";

export function loadPrivate(name: PrivateFile): string {
  return String(call("session.loadPrivate", { name }).text ?? "");
}

export function savePrivate(name: PrivateFile, text: string): void {
  call("session.savePrivate", { name, text });
}

export type MediaRefInput = { cid: string; mime: string; size: number; sha256: string };

export type SignedForNetwork = {
  post: ForumerPost;
  wire: Uint8Array;
  id: string;
  author: string;
  me: Me;
  /** Each picture's preview, sealed and signed, in the pieces it is sent as. */
  previewWires: { index: number; parts: Uint8Array[] }[];
};

export async function signForAccount(input: {
  kind: "post" | "reply";
  forum: string;
  title?: string;
  body: string;
  domains?: string[];
  root?: string;
  parent?: string;
  disclosure: Disclosure;
  timestampMs: number;
  knownKeys: string[];
  evenWhileRestoring?: boolean;
  media?: MediaRefInput[];
  previews?: { index: number; jpegBase64: string }[];
}): Promise<SignedForNetwork> {
  const result = await callAsync("session.sign", input);
  const previewWires = Array.isArray(result.previewWires)
    ? (result.previewWires as { index: number; parts: string[] }[]).map((w) => ({
        index: Number(w.index),
        parts: (Array.isArray(w.parts) ? w.parts : []).map((p) => base64ToBytes(String(p))),
      }))
    : [];
  return {
    previewWires,
    post: postFromEngine(asEnginePost(result.post)),
    wire: base64ToBytes(String(result.wireBase64)),
    id: String(result.id),
    author: String(result.author),
    me: me(result),
  };
}

export function createForum(name: string): { me: Me; forum: ForumInfo } {
  const result = call("session.forumCreate", { name, nowMs: Date.now() });
  return { me: me(result), forum: result.forum as ForumInfo };
}

export function joinForum(key: string, name: string): { me: Me; forum: ForumInfo; already: boolean } {
  const result = call("session.forumJoin", { key, name, nowMs: Date.now() });
  return { me: me(result), forum: result.forum as ForumInfo, already: result.already === true };
}

export function leaveForum(id: string): Me {
  return me(call("session.forumLeave", { id }));
}

export function forumInvite(id: string): string {
  return String(call("session.forumInvite", { id }).link);
}

/** Seal a wire message for a private forum's topic. */
export function sealForForum(id: string, payload: Uint8Array): Uint8Array {
  return base64ToBytes(String(call("session.forumSeal", { id, wireBase64: bytesToBase64(payload) }).wireBase64));
}

/** Open a message from a private forum's topic; null if it isn't that forum's. */
export function openForForum(id: string, sealed: Uint8Array): Uint8Array | null {
  try {
    return base64ToBytes(String(call("session.forumOpen", { id, wireBase64: bytesToBase64(sealed) }).wireBase64));
  } catch {
    return null;
  }
}

/** A complete preview, checked against its author's signature; the JPEG, or null. */
export function openPreview(post: ForumerPost, index: number, blob: Uint8Array, signatureHex: string): Uint8Array | null {
  try {
    const result = call("session.previewOpen", {
      post: postToEngine(post),
      index,
      blobBase64: bytesToBase64(blob),
      signatureHex,
    });
    return base64ToBytes(String(result.jpegBase64));
  } catch {
    return null;
  }
}

export function mediaAskWire(cid: string): Uint8Array | null {
  try {
    return base64ToBytes(String(call("session.mediaAsk", { cid }).wireBase64));
  } catch {
    return null;
  }
}

/** Seal a picture or video (a file) for upload; the blob is written to outPath. */
export async function sealMedia(forum: string, mime: string, inPath: string, outPath: string): Promise<{ size: number; sha256: string; blobSize: number }> {
  const result = await callAsync("session.mediaSeal", { forum, mime, inPath, outPath });
  return { size: Number(result.size), sha256: String(result.sha256), blobSize: Number(result.blobSize) };
}

/** Open a blob fetched for attachment `index` of a post; the file is written to outPath. */
export async function openMedia(post: ForumerPost, index: number, inPath: string, outPath: string): Promise<{ mime: string; size: number }> {
  const result = await callAsync("session.mediaOpen", { post: postToEngine(post), index, inPath, outPath });
  return { mime: String(result.mime), size: Number(result.size) };
}

export function mediaHereWire(cid: string, peer: string, addrs: string[]): Uint8Array | null {
  try {
    return base64ToBytes(String(call("session.mediaHere", { cid, peer, addrs }).wireBase64));
  } catch {
    return null;
  }
}

export function keyHex(key: Uint8Array): string {
  return toHex(key);
}
