#include "download_queue.hpp"
#include "app.hpp"
#include "app_paths.hpp"
#include "download_jobs.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/option_box.hpp"

#include <atomic>

namespace sphaira::dlqueue {
namespace {

auto QueuePath() -> fs::FsPath {
    return fs::FsPath{(paths::DATA_ROOT + "/pending_downloads.txt").c_str()};
}

auto SizeOnSd(fs::FsNativeSd& sd, const std::string& path) -> s64 {
    fs::File f;
    s64 size{};
    if (R_FAILED(sd.OpenFile(fs::FsPath{path.c_str()}, FsOpenMode_Read, &f)) || R_FAILED(f.GetSize(&size))) {
        return -1;
    }
    return size;
}

// a file counts as finished when it is in place with the size the list says
auto Unfinished(fs::FsNativeSd& sd, const Queue& q) -> Queue {
    Queue out{q.title, {}};
    for (const auto& i : q.items) {
        const auto size = SizeOnSd(sd, i.dest);
        if (i.size ? size != static_cast<s64>(i.size) : size < 0) { // size 0 = unknown: being there is enough
            out.items.push_back(i);
        }
    }
    return out;
}

auto Load() -> std::optional<Queue> {
    fs::FsNativeSd sd;
    std::vector<u8> data;
    if (R_FAILED(sd.GetFsOpenResult()) || !sd.FileExists(QueuePath()) || R_FAILED(sd.read_entire_file(QueuePath(), data)) || data.empty()) {
        return std::nullopt;
    }
    return Parse({reinterpret_cast<const char*>(data.data()), data.size()});
}

auto ToJobs(const Queue& q) -> std::vector<jobs::Job> {
    std::vector<jobs::Job> out;
    for (const auto& i : q.items) {
        // a game archive of the ROM downloader goes on being unpacked after the restart
        const bool roms = i.dest.rfind("/tico/roms/", 0) == 0 || i.dest.rfind("/roms/", 0) == 0;
        out.push_back({i.url, i.dest, i.hash, static_cast<hash::Type>(i.hash_type), i.size, roms});
    }
    return out;
}

void DeleteUnfinished(const Queue& left) {
    fs::FsNativeSd sd;
    for (const auto& i : left.items) {
        sd.DeleteFile(fs::FsPath{(i.dest + ".part").c_str()});
        sd.DeleteFile(fs::FsPath{(i.dest + ".part.map").c_str()});
    }
    Clear();
    log_write("[queue] %zu unfinished files deleted\n", left.items.size());
}

} // namespace

void Save(const Queue& q) {
    fs::FsNativeSd sd;
    if (R_FAILED(sd.GetFsOpenResult())) return;
    const auto text = Serialize(q);
    sd.CreateDirectoryRecursivelyWithPath(QueuePath());
    sd.write_entire_file(QueuePath(), std::vector<u8>(text.begin(), text.end()));
}

void Clear() {
    fs::FsNativeSd sd;
    if (R_SUCCEEDED(sd.GetFsOpenResult())) sd.DeleteFile(QueuePath());
}

bool PromptAtStart() {
    static std::atomic_bool asked{false};
    if (asked.exchange(true)) return false;

    const auto queue = Load();
    if (!queue) return false;
    fs::FsNativeSd sd;
    const auto left = Unfinished(sd, *queue);
    if (left.items.empty()) { // everything arrived, only the end of the run was lost
        Clear();
        return false;
    }
    log_write("[queue] \"%s\": %zu of %zu files are not finished\n", queue->title.c_str(), left.items.size(), queue->items.size());

    const std::string message = "The download was not finished"_i18n + ":\n" + queue->title + "\n" +
        std::to_string(left.items.size()) + " " + "files"_i18n + ", " + ui::menu::grid::FormatBytes(TotalSize(left));
    App::Push<ui::OptionBox>(message, "Ask next time"_i18n, "Continue the download"_i18n, "Delete unfinished files"_i18n, 1,
        [left](auto op) {
            if (!op) return; // B: the same as "Ask next time"
            if (*op == 1) {
                jobs::Run(left.title, ToJobs(left));
            } else if (*op == 2) {
                DeleteUnfinished(left);
            }
        });
    return true;
}

} // namespace sphaira::dlqueue
