#include "bridge.h"
#include "bridge_internal.h"

#include <sodium.h>

#include <nlohmann/json.hpp>

#include <cstring>
#include <exception>
#include <optional>
#include <string>
#include <vector>

#include "forumer_core/crypto.h"
#include "forumer_core/flood.h"
#include "forumer_core/identity.h"
#include "forumer_core/post.h"
#include "forumer_core/sync.h"
#include "forumer_core/thread.h"

namespace forumer_bridge {
namespace detail {

using json = nlohmann::json;
using forumer::Bytes;
using forumer::PostSummary;
using forumer::SecretBytes;
namespace post = forumer::post;
namespace identity = forumer::identity;
namespace sync = forumer::sync;
namespace flood = forumer::flood;
namespace thread = forumer::thread;

// Same thresholds the Forumer desktop applies in forumer_backend.h.
constexpr int kPowBits = 16;
constexpr int kAnonymousPowBits = 20;

// Cluster 3 autoshard of /forumer/3/public/proto. The phone already publishes
// light push and store queries on this logos.dev topic.
constexpr const char* kPubsubTopic = "/waku/2/rs/3/4";

void ensureCrypto() {
    static const bool ready = forumer::crypto::initCrypto();
    (void)ready;
}

std::string fail(const std::string& error, int status) {
    return json{{"ok", false}, {"error", error}, {"status", status}}.dump();
}

std::string succeed(json body) {
    body["ok"] = true;
    return body.dump();
}

std::string b64(const uint8_t* data, size_t size) {
    const size_t need = sodium_base64_ENCODED_LEN(size, sodium_base64_VARIANT_ORIGINAL);
    std::string out(need, '\0');
    sodium_bin2base64(out.data(), out.size(), data, size, sodium_base64_VARIANT_ORIGINAL);
    out.resize(std::strlen(out.c_str()));
    return out;
}

std::string b64(const std::vector<uint8_t>& bytes) { return b64(bytes.data(), bytes.size()); }

bool unb64(const std::string& text, std::vector<uint8_t>& out) {
    // Image-preview pieces (mprev) are the largest messages, up to
    // sync::kMaxPreviewPayload bytes before base64.
    if (text.empty() || text.size() > 200'000) return false;
    out.assign(text.size(), 0);
    size_t len = 0;
    if (sodium_base642bin(out.data(), out.size(), text.data(), text.size(), nullptr, &len, nullptr,
                          sodium_base64_VARIANT_ORIGINAL) != 0) {
        return false;
    }
    out.resize(len);
    return true;
}

std::optional<Bytes> hexBytes(const json& value) {
    if (!value.is_string()) return std::nullopt;
    return forumer::fromHex(value.get<std::string>());
}

json postJson(const post::Post& p) {
    json media = json::array();
    for (const auto& item : p.content.media) {
        media.push_back({{"cid", item.cid},
                         {"mime", item.mime},
                         {"size", item.size},
                         {"sha256", item.sha256}});
    }
    return json{{"version", p.version},
                {"kind", p.content.kind == post::Kind::Post ? "post" : "reply"},
                {"forum", p.content.forum},
                {"root", p.content.root},
                {"parent", p.content.parent},
                {"title", p.content.title},
                {"body", p.content.body},
                {"domains", p.content.domains},
                {"media", media},
                {"timestampMs", p.content.timestampMs},
                {"publicKeyHex", forumer::toHex(p.publicKey)},
                {"disclosure", std::string(identity::toString(p.disclosure))},
                {"alias", p.alias},
                {"showFingerprint", p.showFingerprint},
                {"powBits", p.powBits},
                {"nonceHex", forumer::toHex(p.nonce)},
                {"signatureHex", forumer::toHex(p.signature)},
                {"id", p.id}};
}

std::optional<post::Post> postFrom(const json& doc) {
    if (!doc.is_object()) return std::nullopt;
    try {
        post::Post p;
        p.version = doc.value("version", 1);
        const std::string kind = doc.value("kind", "");
        if (kind == "post") p.content.kind = post::Kind::Post;
        else if (kind == "reply") p.content.kind = post::Kind::Reply;
        else return std::nullopt;
        p.content.forum = doc.value("forum", "");
        p.content.root = doc.value("root", "");
        p.content.parent = doc.value("parent", "");
        p.content.title = doc.value("title", "");
        p.content.body = doc.value("body", "");
        p.content.timestampMs = doc.value("timestampMs", static_cast<int64_t>(0));
        if (doc.contains("domains") && doc["domains"].is_array()) {
            for (const auto& domain : doc["domains"]) {
                if (!domain.is_string()) return std::nullopt;
                p.content.domains.push_back(domain.get<std::string>());
            }
        }
        if (doc.contains("media") && doc["media"].is_array()) {
            for (const auto& item : doc["media"]) {
                if (!item.is_object()) return std::nullopt;
                post::MediaRef media;
                media.cid = item.value("cid", "");
                media.mime = item.value("mime", "");
                media.size = item.value("size", static_cast<uint64_t>(0));
                media.sha256 = item.value("sha256", "");
                p.content.media.push_back(std::move(media));
            }
        }
        auto disclosure = identity::disclosureFrom(doc.value("disclosure", ""));
        if (!disclosure) return std::nullopt;
        p.disclosure = *disclosure;
        p.alias = doc.value("alias", "");
        p.showFingerprint = doc.value("showFingerprint", false);
        p.powBits = doc.value("powBits", 0);
        p.id = doc.value("id", "");
        auto pk = hexBytes(doc.value("publicKeyHex", json()));
        auto nonce = hexBytes(doc.value("nonceHex", json("")));
        auto sig = hexBytes(doc.value("signatureHex", json("")));
        if (!pk || !nonce || !sig) return std::nullopt;
        p.publicKey = std::move(*pk);
        p.nonce = std::move(*nonce);
        p.signature = std::move(*sig);
        return p;
    } catch (const json::exception&) {
        return std::nullopt;
    }
}

std::string canonicalOf(const post::Post& p) {
    json doc = json::parse(p.toJson());
    doc.erase("nonce");
    doc.erase("sig");
    doc.erase("id");
    return doc.dump();
}

std::optional<identity::Persona> personaFromSeed(const std::string& seedHex) {
    auto raw = forumer::fromHex(seedHex);
    if (!raw || raw->size() != forumer::crypto::kSeedBytes) return std::nullopt;
    SecretBytes seed(raw->data(), raw->size());
    auto keys = forumer::crypto::signingKeyPairFromSeed(seed);
    if (!keys) return std::nullopt;
    identity::Persona persona;
    persona.keys = std::move(*keys);
    return persona;
}

std::vector<PostSummary> summaries(const json& held) {
    std::vector<PostSummary> out;
    if (!held.is_array()) return out;
    out.reserve(held.size());
    for (const auto& item : held) {
        if (!item.is_object() || !item.contains("id") || !item["id"].is_string()) continue;
        if (!item.contains("timestampMs") || !item["timestampMs"].is_number_integer()) continue;
        out.push_back(PostSummary{item["id"].get<std::string>(), item["timestampMs"].get<int64_t>()});
    }
    return out;
}

post::Post sketch(const json& doc) {
    post::Post p;
    const std::string kind = doc.value("kind", "reply");
    p.content.kind = kind == "post" ? post::Kind::Post : post::Kind::Reply;
    p.content.forum = doc.value("forum", "");
    p.content.root = doc.value("root", "");
    p.content.parent = doc.value("parent", "");
    p.id = doc.value("id", "");
    return p;
}

int defaultPow(identity::Disclosure disclosure) {
    return disclosure == identity::Disclosure::Anonymous ? kAnonymousPowBits : kPowBits;
}

std::string constants() {
    return succeed(json{{"contentTopic", sync::contentTopic("public")},
                        {"forum", "public"},
                        {"clusterId", 3},
                        {"shardId", 4},
                        {"pubsubTopic", kPubsubTopic},
                        {"liveWindowMs", sync::kWindowMs},
                        {"historySpanMs", sync::kHistorySpanMs},
                        {"maxDigestIds", sync::kMaxDigestIds},
                        {"maxAnswer", sync::kMaxAnswer},
                        {"shortIdLength", sync::kShortIdLength},
                        {"maxClockSkewMs", sync::kMaxClockSkewMs},
                        {"maxPayload", sync::kMaxPayload},
                        {"floodWindowMs", flood::kWindowMs},
                        {"maxTopics", flood::kMaxTopics},
                        {"maxReplies", flood::kMaxReplies},
                        {"dayMs", flood::kDayMs},
                        {"maxTopicsPerArrival", flood::maxPerArrival(post::Kind::Post)},
                        {"maxRepliesPerArrival", flood::maxPerArrival(post::Kind::Reply)},
                        {"maxTopicsPerDay", flood::maxPerDay(post::Kind::Post)},
                        {"maxRepliesPerDay", flood::maxPerDay(post::Kind::Reply)},
                        {"newKeyPerMinute", flood::kNewKeyPerMinute},
                        {"newKeyBurst", flood::kNewKeyBurst},
                        {"powPriority", flood::kPriorityPowBits},
                        {"priorityPerMinute", flood::kPriorityPerMinute},
                        {"priorityBurst", flood::kPriorityBurst},
                        {"powPersona", kPowBits},
                        {"powAnonymous", kAnonymousPowBits},
                        {"maxBodyBytes", post::kMaxBody},
                        {"maxFutureMs", sync::kMaxClockSkewMs}});
}

std::string publicKey(const json& req) {
    auto persona = personaFromSeed(req.value("seedHex", ""));
    if (!persona) return fail("A persona seed is 32 bytes.");
    return succeed(json{{"publicKeyHex", forumer::toHex(persona->publicKey())}});
}

std::string fingerprintOf(const json& req) {
    auto key = hexBytes(req.value("publicKeyHex", json()));
    if (!key) return fail("That public key is not hex.");
    return succeed(json{{"fingerprint", identity::fingerprint(*key)}});
}

std::string base64Url(const json& req) {
    auto key = hexBytes(req.value("hex", json()));
    if (!key) return fail("That is not hex.");
    return succeed(json{{"text", forumer::toBase64Url(*key)}});
}

std::string signMessage(const json& req) {
    auto persona = personaFromSeed(req.value("seedHex", ""));
    auto message = hexBytes(req.value("messageHex", json("")));
    if (!persona || !message) return fail("That signature request is malformed.");
    const Bytes sig = persona->sign(*message);
    return succeed(json{{"signatureHex", forumer::toHex(sig)},
                        {"publicKeyHex", forumer::toHex(persona->publicKey())}});
}

std::string authorOf(const json& req) {
    auto key = hexBytes(req.value("publicKeyHex", json()));
    auto disclosure = identity::disclosureFrom(req.value("disclosure", ""));
    if (!key || !disclosure) return fail("That author is malformed.");
    post::Post p;
    p.publicKey = std::move(*key);
    p.disclosure = *disclosure;
    p.alias = req.value("alias", "");
    p.showFingerprint = req.value("showFingerprint", false);
    return succeed(json{{"author", p.authorDisplay()}});
}

std::string signPost(const json& req) {
    const std::string kind = req.value("kind", "");
    post::Draft draft;
    if (kind == "post") draft.kind = post::Kind::Post;
    else if (kind == "reply") draft.kind = post::Kind::Reply;
    else return fail("That message is not a Forumer post.");
    draft.forum = req.value("forum", "public");
    draft.title = req.value("title", "");
    draft.body = req.value("body", "");
    draft.root = req.value("root", "");
    draft.parent = req.value("parent", "");
    draft.timestampMs = req.value("timestampMs", static_cast<int64_t>(0));
    if (req.contains("domains") && req["domains"].is_array()) {
        for (const auto& domain : req["domains"]) {
            if (domain.is_string()) draft.domains.push_back(domain.get<std::string>());
        }
    }
    auto disclosure = identity::disclosureFrom(req.value("disclosure", "persona"));
    if (!disclosure) return fail("Choose persona, a name, or anonymous.");
    auto persona = personaFromSeed(req.value("seedHex", ""));
    if (!persona) return fail("The signing key on this phone is missing.");
    if (*disclosure == identity::Disclosure::Anonymous) {
        // Forumer signs every anonymous post with a one-time key (review F1),
        // so it can't be linked to the persona or to other anonymous posts.
        // The key is thrown away after signing.
        const SecretBytes oneTime = forumer::crypto::randomSecret(forumer::crypto::kSeedBytes);
        auto keys = forumer::crypto::signingKeyPairFromSeed(oneTime);
        if (!keys) return fail("Could not make a one-time key.");
        persona->keys = std::move(*keys);
    }
    int powBits = defaultPow(*disclosure);
    if (req.contains("powBits")) {
        if (!req["powBits"].is_number_integer()) return fail("Bad proof-of-work setting.");
        powBits = req["powBits"].get<int>();
    }
    if (powBits < 0 || powBits > 24) return fail("Bad proof-of-work setting.");
    post::Error error = post::Error::None;
    auto signedPost = post::sign(std::move(draft), *persona, *disclosure, req.value("alias", ""), powBits, &error);
    if (!signedPost) return fail(post::describe(error));
    const std::vector<uint8_t> wire = sync::encodePost(*signedPost);
    if (wire.size() > sync::kMaxPayload) return fail("The signed comment is too large.");
    return succeed(json{{"post", postJson(*signedPost)},
                        {"wireBase64", b64(wire)},
                        {"author", signedPost->authorDisplay()},
                        {"canonical", canonicalOf(*signedPost)},
                        {"id", signedPost->id}});
}

std::string verify(const json& req) {
    if (!req.contains("post")) return fail("A Forumer field is missing.");
    auto parsed = postFrom(req["post"]);
    if (!parsed) return fail("That message is not a Forumer post.");
    int minPow = defaultPow(parsed->disclosure);
    if (req.contains("minPow")) {
        if (!req["minPow"].is_number_integer()) return fail("Bad proof-of-work setting.");
        minPow = req["minPow"].get<int>();
    }
    const post::Error error = post::verify(*parsed, minPow);
    if (error != post::Error::None) return fail(post::describe(error));
    return succeed(json::object());
}

std::string work(const json& req) {
    if (!req.contains("post")) return fail("A Forumer field is missing.");
    auto parsed = postFrom(req["post"]);
    if (!parsed) return fail("That message is not a Forumer post.");
    return succeed(json{{"bits", post::workBits(*parsed)}});
}

std::string canonical(const json& req) {
    if (!req.contains("post")) return fail("A Forumer field is missing.");
    auto parsed = postFrom(req["post"]);
    if (!parsed) return fail("That message is not a Forumer post.");
    try {
        return succeed(json{{"canonical", canonicalOf(*parsed)}});
    } catch (const json::exception&) {
        return fail("That message is not a Forumer post.");
    }
}

std::string parseWire(const json& req) {
    std::vector<uint8_t> bytes;
    if (!unb64(req.value("wireBase64", ""), bytes)) return fail("The signed comment is not readable.");
    const sync::DecodeResult decoded = sync::decode(bytes);
    if (!decoded.message || decoded.message->type != sync::MessageType::Post || !decoded.message->post) {
        return fail("That message is not a Forumer post.");
    }
    return succeed(json{{"post", postJson(*decoded.message->post)}});
}

std::string encodeWire(const json& req) {
    if (!req.contains("post")) return fail("A Forumer field is missing.");
    auto parsed = postFrom(req["post"]);
    if (!parsed) return fail("That message is not a Forumer post.");
    const std::vector<uint8_t> wire = sync::encodePost(*parsed);
    if (wire.size() > sync::kMaxPayload) return fail("The signed comment is too large.");
    return succeed(json{{"wireBase64", b64(wire)}});
}

std::string placement(const json& req) {
    if (!req.contains("reply") || !req["reply"].is_object()) return fail("A Forumer field is missing.");
    const post::Post reply = sketch(req["reply"]);
    std::optional<post::Post> parent;
    if (req.contains("parent") && req["parent"].is_object()) parent = sketch(req["parent"]);
    const thread::Placement result = thread::checkPlacement(reply, parent);
    const char* name = "ok";
    if (result == thread::Placement::WrongThread) name = "wrongThread";
    else if (result == thread::Placement::TooDeep) name = "tooDeep";
    return succeed(json{{"placement", name}, {"detail", thread::describe(result)}});
}

std::string domains(const json& req) {
    std::vector<std::string> raw;
    if (req.contains("domains") && req["domains"].is_array()) {
        for (const auto& domain : req["domains"]) {
            if (domain.is_string()) raw.push_back(domain.get<std::string>());
        }
    }
    return succeed(json{{"domains", post::normalizeDomains(raw)}});
}

std::string decode(const json& req) {
    std::vector<uint8_t> bytes;
    if (!unb64(req.value("wireBase64", ""), bytes)) return fail("That message is not a Forumer post.");
    const sync::DecodeResult decoded = sync::decode(bytes);
    if (!decoded.message) return fail(decoded.error == sync::DecodeError::TooLarge
                                          ? "That message is too large."
                                          : "That message is not a Forumer post.");
    if (decoded.message->type == sync::MessageType::Post && decoded.message->post) {
        return succeed(json{{"type", "post"}, {"post", postJson(*decoded.message->post)}});
    }
    // Forumer 0.2.4+ also sends image messages on the forum topic. They must
    // not be read as digests: an empty "have" would ask us to re-send everything.
    if (decoded.message->type == sync::MessageType::Preview) {
        const sync::PreviewPart& part = decoded.message->preview;
        return succeed(json{{"type", "preview"},
                            {"postId", part.postId},
                            {"index", part.index},
                            {"part", part.part},
                            {"parts", part.parts},
                            {"signatureHex", forumer::toHex(part.signature)},
                            {"dataBase64", b64(part.data)}});
    }
    if (decoded.message->type == sync::MessageType::MediaAsk) {
        return succeed(json{{"type", "mask"}, {"cid", decoded.message->media.cid}});
    }
    if (decoded.message->type == sync::MessageType::MediaHere) {
        const sync::MediaHint& hint = decoded.message->media;
        return succeed(json{{"type", "mhere"}, {"cid", hint.cid}, {"peer", hint.peer}, {"addrs", hint.addrs}});
    }
    if (decoded.message->type != sync::MessageType::Digest && decoded.message->type != sync::MessageType::Range) {
        return fail("That message is not a Forumer post.");
    }
    const sync::Digest& digest = decoded.message->digest;
    const char* type = decoded.message->type == sync::MessageType::Range ? "range" : "digest";
    return succeed(json{{"type", type},
                        {"since", digest.sinceMs},
                        {"until", digest.untilMs},
                        {"have", digest.have},
                        {"oldest", digest.oldestMs}});
}

sync::Digest digestFrom(const json& req) {
    sync::Digest digest;
    digest.sinceMs = req.value("since", static_cast<int64_t>(0));
    digest.untilMs = req.value("until", static_cast<int64_t>(0));
    digest.oldestMs = req.value("oldest", static_cast<int64_t>(0));
    if (req.contains("have") && req["have"].is_array()) {
        for (const auto& id : req["have"]) {
            if (id.is_string()) digest.have.push_back(id.get<std::string>());
        }
    }
    return digest;
}

std::string encodeDigest(const json& req) {
    const sync::Digest digest = digestFrom(req);
    const std::vector<uint8_t> wire =
        req.value("range", false) ? sync::encodeRange(digest) : sync::encodeDigest(digest);
    return succeed(json{{"wireBase64", b64(wire)}});
}

std::string makeDigest(const json& req) {
    const size_t maxIds = req.value("maxIds", sync::kMaxDigestIds);
    const sync::Digest digest = sync::makeDigest(summaries(req.value("held", json::array())),
                                                 req.value("since", static_cast<int64_t>(0)), maxIds,
                                                 req.value("until", static_cast<int64_t>(0)));
    return succeed(json{{"since", digest.sinceMs},
                        {"until", digest.untilMs},
                        {"have", digest.have},
                        {"oldest", digest.oldestMs}});
}

std::string missing(const json& req) {
    const size_t max = req.value("max", sync::kMaxAnswer);
    const std::vector<std::string> ids = sync::missingFrom(digestFrom(req), summaries(req.value("held", json::array())), max);
    return succeed(json{{"ids", ids}});
}

std::string unknown(const json& req) {
    const bool listed = sync::listsUnknown(digestFrom(req), summaries(req.value("held", json::array())));
    return succeed(json{{"unknown", listed}});
}

std::string timestampOk(const json& req) {
    const bool ok = sync::acceptTimestamp(req.value("postMs", static_cast<int64_t>(0)),
                                          req.value("nowMs", static_cast<int64_t>(0)));
    return succeed(json{{"accepted", ok}});
}

std::string limit(const json& req) {
    const std::string kind = req.value("kind", "");
    const post::Kind parsed = kind == "post" ? post::Kind::Post : post::Kind::Reply;
    if (kind != "post" && kind != "reply") return fail("That message is not a Forumer post.");
    const size_t count = req.value("count", static_cast<size_t>(0));
    return succeed(json{{"allowed", flood::withinLimit(parsed, count)}, {"max", flood::maxPerWindow(parsed)}});
}

std::string historyStart(const json& req) {
    const std::vector<PostSummary> held = summaries(req.value("held", json::array()));
    const int64_t since = sync::historyWindowStart(
        req.value("floorMs", static_cast<int64_t>(0)), req.value("targetMs", static_cast<int64_t>(0)),
        [&](int64_t from, int64_t to) {
            size_t n = 0;
            for (const auto& item : held) {
                if (item.timestampMs >= from && item.timestampMs < to) ++n;
            }
            return n;
        });
    return succeed(json{{"since", since}});
}

std::string dispatch(const json& req) {
    const std::string op = req.value("op", "");
    if (op == "constants") return constants();
    if (op == "publicKey") return publicKey(req);
    if (op == "fingerprint") return fingerprintOf(req);
    if (op == "base64url") return base64Url(req);
    if (op == "signMessage") return signMessage(req);
    if (op == "author") return authorOf(req);
    if (op == "sign") return signPost(req);
    if (op == "verify") return verify(req);
    if (op == "workBits") return work(req);
    if (op == "canonical") return canonical(req);
    if (op == "parseWire") return parseWire(req);
    if (op == "encodeWire") return encodeWire(req);
    if (op == "placement") return placement(req);
    if (op == "normalizeDomains") return domains(req);
    if (op == "decode") return decode(req);
    if (op == "encodeDigest") return encodeDigest(req);
    if (op == "makeDigest") return makeDigest(req);
    if (op == "missingFrom") return missing(req);
    if (op == "listsUnknown") return unknown(req);
    if (op == "acceptTimestamp") return timestampOk(req);
    if (op == "withinLimit") return limit(req);
    if (op == "historyStart") return historyStart(req);
    if (auto handled = sessionCall(op, req)) return *handled;
    if (auto handled = storageCall(op, req)) return *handled;
    return fail("The Forumer engine does not know that request.");
}

}  // namespace detail

using namespace detail;

std::string call(std::string_view request) {
    ensureCrypto();
    if (request.size() > 2'000'000) return fail("That message is too large.");
    try {
        const json parsed = json::parse(request.begin(), request.end(), nullptr, false);
        if (parsed.is_discarded() || !parsed.is_object()) return fail("That message is not a Forumer post.");
        return dispatch(parsed);
    } catch (const std::exception&) {
        return fail("The Forumer engine could not read that.");
    }
}

}  // namespace forumer_bridge

#ifdef __EMSCRIPTEN__
extern "C" {

const char* forumer_call(const char* request) {
    static std::string last;
    last = forumer_bridge::call(request ? request : "");
    return last.c_str();
}

}
#endif
