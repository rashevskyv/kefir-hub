#include "download_jobs.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "download_parallel.hpp"
#include "download_queue.hpp"
#include "archive_volumes.hpp"
#include "download_unpack.hpp"
#include "download_segments.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "rom_unpack.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/grid_menu_base.hpp"

#include <cstring>
#include <memory>
#include <algorithm>
#include <mutex>
#include <set>
#include <strings.h>

namespace sphaira::jobs {
namespace {

struct Outcome {
    int downloaded{};
    int skipped{};
    int failed{};
    std::string last_error;
    std::string conflict_path;
    UnpackStats unpacked;
};

// the list on the card, shared with the unpacking thread: an archive that is unpacked and deleted is no longer to fetch
struct SavedQueue {
    std::mutex mutex;
    dlqueue::Queue queue;
    bool saved{};
};

auto BaseName(const std::string& path) -> std::string {
    const auto slash = path.rfind('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

auto FileSizeOnSd(fs::Fs& fs, const fs::FsPath& path) -> s64 {
    fs::File f;
    if (R_FAILED(fs.OpenFile(path, FsOpenMode_Read, &f))) {
        return -1;
    }
    s64 size{};
    if (R_FAILED(f.GetSize(&size))) {
        return -1;
    }
    return size;
}

// `done` of `total` bytes of the whole list were fetched before this job: the second bar of the box follows the whole list
auto Fetch(ui::ProgressBox* pbox, fs::Fs& fs, const Job& job, Outcome& out, std::uint64_t done, std::uint64_t total) -> Result {
    const fs::FsPath dest{job.dest};
    const auto conflict = [&](const std::string& path) -> Result {
        log_write("[jobs] path conflict: %s (destination %s)\n", path.c_str(), job.dest.c_str());
        out.failed++;
        out.last_error = job.dest;
        out.conflict_path = path;
        R_SUCCEED();
    };
    if (fs.DirExists(dest)) {
        return conflict(job.dest);
    }
    if (job.size && FileSizeOnSd(fs, dest) == static_cast<s64>(job.size)) {
        out.skipped++;
        R_SUCCEED();
    }
    // an archive that was unpacked is gone, but its game is there: not downloaded again
    if (job.unpack && rom::IsUnpackable(job.dest)) {
        const auto stem = job.dest.substr(0, job.dest.rfind('/') + 1) + rom::ArchiveStem(job.dest);
        for (const auto ext : rom::GAME_EXTENSIONS) {
            if (fs.FileExists(fs::FsPath{stem + std::string{ext}})) {
                out.skipped++;
                R_SUCCEED();
            }
        }
    }

    const fs::FsPath part{job.dest + ".part"};
    const fs::FsPath part_map{job.dest + ".part.map"};
    const auto dir_rc = fs.CreateDirectoryRecursivelyWithPath(dest);
    // A file can occupy an ancestor that this job needs as a folder. The
    // recursive mkdir helper may report that path as already existing.
    for (size_t slash = job.dest.find('/', 1); slash != std::string::npos; slash = job.dest.find('/', slash + 1)) {
        const auto ancestor = job.dest.substr(0, slash);
        if (fs.FileExists(fs::FsPath{ancestor})) {
            return conflict(ancestor);
        }
    }
    R_TRY(dir_rc);
    pbox->NewTransfer(BaseName(job.dest));
    const auto name = BaseName(job.dest);
    const curl::OnProgress on_progress{[pbox, done, total, name, shown = s64{-1}](s64 dltotal, s64 dlnow, s64 connections, s64) mutable {
        if (pbox->ShouldExit()) {
            return false;
        }
        // a big file comes over several connections: the box says how many are alive, and the file is named with them
        if (connections != shown) {
            shown = connections;
            pbox->SetTransfer(connections > 0 ? name + " · " + std::to_string(connections) + " " + "connections"_i18n : name);
        }
        pbox->UpdateTransfer(dlnow, dltotal);
        if (total) {
            pbox->SetOverall(static_cast<s64>(done) + dlnow, static_cast<s64>(total), true);
        }
        return true;
    }};

    // a big file of a known size comes over several connections, and goes on where it stopped after a cancel or a failure
    bool fetched = false;
    if (job.size >= segments::MIN_SIZE && (job.url.rfind("http://", 0) == 0 || job.url.rfind("https://", 0) == 0)) {
        const auto par = curl::ToFileParallel(job.url, part, static_cast<s64>(job.size), on_progress);
        R_TRY(pbox->ShouldExitResult());
        if (par.status == curl::ParallelStatus::Failed || par.status == curl::ParallelStatus::Cancelled) {
            log_write("[jobs] %s: parallel download failed, http %ld; the part stays for a next try\n", job.dest.c_str(), par.code);
            out.failed++;
            out.last_error = BaseName(job.dest);
            R_SUCCEED();
        }
        fetched = par.status == curl::ParallelStatus::Done;
    }

    if (!fetched) {
        fs.DeleteFile(part);
        fs.DeleteFile(part_map);
        const auto result = curl::Api().ToFile(curl::Url{job.url}, curl::Path{part}, curl::OnProgress{on_progress});
        R_TRY(pbox->ShouldExitResult());
        const auto got = FileSizeOnSd(fs, part);
        if (!result.success || got < 0 || (job.size && got != static_cast<s64>(job.size))) {
            log_write("[jobs] %s: http %ld, size %lld (want %llu)\n", job.dest.c_str(), result.code,
                static_cast<long long>(got), static_cast<unsigned long long>(job.size));
            fs.DeleteFile(part);
            out.failed++;
            out.last_error = BaseName(job.dest);
            R_SUCCEED();
        }
    }

    if (!job.hash.empty()) {
        std::string hex;
        R_TRY(hash::Hash(pbox, job.hash_type, &fs, part, hex));
        if (strncasecmp(hex.c_str(), job.hash.c_str(), job.hash.size()) != 0) {
            log_write("[jobs] %s: hash %s, want %s\n", job.dest.c_str(), hex.c_str(), job.hash.c_str());
            fs.DeleteFile(part);
            fs.DeleteFile(part_map);
            out.failed++;
            out.last_error = BaseName(job.dest);
            R_SUCCEED();
        }
    }

    const auto delete_rc = fs.DeleteFile(dest);
    if (R_FAILED(delete_rc) && delete_rc != FsError_PathNotFound && delete_rc != FsError_FileNotFound) {
        return delete_rc;
    }
    const auto rename_rc = fs.RenameFile(part, dest);
    if (rename_rc == FsError_PathAlreadyExists && fs.DirExists(dest)) {
        return conflict(job.dest);
    }
    R_TRY(rename_rc);
    fs.DeleteFile(part_map);
    out.downloaded++;
    R_SUCCEED();
}

} // namespace

auto Describe(const std::vector<Job>& jobs) -> std::string {
    return std::to_string(jobs.size()) + " " + "files"_i18n + ", " + ui::menu::grid::FormatBytes(TotalSize(jobs));
}

void Run(const std::string& title, std::vector<Job> jobs, std::function<void()> on_done) {
    // the list goes to the card first: if the console switches off in the middle, the next start offers to go on
    // (only a list with a big file, the ones that can be long: a small BIOS download must not replace a list still waiting)
    dlqueue::Queue queue{title, {}};
    bool big = false;
    for (const auto& j : jobs) {
        queue.items.push_back({j.url, j.dest, j.hash, static_cast<int>(j.hash_type), j.size});
        big = big || j.size >= segments::MIN_SIZE;
    }
    if (big) {
        dlqueue::Save(queue);
    }

    auto out = std::make_shared<Outcome>();
    auto saved = std::make_shared<SavedQueue>();
    saved->queue = queue;
    saved->saved = big;
    App::Push<ui::ProgressBox>(0, title, "", [jobs = std::move(jobs), out, saved](auto pbox) -> Result {
        fs::FsNativeSd fs;
        R_TRY(fs.GetFsOpenResult());
        Unpacker unpacker{pbox, [saved](const std::string& path) {
            std::lock_guard lock{saved->mutex};
            std::erase_if(saved->queue.items, [&](const auto& item) { return item.dest == path; });
            if (!saved->saved) return;
            if (saved->queue.items.empty()) dlqueue::Clear(); else dlqueue::Save(saved->queue);
        }};
        // the second bar is for a list of several files: by bytes when the sizes are known, else by the file count
        const auto total = TotalSize(jobs);
        std::uint64_t done = 0;
        std::set<std::string> fetched; // the files of this list that are on the card and may be unpacked
        for (size_t i = 0; i < jobs.size(); i++) {
            R_TRY(pbox->ShouldExitResult());
            pbox->SetTitle(std::to_string(i + 1) + " / " + std::to_string(jobs.size()));
            if (jobs.size() > 1) {
                pbox->SetOverall(total ? static_cast<s64>(done) : static_cast<s64>(i), total ? static_cast<s64>(total) : static_cast<s64>(jobs.size()), total != 0);
            }
            const int failed_before = out->failed;
            R_TRY(Fetch(pbox, fs, jobs[i], *out, done, jobs.size() > 1 ? total : 0));
            done += jobs[i].size;
            if (!jobs[i].unpack || out->failed != failed_before) continue;
            fetched.insert(jobs[i].dest);
            // a split archive goes to the thread when its last part is here, as its first volume; one file at once
            const auto dir = jobs[i].dest.substr(0, jobs[i].dest.rfind('/') + 1);
            std::vector<std::string> names;
            for (const auto& j : jobs) {
                if (j.dest.rfind(dir, 0) == 0 && j.dest.find('/', dir.size()) == std::string::npos) names.push_back(j.dest.substr(dir.size()));
            }
            const auto volumes = archive::Volumes(jobs[i].dest.substr(dir.size()), names);
            const bool whole = std::ranges::all_of(volumes, [&](const auto& v) { return fetched.contains(dir + v); });
            if (whole && rom::IsUnpackable(dir + volumes.front())) {
                unpacker.Push(dir + volumes.front()); // the thread takes it while the next file downloads
            }
        }
        pbox->SetTitle("Unpacking"_i18n);
        out->unpacked = unpacker.Finish();
        R_TRY(pbox->ShouldExitResult()); // a cancel during the last unpack ends the list as a cancel
        R_SUCCEED();
    }, [out, title, on_done, big](Result rc) {
        log_write("[jobs] %s: %d downloaded, %d skipped, %d failed, rc 0x%X\n", title.c_str(),
            out->downloaded, out->skipped, out->failed, rc);
        ON_SCOPE_EXIT(if (on_done) on_done());
        // the list stays for the next start when the Hub is closing or something failed; a finished list or a cancel by the user ends it
        if (big && !App::IsExiting() && (rc == Result_TransferCancelled || (R_SUCCEEDED(rc) && !out->failed))) {
            dlqueue::Clear();
        }
        if (rc == Result_TransferCancelled) {
            return;
        }
        App::PushErrorBox(rc, "Download failed"_i18n);
        if (R_FAILED(rc)) {
            return;
        }
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%d %s, %d %s, %d %s",
            out->downloaded, "downloaded"_i18n.c_str(), out->skipped, "already there"_i18n.c_str(),
            out->failed, "failed"_i18n.c_str());
        std::string text = buf;
        if (out->unpacked.unpacked) {
            text += ", " + std::to_string(out->unpacked.unpacked) + " " + "unpacked"_i18n;
        }
        if (out->failed) {
            text += "\n" + "Last failed file: "_i18n + out->last_error;
            if (!out->conflict_path.empty()) {
                text += "\n\n" + "A file and a folder need the same path. Rename or move the existing item, then try again."_i18n + "\n" + out->conflict_path;
            }
            App::Push<ui::OptionBox>(text, "OK"_i18n);
        } else if (out->unpacked.kept) {
            // an archive that did not unpack stays on the card as it came: a set inside another archive, no room, an error
            App::Push<ui::OptionBox>(text + "\n" + std::to_string(out->unpacked.kept) + " " + "archives stay packed (see the log). Unpack them on a computer or with the file manager."_i18n
                + "\n" + out->unpacked.last_kept, "OK"_i18n);
        } else {
            App::Notify(text);
        }
    });
}

} // namespace sphaira::jobs
