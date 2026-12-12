#pragma once

#include "title_info.hpp"
#include "defines.hpp"
#include "log.hpp"
#include <switch.h>
#include <vector>

namespace sphaira::title {

// a move runs on a worker thread while the menu underneath keeps issuing ncm
// requests from its Draw() (icons, per-title sizes). the kernel serialises
// requests per session, so sharing the global handles would park every frame
// behind a multi-MiB transfer and freeze the ui - the move gets its own.
struct NcmSession {
    NcmContentStorage cs{};
    NcmContentMetaDatabase db{};

    Result Open(u8 storage_id) {
        R_TRY(ncmOpenContentStorage(std::addressof(cs), (NcmStorageId)storage_id));
        R_TRY(ncmOpenContentMetaDatabase(std::addressof(db), (NcmStorageId)storage_id));
        R_SUCCEED();
    }

    ~NcmSession() {
        ncmContentStorageClose(std::addressof(cs));
        ncmContentMetaDatabaseClose(std::addressof(db));
    }
};

// undoes everything a component copy placed on the target storage. armed until
// Commit(), which is only reached once the application record points at the new
// storage - up to that moment the source copy is still whole and still the one
// the system launches from.
struct MoveRollback {
    NcmContentStorage* cs{};
    NcmContentMetaDatabase* db{};
    std::vector<NcmPlaceHolderId> placeholders{};
    std::vector<NcmContentId> registered{};
    NcmContentMetaKey meta_key{};
    bool has_meta{};
    bool committed{};

    void Commit() {
        committed = true;
    }

    ~MoveRollback() {
        if (committed) {
            return;
        }

        log_write("[MOVE] rolling back %zu placeholders, %zu ncas, meta: %u\n", placeholders.size(), registered.size(), has_meta);

        if (has_meta) {
            ncmContentMetaDatabaseRemove(db, std::addressof(meta_key));
            ncmContentMetaDatabaseCommit(db);
        }
        for (const auto& id : registered) {
            ncmContentStorageDelete(cs, std::addressof(id));
        }
        for (const auto& id : placeholders) {
            ncmContentStorageDeletePlaceHolder(cs, std::addressof(id));
        }
    }
};

// defined in title_move.cpp
Result GetComponentContents(NcmContentMetaDatabase& db, const NsApplicationContentMetaStatus& status, NcmContentMetaKey& key, std::vector<NcmContentInfo>& infos);
// writes the application record so that `key` resolves to target_storage (adds it if missing).
Result RepointApplicationRecord(u64 app_id, const NcmContentMetaKey& key, NcmStorageId target_storage);

void FakeNacpEntry(ThreadResultData* e);
bool TryParseNacpV2(const u8* raw_nacp, size_t raw_size, char* out_name, char* out_author);
Result LoadControlManual(u64 id, NacpStruct& nacp, ThreadResultData* data);

} // namespace sphaira::title
