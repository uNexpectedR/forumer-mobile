// The phone's Logos Storage node: full-size pictures and videos.
//
// Posts carry their pictures and videos by reference (a Storage CID); the
// bytes travel between storage nodes, sealed (media.h). On a desktop that is
// Basecamp's storage_module; on the phone it is libstorage itself
// (logos-storage-nim v0.6.0, built for Android by native/storage/
// build-libstorage.sh), driven from here.
//
// libstorage's calls are asynchronous: each takes a callback and returns at
// once. Node shouldn't block on them (a download can take minutes), so every
// call here is a job: storage.<op> starts one and answers its id, and
// storage.job reports how it is going and, at the end, its answer. Node polls.
//
// All calls into libstorage are made from one thread of our own, with a
// large stack, in the order they were asked for. Replies arrive on
// libstorage's threads and only touch the job table.
//
// Built without libstorage (FORUMER_STORAGE undefined), every op answers that
// this build has no storage node; the rest of the app is unaffected.

#include "bridge_internal.h"

#include <nlohmann/json.hpp>

#include <optional>
#include <string>

#ifdef FORUMER_STORAGE
#include <pthread.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <vector>

#include "storage.h"
#endif

namespace forumer_bridge::detail {

using json = nlohmann::json;

#ifndef FORUMER_STORAGE

std::optional<std::string> storageCall(const std::string& op, const json&) {
    if (op.rfind("storage.", 0) != 0) return std::nullopt;
    if (op == "storage.available") return succeed(json{{"available", false}});
    return fail("This build of Forumer has no storage node, so full pictures and videos can't be fetched or sent.", 503);
}

#else

namespace {

constexpr uint64_t kChunk = 64 * 1024;   // Storage's block size, as Forumer on a desktop
constexpr size_t kMaxJobs = 256;

struct Job {
    std::string state = "running";   // running | done | failed
    std::string value;
    std::string error;
    uint64_t bytes = 0;               // progress: bytes downloaded or stored
    std::string cid;                  // download: which CID's chunks count
    std::string session;              // upload: which session's progress counts
    std::string path;                 // download: the file it streams into
    std::chrono::steady_clock::time_point finished{};
};

struct Node {
    std::mutex lock;
    std::condition_variable wake;
    std::deque<std::function<void()>> queue;
    bool threadStarted = false;

    StorageCtx* ctx = nullptr;
    std::string state = "off";   // off | creating | starting | running | failed
    std::string error;
    std::vector<uint64_t> startJobs;   // jobs waiting for the node to run

    std::map<uint64_t, Job> jobs;
    uint64_t nextJob = 1;
};

Node& node() {
    static Node* n = new Node();   // never destroyed: libstorage's threads may call back late
    return *n;
}

// ── The calling thread ──────────────────────────────────────────────────────

void* runQueue(void*) {
    Node& n = node();
    for (;;) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> guard(n.lock);
            n.wake.wait(guard, [&n] { return !n.queue.empty(); });
            task = std::move(n.queue.front());
            n.queue.pop_front();
        }
        task();
    }
    return nullptr;
}

// Call with n.lock held.
bool enqueue(Node& n, std::function<void()> task) {
    if (!n.threadStarted) {
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setstacksize(&attr, 16 * 1024 * 1024);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        pthread_t thread;
        const int rc = pthread_create(&thread, &attr, runQueue, nullptr);
        pthread_attr_destroy(&attr);
        if (rc != 0) return false;
        n.threadStarted = true;
    }
    n.queue.push_back(std::move(task));
    n.wake.notify_one();
    return true;
}

// ── Jobs ────────────────────────────────────────────────────────────────────

// Call with n.lock held. Old finished jobs nobody asked about make room.
uint64_t newJob(Node& n) {
    if (n.jobs.size() >= kMaxJobs) {
        const auto now = std::chrono::steady_clock::now();
        for (auto it = n.jobs.begin(); it != n.jobs.end();) {
            if (it->second.state != "running" && now - it->second.finished > std::chrono::minutes(2)) it = n.jobs.erase(it);
            else ++it;
        }
    }
    const uint64_t id = n.nextJob++;
    n.jobs[id] = Job{};
    return id;
}

void finish(uint64_t id, int code, const char* value, const char* error) {
    Node& n = node();
    std::lock_guard<std::mutex> guard(n.lock);
    auto it = n.jobs.find(id);
    if (it == n.jobs.end() || it->second.state != "running") return;
    if (code == 0) {
        it->second.state = "done";
        it->second.value = value ? value : "";
    } else {
        it->second.state = "failed";
        it->second.error = error && *error ? error : "Storage refused that.";
    }
    it->second.finished = std::chrono::steady_clock::now();
}

void* tag(uint64_t id) { return reinterpret_cast<void*>(static_cast<uintptr_t>(id)); }
uint64_t untag(void* ud) { return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(ud)); }

// Every reply of the calls used here is a string (or nothing).
void onReply(int code, const char* const* reply, const char* error, void* ud) {
    finish(untag(ud), code, reply && *reply ? *reply : "", error);
}

// ── Events ──────────────────────────────────────────────────────────────────

void onChunk(const OnDownloadChunkPayload* evt, void*) {
    if (!evt || !evt->cid) return;
    Node& n = node();
    std::lock_guard<std::mutex> guard(n.lock);
    for (auto& [id, job] : n.jobs) {
        if (job.state == "running" && job.cid == evt->cid) job.bytes += evt->data.len;
    }
}

void onUploadProgress(const OnUploadProgressPayload* evt, void*) {
    if (!evt || !evt->sessionId) return;
    Node& n = node();
    std::lock_guard<std::mutex> guard(n.lock);
    for (auto& [id, job] : n.jobs) {
        if (job.state == "running" && job.session == evt->sessionId) {
            job.bytes = evt->storedBytes > 0 ? static_cast<uint64_t>(evt->storedBytes) : 0;
        }
    }
}

// ── Starting the node ───────────────────────────────────────────────────────

void startFailed(const std::string& error) {
    Node& n = node();
    std::vector<uint64_t> waiting;
    {
        std::lock_guard<std::mutex> guard(n.lock);
        n.state = "failed";
        n.error = error;
        waiting.swap(n.startJobs);
    }
    for (uint64_t id : waiting) finish(id, 1, nullptr, error.c_str());
}

void onStarted(int code, const char* const*, const char* error, void*) {
    if (code != 0) {
        startFailed(std::string("The storage node didn't start: ") + (error ? error : ""));
        return;
    }
    Node& n = node();
    std::vector<uint64_t> waiting;
    {
        std::lock_guard<std::mutex> guard(n.lock);
        n.state = "running";
        waiting.swap(n.startJobs);
    }
    for (uint64_t id : waiting) finish(id, 0, "running", nullptr);
}

void onCreated(int code, StorageCtx* ctx, const char* error, void*) {
    if (code != 0 || !ctx) {
        startFailed(std::string("The storage node couldn't be set up: ") + (error ? error : ""));
        return;
    }
    storage_ctx_add_on_download_chunk_listener(ctx, onChunk, nullptr);
    storage_ctx_add_on_upload_progress_listener(ctx, onUploadProgress, nullptr);
    Node& n = node();
    std::lock_guard<std::mutex> guard(n.lock);
    n.ctx = ctx;
    n.state = "starting";
    enqueue(n, [ctx]() {
        if (storage_ctx_start(ctx, onStarted, nullptr) != 0) startFailed("The storage node didn't start.");
    });
}

std::string start(Node& n, const json& req) {
    std::lock_guard<std::mutex> guard(n.lock);
    const uint64_t id = newJob(n);
    if (n.state == "running") {
        n.jobs[id].state = "done";
        n.jobs[id].value = "running";
        n.jobs[id].finished = std::chrono::steady_clock::now();
        return succeed(json{{"job", id}});
    }
    n.startJobs.push_back(id);
    if (n.state == "creating" || n.state == "starting") return succeed(json{{"job", id}});
    if (n.state == "failed" && n.ctx) {
        // A node that was created but didn't start can't be started again.
        n.startJobs.clear();
        n.jobs[id].state = "failed";
        n.jobs[id].error = n.error + " Close Forumer and open it again to retry.";
        n.jobs[id].finished = std::chrono::steady_clock::now();
        return succeed(json{{"job", id}});
    }
    const std::string config = req.contains("config") ? req["config"].dump() : "{}";
    n.state = "creating";
    n.error.clear();
    if (!enqueue(n, [config]() {
            if (storage_ctx_create(config.c_str(), onCreated, nullptr) != 0) {
                // The callback has fired already with the reason.
            }
        })) {
        n.state = "failed";
        n.startJobs.clear();
        return fail("Could not start the storage thread.", 500);
    }
    return succeed(json{{"job", id}});
}

// ── Calls on a running node ─────────────────────────────────────────────────

using Call = std::function<int(StorageCtx*, uint64_t)>;

// Queue `call` for the node; its reply finishes the job.
std::string submit(Node& n, Call call, const std::string& cid = "", bool trackCid = false, const std::string& path = "") {
    std::lock_guard<std::mutex> guard(n.lock);
    if (n.state != "running" || !n.ctx) return fail("The storage node isn't running.", 409);
    const uint64_t id = newJob(n);
    if (trackCid) n.jobs[id].cid = cid;
    n.jobs[id].path = path;
    StorageCtx* ctx = n.ctx;
    enqueue(n, [ctx, id, call]() {
        if (call(ctx, id) != 0) {
            // A refused send has already answered through the callback;
            // make sure the job ends either way.
            finish(id, 1, nullptr, "Storage refused the request.");
        }
    });
    return succeed(json{{"job", id}});
}

std::string str(const json& req, const char* key) { return req.value(key, std::string()); }

// Upload: open a session for the file, then store it. The CID is the answer.
void onUploadInit(int code, const char* const* reply, const char* error, void* ud) {
    const uint64_t id = untag(ud);
    if (code != 0 || !reply || !*reply) {
        finish(id, 1, nullptr, error ? error : "Storage didn't open an upload.");
        return;
    }
    const std::string session = *reply;
    Node& n = node();
    std::lock_guard<std::mutex> guard(n.lock);
    auto it = n.jobs.find(id);
    if (it != n.jobs.end()) it->second.session = session;
    StorageCtx* ctx = n.ctx;
    enqueue(n, [ctx, id, session]() {
        if (storage_ctx_upload_file(ctx, session.c_str(), onReply, tag(id)) != 0) {
            finish(id, 1, nullptr, "Storage refused the upload.");
        }
    });
}

// Download: open the session (network or local store only), then stream it
// into the file. Chunks count as progress.
void onDownloadInit(int code, const char* const*, const char* error, void* ud) {
    const uint64_t id = untag(ud);
    if (code != 0) {
        finish(id, 1, nullptr, error ? error : "Storage didn't open the download.");
        return;
    }
    Node& n = node();
    std::lock_guard<std::mutex> guard(n.lock);
    auto it = n.jobs.find(id);
    if (it == n.jobs.end() || it->second.state != "running") return;
    const std::string cid = it->second.cid;
    const std::string path = it->second.path;
    StorageCtx* ctx = n.ctx;
    enqueue(n, [ctx, id, cid, path]() {
        if (storage_ctx_download_stream(ctx, cid.c_str(), kChunk, path.c_str(), onReply, tag(id)) != 0) {
            finish(id, 1, nullptr, "Storage refused the download.");
        }
    });
}

std::string jobState(Node& n, const json& req) {
    std::lock_guard<std::mutex> guard(n.lock);
    const uint64_t id = req.value("job", static_cast<uint64_t>(0));
    auto it = n.jobs.find(id);
    if (it == n.jobs.end()) return fail("No such storage job.", 404);
    json out{{"state", it->second.state}, {"bytes", it->second.bytes}};
    if (it->second.state == "done") out["value"] = it->second.value;
    if (it->second.state == "failed") out["error"] = it->second.error;
    if (it->second.state != "running" && req.value("forget", false)) n.jobs.erase(it);
    return succeed(out);
}

}  // namespace

std::optional<std::string> storageCall(const std::string& op, const json& req) {
    if (op.rfind("storage.", 0) != 0) return std::nullopt;
    Node& n = node();
    const std::string name = op.substr(8);
    if (name == "available") return succeed(json{{"available", true}});
    if (name == "state") {
        std::lock_guard<std::mutex> guard(n.lock);
        return succeed(json{{"state", n.state}, {"error", n.error}});
    }
    if (name == "start") return start(n, req);
    if (name == "job") return jobState(n, req);

    if (name == "peerId") return submit(n, [](StorageCtx* c, uint64_t id) { return storage_ctx_peer_id(c, onReply, tag(id)); });
    if (name == "debug") return submit(n, [](StorageCtx* c, uint64_t id) { return storage_ctx_debug(c, onReply, tag(id)); });
    if (name == "spr") return submit(n, [](StorageCtx* c, uint64_t id) { return storage_ctx_spr(c, onReply, tag(id)); });
    if (name == "space") return submit(n, [](StorageCtx* c, uint64_t id) { return storage_ctx_space(c, onReply, tag(id)); });
    if (name == "disconnectAll") {
        return submit(n, [](StorageCtx* c, uint64_t id) { return storage_ctx_disconnect_all(c, onReply, tag(id)); });
    }

    const std::string cid = str(req, "cid");
    if (name == "exists") {
        return submit(n, [cid](StorageCtx* c, uint64_t id) { return storage_ctx_exists(c, cid.c_str(), onReply, tag(id)); });
    }
    if (name == "delete") {
        return submit(n, [cid](StorageCtx* c, uint64_t id) { return storage_ctx_delete(c, cid.c_str(), onReply, tag(id)); });
    }
    if (name == "manifest") {
        const bool advertise = req.value("advertise", false);
        return submit(n, [cid, advertise](StorageCtx* c, uint64_t id) {
            return storage_ctx_download_manifest(c, cid.c_str(), false, advertise, onReply, tag(id));
        });
    }
    if (name == "cancel") {
        return submit(n, [cid](StorageCtx* c, uint64_t id) { return storage_ctx_download_cancel(c, cid.c_str(), onReply, tag(id)); });
    }
    if (name == "connect") {
        const std::string peer = str(req, "peer");
        std::vector<std::string> addrs;
        if (req.contains("addrs") && req["addrs"].is_array()) {
            for (const auto& a : req["addrs"]) {
                if (a.is_string() && addrs.size() < 8) addrs.push_back(a.get<std::string>());
            }
        }
        if (peer.empty()) return fail("Connect to which peer?");
        return submit(n, [peer, addrs](StorageCtx* c, uint64_t id) {
            std::vector<const char*> list;
            for (const auto& a : addrs) list.push_back(a.c_str());
            StorageSeq_Str seq{list.data(), list.size()};
            return storage_ctx_connect(c, peer.c_str(), &seq, onReply, tag(id));
        });
    }
    if (name == "upload") {
        const std::string path = str(req, "path");
        const bool advertise = req.value("advertise", true);
        if (path.empty() || path[0] != '/') return fail("Upload which file?");
        return submit(n, [path, advertise](StorageCtx* c, uint64_t id) {
            return storage_ctx_upload_init(c, path.c_str(), kChunk, advertise, onUploadInit, tag(id));
        });
    }
    if (name == "download") {
        const std::string path = str(req, "path");
        const bool local = req.value("local", false);
        const bool advertise = req.value("advertise", false);
        if (cid.empty() || path.empty() || path[0] != '/') return fail("A download needs a CID and a file.");
        return submit(
            n,
            [cid, local, advertise](StorageCtx* c, uint64_t id) {
                return storage_ctx_download_init(c, cid.c_str(), kChunk, local, false, advertise, onDownloadInit, tag(id));
            },
            cid, true, path);
    }
    return fail("The storage node does not know that request.");
}

#endif

}  // namespace forumer_bridge::detail
