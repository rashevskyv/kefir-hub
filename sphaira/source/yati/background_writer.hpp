#pragma once

#include "fs.hpp"
#include "log.hpp"
#include "defines.hpp"
#include "sd_sleep_driver.hpp"

#include <optional>
#include <string_view>
#include <switch.h>

namespace sphaira::yati::detail {

// true if the running emuMMC driver sleeps while the card writes. fusee takes sdmc:/atmosphere/emummc.kip when
// it is there, else the driver in package3.
// ponytail: this reads the card, not the running driver. Wrong answers: a new driver copied without a reboot, Kefir
// Safe Mode or a hekate fss0 boot, which ignore emummc.kip. A signal from the driver itself would fix all three.
inline auto HasSleepingSdDriver() -> bool {
    static const bool has = [] {
        auto f = std::fopen("/atmosphere/emummc.kip", "rb");
        if (!f) {
            f = std::fopen("/atmosphere/package3", "rb");
        }
        if (!f) {
            return false;
        }
        const auto found = HasSdSleepMarker(f);
        std::fclose(f);
        return found;
    }();
    return has;
}

// Writes the placeholder of an nca past ncm, with an own priority.
// A card write of a file based emuMMC keeps the system core busy until the card is done. At the normal priority
// the network services get no time in it, so a network install could only receive between the writes. ncm does not
// pass the priority of its client on, so the file is opened here. A driver that sleeps lets the network run, so
// the write then keeps the normal priority, which is much faster.
struct BackgroundWriter {
    ~BackgroundWriter() {
        Close();
    }

    Result Close() {
        if (!m_fs) {
            R_SUCCEED();
        }
        const auto rc = fsFileFlush(&m_file);
        fsFileClose(&m_file);
        m_fs.reset();
        fsSetPriority(FsPriority_Normal);
        return rc;
    }

    // the priority belongs to the thread: open, write and destroy on the same one.
    Result Open(NcmContentStorage* cs, NcmStorageId storage, const NcmPlaceHolderId& id) {
        fs::FsPath path{};
        R_TRY(ncmContentStorageFlushPlaceHolder(cs)); // ncm keeps the file open after it set the size
        R_TRY(ncmContentStorageGetPlaceHolderPath(cs, path, sizeof(path), &id)); // "@SdCardContent://placehld/..."
        const auto at = std::string_view{path.s}.find(":/");
        R_UNLESS(at != std::string_view::npos, FsError_PathNotFound);

        fs::FsPath file_path{};
        std::snprintf(file_path, sizeof(file_path), "%s", path.s + at + 2);

        m_fs.emplace(storage == NcmStorageId_SdCard ? FsContentStorageId_SdCard : FsContentStorageId_User);
        auto rc = m_fs->GetFsOpenResult();
        if (R_SUCCEEDED(rc)) {
            rc = fsFsOpenFile(&m_fs->m_fs, file_path, FsOpenMode_Write, &m_file);
        }
        if (R_FAILED(rc)) {
            m_fs.reset();
            return rc;
        }
        const auto priority = HasSleepingSdDriver() ? FsPriority_Normal : FsPriority_Background;
        log_write("background writer: priority %d\n", priority);
        fsSetPriority(priority);
        R_SUCCEED();
    }

    explicit operator bool() const {
        return m_fs.has_value();
    }

    Result Write(s64 off, const void* data, u64 size) {
        return fsFileWrite(&m_file, off, data, size, FsWriteOption_None);
    }

private:
    std::optional<fs::FsNativeContentStorage> m_fs{};
    FsFile m_file{};
};

} // namespace sphaira::yati::detail
