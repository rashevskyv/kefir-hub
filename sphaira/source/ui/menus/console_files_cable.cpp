// Console Transfer, files and folders over a USB cable. Same package as over Wi-Fi (a manifest and
// "<N>.zip|.bin" payloads), read with the tinfoil protocol: the sender is the USB host.

#include "ui/menus/console_files_cable.hpp"

#if ENABLE_NETWORK_INSTALL

#include "ui/option_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "haze_helper.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "threaded_file_transfer.hpp"
#include "usb/tinfoil.hpp"
#include "usb/usb_uploader.hpp"
#include "yati/source/usb.hpp"

#include <usbhsfs.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>

namespace sphaira::ui::menu::console_files {
namespace {

namespace ft = ::sphaira::files_transfer;

// the tinfoil list has no sizes, so the receiver asks for this much and the sender pads with zeros.
constexpr s64 MANIFEST_READ = 0x10000;

// the payloads of the package, by the names of the manifest. A file stays where it lies.
struct PackageUsb final : usb::upload::Usb {
    PackageUsb(ProgressBox* pbox, std::string text)
    : Usb{UINT64_MAX}, m_pbox{pbox}, m_manifest{std::move(text)}, m_items{ft::ParseManifest(m_manifest)} {}

    auto Names() const {
        std::vector<std::string> names{ft::MANIFEST_NAME};
        for (const auto& i : m_items) {
            names.push_back(i.payload);
        }
        return names;
    }

    Result Read(const std::string& name, void* buf, s64 off, s64 size, u64* bytes_read) override {
        if (name == ft::MANIFEST_NAME) {
            std::memset(buf, 0, size);
            if (off < static_cast<s64>(m_manifest.size())) {
                std::memcpy(buf, m_manifest.data() + off, std::min<s64>(size, m_manifest.size() - off));
            }
            *bytes_read = size;
            R_SUCCEED();
        }

        if (name != m_name) {
            const auto item = std::ranges::find(m_items, name, &ft::Item::payload);
            R_UNLESS(item != m_items.end(), Result_FsInvalidType);
            const auto path = item->dir ? fs::AppendPath(SendDir(), item->payload) : fs::FsPath{ft::TargetPath(*item, "", true)};
            m_file = {};
            R_TRY(m_sd.OpenFile(path, FsOpenMode_Read, &m_file));
            m_name = name;
            m_size = item->size;
            m_done = 0;
            m_pbox->SetTitle(item->name);
            m_pbox->NewTransfer(item->name);
        }

        R_TRY(m_file.Read(off, buf, size, FsReadOption_None, bytes_read));
        R_UNLESS(*bytes_read, Result_FsInvalidType); // shorter than the manifest says: do not spin
        m_pbox->UpdateTransfer(m_done += *bytes_read, m_size);
        R_SUCCEED();
    }

private:
    ProgressBox* m_pbox;
    std::string m_manifest;
    std::vector<ft::Item> m_items;
    fs::FsNativeSd m_sd{};
    fs::File m_file{};
    std::string m_name{};
    s64 m_size{};
    s64 m_done{};
};

Result SendPackage(ProgressBox* pbox) {
    std::vector<u8> data;
    fs::FsNativeSd sd;
    R_TRY(sd.read_entire_file(fs::AppendPath(SendDir(), ft::MANIFEST_NAME), data));
    R_UNLESS(!data.empty() && data.size() <= MANIFEST_READ, Result_FsInvalidType);

    PackageUsb usb{pbox, std::string{data.begin(), data.end()}};
    pbox->AddCancelEvent(usb.GetCancelEvent());
    ON_SCOPE_EXIT(pbox->RemoveCancelEvent(usb.GetCancelEvent()));

    const auto names = usb.Names();
    pbox->NewTransfer("Waiting for USB — open Receive files → USB cable on the other console"_i18n);
    while (!pbox->ShouldExit()) {
        if (R_FAILED(usb.IsUsbConnected(1e+9)) || R_FAILED(usb.WaitForConnection(3e+9, usb::tinfoil::USBFlag_NONE, names))) {
            continue;
        }

        pbox->NewTransfer("Sent file list, waiting for command..."_i18n);
        while (!pbox->ShouldExit()) {
            const auto rc = usb.PollCommands();
            if (rc == Result_UsbUploadExit) {
                R_SUCCEED();
            }
            R_TRY(rc);
        }
    }
    R_THROW(Result_TransferCancelled);
}

// `games` is set when the other console offers games, not files.
Result ReceivePackage(ProgressBox* pbox, size_t& count, bool& games) {
    auto usb = std::make_unique<yati::source::Usb>(1e+10);
    std::vector<std::string> names;
    R_TRY(WaitForSender(pbox, *usb, names));
    if ((games = names.front() != ft::MANIFEST_NAME)) {
        return usb->Finished(3e+9); // the sender closes its window, no error there
    }

    std::vector<u8> text(MANIFEST_READ);
    u64 got{};
    usb->SetFileNameForTranfser(ft::MANIFEST_NAME);
    R_TRY(usb->Read(text.data(), 0, text.size(), &got));
    const auto items = ft::ParseManifest(std::string_view{reinterpret_cast<const char*>(text.data()), static_cast<size_t>(got)});
    R_UNLESS(!items.empty(), Result_FsEmpty);

    fs::FsNativeSd sd;
    const auto tmp_dir = RecvDir();
    if (sd.DirExists(tmp_dir)) {
        sd.DeleteDirectoryRecursively(tmp_dir);
    }
    R_TRY(sd.CreateDirectoryRecursively(tmp_dir));
    ON_SCOPE_EXIT(sd.DeleteDirectoryRecursively(tmp_dir));

    for (const auto& item : items) {
        pbox->SetTitle(item.name);
        pbox->NewTransfer(item.name);

        const auto tmp = fs::AppendPath(tmp_dir, item.payload);
        R_TRY(sd.CreateFile(tmp, item.size, 0));
        if (item.size) {
            fs::File file;
            R_TRY(sd.OpenFile(tmp, FsOpenMode_Write, &file));
            usb->SetFileNameForTranfser(item.payload);
            R_TRY(thread::Transfer(pbox, item.size,
                [&](void* out, s64 off, s64 len, u64* bytes_read) { return usb->Read(out, off, len, bytes_read); },
                [&](const void* in, s64 off, s64 len) { return file.Write(off, in, len, FsWriteOption_None); }));
        }
        R_TRY(PlaceReceived(pbox, sd, item, tmp, "", true));
        count++;
    }

    // lets the sender close its window.
    return usb->Finished(3e+9);
}

} // namespace

Result WaitForSender(ProgressBox* pbox, yati::source::Usb& usb, std::vector<std::string>& names) {
    R_TRY(usb.GetOpenResult());
    pbox->NewTransfer("Waiting for the other console"_i18n);
    while (R_FAILED(usb.IsUsbConnected(3e+9)) || R_FAILED(usb.WaitForConnection(1e+9, names)) || names.empty()) {
        R_TRY(pbox->ShouldExitResult());
        svcSleepThread(1e+8); // a failed round returns at once when no cable is in
    }
    R_SUCCEED();
}

void RunWithUsbDevice(std::function<Result(ProgressBox*)> work, std::function<void(Result)> done) {
    // usb:ds has one owner, as for PC Install (USB).
    const bool mtp = App::GetMtpEnable();
    if (mtp) {
        App::SetMtpEnable(false);
    }
    if (haze::IsRunning()) {
        haze::Exit(false);
    }
    const bool hdd = App::GetHddEnable();
    if (hdd) {
        usbHsFsExit();
    }

    // a cancel can end a transfer with a usb error: it is still a cancel.
    App::Push<ProgressBox>(0, "Receiving"_i18n, "USB cable"_i18n, [work = std::move(work)](ProgressBox* pbox) -> Result {
        const auto rc = work(pbox);
        return R_FAILED(rc) && pbox->ShouldExit() ? Result_TransferCancelled : rc;
    }, [done = std::move(done), mtp, hdd](Result rc) {
        if (hdd) {
            location::InitUsbDrives();
        }
        if (mtp) {
            App::SetMtpEnable(true);
        }
        if (rc != Result_TransferCancelled) {
            done(rc);
        }
    });
}

void SendByCable() {
    App::Push<ProgressBox>(0, "Send files"_i18n, "USB cable"_i18n, [](ProgressBox* pbox) -> Result {
        const auto rc = SendPackage(pbox);
        return R_FAILED(rc) && pbox->ShouldExit() ? Result_TransferCancelled : rc;
    }, [](Result rc) {
        fs::FsNativeSd().DeleteDirectoryRecursively(SendDir());
        if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "Send failed!"_i18n);
            if (R_SUCCEEDED(rc)) {
                App::Notify("Sent"_i18n);
            }
        }
    });
}

void ReceiveByCable() {
    App::Push<OptionBox>(
        "Items go to the same folders as on the other console.\nItems with the same name are replaced."_i18n,
        "Cancel"_i18n, "Receive"_i18n, 1,
        [](auto op_index) {
            if (!op_index || *op_index != 1) {
                return;
            }
            auto count = std::make_shared<size_t>();
            auto games = std::make_shared<bool>();
            RunWithUsbDevice([count, games](ProgressBox* pbox) {
                return ReceivePackage(pbox, *count, *games);
            }, [count, games](Result rc) {
                App::PushErrorBox(rc, "Receive failed!"_i18n);
                if (R_SUCCEEDED(rc) && *games) {
                    App::Push<OptionBox>("The other console sends games. Open Console Transfer → Receive games."_i18n, "OK"_i18n);
                } else if (R_SUCCEEDED(rc)) {
                    App::Notify("Received"_i18n + " " + std::to_string(*count) + " " + "items"_i18n);
                }
            });
        });
}

} // namespace sphaira::ui::menu::console_files

#endif
