import assert from "node:assert/strict";
import { createHash, createPrivateKey, sign } from "node:crypto";
import test from "node:test";
import {
  PUBSUB_TOPIC,
  authorDisplay,
  bytesToBase64,
  canonicalJson,
  fingerprint,
  fromHex,
  normalizeDomains,
  parseWire,
  placementProblem,
  protocolConstants,
  publicKeyFromSeed,
  signBytes,
  signPersonaReply,
  signPersonaTopic,
  toBase64Url,
  verifyPost,
  workBits,
  type ForumerPost,
} from "../src/lib/forumer/codec.ts";
import { parseSigningProfile, serializeSigningProfile } from "../src/lib/forumer/profile.ts";

const RFC_SEED = fromHex("9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60");
const RFC_PUBLIC = "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a";
const RFC_SIG =
  "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b";

test("hashes and signs the way Forumer's libsodium wrappers do", () => {
  assert.equal(Buffer.from(publicKeyFromSeed(RFC_SEED)).toString("hex"), RFC_PUBLIC);
  assert.equal(Buffer.from(signBytes(RFC_SEED, new Uint8Array())).toString("hex"), RFC_SIG);

  const seed = fromHex("11".repeat(32));
  const message = Buffer.from("canonical-bytes");
  const fromEngine = Buffer.from(signBytes(seed, message));
  const key = createPrivateKey({
    key: Buffer.concat([Buffer.from("302e020100300506032b657004220420", "hex"), Buffer.from(seed)]),
    format: "der",
    type: "pkcs8",
  });
  assert.equal(sign(null, message, key).equals(fromEngine), true);
});

test("puts a persona reply on the Forumer content topic's shard", () => {
  const digest = createHash("sha256").update("forumer3").digest();
  assert.equal(digest.readBigUInt64BE(24) % 8n, 4n);
  assert.equal(PUBSUB_TOPIC, "/waku/2/rs/3/4");
});

test("canonical JSON matches nlohmann key order and escaping", async () => {
  const seed = fromHex("22".repeat(32));
  const publicKey = publicKeyFromSeed(seed);
  const root = "ab".repeat(16);
  const signed = await signPersonaReply({
    body: 'say "hi" café',
    root,
    parent: root,
    timestampMs: 1_700_000_000_000,
    seed,
    powBits: 0,
    nonceStart: fromHex("0102030405060708"),
  });
  const expected =
    `{"alias":"","body":"say \\"hi\\" café","disc":"persona","domains":[],"forum":"public","fp":true,"kind":"reply","media":[],"parent":"${root}","pk":"${toBase64Url(publicKey)}","pow":0,"root":"${root}","title":"","ts":1700000000000,"v":1}`;
  assert.equal(canonicalJson(signed.post), expected);
  assert.equal(Buffer.from(publicKey).toString("base64url"), toBase64Url(publicKey));
  assert.match(fingerprint(publicKey), /^fr:[0-9A-HJKMNP-TV-Z]{4}-[0-9A-HJKMNP-TV-Z]{4}$/);
  assert.equal(authorDisplay(signed.post), fingerprint(publicKey));
});

test("a signed comment verifies, and a changed body does not", async () => {
  const seed = fromHex("33".repeat(32));
  const root = "cd".repeat(16);
  const signed = await signPersonaReply({
    body: "See you at the circle.",
    root,
    parent: root,
    timestampMs: 1_700_000_000_000,
    seed,
    powBits: 8,
  });
  assert.equal(signed.id.length, 32);
  assert.ok(workBits(signed.post) >= 8);
  verifyPost(signed.post, 8);
  const wire = JSON.parse(new TextDecoder().decode(signed.wire)) as { env: string; t: string; v: number };
  assert.deepEqual(Object.keys(wire), ["env", "t", "v"]);
  assert.equal(wire.t, "post");
  assert.equal(wire.v, 1);
  const roundTrip = parseWire(signed.wire);
  verifyPost(roundTrip, 8);
  assert.equal(bytesToBase64(signed.wire).length > 0, true);

  const tampered: ForumerPost = { ...signed.post, body: "See you at the circle!" };
  assert.throws(() => verifyPost(tampered, 8), /proof-of-work/i);
  const badSig = new Uint8Array(signed.post.signature);
  badSig[0] = (badSig[0] ?? 0) ^ 0xff;
  assert.throws(() => verifyPost({ ...signed.post, signature: badSig }, 8), /signature/i);
  assert.throws(() => verifyPost(signed.post, 16), /proof-of-work/i);
});

test("a name keeps the persona key; anonymous signs with a one-time key", async () => {
  const seed = fromHex("44".repeat(32));
  const root = "ef".repeat(16);
  const named = await signPersonaReply({
    body: "hello",
    root,
    parent: root,
    timestampMs: 1_700_000_000_000,
    seed,
    powBits: 0,
    disclosure: "alias",
    alias: "Ada",
    showFingerprint: true,
  });
  verifyPost(named.post, 0);
  assert.equal(named.post.disclosure, "alias");
  assert.equal(named.author, `Ada · ${fingerprint(named.post.publicKey)}`);

  const hidden = await signPersonaReply({
    body: "hello",
    root,
    parent: root,
    timestampMs: 1_700_000_000_000,
    seed,
    powBits: 0,
    disclosure: "anonymous",
  });
  assert.equal(hidden.post.disclosure, "anonymous");
  assert.equal(hidden.post.alias, "");
  assert.equal(hidden.post.showFingerprint, false);
  assert.equal(hidden.author, "Anonymous");
  assert.equal(hidden.post.publicKey.length, named.post.publicKey.length);
  assert.throws(() => verifyPost(hidden.post), /proof-of-work/i);

  // Forumer review F1: an anonymous post can't be linked to the persona or
  // to another anonymous post from the same phone.
  assert.equal(Buffer.from(named.post.publicKey).toString("hex"), Buffer.from(publicKeyFromSeed(seed)).toString("hex"));
  assert.notEqual(Buffer.from(hidden.post.publicKey).toString("hex"), Buffer.from(publicKeyFromSeed(seed)).toString("hex"));
  const again = await signPersonaReply({
    body: "hello",
    root,
    parent: root,
    timestampMs: 1_700_000_000_000,
    seed,
    powBits: 0,
    disclosure: "anonymous",
  });
  assert.notEqual(Buffer.from(again.post.publicKey).toString("hex"), Buffer.from(hidden.post.publicKey).toString("hex"));
});

test("exposes Forumer 0.3.0's flood lanes and first-post work", () => {
  const limits = protocolConstants();
  assert.equal(limits.powPriority, 18);
  assert.ok(limits.powPriority > limits.powPersona && limits.powPriority < limits.powAnonymous);
  assert.equal(limits.maxTopicsPerDay, 40);
  assert.equal(limits.maxRepliesPerDay, 240);
  assert.equal(limits.maxRepliesPerArrival, 2 * limits.maxReplies);
});

test("a saved signing key still loads, and a chosen name is kept", () => {
  const seed = "ab".repeat(32);
  const legacy = parseSigningProfile(seed);
  assert.equal(legacy?.disclosure, "persona");
  assert.equal(legacy?.seed, seed);
  const saved = serializeSigningProfile({
    seed,
    disclosure: "alias",
    alias: "Ada",
    showFingerprint: false,
  });
  assert.deepEqual(parseSigningProfile(saved), {
    seed,
    disclosure: "alias",
    alias: "Ada",
    showFingerprint: false,
  });
  assert.equal(parseSigningProfile("not-a-key"), null);
});

test("a signed topic verifies and lands in general when no domain is given", async () => {
  const seed = fromHex("55".repeat(32));
  const signed = await signPersonaTopic({
    title: "Hello forum",
    body: "Opening note",
    domains: ["Privacy", "x"],
    timestampMs: 1_700_000_000_000,
    seed,
    powBits: 0,
    nonceStart: fromHex("0102030405060708"),
  });
  verifyPost(signed.post, 0);
  assert.equal(signed.post.kind, "post");
  assert.deepEqual(signed.post.domains, ["privacy"]);
  assert.equal(signed.post.root, "");
  assert.equal(signed.post.parent, "");
  const again = parseWire(signed.wire);
  verifyPost(again, 0);
  assert.equal(again.title, "Hello forum");
});

test("posts parse on a Node built without ICU, and bad UTF-8 is still refused", async () => {
  const signed = await signPersonaTopic({
    title: "Žurka — ćao",
    domains: ["general"],
    timestampMs: 1_700_000_000_000,
    seed: fromHex("66".repeat(32)),
    powBits: 0,
    nonceStart: fromHex("0102030405060708"),
  });
  const Original = globalThis.TextDecoder;
  class NoIcuDecoder extends Original {
    constructor(label?: string, options?: TextDecoderOptions) {
      if (options?.fatal) throw new TypeError('"fatal" option is not supported on Node.js compiled without ICU');
      super(label, options);
    }
  }
  globalThis.TextDecoder = NoIcuDecoder as typeof TextDecoder;
  try {
    assert.equal(parseWire(signed.wire).title, "Žurka — ćao");
    const broken = new Uint8Array([...signed.wire.slice(0, 20), 0xc3, 0x28, ...signed.wire.slice(20)]);
    assert.throws(() => parseWire(broken), /not a Forumer post/);
  } finally {
    globalThis.TextDecoder = Original;
  }
});

test("rejects a reply nested deeper than Forumer allows", () => {
  const topic = postStub("aa".repeat(16), "post", "", "");
  const level1 = postStub("bb".repeat(16), "reply", topic.id, topic.id);
  const level2 = postStub("cc".repeat(16), "reply", topic.id, level1.id);
  const underTopic = postStub("dd".repeat(16), "reply", topic.id, topic.id);
  const tooDeep = postStub("ee".repeat(16), "reply", topic.id, level2.id);
  assert.equal(placementProblem(underTopic, topic), null);
  assert.equal(placementProblem(level2, level1), null);
  assert.match(placementProblem(tooDeep, level2) ?? "", /two levels/);
  assert.equal(normalizeDomains(["Privacy", " privacy ", "Campus Life"]).join(","), "privacy,campus-life");
});

function postStub(id: string, kind: "post" | "reply", root: string, parent: string): ForumerPost {
  return {
    version: 1,
    kind,
    forum: "public",
    root,
    parent,
    title: kind === "post" ? "Hello" : "",
    body: "body",
    domains: kind === "post" ? ["general"] : [],
    media: [],
    timestampMs: 1,
    publicKey: new Uint8Array(32),
    disclosure: "persona",
    alias: "",
    showFingerprint: true,
    powBits: 16,
    nonce: new Uint8Array(8),
    signature: new Uint8Array(64),
    id,
  };
}
