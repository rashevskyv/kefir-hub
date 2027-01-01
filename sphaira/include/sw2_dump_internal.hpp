#pragma once

// Shared by the dump (sw2_dump.cpp) and the NUP hash cache / MTP stream (sw2_nup.cpp).
#ifdef __SWITCH2__

#include "nup_layout.hpp"
#include "romfs_index.hpp"
#include "title_info.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::sw2dump {

// a RomFS read from a raw data storage: fsp-srv 206 and the data id open give no file system.
struct RomStorage {
    FsStorage storage{};
    romfs::Header header{};
    romfs::Files files;
};

// where a file is read: a file system, or a RomFS storage (then fs is null).
struct Source {
    FsFileSystem* fs{};
    RomStorage* rom{};
};

// one installed component, its file systems open and (after a scan) its trees.
struct Part {
    NsApplicationContentMetaStatus status{};
    nup::Kind kind{};
    std::string folder;           // extracted layout: base, game, dlc/<ID>/0
    FsFileSystem exefs{}, romfs{};
    RomStorage rom{};
    bool has_exefs{}, has_romfs{}, rom_storage{};
    bool ask_license{};           // es may be asked for the title key (once per part)
    Service license{};            // the es context that holds the key: closed last, with the part
    nup::Node exefs_tree{"exefs", true}, romfs_tree{"romfs", true};

    Source Exefs() { return {&exefs}; }
    Source Romfs() { return rom_storage ? Source{nullptr, &rom} : Source{&romfs}; }

    ~Part() {
        if (has_exefs) fsFsClose(&exefs);
        if (has_romfs) rom_storage ? fsStorageClose(&rom.storage) : fsFsClose(&romfs);
        serviceClose(&license);
    }
};

struct Progress {
    ui::ProgressBox* pbox{};
    s64 done{}, total{};
};

// opens every installed component of the game (or only ids); scan fills the trees and pr.total.
// license = ask es for a missing title key: only when the user copies the game, never on start.
// Needs fsldrInitialize. A part with nothing readable is left out.
Result OpenParts(u64 app_id, const std::vector<u64>& ids, bool scan, bool license, std::vector<std::unique_ptr<Part>>& parts, Progress& pr);

// the data storage of the game the Hub runs in the place of: its RomFS with the update (sw2_browse.cpp).
Result OpenRunningStorage(FsStorage& out, u64 app_id);

// reads one file, hashes it into file.sha and, with out, writes it at out_off. pr.pbox may be null.
Result CopyData(Source src, const std::string& path, nup::Node& file, FsFile* out, s64 out_off, std::vector<u8>& buf, Progress& pr);

// size bytes at off of one file of a RomFS storage.
Result RomRead(RomStorage& rom, const std::string& path, u64 off, void* buf, u64 size);

nup::Hash Sha(const void* data, size_t size);

// the package of a part, with its trees.
nup::Package ToPackage(const Part& p);

// a file in NUP index order with where to read it.
struct Src { nup::Node* node; Source src; std::string path; };
void Walk(nup::Node& dir, Source src, const std::string& path, std::vector<Src>& out);

// /config/kefir/nup/<ID>_v<version>.txt: the hashed tree of one part.
std::string CachePath(const NsApplicationContentMetaStatus& st);
void SaveCache(const NsApplicationContentMetaStatus& st, const nup::Node& root);

} // namespace sphaira::sw2dump

#endif // __SWITCH2__
