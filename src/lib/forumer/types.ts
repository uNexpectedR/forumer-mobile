export type Disclosure = "persona" | "alias" | "anonymous";
export type PostKind = "post" | "reply";

export type MediaRef = {
  cid: string;
  mime: string;
  size: number;
  sha256: string;
};

export type ForumerPost = {
  version: number;
  kind: PostKind;
  forum: string;
  root: string;
  parent: string;
  title: string;
  body: string;
  domains: string[];
  media: MediaRef[];
  timestampMs: number;
  publicKey: Uint8Array;
  disclosure: Disclosure;
  alias: string;
  showFingerprint: boolean;
  powBits: number;
  nonce: Uint8Array;
  signature: Uint8Array;
  id: string;
};

export type FeedMedia = {
  mime: string;
  size: number;
  /** A preview of this image has arrived and can be fetched. */
  preview: boolean;
};

export type FeedTopic = {
  id: string;
  title: string;
  body: string;
  author: string;
  /** The signing persona's fingerprint, "" for anonymous posts (one-time keys). */
  persona?: string;
  /** Signed by one of this account's personas. */
  mine?: boolean;
  domains: string[];
  media?: FeedMedia[];
  timestampMs: number;
};

export type FeedReply = {
  id: string;
  root: string;
  parent: string;
  body: string;
  author: string;
  persona?: string;
  mine?: boolean;
  media?: FeedMedia[];
  timestampMs: number;
};

export type StoreArchive = {
  state: "asking" | "done" | "empty" | "unreachable";
  messages: number;
  posts: number;
  peer: string;
  error?: string;
};

export type FeedResponse = {
  forum?: string;
  status: "ok" | "empty" | "unreachable";
  error?: string;
  syncing?: boolean;
  archive?: StoreArchive;
  fetchedAt: number;
  topics: FeedTopic[];
  replies: FeedReply[];
};

export type SignedReply = {
  id: string;
  author: string;
  wire: Uint8Array;
  post: ForumerPost;
};

export type SealInput = {
  timestampMs: number;
  seed: Uint8Array;
  disclosure?: Disclosure;
  alias?: string;
  showFingerprint?: boolean;
  powBits?: number;
  nonceStart?: Uint8Array;
  yieldEvery?: number;
  onTried?: (tried: number) => void;
};

export type SignReplyInput = SealInput & {
  body: string;
  root: string;
  parent: string;
};

export type SignTopicInput = SealInput & {
  title: string;
  body?: string;
  domains?: string[];
};

export type ProtocolConstants = {
  contentTopic: string;
  forum: string;
  clusterId: number;
  shardId: number;
  pubsubTopic: string;
  liveWindowMs: number;
  historySpanMs: number;
  maxDigestIds: number;
  maxAnswer: number;
  shortIdLength: number;
  maxClockSkewMs: number;
  maxPayload: number;
  floodWindowMs: number;
  maxTopics: number;
  maxReplies: number;
  dayMs: number;
  maxTopicsPerArrival: number;
  maxRepliesPerArrival: number;
  maxTopicsPerDay: number;
  maxRepliesPerDay: number;
  newKeyPerMinute: number;
  newKeyBurst: number;
  powPriority: number;
  priorityPerMinute: number;
  priorityBurst: number;
  powPersona: number;
  powAnonymous: number;
  maxBodyBytes: number;
  maxFutureMs: number;
};

export type HeldSummary = { id: string; timestampMs: number };

export type DigestFields = {
  since: number;
  until: number;
  have: string[];
  oldest: number;
};
