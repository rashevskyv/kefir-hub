#include "ui/menus/save/save_long_paths_fs.hpp"
#include "save_long_paths.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <yyjson.h>
#include <cstdlib>

namespace sphaira::ui::menu::save {
namespace {

// one byte spare: the zip writer appends '/' to folder names.
constexpr std::size_t CAPACITY = sizeof(fs::FsPath) - 1;

struct Io {
    fs::Fs* fs;

    auto List(const std::string& dir, std::vector<std::pair<std::string, bool>>& out) -> unsigned {
        fs::Dir d;
        if (const auto rc = fs->OpenDirectory(dir, FsDirOpenMode_ReadDirs|FsDirOpenMode_ReadFiles|FsDirOpenMode_NoFileSize, &d); R_FAILED(rc)) {
            return rc;
        }
        std::vector<FsDirectoryEntry> entries;
        if (const auto rc = d.ReadAll(entries); R_FAILED(rc)) {
            return rc;
        }
        for (const auto& e : entries) {
            out.emplace_back(e.name, e.type == FsDirEntryType_Dir);
        }
        return 0;
    }

    auto MakeDir(const std::string& path) -> unsigned {
        return fs->CreateDirectory(path);
    }

    auto Rename(const std::string& from, const std::string& to) -> unsigned {
        log_write("[SAVE] long path: %s -> %s\n", from.c_str(), to.c_str());
        // a zip without folder entries does not recreate an emptied parent.
        fs->CreateDirectoryRecursivelyWithPath(to);
        return fs->RenameDirectory(from, to);
    }
};

} // namespace

Result FlattenLongPaths(fs::Fs* save_fs, bool* out_moved) {
    *out_moved = false;
    Io io{save_fs};
    std::vector<std::string> moved;
    const Result walk_rc = save_long::Flatten(io, "/", CAPACITY, moved);
    if (R_FAILED(walk_rc)) {
        save_long::Relink(io, moved);
        R_THROW(walk_rc);
    }
    if (moved.empty()) {
        R_SUCCEED();
    }

    auto doc = yyjson_mut_doc_new(nullptr);
    ON_SCOPE_EXIT(yyjson_mut_doc_free(doc));
    auto root = yyjson_mut_arr(doc);
    yyjson_mut_doc_set_root(doc, root);
    for (const auto& path : moved) {
        yyjson_mut_arr_add_str(doc, root, path.c_str());
    }

    size_t len{};
    auto json = yyjson_mut_write(doc, YYJSON_WRITE_PRETTY, &len);
    R_UNLESS(json, FsError_InvalidSize);
    ON_SCOPE_EXIT(std::free(json));
    R_TRY(save_fs->write_entire_file(save_long::MAP, std::vector<u8>(json, json + len)));
    *out_moved = true;
    R_SUCCEED();
}

Result RelinkLongPaths(fs::Fs* save_fs, bool* out_changed) {
    *out_changed = false;
    if (!save_fs->FileExists(save_long::MAP)) {
        R_SUCCEED();
    }

    std::vector<u8> data;
    R_TRY(save_fs->read_entire_file(save_long::MAP, data));
    auto doc = yyjson_read(reinterpret_cast<const char*>(data.data()), data.size(), YYJSON_READ_NOFLAG);
    R_UNLESS(doc, FsError_InvalidSize);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));

    std::vector<std::string> moved;
    size_t idx, max;
    yyjson_val* v;
    yyjson_arr_foreach(yyjson_doc_get_root(doc), idx, max, v) {
        const char* path = yyjson_get_str(v);
        R_UNLESS(path && path[0] == '/' && yyjson_get_len(v) < CAPACITY, FsError_TooLongPath);
        moved.emplace_back(path);
    }

    Io io{save_fs};
    R_TRY(save_long::Relink(io, moved));
    R_TRY(save_fs->DeleteFile(save_long::MAP));
    R_TRY(save_fs->DeleteDirectory(save_long::DIR));
    *out_changed = true;
    R_SUCCEED();
}

} // namespace sphaira::ui::menu::save
