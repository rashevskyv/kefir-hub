#pragma once

// Shared by the dump (sw2_dump.cpp) and the NUP hash cache / MTP stream (sw2_nup.cpp).
#ifdef __SWITCH2__

#include "nup_layout.hpp"
#include "title_info.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::sw2dump {

// one installed component, its file systems open and (after a scan) its trees.
struct Part {
    NsApplicationContentMetaStatus status{};
    nup::Kind kind{};
    std::string folder;           // extracted layout: base, game, dlc/<ID>/0
    FsFileSystem exefs{}, romfs{};
    bool has_exefs{}, has_romfs{};
    nup::Node exefs_tree{"exefs", true}, romfs_tree{"romfs", true};

    ~Part() {
        if (has_exefs) fsFsClose(&exefs);
        if (has_romfs) fsFsClose(&romfs);
    }
};

struct Progress {
    ui::ProgressBox* pbox{};
    s64 done{}, total{};
};

// opens every installed component of the game (or only ids); scan fills the trees and pr.total.
// Needs fsldrInitialize. A part with nothing readable is left out.
Result OpenParts(u64 app_id, const std::vector<u64>& ids, bool scan, std::vector<std::unique_ptr<Part>>& parts, Progress& pr);

// reads one file, hashes it into file.sha and, with out, writes it at out_off. pr.pbox may be null.
Result CopyData(FsFileSystem* fs, const std::string& path, nup::Node& file, FsFile* out, s64 out_off, std::vector<u8>& buf, Progress& pr);

nup::Hash Sha(const void* data, size_t size);

// the package of a part, with its trees.
nup::Package ToPackage(const Part& p);

// a file in NUP index order with where to read it.
struct Src { nup::Node* node; FsFileSystem* fs; std::string path; };
void Walk(nup::Node& dir, FsFileSystem* fs, const std::string& path, std::vector<Src>& out);

// /config/kefir/nup/<ID>_v<version>.txt: the hashed tree of one part.
std::string CachePath(const NsApplicationContentMetaStatus& st);
void SaveCache(const NsApplicationContentMetaStatus& st, const nup::Node& root);

} // namespace sphaira::sw2dump

#endif // __SWITCH2__
