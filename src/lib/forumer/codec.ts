export { ForumerError } from "./errors.ts";
export { base64ToBytes, bytesToBase64, fromHex, toHex } from "./bytes.ts";
export type {
  Disclosure,
  FeedMedia,
  FeedReply,
  FeedResponse,
  FeedTopic,
  ForumerPost,
  PostKind,
  SignedReply,
  SignReplyInput,
  SignTopicInput,
  StoreArchive,
} from "./types.ts";
export {
  acceptTimestamp,
  authorDisplay,
  canonicalJson,
  decodePayload,
  encodeDigest,
  encodeRange,
  encodeWire,
  fingerprint,
  historyWindowStart,
  listsUnknown,
  makeDigest,
  missingFrom,
  normalizeDomains,
  parseWire,
  placementProblem,
  protocolConstants,
  publicKeyFromSeed,
  signBytes,
  signPersonaReply,
  signPersonaTopic,
  toBase64Url,
  toFeedReply,
  toFeedTopic,
  verifyPost,
  withinLimit,
  workBits,
} from "./bind.ts";

import { protocolConstants } from "./bind.ts";

const protocol = protocolConstants();

export const CONTENT_TOPIC = protocol.contentTopic;
export const CLUSTER_ID = protocol.clusterId;
export const SHARD_ID = protocol.shardId;
export const PUBSUB_TOPIC = protocol.pubsubTopic;
export const FORUM = protocol.forum;
export const PERSONA_POW_BITS = protocol.powPersona;
export const ANONYMOUS_POW_BITS = protocol.powAnonymous;
export const MAX_BODY_BYTES = protocol.maxBodyBytes;
export const MAX_FUTURE_MS = protocol.maxFutureMs;
