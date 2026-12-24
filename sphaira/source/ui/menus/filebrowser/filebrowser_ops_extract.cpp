// Extract in the file browser. New files are written at once; the first file that is already there
// raises a question and extraction goes on: files that are there wait until the answer, then a second
// pass over the archive writes the ones the answer replaces (2026-12-05: a .kefir-sd.tar was written
// silently over an MTP copy of the same game; the owner wants a question that never stops the unpack).
#include "ui/menus/filebrowser.hpp"
#include "archive_extract.hpp"
#include "archive_extract_plan.hpp"
#include "evman.hpp"
#include "path_util.hpp"
#include "sd_bundle_rules.hpp"
#include "zip_extract_plan.hpp"
#include "ui/menus/filebrowser_delete_tree.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/error_box.hpp"
#include "threaded_file_transfer.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace sphaira::ui::menu::filebrowser {
namespace {

// a microSD bundle (DBI Backend Qt) keeps the rules it has when it is installed: nothing under
// Nintendo/, emuMMC/ or bootloader/, and a port's save that is already there stays.
bool Refused(fs::Fs* fs, bool bundle, const std::string& rel, const fs::FsPath& dest) {
    return bundle && (!sd_bundle::IsWritable(rel) || (sd_bundle::IsSaveData(rel) && fs->FileExists(dest)));
}

// the modification time of the file at `dest`, 0 when unknown.
s64 Mtime(fs::Fs* fs, const fs::FsPath& dest) {
    FsTimeStampRaw ts{};
    // ponytail: the card's FAT times are local, an archive's are UTC; "older" can be off by the time zone.
    return R_SUCCEEDED(fs->GetFileTimeStampRaw(dest, &ts)) && ts.is_valid ? static_cast<s64>(ts.modified) : 0;
}

constexpr int UNANSWERED = -1;

// the user's answer, shared by the worker and the question (which may outlive the box).
struct Answer {
    std::atomic<int> ow{UNANSWERED}; // an archive::Overwrite once answered
    std::atomic<bool> asked{false};
};

// shown on the main thread; B counts as "keep".
void Ask(const std::shared_ptr<Answer>& answer) {
    evman::push(evman::FunctionalEventData{[answer]() {
        PopupList::Items items;
        items.emplace_back("Replace all"_i18n);
        items.emplace_back("Replace older files only"_i18n);
        items.emplace_back("Keep the files that are there"_i18n);
        auto popup = std::make_unique<PopupList>("Some files are already there"_i18n, items, [answer](auto op) {
            const archive::Overwrite ow[] = { archive::Overwrite::All, archive::Overwrite::Older, archive::Overwrite::Keep };
            answer->ow = static_cast<int>(op ? ow[std::min<s64>(*op, 2)] : archive::Overwrite::Keep);
            log_write("[extract] answer %d\n", answer->ow.load());
        });
        // B pops the list without the callback: without this the worker would wait forever.
        popup->SetOnCancel([answer]() { answer->ow = static_cast<int>(archive::Overwrite::Keep); });
        App::Push(std::move(popup));
    }});
}

// the worker waits here only when files are left for the answer; cancel still works.
Result WaitForAnswer(ProgressBox* pbox, const Answer& answer) {
    if (answer.ow.load() == UNANSWERED) {
        pbox->NewTransfer("Waiting for your answer"_i18n);
    }
    while (answer.ow.load() == UNANSWERED) {
        R_TRY(pbox->CheckCancelled());
        svcSleepThread(100'000'000);
    }
    R_SUCCEED();
}

} // namespace

void FsView::UnzipFiles(fs::FsPath dir_path, bool own_folder) {
    ExtractFiles(dir_path.empty() ? m_path : dir_path, own_folder, GetSelectedEntries());
}

void FsView::ExtractFiles(fs::FsPath base_path, bool own_folder, std::vector<FileEntry> targets) {
    // what the interrupted archive added to its folder, for the "delete what was extracted" offer
    auto created = std::make_shared<std::vector<fs::FsPath>>();
    auto answer = std::make_shared<Answer>();

    // no CPU boost: FastLoad clocks the GPU down to 76.8 MHz and extracting is I/O, not CPU work. With it the
    // box stood still 30 s and more in draw while a 1.9 GB .kefir-sd.tar was written (2026-12-05).
    App::Push<ui::ProgressBox>(0, "Extracting "_i18n, "", [this, base_path, own_folder, targets, created, answer](auto pbox) -> Result {
        const auto is_hdd_fs = m_fs->Root().starts_with("ums");

        for (auto& e : targets) {
            pbox->SetTitle(e.GetName());
            const auto zip_out = GetNewPath(e);
            const fs::FsPath dir_path = own_folder ? fs::FsPath{zip_extract::NewFolderDest(base_path, e.GetName())} : base_path;
            const bool bundle = sd_bundle::IsBundleName(e.GetName());

            // ponytail: top-level names only; files an archive adds inside a folder that was already there stay.
            // A new destination folder is taken whole.
            std::vector<FsDirectoryEntry> before;
            const bool new_dir = !m_fs->DirExists(dir_path);
            if (!new_dir) {
                delete_tree::List(m_fs.get(), dir_path, before);
            }
            ON_SCOPE_EXIT(
                if (pbox->ShouldExit()) {
                    if (new_dir) {
                        if (m_fs->DirExists(dir_path)) created->emplace_back(dir_path);
                    } else {
                        std::vector<FsDirectoryEntry> after;
                        delete_tree::List(m_fs.get(), dir_path, after);
                        for (const auto& a : after) {
                            const bool old = std::ranges::any_of(before, [&](const auto& b){ return !std::strcmp(a.name, b.name); });
                            if (!old) created->emplace_back(delete_tree::Join(dir_path, a.name));
                        }
                    }
                }
            );
            // zip goes through libarchive too: it reads the archive front to back, names each file and moves
            // the bar by archive bytes. minizip jumped between the central directory and the data on
            // every entry (a 512 KiB stdio refill each way: an estimated ~37 GB read for a 37k-file, 2.7 GB mod pack),
            // and its bar stood still for minutes over thousands of small files (2026-12-04).
            const auto ext = path::Extension(e.GetName());
            if (!path::IsAnyOfIC(ext, archive::EXTENSIONS) && !path::EqualsIC(ext, "zip")) {
                R_TRY(thread::TransferUnzipAll(pbox, zip_out, m_fs.get(), dir_path, nullptr, is_hdd_fs ? thread::Mode::SingleThreaded : thread::Mode::SingleThreadedIfSmaller));
                continue;
            }

            // first pass: everything that is new, and what is there once the answer allows it.
            std::set<std::string> waiting;
            const auto first = [&](const std::string& rel, const fs::FsPath& dest, s64 mtime) {
                if (Refused(m_fs.get(), bundle, rel, dest)) {
                    return false;
                }
                if (!m_fs->FileExists(dest)) {
                    return true;
                }
                const int ow = answer->ow.load();
                if (ow == UNANSWERED) {
                    if (!answer->asked.exchange(true)) {
                        Ask(answer);
                    }
                    waiting.insert(rel);
                    return false;
                }
                const auto o = static_cast<archive::Overwrite>(ow);
                return archive::ShouldWrite(true, o, o == archive::Overwrite::Older ? Mtime(m_fs.get(), dest) : 0, mtime);
            };
            R_TRY(archive::Extract(pbox, m_fs.get(), zip_out, dir_path, first, true));
            if (waiting.empty()) {
                continue;
            }

            // second pass: only the files that waited, as answered.
            R_TRY(WaitForAnswer(pbox, *answer));
            const auto ow = static_cast<archive::Overwrite>(answer->ow.load());
            log_write("[extract] %zu files were there, answer %d\n", waiting.size(), static_cast<int>(ow));
            if (ow == archive::Overwrite::Keep) {
                continue;
            }
            const auto second = [&](const std::string& rel, const fs::FsPath& dest, s64 mtime) {
                return waiting.contains(rel) &&
                    archive::ShouldWrite(true, ow, ow == archive::Overwrite::Older ? Mtime(m_fs.get(), dest) : 0, mtime);
            };
            R_TRY(archive::Extract(pbox, m_fs.get(), zip_out, dir_path, second, true));
        }

        R_SUCCEED();
    }, [this, created](Result rc){
        if (rc == Result_TransferCancelled) {
            log_write("[extract] cancelled, %zu new top-level entries\n", created->size());
            SortAndFindLastFile(true);
            if (created->empty()) {
                App::Notify("Extraction cancelled."_i18n);
                return;
            }
            App::Push<OptionBox>("Extraction cancelled. Delete the files already extracted?"_i18n,
                "Keep"_i18n, "Delete"_i18n, 1, [this, created](auto op) {
                    if (op && *op == 1) {
                        DeletePaths(*created);
                    }
                });
            return;
        }

        App::PushErrorBox(rc, "Extract failed!"_i18n);

        if (R_SUCCEEDED(rc)) {
            App::Notify("Extract success!"_i18n);
        }

        SortAndFindLastFile(true);
        log_write("did extract\n");
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

} // namespace sphaira::ui::menu::filebrowser
