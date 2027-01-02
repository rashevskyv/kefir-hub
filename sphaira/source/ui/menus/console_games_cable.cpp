// Console Transfer, installed games over a USB cable, the Switch 2 side. The other console is the
// host and speaks the tinfoil protocol (StartSendingByCable); nothing is installed here, the NSP
// files go to a games folder.

#include "ui/menus/console_files_cable.hpp"
#include "ui/menus/console_games_transfer_internal.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/option_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nup_launch.hpp"
#include "files_transfer_plan.hpp"
#include "threaded_file_transfer.hpp"
#include "yati/container/nsp.hpp"
#include "yati/source/usb.hpp"

#include <algorithm>
#include <map>
#include <memory>

namespace sphaira::ui::menu::games_transfer {

#if defined(__SWITCH2__) && ENABLE_NETWORK_INSTALL
namespace {

// one NSP off the cable. The tinfoil list has no sizes: the NSP header says where its last file ends.
Result ReceiveNsp(ProgressBox* pbox, fs::FsNativeSd& sd, yati::source::Usb& usb, const std::string& name, const std::string& target) {
    usb.SetFileNameForTranfser(name);
    yati::container::Collections files;
    R_TRY(yati::container::Nsp{&usb}.GetCollections(files));
    s64 size{};
    for (const auto& f : files) {
        size = std::max(size, f.offset + f.size);
    }

    const fs::FsPath path{target};
    // the same file from an earlier run stays.
    if (sd.FileExists(path)) {
        fs::File file;
        s64 have{};
        if (R_SUCCEEDED(sd.OpenFile(path, FsOpenMode_Read, &file)) && R_SUCCEEDED(file.GetSize(&have)) && have == size) {
            R_SUCCEED();
        }
    }

    const fs::FsPath part{target + ".part"};
    R_TRY(sd.CreateDirectoryRecursivelyWithPath(part));
    sd.DeleteFile(part);
    ON_SCOPE_EXIT(sd.DeleteFile(part)); // gone already when the rename worked
    R_TRY(sd.CreateFile(part, size, FsCreateOption_BigFile));
    {
        fs::File file;
        R_TRY(sd.OpenFile(part, FsOpenMode_Write, &file));
        R_TRY(thread::Transfer(pbox, size,
            [&](void* data, s64 off, s64 len, u64* bytes_read) -> Result {
                return usb.Read(data, off, len, bytes_read);
            },
            [&](const void* data, s64 off, s64 len) -> Result {
                return file.Write(off, data, len, FsWriteOption_None);
            }));
    }
    sd.DeleteFile(path);
    return sd.RenameFile(part, path);
}

// what came; shown when the session is over.
struct Received {
    size_t files{};
    std::string other{}; // a hint for a sender that this screen cannot take
    std::vector<save::ReceivedSave> saves{};
    std::vector<std::string> report{};
};

Result ReceiveByCable(ProgressBox* pbox, const std::string& folder, Received& out) {
    auto usb = std::make_unique<yati::source::Usb>(1e+10);
    std::vector<std::string> names;
    R_TRY(console_files::WaitForSender(pbox, *usb, names));
    if (names.front() == files_transfer::MANIFEST_NAME) {
        out.other = "The other console sends files. Open Console Transfer → Receive files.";
        return usb->Finished(3e+9); // the sender closes its window, no error there
    }
    // a stream (Dump's default) cannot be read twice, and the size comes from a first read.
    if (usb->IsStream()) {
        out.other = "On the other console, send with Console Transfer → Send installed games.";
        return usb->Finished(3e+9);
    }

    const bool extras = std::erase(names, sphaira::games_transfer::EXTRAS_NAME) > 0;

    // one folder per game, the layout of the Wi-Fi receive.
    std::map<u64, std::vector<std::string>> games;
    for (const auto& name : names) {
        R_UNLESS(files_transfer::IsSafeName(name), Result_FsInvalidType);
        games[nup_launch::BaseIdOfNsp(name)].push_back(name);
    }

    fs::FsNativeSd sd;
    for (const auto& [_, parts] : games) {
        const auto targets = nup_launch::ReceivedPaths(folder, parts);
        for (size_t i = 0; i < parts.size(); i++) {
            pbox->SetTitle(parts[i]);
            pbox->NewTransfer(parts[i]);
            R_TRY(ReceiveNsp(pbox, sd, *usb, parts[i], targets[i]));
            out.files++;
        }
    }
    if (extras) {
        R_TRY(ReceiveExtras(pbox, *usb, out.saves, out.report));
    }

    // lets the sender close its window.
    return usb->Finished(3e+9);
}

} // namespace

void ReceiveOverCable() {
    AskReceiveFolder([](const std::string& folder) {
        auto got = std::make_shared<Received>();
        console_files::RunWithUsbDevice([folder, got](ProgressBox* pbox) -> Result {
            return ReceiveByCable(pbox, folder, *got);
        }, [got](Result rc) {
            App::PushErrorBox(rc, "Receive failed!"_i18n);
            if (R_SUCCEEDED(rc) && !got->other.empty()) {
                App::Push<OptionBox>(i18n::get(got->other), "OK"_i18n);
            } else if (R_SUCCEEDED(rc)) {
                FinishReceive("Received"_i18n + " " + std::to_string(got->files) + " " + "files"_i18n, std::move(got->saves), got->report);
            } else if (rc != Result_TransferCancelled) {
                FinishReceive({}, std::move(got->saves), got->report); // what came before the cable was lost
            }
        });
    });
}
#endif

} // namespace sphaira::ui::menu::games_transfer
