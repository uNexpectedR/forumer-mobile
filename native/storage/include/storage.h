#ifndef NIM_FFI_LIB_STORAGE_H_INCLUDED
#define NIM_FFI_LIB_STORAGE_H_INCLUDED
#include "nim_ffi_cbor.h"

/* ============================================================ */
/* Generated types (user-declared + per-proc request envelopes) */
/* ============================================================ */

typedef struct {
    const char* cid;
    NimFfiBytes data;
} OnDownloadChunkPayload;
typedef struct {
    const char* cid;
    const char* error;
} OnDownloadDonePayload;
typedef struct {
    const char* sessionId;
    int64_t storedBytes;
} OnUploadProgressPayload;
typedef struct {
    const char* filepath;
    uint64_t chunkSize;
    bool advertise;
} StorageUploadInitReq;
typedef struct {
    const char* sessionId;
    NimFfiBytes data;
} StorageUploadChunkReq;
typedef struct {
    const char* sessionId;
} StorageUploadFinalizeReq;
typedef struct {
    const char* sessionId;
} StorageUploadCancelReq;
typedef struct {
    const char* sessionId;
} StorageUploadFileReq;
typedef struct {
    const char* cid;
    uint64_t chunkSize;
    bool local;
    bool isPrivate;
    bool advertise;
} StorageDownloadInitReq;
typedef struct {
    const char* cid;
} StorageDownloadChunkReq;
typedef struct {
    const char* cid;
    uint64_t chunkSize;
    const char* filepath;
} StorageDownloadStreamReq;
typedef struct {
    const char* cid;
} StorageDownloadCancelReq;
typedef struct {
    const char* cid;
    bool isPrivate;
    bool advertise;
} StorageDownloadManifestReq;
typedef struct {
    const char* configJson;
} StorageNewCtorReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageStartReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageStopReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageRepoReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageSprReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StoragePeerIdReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageGetMetricsReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageDebugReq;
typedef struct {
    const char* peerId;
} StoragePeerDebugReq;
typedef struct {
    const char* logLevel;
} StorageLogLevelReq;
typedef struct {
    const char** data;
    size_t len;
} StorageSeq_Str;
typedef struct {
    const char* peerId;
    StorageSeq_Str peerAddresses;
} StorageConnectReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageDisconnectAllReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageListReq;
typedef struct {
    char _nimffi_empty; /* C forbids empty structs */
} StorageSpaceReq;
typedef struct {
    const char* cid;
} StorageDeleteReq;
typedef struct {
    const char* cid;
    bool isPrivate;
    bool advertise;
} StorageFetchReq;
typedef struct {
    const char* cid;
} StorageExistsReq;
typedef struct {
    const char* cid;
} StorageGetAdvertiseReq;
typedef struct {
    const char* cid;
    bool advertise;
} StorageSetAdvertiseReq;
typedef struct {
    const char* label;
    const char* cid;
    uint64_t seqnum;
} StorageNamePublishReq;
typedef struct {
    const char* label;
} StorageNameStopPublishingReq;
typedef struct {
    const char* nameKey;
} StorageNameRefreshReq;
typedef struct {
    const char* nameKey;
} StorageNameResolveReq;
typedef struct {
    const char* nameKey;
} StorageNameIsKeyReq;
typedef struct {
    const char* peerId;
    const char* label;
} StorageNameResolveKeyReq;

static inline CborError storage_enc_OnDownloadChunkPayload(
        CborEncoder* e, const OnDownloadChunkPayload* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 2);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "data");
    if (err) return err;
    err = nimffi_enc_bytes(&m, &v->data);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_OnDownloadChunkPayload(
        CborValue* it, OnDownloadChunkPayload* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "data", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bytes(&field, &out->data);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_OnDownloadChunkPayload(OnDownloadChunkPayload* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
    nimffi_free_bytes(&v->data);
}
static inline CborError storage_enc_OnDownloadDonePayload(
        CborEncoder* e, const OnDownloadDonePayload* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 2);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "error");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->error);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_OnDownloadDonePayload(
        CborValue* it, OnDownloadDonePayload* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "error", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->error);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_OnDownloadDonePayload(OnDownloadDonePayload* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
    do { free((void*)v->error); v->error = NULL; } while (0);
}
static inline CborError storage_enc_OnUploadProgressPayload(
        CborEncoder* e, const OnUploadProgressPayload* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 2);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "sessionId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->sessionId);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "storedBytes");
    if (err) return err;
    err = nimffi_enc_i64(&m, &v->storedBytes);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_OnUploadProgressPayload(
        CborValue* it, OnUploadProgressPayload* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "sessionId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->sessionId);
    if (err) return err;
    err = cbor_value_map_find_value(it, "storedBytes", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_i64(&field, &out->storedBytes);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_OnUploadProgressPayload(OnUploadProgressPayload* v) {
    if (!v) return;
    do { free((void*)v->sessionId); v->sessionId = NULL; } while (0);
}
static inline CborError storage_enc_StorageUploadInitReq(
        CborEncoder* e, const StorageUploadInitReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 3);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "filepath");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->filepath);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "chunkSize");
    if (err) return err;
    err = nimffi_enc_u64(&m, &v->chunkSize);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "advertise");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->advertise);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageUploadInitReq(
        CborValue* it, StorageUploadInitReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "filepath", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->filepath);
    if (err) return err;
    err = cbor_value_map_find_value(it, "chunkSize", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_u64(&field, &out->chunkSize);
    if (err) return err;
    err = cbor_value_map_find_value(it, "advertise", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->advertise);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageUploadInitReq(StorageUploadInitReq* v) {
    if (!v) return;
    do { free((void*)v->filepath); v->filepath = NULL; } while (0);
}
static inline CborError storage_enc_StorageUploadChunkReq(
        CborEncoder* e, const StorageUploadChunkReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 2);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "sessionId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->sessionId);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "data");
    if (err) return err;
    err = nimffi_enc_bytes(&m, &v->data);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageUploadChunkReq(
        CborValue* it, StorageUploadChunkReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "sessionId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->sessionId);
    if (err) return err;
    err = cbor_value_map_find_value(it, "data", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bytes(&field, &out->data);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageUploadChunkReq(StorageUploadChunkReq* v) {
    if (!v) return;
    do { free((void*)v->sessionId); v->sessionId = NULL; } while (0);
    nimffi_free_bytes(&v->data);
}
static inline CborError storage_enc_StorageUploadFinalizeReq(
        CborEncoder* e, const StorageUploadFinalizeReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "sessionId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->sessionId);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageUploadFinalizeReq(
        CborValue* it, StorageUploadFinalizeReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "sessionId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->sessionId);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageUploadFinalizeReq(StorageUploadFinalizeReq* v) {
    if (!v) return;
    do { free((void*)v->sessionId); v->sessionId = NULL; } while (0);
}
static inline CborError storage_enc_StorageUploadCancelReq(
        CborEncoder* e, const StorageUploadCancelReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "sessionId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->sessionId);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageUploadCancelReq(
        CborValue* it, StorageUploadCancelReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "sessionId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->sessionId);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageUploadCancelReq(StorageUploadCancelReq* v) {
    if (!v) return;
    do { free((void*)v->sessionId); v->sessionId = NULL; } while (0);
}
static inline CborError storage_enc_StorageUploadFileReq(
        CborEncoder* e, const StorageUploadFileReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "sessionId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->sessionId);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageUploadFileReq(
        CborValue* it, StorageUploadFileReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "sessionId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->sessionId);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageUploadFileReq(StorageUploadFileReq* v) {
    if (!v) return;
    do { free((void*)v->sessionId); v->sessionId = NULL; } while (0);
}
static inline CborError storage_enc_StorageDownloadInitReq(
        CborEncoder* e, const StorageDownloadInitReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 5);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "chunkSize");
    if (err) return err;
    err = nimffi_enc_u64(&m, &v->chunkSize);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "local");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->local);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "isPrivate");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->isPrivate);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "advertise");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->advertise);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDownloadInitReq(
        CborValue* it, StorageDownloadInitReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "chunkSize", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_u64(&field, &out->chunkSize);
    if (err) return err;
    err = cbor_value_map_find_value(it, "local", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->local);
    if (err) return err;
    err = cbor_value_map_find_value(it, "isPrivate", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->isPrivate);
    if (err) return err;
    err = cbor_value_map_find_value(it, "advertise", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->advertise);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageDownloadInitReq(StorageDownloadInitReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageDownloadChunkReq(
        CborEncoder* e, const StorageDownloadChunkReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDownloadChunkReq(
        CborValue* it, StorageDownloadChunkReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageDownloadChunkReq(StorageDownloadChunkReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageDownloadStreamReq(
        CborEncoder* e, const StorageDownloadStreamReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 3);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "chunkSize");
    if (err) return err;
    err = nimffi_enc_u64(&m, &v->chunkSize);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "filepath");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->filepath);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDownloadStreamReq(
        CborValue* it, StorageDownloadStreamReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "chunkSize", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_u64(&field, &out->chunkSize);
    if (err) return err;
    err = cbor_value_map_find_value(it, "filepath", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->filepath);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageDownloadStreamReq(StorageDownloadStreamReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
    do { free((void*)v->filepath); v->filepath = NULL; } while (0);
}
static inline CborError storage_enc_StorageDownloadCancelReq(
        CborEncoder* e, const StorageDownloadCancelReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDownloadCancelReq(
        CborValue* it, StorageDownloadCancelReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageDownloadCancelReq(StorageDownloadCancelReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageDownloadManifestReq(
        CborEncoder* e, const StorageDownloadManifestReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 3);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "isPrivate");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->isPrivate);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "advertise");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->advertise);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDownloadManifestReq(
        CborValue* it, StorageDownloadManifestReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "isPrivate", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->isPrivate);
    if (err) return err;
    err = cbor_value_map_find_value(it, "advertise", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->advertise);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageDownloadManifestReq(StorageDownloadManifestReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageNewCtorReq(
        CborEncoder* e, const StorageNewCtorReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "configJson");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->configJson);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageNewCtorReq(
        CborValue* it, StorageNewCtorReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "configJson", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->configJson);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageNewCtorReq(StorageNewCtorReq* v) {
    if (!v) return;
    do { free((void*)v->configJson); v->configJson = NULL; } while (0);
}
static inline CborError storage_enc_StorageStartReq(
        CborEncoder* e, const StorageStartReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageStartReq(
        CborValue* it, StorageStartReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageStopReq(
        CborEncoder* e, const StorageStopReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageStopReq(
        CborValue* it, StorageStopReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageRepoReq(
        CborEncoder* e, const StorageRepoReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageRepoReq(
        CborValue* it, StorageRepoReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageSprReq(
        CborEncoder* e, const StorageSprReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageSprReq(
        CborValue* it, StorageSprReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StoragePeerIdReq(
        CborEncoder* e, const StoragePeerIdReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StoragePeerIdReq(
        CborValue* it, StoragePeerIdReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageGetMetricsReq(
        CborEncoder* e, const StorageGetMetricsReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageGetMetricsReq(
        CborValue* it, StorageGetMetricsReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageDebugReq(
        CborEncoder* e, const StorageDebugReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDebugReq(
        CborValue* it, StorageDebugReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StoragePeerDebugReq(
        CborEncoder* e, const StoragePeerDebugReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "peerId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->peerId);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StoragePeerDebugReq(
        CborValue* it, StoragePeerDebugReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "peerId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->peerId);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StoragePeerDebugReq(StoragePeerDebugReq* v) {
    if (!v) return;
    do { free((void*)v->peerId); v->peerId = NULL; } while (0);
}
static inline CborError storage_enc_StorageLogLevelReq(
        CborEncoder* e, const StorageLogLevelReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "logLevel");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->logLevel);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageLogLevelReq(
        CborValue* it, StorageLogLevelReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "logLevel", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->logLevel);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageLogLevelReq(StorageLogLevelReq* v) {
    if (!v) return;
    do { free((void*)v->logLevel); v->logLevel = NULL; } while (0);
}
static inline CborError storage_enc_StorageSeq_Str(
        CborEncoder* e, const StorageSeq_Str* v) {
    CborEncoder arr;
    CborError err = cbor_encoder_create_array(e, &arr, v->len);
    if (err) return err;
    for (size_t i = 0; i < v->len; i++) {
        err = nimffi_enc_str(&arr, &v->data[i]);
        if (err) return err;
    }
    return cbor_encoder_close_container(e, &arr);
}
static inline CborError storage_dec_StorageSeq_Str(
        CborValue* it, StorageSeq_Str* out) {
    if (!cbor_value_is_array(it)) return CborErrorImproperValue;
    size_t len = 0;
    CborError err = cbor_value_get_array_length(it, &len);
    if (err) return err;
    out->data = (const char**)calloc(len ? len : 1, sizeof(const char*));
    if (!out->data) return CborErrorOutOfMemory;
    out->len = len;
    CborValue inner;
    err = cbor_value_enter_container(it, &inner);
    if (err) return err;
    for (size_t i = 0; i < len; i++) {
        err = nimffi_dec_str(&inner, &out->data[i]);
        if (err) return err;
    }
    return cbor_value_leave_container(it, &inner);
}
static inline void storage_free_StorageSeq_Str(StorageSeq_Str* v) {
    if (!v || !v->data) return;
    for (size_t i = 0; i < v->len; i++) do { free((void*)v->data[i]); v->data[i] = NULL; } while (0);
    free(v->data);
    v->data = NULL;
    v->len = 0;
}
static inline CborError storage_enc_StorageConnectReq(
        CborEncoder* e, const StorageConnectReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 2);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "peerId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->peerId);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "peerAddresses");
    if (err) return err;
    err = storage_enc_StorageSeq_Str(&m, &v->peerAddresses);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageConnectReq(
        CborValue* it, StorageConnectReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "peerId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->peerId);
    if (err) return err;
    err = cbor_value_map_find_value(it, "peerAddresses", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = storage_dec_StorageSeq_Str(&field, &out->peerAddresses);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageConnectReq(StorageConnectReq* v) {
    if (!v) return;
    do { free((void*)v->peerId); v->peerId = NULL; } while (0);
    storage_free_StorageSeq_Str(&v->peerAddresses);
}
static inline CborError storage_enc_StorageDisconnectAllReq(
        CborEncoder* e, const StorageDisconnectAllReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDisconnectAllReq(
        CborValue* it, StorageDisconnectAllReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageListReq(
        CborEncoder* e, const StorageListReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageListReq(
        CborValue* it, StorageListReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageSpaceReq(
        CborEncoder* e, const StorageSpaceReq* v) {
    (void)v;
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 0);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageSpaceReq(
        CborValue* it, StorageSpaceReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    (void)out;
    return cbor_value_advance(it);
}
static inline CborError storage_enc_StorageDeleteReq(
        CborEncoder* e, const StorageDeleteReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageDeleteReq(
        CborValue* it, StorageDeleteReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageDeleteReq(StorageDeleteReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageFetchReq(
        CborEncoder* e, const StorageFetchReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 3);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "isPrivate");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->isPrivate);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "advertise");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->advertise);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageFetchReq(
        CborValue* it, StorageFetchReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "isPrivate", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->isPrivate);
    if (err) return err;
    err = cbor_value_map_find_value(it, "advertise", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->advertise);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageFetchReq(StorageFetchReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageExistsReq(
        CborEncoder* e, const StorageExistsReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageExistsReq(
        CborValue* it, StorageExistsReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageExistsReq(StorageExistsReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageGetAdvertiseReq(
        CborEncoder* e, const StorageGetAdvertiseReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageGetAdvertiseReq(
        CborValue* it, StorageGetAdvertiseReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageGetAdvertiseReq(StorageGetAdvertiseReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageSetAdvertiseReq(
        CborEncoder* e, const StorageSetAdvertiseReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 2);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "advertise");
    if (err) return err;
    err = nimffi_enc_bool(&m, &v->advertise);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageSetAdvertiseReq(
        CborValue* it, StorageSetAdvertiseReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "advertise", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_bool(&field, &out->advertise);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageSetAdvertiseReq(StorageSetAdvertiseReq* v) {
    if (!v) return;
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageNamePublishReq(
        CborEncoder* e, const StorageNamePublishReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 3);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "label");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->label);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "cid");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->cid);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "seqnum");
    if (err) return err;
    err = nimffi_enc_u64(&m, &v->seqnum);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageNamePublishReq(
        CborValue* it, StorageNamePublishReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "label", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->label);
    if (err) return err;
    err = cbor_value_map_find_value(it, "cid", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->cid);
    if (err) return err;
    err = cbor_value_map_find_value(it, "seqnum", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_u64(&field, &out->seqnum);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageNamePublishReq(StorageNamePublishReq* v) {
    if (!v) return;
    do { free((void*)v->label); v->label = NULL; } while (0);
    do { free((void*)v->cid); v->cid = NULL; } while (0);
}
static inline CborError storage_enc_StorageNameStopPublishingReq(
        CborEncoder* e, const StorageNameStopPublishingReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "label");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->label);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageNameStopPublishingReq(
        CborValue* it, StorageNameStopPublishingReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "label", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->label);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageNameStopPublishingReq(StorageNameStopPublishingReq* v) {
    if (!v) return;
    do { free((void*)v->label); v->label = NULL; } while (0);
}
static inline CborError storage_enc_StorageNameRefreshReq(
        CborEncoder* e, const StorageNameRefreshReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "nameKey");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->nameKey);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageNameRefreshReq(
        CborValue* it, StorageNameRefreshReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "nameKey", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->nameKey);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageNameRefreshReq(StorageNameRefreshReq* v) {
    if (!v) return;
    do { free((void*)v->nameKey); v->nameKey = NULL; } while (0);
}
static inline CborError storage_enc_StorageNameResolveReq(
        CborEncoder* e, const StorageNameResolveReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "nameKey");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->nameKey);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageNameResolveReq(
        CborValue* it, StorageNameResolveReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "nameKey", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->nameKey);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageNameResolveReq(StorageNameResolveReq* v) {
    if (!v) return;
    do { free((void*)v->nameKey); v->nameKey = NULL; } while (0);
}
static inline CborError storage_enc_StorageNameIsKeyReq(
        CborEncoder* e, const StorageNameIsKeyReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 1);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "nameKey");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->nameKey);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageNameIsKeyReq(
        CborValue* it, StorageNameIsKeyReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "nameKey", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->nameKey);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageNameIsKeyReq(StorageNameIsKeyReq* v) {
    if (!v) return;
    do { free((void*)v->nameKey); v->nameKey = NULL; } while (0);
}
static inline CborError storage_enc_StorageNameResolveKeyReq(
        CborEncoder* e, const StorageNameResolveKeyReq* v) {
    CborEncoder m;
    CborError err = cbor_encoder_create_map(e, &m, 2);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "peerId");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->peerId);
    if (err) return err;
    err = cbor_encode_text_stringz(&m, "label");
    if (err) return err;
    err = nimffi_enc_str(&m, &v->label);
    if (err) return err;
    return cbor_encoder_close_container(e, &m);
}
static inline CborError storage_dec_StorageNameResolveKeyReq(
        CborValue* it, StorageNameResolveKeyReq* out) {
    if (!cbor_value_is_map(it)) return CborErrorImproperValue;
    CborValue field;
    CborError err;
    err = cbor_value_map_find_value(it, "peerId", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->peerId);
    if (err) return err;
    err = cbor_value_map_find_value(it, "label", &field);
    if (err) return err;
    if (!cbor_value_is_valid(&field)) return CborErrorImproperValue;
    err = nimffi_dec_str(&field, &out->label);
    if (err) return err;
    return cbor_value_advance(it);
}
static inline void storage_free_StorageNameResolveKeyReq(StorageNameResolveKeyReq* v) {
    if (!v) return;
    do { free((void*)v->peerId); v->peerId = NULL; } while (0);
    do { free((void*)v->label); v->label = NULL; } while (0);
}

/* ============================================================ */
/* C ABI declarations (symbols exported by the Nim dylib)       */
/* ============================================================ */
#ifdef __cplusplus
extern "C" {
#endif

/** Opens a session. `filepath` is an absolute path, or a name for a chunked upload. */
int storage_upload_init(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Pushes one chunk into the session's stream and returns once it is consumed. */
int storage_upload_chunk(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Closes the session's stream and returns the CID of the stored content. */
int storage_upload_finalize(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Cancels the session. Cancelling an unknown session succeeds. */
int storage_upload_cancel(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Uploads the file named at init and returns the CID, firing `on_upload_progress`. */
int storage_upload_file(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Opens the single download session for `cid`. `local` reads the local store only.
 * `isPrivate` downloads over Mix and must match an open session for `cid`.
 */
int storage_download_init(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Reads the next chunk of `cid`. An empty reply means the stream is at EOF. */
int storage_download_chunk(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Streams `cid` to `on_download_chunk`, and to `filepath` when it is set.
 * Fires `on_download_done` on the event queue after the last chunk.
 */
int storage_download_stream(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Closes the download session of `cid`, which also stops a running stream,
 * and stops the network download of its dataset (a background fetch too).
 */
int storage_download_cancel(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns the manifest of `cid` as JSON. `isPrivate` fetches it over Mix. */
int storage_download_manifest(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Creates a node from a JSON configuration that overrides the defaults. */
void* storage_new(const uint8_t* req_cbor, size_t req_cbor_len, FFICallback callback, void* user_data);
/** Starts the node. Starting a running node is a no-op. */
int storage_start(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Stops the node without releasing it. It cannot be started again: call storage_destroy next. */
int storage_stop(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Stops the node, releases it and tears the FFI context down. */
int storage_destroy(void* ctx);
/** Returns the data directory the node stores into. */
int storage_repo(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns the node's Signed Peer Record as a URI. */
int storage_spr(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns the node's libp2p peer identity. */
int storage_peer_id(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns the process metrics registry as JSON. */
int storage_get_metrics(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns the P2P node information as JSON. */
int storage_debug(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns a peer record as JSON. Needs the storage_enable_api_debug_peers flag. */
int storage_peer_debug(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Sets the log level at run time: TRACE, DEBUG, INFO, NOTICE, WARN, ERROR or FATAL. */
int storage_log_level(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Connects over `peerAddresses`, or looks them up in the DHT when the list is empty. */
int storage_connect(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Closes every open connection. A phone that moves from Wi-Fi to mobile data
 * keeps its old TCP connections in the switch: they look open, block requests
 * go into them, and nothing fails until the kernel gives up on retransmits
 * (15-30 min). Dropping them all makes the next request dial afresh over the
 * new network. Answers the number of peers dropped.
 */
int storage_disconnect_all(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns every manifest stored by the node, as JSON. */
int storage_list(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Returns the local store quota figures as JSON. */
int storage_space(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Deletes a single block or a whole dataset from the local node. */
int storage_delete(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Downloads a dataset from the network into the local store, in the background.
 * `isPrivate` downloads over Mix.
 */
int storage_fetch(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Reports whether the local store holds the block. */
int storage_exists(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Reports whether the dataset is announced to the DHT and served to peers. */
int storage_get_advertise(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Turns DHT announce and serving of the dataset on or off. */
int storage_set_advertise(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Publishes a name record for the label and returns the name key.
 * A seqnum of 0 means the current time.
 */
int storage_name_publish(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Deletes the stored name record of the label. */
int storage_name_stop_publishing(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Advertises the name record of the name key in the DHT again. */
int storage_name_refresh(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Returns the CID of the name key, or an empty string when the DHT doesn't
 * have a name record.
 */
int storage_name_resolve(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/** Reports whether the string is a name key. */
int storage_name_is_key(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
/**
 * Returns the CID of the name that the peer publishes for the label, or an
 * empty string when the DHT doesn't have a name record.
 */
int storage_name_resolve_key(void* ctx, FFICallback callback, void* user_data, const uint8_t* req_cbor, size_t req_cbor_len);
uint64_t storage_add_event_listener(void* ctx, const char* event_name, FFICallback callback, void* user_data);
/**
 * Unregister a listener by id.
 * A call from another thread returns after the last delivery to that listener,
 * so its user data is then safe to free.
 * A call from inside a listener callback returns at once, and the dispatch in
 * flight can still deliver to a listener that you remove that way. Keep the user
 * data of that listener alive until the dispatch ends.
 */
int storage_remove_event_listener(void* ctx, uint64_t listener_id);
/**
 * Stop every context the library still holds and join their threads.
 * Call it before the process exits when a context is still alive, or when a
 * static proc built the shared context.
 * Returns 0 when every context stopped, 1 when one was left running.
 */
int storage_shutdown(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

/* CBOR buffer adapters (typed codec → void* driver signature) */
static inline CborError storage_encv_StorageUploadInitReq(CborEncoder* e, const void* v) { return storage_enc_StorageUploadInitReq(e, (const StorageUploadInitReq*)v); }
static inline CborError storage_encv_StorageUploadChunkReq(CborEncoder* e, const void* v) { return storage_enc_StorageUploadChunkReq(e, (const StorageUploadChunkReq*)v); }
static inline CborError storage_encv_StorageUploadFinalizeReq(CborEncoder* e, const void* v) { return storage_enc_StorageUploadFinalizeReq(e, (const StorageUploadFinalizeReq*)v); }
static inline CborError storage_encv_StorageUploadCancelReq(CborEncoder* e, const void* v) { return storage_enc_StorageUploadCancelReq(e, (const StorageUploadCancelReq*)v); }
static inline CborError storage_encv_StorageUploadFileReq(CborEncoder* e, const void* v) { return storage_enc_StorageUploadFileReq(e, (const StorageUploadFileReq*)v); }
static inline CborError storage_encv_StorageDownloadInitReq(CborEncoder* e, const void* v) { return storage_enc_StorageDownloadInitReq(e, (const StorageDownloadInitReq*)v); }
static inline CborError storage_encv_StorageDownloadChunkReq(CborEncoder* e, const void* v) { return storage_enc_StorageDownloadChunkReq(e, (const StorageDownloadChunkReq*)v); }
static inline CborError storage_encv_StorageDownloadStreamReq(CborEncoder* e, const void* v) { return storage_enc_StorageDownloadStreamReq(e, (const StorageDownloadStreamReq*)v); }
static inline CborError storage_encv_StorageDownloadCancelReq(CborEncoder* e, const void* v) { return storage_enc_StorageDownloadCancelReq(e, (const StorageDownloadCancelReq*)v); }
static inline CborError storage_encv_StorageDownloadManifestReq(CborEncoder* e, const void* v) { return storage_enc_StorageDownloadManifestReq(e, (const StorageDownloadManifestReq*)v); }
static inline CborError storage_encv_StorageNewCtorReq(CborEncoder* e, const void* v) { return storage_enc_StorageNewCtorReq(e, (const StorageNewCtorReq*)v); }
static inline CborError storage_encv_StorageStartReq(CborEncoder* e, const void* v) { return storage_enc_StorageStartReq(e, (const StorageStartReq*)v); }
static inline CborError storage_encv_StorageStopReq(CborEncoder* e, const void* v) { return storage_enc_StorageStopReq(e, (const StorageStopReq*)v); }
static inline CborError storage_encv_StorageRepoReq(CborEncoder* e, const void* v) { return storage_enc_StorageRepoReq(e, (const StorageRepoReq*)v); }
static inline CborError storage_encv_StorageSprReq(CborEncoder* e, const void* v) { return storage_enc_StorageSprReq(e, (const StorageSprReq*)v); }
static inline CborError storage_encv_StoragePeerIdReq(CborEncoder* e, const void* v) { return storage_enc_StoragePeerIdReq(e, (const StoragePeerIdReq*)v); }
static inline CborError storage_encv_StorageGetMetricsReq(CborEncoder* e, const void* v) { return storage_enc_StorageGetMetricsReq(e, (const StorageGetMetricsReq*)v); }
static inline CborError storage_encv_StorageDebugReq(CborEncoder* e, const void* v) { return storage_enc_StorageDebugReq(e, (const StorageDebugReq*)v); }
static inline CborError storage_encv_StoragePeerDebugReq(CborEncoder* e, const void* v) { return storage_enc_StoragePeerDebugReq(e, (const StoragePeerDebugReq*)v); }
static inline CborError storage_encv_StorageLogLevelReq(CborEncoder* e, const void* v) { return storage_enc_StorageLogLevelReq(e, (const StorageLogLevelReq*)v); }
static inline CborError storage_encv_StorageConnectReq(CborEncoder* e, const void* v) { return storage_enc_StorageConnectReq(e, (const StorageConnectReq*)v); }
static inline CborError storage_encv_StorageDisconnectAllReq(CborEncoder* e, const void* v) { return storage_enc_StorageDisconnectAllReq(e, (const StorageDisconnectAllReq*)v); }
static inline CborError storage_encv_StorageListReq(CborEncoder* e, const void* v) { return storage_enc_StorageListReq(e, (const StorageListReq*)v); }
static inline CborError storage_encv_StorageSpaceReq(CborEncoder* e, const void* v) { return storage_enc_StorageSpaceReq(e, (const StorageSpaceReq*)v); }
static inline CborError storage_encv_StorageDeleteReq(CborEncoder* e, const void* v) { return storage_enc_StorageDeleteReq(e, (const StorageDeleteReq*)v); }
static inline CborError storage_encv_StorageFetchReq(CborEncoder* e, const void* v) { return storage_enc_StorageFetchReq(e, (const StorageFetchReq*)v); }
static inline CborError storage_encv_StorageExistsReq(CborEncoder* e, const void* v) { return storage_enc_StorageExistsReq(e, (const StorageExistsReq*)v); }
static inline CborError storage_encv_StorageGetAdvertiseReq(CborEncoder* e, const void* v) { return storage_enc_StorageGetAdvertiseReq(e, (const StorageGetAdvertiseReq*)v); }
static inline CborError storage_encv_StorageSetAdvertiseReq(CborEncoder* e, const void* v) { return storage_enc_StorageSetAdvertiseReq(e, (const StorageSetAdvertiseReq*)v); }
static inline CborError storage_encv_StorageNamePublishReq(CborEncoder* e, const void* v) { return storage_enc_StorageNamePublishReq(e, (const StorageNamePublishReq*)v); }
static inline CborError storage_encv_StorageNameStopPublishingReq(CborEncoder* e, const void* v) { return storage_enc_StorageNameStopPublishingReq(e, (const StorageNameStopPublishingReq*)v); }
static inline CborError storage_encv_StorageNameRefreshReq(CborEncoder* e, const void* v) { return storage_enc_StorageNameRefreshReq(e, (const StorageNameRefreshReq*)v); }
static inline CborError storage_encv_StorageNameResolveReq(CborEncoder* e, const void* v) { return storage_enc_StorageNameResolveReq(e, (const StorageNameResolveReq*)v); }
static inline CborError storage_encv_StorageNameIsKeyReq(CborEncoder* e, const void* v) { return storage_enc_StorageNameIsKeyReq(e, (const StorageNameIsKeyReq*)v); }
static inline CborError storage_encv_StorageNameResolveKeyReq(CborEncoder* e, const void* v) { return storage_enc_StorageNameResolveKeyReq(e, (const StorageNameResolveKeyReq*)v); }
static inline CborError storage_decv_Str(CborValue* it, void* v) { return nimffi_dec_str(it, (const char**)v); }
static inline CborError storage_decv_Bytes(CborValue* it, void* v) { return nimffi_dec_bytes(it, (NimFfiBytes*)v); }

/* Event listener machinery */
typedef void (*StorageOnDownloadChunkFn)(const OnDownloadChunkPayload* evt, void* user_data);
typedef struct { StorageOnDownloadChunkFn fn; void* user_data; } StorageOnDownloadChunkBox;
static void storage_on_download_chunk_trampoline(int ret, const char* msg, size_t len, void* ud) {
    if (!ud || ret != 0 || !msg || len == 0) return;
    StorageOnDownloadChunkBox* box = (StorageOnDownloadChunkBox*)ud;
    if (!box->fn) return;
    CborParser parser;
    CborValue it;
    if (cbor_parser_init((const uint8_t*)msg, len, 0, &parser, &it) != CborNoError) return;
    if (!cbor_value_is_map(&it)) return;
    CborValue payloadField;
    if (cbor_value_map_find_value(&it, "payload", &payloadField) != CborNoError) return;
    OnDownloadChunkPayload payload;
    memset(&payload, 0, sizeof(payload));
    if (storage_dec_OnDownloadChunkPayload(&payloadField, &payload) != CborNoError) return;
    box->fn(&payload, box->user_data);
    storage_free_OnDownloadChunkPayload(&payload);
}

typedef void (*StorageOnDownloadDoneFn)(const OnDownloadDonePayload* evt, void* user_data);
typedef struct { StorageOnDownloadDoneFn fn; void* user_data; } StorageOnDownloadDoneBox;
static void storage_on_download_done_trampoline(int ret, const char* msg, size_t len, void* ud) {
    if (!ud || ret != 0 || !msg || len == 0) return;
    StorageOnDownloadDoneBox* box = (StorageOnDownloadDoneBox*)ud;
    if (!box->fn) return;
    CborParser parser;
    CborValue it;
    if (cbor_parser_init((const uint8_t*)msg, len, 0, &parser, &it) != CborNoError) return;
    if (!cbor_value_is_map(&it)) return;
    CborValue payloadField;
    if (cbor_value_map_find_value(&it, "payload", &payloadField) != CborNoError) return;
    OnDownloadDonePayload payload;
    memset(&payload, 0, sizeof(payload));
    if (storage_dec_OnDownloadDonePayload(&payloadField, &payload) != CborNoError) return;
    box->fn(&payload, box->user_data);
    storage_free_OnDownloadDonePayload(&payload);
}

typedef void (*StorageOnUploadProgressFn)(const OnUploadProgressPayload* evt, void* user_data);
typedef struct { StorageOnUploadProgressFn fn; void* user_data; } StorageOnUploadProgressBox;
static void storage_on_upload_progress_trampoline(int ret, const char* msg, size_t len, void* ud) {
    if (!ud || ret != 0 || !msg || len == 0) return;
    StorageOnUploadProgressBox* box = (StorageOnUploadProgressBox*)ud;
    if (!box->fn) return;
    CborParser parser;
    CborValue it;
    if (cbor_parser_init((const uint8_t*)msg, len, 0, &parser, &it) != CborNoError) return;
    if (!cbor_value_is_map(&it)) return;
    CborValue payloadField;
    if (cbor_value_map_find_value(&it, "payload", &payloadField) != CborNoError) return;
    OnUploadProgressPayload payload;
    memset(&payload, 0, sizeof(payload));
    if (storage_dec_OnUploadProgressPayload(&payloadField, &payload) != CborNoError) return;
    box->fn(&payload, box->user_data);
    storage_free_OnUploadProgressPayload(&payload);
}

/* ============================================================ */
/* High-level context wrapper                                   */
/* ============================================================ */
typedef struct {
    uint64_t id;
    void* box;
} StorageCtxListener;

typedef struct {
    void* ptr;
    StorageCtxListener* listeners;
    size_t listeners_len;
    size_t listeners_cap;
} StorageCtx;

typedef void (*StorageCreateFn)(int err_code, StorageCtx* ctx, const char* err_msg, void* user_data);
typedef struct { StorageCreateFn fn; void* user_data; } StorageCreateBox;
static void storage_create_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageCreateBox* box = (StorageCreateBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI create failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* addr;
    memset(&addr, 0, sizeof(addr));
    if (nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &addr, &err) != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        free(box);
        return;
    }
    char* endp = NULL;
    unsigned long long a = addr ? strtoull(addr, &endp, 10) : 0;
    bool ok = addr && addr[0] != '\0' && endp && *endp == '\0';
    free((void*)addr);
    if (!ok) {
        box->fn(-1, NULL, "FFI create returned non-numeric address", box->user_data);
        free(box);
        return;
    }
    StorageCtx* ctx = (StorageCtx*)calloc(1, sizeof(StorageCtx));
    if (!ctx) {
        box->fn(-1, NULL, "out of memory", box->user_data);
        free(box);
        return;
    }
    ctx->ptr = (void*)(uintptr_t)a;
    box->fn(NIMFFI_RET_OK, ctx, NULL, box->user_data);
    free(box);
}

/** Creates a node from a JSON configuration that overrides the defaults. */
static inline int storage_ctx_create(const char* configJson, StorageCreateFn on_created, void* user_data) {
    StorageNewCtorReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.configJson = configJson;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageNewCtorReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_created) on_created(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageCreateBox* box = (StorageCreateBox*)malloc(sizeof(StorageCreateBox));
    if (!box) {
        free(req_buf);
        if (on_created) on_created(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_created;
    box->user_data = user_data;
    void* tok = storage_new(req_buf, req_len, storage_create_trampoline, box);
    free(req_buf);
    return tok ? 0 : -1;
}

/** Stops the node, releases it and tears the FFI context down. */
static inline int storage_ctx_destroy(StorageCtx* ctx) {
    if (!ctx) return NIMFFI_RET_OK;
    int rc = NIMFFI_RET_OK;
    if (ctx->ptr) { rc = storage_destroy(ctx->ptr); ctx->ptr = NULL; }
    if (rc == NIMFFI_RET_OK) {
        for (size_t i = 0; i < ctx->listeners_len; i++) free(ctx->listeners[i].box);
    }
    free(ctx->listeners);
    free(ctx);
    return rc;
}

/** `storage_download_stream` fires this for each chunk that it reads. */
static inline uint64_t storage_ctx_add_on_download_chunk_listener(StorageCtx* ctx, StorageOnDownloadChunkFn fn, void* user_data) {
    StorageOnDownloadChunkBox* box = (StorageOnDownloadChunkBox*)malloc(sizeof(StorageOnDownloadChunkBox));
    if (!box) return 0;
    box->fn = fn;
    box->user_data = user_data;
    uint64_t id = storage_add_event_listener(ctx->ptr, "on_download_chunk", storage_on_download_chunk_trampoline, box);
    if (id == 0) { free(box); return 0; }
    if (ctx->listeners_len == ctx->listeners_cap) {
        size_t ncap = ctx->listeners_cap ? ctx->listeners_cap * 2 : 4;
        StorageCtxListener* grown = (StorageCtxListener*)realloc(ctx->listeners, ncap * sizeof(StorageCtxListener));
        if (!grown) { storage_remove_event_listener(ctx->ptr, id); free(box); return 0; }
        ctx->listeners = grown;
        ctx->listeners_cap = ncap;
    }
    ctx->listeners[ctx->listeners_len].id = id;
    ctx->listeners[ctx->listeners_len].box = box;
    ctx->listeners_len++;
    return id;
}

/** `storage_download_stream` fires this last. An empty `error` means success. */
static inline uint64_t storage_ctx_add_on_download_done_listener(StorageCtx* ctx, StorageOnDownloadDoneFn fn, void* user_data) {
    StorageOnDownloadDoneBox* box = (StorageOnDownloadDoneBox*)malloc(sizeof(StorageOnDownloadDoneBox));
    if (!box) return 0;
    box->fn = fn;
    box->user_data = user_data;
    uint64_t id = storage_add_event_listener(ctx->ptr, "on_download_done", storage_on_download_done_trampoline, box);
    if (id == 0) { free(box); return 0; }
    if (ctx->listeners_len == ctx->listeners_cap) {
        size_t ncap = ctx->listeners_cap ? ctx->listeners_cap * 2 : 4;
        StorageCtxListener* grown = (StorageCtxListener*)realloc(ctx->listeners, ncap * sizeof(StorageCtxListener));
        if (!grown) { storage_remove_event_listener(ctx->ptr, id); free(box); return 0; }
        ctx->listeners = grown;
        ctx->listeners_cap = ncap;
    }
    ctx->listeners[ctx->listeners_len].id = id;
    ctx->listeners[ctx->listeners_len].box = box;
    ctx->listeners_len++;
    return id;
}

/** `storage_upload_file` fires this each time a block reaches the local store. */
static inline uint64_t storage_ctx_add_on_upload_progress_listener(StorageCtx* ctx, StorageOnUploadProgressFn fn, void* user_data) {
    StorageOnUploadProgressBox* box = (StorageOnUploadProgressBox*)malloc(sizeof(StorageOnUploadProgressBox));
    if (!box) return 0;
    box->fn = fn;
    box->user_data = user_data;
    uint64_t id = storage_add_event_listener(ctx->ptr, "on_upload_progress", storage_on_upload_progress_trampoline, box);
    if (id == 0) { free(box); return 0; }
    if (ctx->listeners_len == ctx->listeners_cap) {
        size_t ncap = ctx->listeners_cap ? ctx->listeners_cap * 2 : 4;
        StorageCtxListener* grown = (StorageCtxListener*)realloc(ctx->listeners, ncap * sizeof(StorageCtxListener));
        if (!grown) { storage_remove_event_listener(ctx->ptr, id); free(box); return 0; }
        ctx->listeners = grown;
        ctx->listeners_cap = ncap;
    }
    ctx->listeners[ctx->listeners_len].id = id;
    ctx->listeners[ctx->listeners_len].box = box;
    ctx->listeners_len++;
    return id;
}

/**
 * Unregister a listener and release the box that holds the handler.
 * Call it from inside a listener callback only for the listener that runs.
 * A remove of a different listener releases a box that the dispatch in flight can
 * still call.
 */
static inline bool storage_ctx_remove_event_listener(StorageCtx* ctx, uint64_t id) {
    if (id == 0) return false;
    int rc = storage_remove_event_listener(ctx->ptr, id);
    for (size_t i = 0; i < ctx->listeners_len; i++) {
        if (ctx->listeners[i].id == id) {
            free(ctx->listeners[i].box);
            ctx->listeners[i] = ctx->listeners[ctx->listeners_len - 1];
            ctx->listeners_len--;
            break;
        }
    }
    return rc == 0;
}

typedef void (*StorageUploadInitReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageUploadInitReplyFn fn; void* user_data; } StorageUploadInitCallBox;
static void storage_upload_init_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageUploadInitCallBox* box = (StorageUploadInitCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Opens a session. `filepath` is an absolute path, or a name for a chunked upload. */
static inline int storage_ctx_upload_init(const StorageCtx* ctx, const char* filepath, uint64_t chunkSize, bool advertise, StorageUploadInitReplyFn on_reply, void* user_data) {
    StorageUploadInitReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.filepath = filepath;
    ffi_req.chunkSize = chunkSize;
    ffi_req.advertise = advertise;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageUploadInitReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageUploadInitCallBox* box = (StorageUploadInitCallBox*)malloc(sizeof(StorageUploadInitCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_upload_init(ctx->ptr, storage_upload_init_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageUploadChunkReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageUploadChunkReplyFn fn; void* user_data; } StorageUploadChunkCallBox;
static void storage_upload_chunk_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageUploadChunkCallBox* box = (StorageUploadChunkCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Pushes one chunk into the session's stream and returns once it is consumed. */
static inline int storage_ctx_upload_chunk(const StorageCtx* ctx, const char* sessionId, const NimFfiBytes* data, StorageUploadChunkReplyFn on_reply, void* user_data) {
    StorageUploadChunkReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.sessionId = sessionId;
    ffi_req.data = *data;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageUploadChunkReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageUploadChunkCallBox* box = (StorageUploadChunkCallBox*)malloc(sizeof(StorageUploadChunkCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_upload_chunk(ctx->ptr, storage_upload_chunk_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageUploadFinalizeReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageUploadFinalizeReplyFn fn; void* user_data; } StorageUploadFinalizeCallBox;
static void storage_upload_finalize_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageUploadFinalizeCallBox* box = (StorageUploadFinalizeCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Closes the session's stream and returns the CID of the stored content. */
static inline int storage_ctx_upload_finalize(const StorageCtx* ctx, const char* sessionId, StorageUploadFinalizeReplyFn on_reply, void* user_data) {
    StorageUploadFinalizeReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.sessionId = sessionId;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageUploadFinalizeReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageUploadFinalizeCallBox* box = (StorageUploadFinalizeCallBox*)malloc(sizeof(StorageUploadFinalizeCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_upload_finalize(ctx->ptr, storage_upload_finalize_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageUploadCancelReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageUploadCancelReplyFn fn; void* user_data; } StorageUploadCancelCallBox;
static void storage_upload_cancel_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageUploadCancelCallBox* box = (StorageUploadCancelCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Cancels the session. Cancelling an unknown session succeeds. */
static inline int storage_ctx_upload_cancel(const StorageCtx* ctx, const char* sessionId, StorageUploadCancelReplyFn on_reply, void* user_data) {
    StorageUploadCancelReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.sessionId = sessionId;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageUploadCancelReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageUploadCancelCallBox* box = (StorageUploadCancelCallBox*)malloc(sizeof(StorageUploadCancelCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_upload_cancel(ctx->ptr, storage_upload_cancel_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageUploadFileReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageUploadFileReplyFn fn; void* user_data; } StorageUploadFileCallBox;
static void storage_upload_file_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageUploadFileCallBox* box = (StorageUploadFileCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Uploads the file named at init and returns the CID, firing `on_upload_progress`. */
static inline int storage_ctx_upload_file(const StorageCtx* ctx, const char* sessionId, StorageUploadFileReplyFn on_reply, void* user_data) {
    StorageUploadFileReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.sessionId = sessionId;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageUploadFileReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageUploadFileCallBox* box = (StorageUploadFileCallBox*)malloc(sizeof(StorageUploadFileCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_upload_file(ctx->ptr, storage_upload_file_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDownloadInitReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageDownloadInitReplyFn fn; void* user_data; } StorageDownloadInitCallBox;
static void storage_download_init_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDownloadInitCallBox* box = (StorageDownloadInitCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Opens the single download session for `cid`. `local` reads the local store only.
 * `isPrivate` downloads over Mix and must match an open session for `cid`.
 */
static inline int storage_ctx_download_init(const StorageCtx* ctx, const char* cid, uint64_t chunkSize, bool local, bool isPrivate, bool advertise, StorageDownloadInitReplyFn on_reply, void* user_data) {
    StorageDownloadInitReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    ffi_req.chunkSize = chunkSize;
    ffi_req.local = local;
    ffi_req.isPrivate = isPrivate;
    ffi_req.advertise = advertise;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDownloadInitReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDownloadInitCallBox* box = (StorageDownloadInitCallBox*)malloc(sizeof(StorageDownloadInitCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_download_init(ctx->ptr, storage_download_init_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDownloadChunkReplyFn)(int err_code, const NimFfiBytes* reply, const char* err_msg, void* user_data);
typedef struct { StorageDownloadChunkReplyFn fn; void* user_data; } StorageDownloadChunkCallBox;
static void storage_download_chunk_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDownloadChunkCallBox* box = (StorageDownloadChunkCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    NimFfiBytes out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Bytes, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        nimffi_free_bytes(&out);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    nimffi_free_bytes(&out);
    free(box);
}
/** Reads the next chunk of `cid`. An empty reply means the stream is at EOF. */
static inline int storage_ctx_download_chunk(const StorageCtx* ctx, const char* cid, StorageDownloadChunkReplyFn on_reply, void* user_data) {
    StorageDownloadChunkReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDownloadChunkReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDownloadChunkCallBox* box = (StorageDownloadChunkCallBox*)malloc(sizeof(StorageDownloadChunkCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_download_chunk(ctx->ptr, storage_download_chunk_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDownloadStreamReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageDownloadStreamReplyFn fn; void* user_data; } StorageDownloadStreamCallBox;
static void storage_download_stream_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDownloadStreamCallBox* box = (StorageDownloadStreamCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Streams `cid` to `on_download_chunk`, and to `filepath` when it is set.
 * Fires `on_download_done` on the event queue after the last chunk.
 */
static inline int storage_ctx_download_stream(const StorageCtx* ctx, const char* cid, uint64_t chunkSize, const char* filepath, StorageDownloadStreamReplyFn on_reply, void* user_data) {
    StorageDownloadStreamReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    ffi_req.chunkSize = chunkSize;
    ffi_req.filepath = filepath;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDownloadStreamReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDownloadStreamCallBox* box = (StorageDownloadStreamCallBox*)malloc(sizeof(StorageDownloadStreamCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_download_stream(ctx->ptr, storage_download_stream_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDownloadCancelReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageDownloadCancelReplyFn fn; void* user_data; } StorageDownloadCancelCallBox;
static void storage_download_cancel_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDownloadCancelCallBox* box = (StorageDownloadCancelCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Closes the download session of `cid`, which also stops a running stream,
 * and stops the network download of its dataset (a background fetch too).
 */
static inline int storage_ctx_download_cancel(const StorageCtx* ctx, const char* cid, StorageDownloadCancelReplyFn on_reply, void* user_data) {
    StorageDownloadCancelReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDownloadCancelReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDownloadCancelCallBox* box = (StorageDownloadCancelCallBox*)malloc(sizeof(StorageDownloadCancelCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_download_cancel(ctx->ptr, storage_download_cancel_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDownloadManifestReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageDownloadManifestReplyFn fn; void* user_data; } StorageDownloadManifestCallBox;
static void storage_download_manifest_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDownloadManifestCallBox* box = (StorageDownloadManifestCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns the manifest of `cid` as JSON. `isPrivate` fetches it over Mix. */
static inline int storage_ctx_download_manifest(const StorageCtx* ctx, const char* cid, bool isPrivate, bool advertise, StorageDownloadManifestReplyFn on_reply, void* user_data) {
    StorageDownloadManifestReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    ffi_req.isPrivate = isPrivate;
    ffi_req.advertise = advertise;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDownloadManifestReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDownloadManifestCallBox* box = (StorageDownloadManifestCallBox*)malloc(sizeof(StorageDownloadManifestCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_download_manifest(ctx->ptr, storage_download_manifest_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageStartReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageStartReplyFn fn; void* user_data; } StorageStartCallBox;
static void storage_start_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageStartCallBox* box = (StorageStartCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Starts the node. Starting a running node is a no-op. */
static inline int storage_ctx_start(const StorageCtx* ctx, StorageStartReplyFn on_reply, void* user_data) {
    StorageStartReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageStartReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageStartCallBox* box = (StorageStartCallBox*)malloc(sizeof(StorageStartCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_start(ctx->ptr, storage_start_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageStopReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageStopReplyFn fn; void* user_data; } StorageStopCallBox;
static void storage_stop_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageStopCallBox* box = (StorageStopCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Stops the node without releasing it. It cannot be started again: call storage_destroy next. */
static inline int storage_ctx_stop(const StorageCtx* ctx, StorageStopReplyFn on_reply, void* user_data) {
    StorageStopReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageStopReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageStopCallBox* box = (StorageStopCallBox*)malloc(sizeof(StorageStopCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_stop(ctx->ptr, storage_stop_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageRepoReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageRepoReplyFn fn; void* user_data; } StorageRepoCallBox;
static void storage_repo_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageRepoCallBox* box = (StorageRepoCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns the data directory the node stores into. */
static inline int storage_ctx_repo(const StorageCtx* ctx, StorageRepoReplyFn on_reply, void* user_data) {
    StorageRepoReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageRepoReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageRepoCallBox* box = (StorageRepoCallBox*)malloc(sizeof(StorageRepoCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_repo(ctx->ptr, storage_repo_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageSprReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageSprReplyFn fn; void* user_data; } StorageSprCallBox;
static void storage_spr_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageSprCallBox* box = (StorageSprCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns the node's Signed Peer Record as a URI. */
static inline int storage_ctx_spr(const StorageCtx* ctx, StorageSprReplyFn on_reply, void* user_data) {
    StorageSprReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageSprReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageSprCallBox* box = (StorageSprCallBox*)malloc(sizeof(StorageSprCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_spr(ctx->ptr, storage_spr_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StoragePeerIdReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StoragePeerIdReplyFn fn; void* user_data; } StoragePeerIdCallBox;
static void storage_peer_id_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StoragePeerIdCallBox* box = (StoragePeerIdCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns the node's libp2p peer identity. */
static inline int storage_ctx_peer_id(const StorageCtx* ctx, StoragePeerIdReplyFn on_reply, void* user_data) {
    StoragePeerIdReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StoragePeerIdReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StoragePeerIdCallBox* box = (StoragePeerIdCallBox*)malloc(sizeof(StoragePeerIdCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_peer_id(ctx->ptr, storage_peer_id_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageGetMetricsReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageGetMetricsReplyFn fn; void* user_data; } StorageGetMetricsCallBox;
static void storage_get_metrics_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageGetMetricsCallBox* box = (StorageGetMetricsCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns the process metrics registry as JSON. */
static inline int storage_ctx_get_metrics(const StorageCtx* ctx, StorageGetMetricsReplyFn on_reply, void* user_data) {
    StorageGetMetricsReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageGetMetricsReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageGetMetricsCallBox* box = (StorageGetMetricsCallBox*)malloc(sizeof(StorageGetMetricsCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_get_metrics(ctx->ptr, storage_get_metrics_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDebugReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageDebugReplyFn fn; void* user_data; } StorageDebugCallBox;
static void storage_debug_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDebugCallBox* box = (StorageDebugCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns the P2P node information as JSON. */
static inline int storage_ctx_debug(const StorageCtx* ctx, StorageDebugReplyFn on_reply, void* user_data) {
    StorageDebugReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDebugReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDebugCallBox* box = (StorageDebugCallBox*)malloc(sizeof(StorageDebugCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_debug(ctx->ptr, storage_debug_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StoragePeerDebugReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StoragePeerDebugReplyFn fn; void* user_data; } StoragePeerDebugCallBox;
static void storage_peer_debug_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StoragePeerDebugCallBox* box = (StoragePeerDebugCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns a peer record as JSON. Needs the storage_enable_api_debug_peers flag. */
static inline int storage_ctx_peer_debug(const StorageCtx* ctx, const char* peerId, StoragePeerDebugReplyFn on_reply, void* user_data) {
    StoragePeerDebugReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.peerId = peerId;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StoragePeerDebugReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StoragePeerDebugCallBox* box = (StoragePeerDebugCallBox*)malloc(sizeof(StoragePeerDebugCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_peer_debug(ctx->ptr, storage_peer_debug_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageLogLevelReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageLogLevelReplyFn fn; void* user_data; } StorageLogLevelCallBox;
static void storage_log_level_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageLogLevelCallBox* box = (StorageLogLevelCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Sets the log level at run time: TRACE, DEBUG, INFO, NOTICE, WARN, ERROR or FATAL. */
static inline int storage_ctx_log_level(const StorageCtx* ctx, const char* logLevel, StorageLogLevelReplyFn on_reply, void* user_data) {
    StorageLogLevelReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.logLevel = logLevel;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageLogLevelReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageLogLevelCallBox* box = (StorageLogLevelCallBox*)malloc(sizeof(StorageLogLevelCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_log_level(ctx->ptr, storage_log_level_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageConnectReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageConnectReplyFn fn; void* user_data; } StorageConnectCallBox;
static void storage_connect_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageConnectCallBox* box = (StorageConnectCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Connects over `peerAddresses`, or looks them up in the DHT when the list is empty. */
static inline int storage_ctx_connect(const StorageCtx* ctx, const char* peerId, const StorageSeq_Str* peerAddresses, StorageConnectReplyFn on_reply, void* user_data) {
    StorageConnectReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.peerId = peerId;
    ffi_req.peerAddresses = *peerAddresses;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageConnectReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageConnectCallBox* box = (StorageConnectCallBox*)malloc(sizeof(StorageConnectCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_connect(ctx->ptr, storage_connect_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDisconnectAllReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageDisconnectAllReplyFn fn; void* user_data; } StorageDisconnectAllCallBox;
static void storage_disconnect_all_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDisconnectAllCallBox* box = (StorageDisconnectAllCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Closes every open connection. A phone that moves from Wi-Fi to mobile data
 * keeps its old TCP connections in the switch: they look open, block requests
 * go into them, and nothing fails until the kernel gives up on retransmits
 * (15-30 min). Dropping them all makes the next request dial afresh over the
 * new network. Answers the number of peers dropped.
 */
static inline int storage_ctx_disconnect_all(const StorageCtx* ctx, StorageDisconnectAllReplyFn on_reply, void* user_data) {
    StorageDisconnectAllReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDisconnectAllReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDisconnectAllCallBox* box = (StorageDisconnectAllCallBox*)malloc(sizeof(StorageDisconnectAllCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_disconnect_all(ctx->ptr, storage_disconnect_all_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageListReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageListReplyFn fn; void* user_data; } StorageListCallBox;
static void storage_list_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageListCallBox* box = (StorageListCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns every manifest stored by the node, as JSON. */
static inline int storage_ctx_list(const StorageCtx* ctx, StorageListReplyFn on_reply, void* user_data) {
    StorageListReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageListReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageListCallBox* box = (StorageListCallBox*)malloc(sizeof(StorageListCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_list(ctx->ptr, storage_list_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageSpaceReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageSpaceReplyFn fn; void* user_data; } StorageSpaceCallBox;
static void storage_space_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageSpaceCallBox* box = (StorageSpaceCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Returns the local store quota figures as JSON. */
static inline int storage_ctx_space(const StorageCtx* ctx, StorageSpaceReplyFn on_reply, void* user_data) {
    StorageSpaceReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageSpaceReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageSpaceCallBox* box = (StorageSpaceCallBox*)malloc(sizeof(StorageSpaceCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_space(ctx->ptr, storage_space_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageDeleteReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageDeleteReplyFn fn; void* user_data; } StorageDeleteCallBox;
static void storage_delete_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageDeleteCallBox* box = (StorageDeleteCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Deletes a single block or a whole dataset from the local node. */
static inline int storage_ctx_delete(const StorageCtx* ctx, const char* cid, StorageDeleteReplyFn on_reply, void* user_data) {
    StorageDeleteReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageDeleteReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageDeleteCallBox* box = (StorageDeleteCallBox*)malloc(sizeof(StorageDeleteCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_delete(ctx->ptr, storage_delete_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageFetchReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageFetchReplyFn fn; void* user_data; } StorageFetchCallBox;
static void storage_fetch_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageFetchCallBox* box = (StorageFetchCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Downloads a dataset from the network into the local store, in the background.
 * `isPrivate` downloads over Mix.
 */
static inline int storage_ctx_fetch(const StorageCtx* ctx, const char* cid, bool isPrivate, bool advertise, StorageFetchReplyFn on_reply, void* user_data) {
    StorageFetchReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    ffi_req.isPrivate = isPrivate;
    ffi_req.advertise = advertise;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageFetchReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageFetchCallBox* box = (StorageFetchCallBox*)malloc(sizeof(StorageFetchCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_fetch(ctx->ptr, storage_fetch_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageExistsReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageExistsReplyFn fn; void* user_data; } StorageExistsCallBox;
static void storage_exists_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageExistsCallBox* box = (StorageExistsCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Reports whether the local store holds the block. */
static inline int storage_ctx_exists(const StorageCtx* ctx, const char* cid, StorageExistsReplyFn on_reply, void* user_data) {
    StorageExistsReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageExistsReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageExistsCallBox* box = (StorageExistsCallBox*)malloc(sizeof(StorageExistsCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_exists(ctx->ptr, storage_exists_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageGetAdvertiseReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageGetAdvertiseReplyFn fn; void* user_data; } StorageGetAdvertiseCallBox;
static void storage_get_advertise_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageGetAdvertiseCallBox* box = (StorageGetAdvertiseCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Reports whether the dataset is announced to the DHT and served to peers. */
static inline int storage_ctx_get_advertise(const StorageCtx* ctx, const char* cid, StorageGetAdvertiseReplyFn on_reply, void* user_data) {
    StorageGetAdvertiseReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageGetAdvertiseReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageGetAdvertiseCallBox* box = (StorageGetAdvertiseCallBox*)malloc(sizeof(StorageGetAdvertiseCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_get_advertise(ctx->ptr, storage_get_advertise_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageSetAdvertiseReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageSetAdvertiseReplyFn fn; void* user_data; } StorageSetAdvertiseCallBox;
static void storage_set_advertise_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageSetAdvertiseCallBox* box = (StorageSetAdvertiseCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Turns DHT announce and serving of the dataset on or off. */
static inline int storage_ctx_set_advertise(const StorageCtx* ctx, const char* cid, bool advertise, StorageSetAdvertiseReplyFn on_reply, void* user_data) {
    StorageSetAdvertiseReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.cid = cid;
    ffi_req.advertise = advertise;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageSetAdvertiseReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageSetAdvertiseCallBox* box = (StorageSetAdvertiseCallBox*)malloc(sizeof(StorageSetAdvertiseCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_set_advertise(ctx->ptr, storage_set_advertise_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageNamePublishReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageNamePublishReplyFn fn; void* user_data; } StorageNamePublishCallBox;
static void storage_name_publish_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageNamePublishCallBox* box = (StorageNamePublishCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Publishes a name record for the label and returns the name key.
 * A seqnum of 0 means the current time.
 */
static inline int storage_ctx_name_publish(const StorageCtx* ctx, const char* label, const char* cid, uint64_t seqnum, StorageNamePublishReplyFn on_reply, void* user_data) {
    StorageNamePublishReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.label = label;
    ffi_req.cid = cid;
    ffi_req.seqnum = seqnum;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageNamePublishReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageNamePublishCallBox* box = (StorageNamePublishCallBox*)malloc(sizeof(StorageNamePublishCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_name_publish(ctx->ptr, storage_name_publish_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageNameStopPublishingReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageNameStopPublishingReplyFn fn; void* user_data; } StorageNameStopPublishingCallBox;
static void storage_name_stop_publishing_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageNameStopPublishingCallBox* box = (StorageNameStopPublishingCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Deletes the stored name record of the label. */
static inline int storage_ctx_name_stop_publishing(const StorageCtx* ctx, const char* label, StorageNameStopPublishingReplyFn on_reply, void* user_data) {
    StorageNameStopPublishingReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.label = label;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageNameStopPublishingReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageNameStopPublishingCallBox* box = (StorageNameStopPublishingCallBox*)malloc(sizeof(StorageNameStopPublishingCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_name_stop_publishing(ctx->ptr, storage_name_stop_publishing_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageNameRefreshReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageNameRefreshReplyFn fn; void* user_data; } StorageNameRefreshCallBox;
static void storage_name_refresh_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageNameRefreshCallBox* box = (StorageNameRefreshCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Advertises the name record of the name key in the DHT again. */
static inline int storage_ctx_name_refresh(const StorageCtx* ctx, const char* nameKey, StorageNameRefreshReplyFn on_reply, void* user_data) {
    StorageNameRefreshReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.nameKey = nameKey;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageNameRefreshReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageNameRefreshCallBox* box = (StorageNameRefreshCallBox*)malloc(sizeof(StorageNameRefreshCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_name_refresh(ctx->ptr, storage_name_refresh_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageNameResolveReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageNameResolveReplyFn fn; void* user_data; } StorageNameResolveCallBox;
static void storage_name_resolve_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageNameResolveCallBox* box = (StorageNameResolveCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Returns the CID of the name key, or an empty string when the DHT doesn't
 * have a name record.
 */
static inline int storage_ctx_name_resolve(const StorageCtx* ctx, const char* nameKey, StorageNameResolveReplyFn on_reply, void* user_data) {
    StorageNameResolveReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.nameKey = nameKey;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageNameResolveReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageNameResolveCallBox* box = (StorageNameResolveCallBox*)malloc(sizeof(StorageNameResolveCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_name_resolve(ctx->ptr, storage_name_resolve_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageNameIsKeyReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageNameIsKeyReplyFn fn; void* user_data; } StorageNameIsKeyCallBox;
static void storage_name_is_key_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageNameIsKeyCallBox* box = (StorageNameIsKeyCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/** Reports whether the string is a name key. */
static inline int storage_ctx_name_is_key(const StorageCtx* ctx, const char* nameKey, StorageNameIsKeyReplyFn on_reply, void* user_data) {
    StorageNameIsKeyReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.nameKey = nameKey;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageNameIsKeyReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageNameIsKeyCallBox* box = (StorageNameIsKeyCallBox*)malloc(sizeof(StorageNameIsKeyCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_name_is_key(ctx->ptr, storage_name_is_key_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

typedef void (*StorageNameResolveKeyReplyFn)(int err_code, const char* const* reply, const char* err_msg, void* user_data);
typedef struct { StorageNameResolveKeyReplyFn fn; void* user_data; } StorageNameResolveKeyCallBox;
static void storage_name_resolve_key_reply_trampoline(int ret, const char* msg, size_t len, void* ud) {
    StorageNameResolveKeyCallBox* box = (StorageNameResolveKeyCallBox*)ud;
    /* Non-terminal progress ping: keep the box for the terminal reply. */
    if (ret == NIMFFI_RET_STALE_WARN) return;
    if (!box->fn) {
        free(box);
        return;
    }
    if (ret != 0) {
        char* em = nimffi_dup_cstr_n(msg ? msg : "", msg ? len : 0);
        box->fn(ret, NULL, em ? em : "FFI call failed", box->user_data);
        free(em);
        free(box);
        return;
    }
    char* err = NULL;
    const char* out;
    memset(&out, 0, sizeof(out));
    int dec = nimffi_decode_from_buf(storage_decv_Str, (const uint8_t*)msg, len, &out, &err);
    if (dec != 0) {
        box->fn(-1, NULL, err ? err : "decode failed", box->user_data);
        free(err);
        do { free((void*)out); out = NULL; } while (0);
        free(box);
        return;
    }
    box->fn(NIMFFI_RET_OK, &out, NULL, box->user_data);
    do { free((void*)out); out = NULL; } while (0);
    free(box);
}
/**
 * Returns the CID of the name that the peer publishes for the label, or an
 * empty string when the DHT doesn't have a name record.
 */
static inline int storage_ctx_name_resolve_key(const StorageCtx* ctx, const char* peerId, const char* label, StorageNameResolveKeyReplyFn on_reply, void* user_data) {
    StorageNameResolveKeyReq ffi_req;
    memset(&ffi_req, 0, sizeof(ffi_req));
    ffi_req.peerId = peerId;
    ffi_req.label = label;
    uint8_t* req_buf = NULL;
    size_t req_len = 0;
    char* err = NULL;
    if (nimffi_encode_to_buf(storage_encv_StorageNameResolveKeyReq, &ffi_req, &req_buf, &req_len, &err) != 0) {
        if (on_reply) on_reply(-1, NULL, err ? err : "encode failed", user_data);
        free(err);
        return -1;
    }
    StorageNameResolveKeyCallBox* box = (StorageNameResolveKeyCallBox*)malloc(sizeof(StorageNameResolveKeyCallBox));
    if (!box) {
        free(req_buf);
        if (on_reply) on_reply(-1, NULL, "out of memory", user_data);
        return -1;
    }
    box->fn = on_reply;
    box->user_data = user_data;
    int ret = storage_name_resolve_key(ctx->ptr, storage_name_resolve_key_reply_trampoline, box, req_buf, req_len);
    free(req_buf);
    if (ret == NIMFFI_RET_MISSING_CALLBACK) {
        if (on_reply) on_reply(-1, NULL, "RET_MISSING_CALLBACK (internal error)", user_data);
        free(box);
        return -1;
    }
    return ret;
}

#endif /* NIM_FFI_LIB_STORAGE_H_INCLUDED */
