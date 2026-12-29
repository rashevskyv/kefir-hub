// the NAND partitions over FTP: ftpsrv's own read-only "bis:" device, shown on demand.
#include "app.hpp"
#include "ftpsrv_helper.hpp"
#include "nand_read.hpp"
#include "option.hpp"

#include <switch.h>

namespace sphaira::ftpsrv {
namespace {

auto ShowNandOption() -> option::OptionBool& {
    static option::OptionBool opt{"config", "ftp_show_nand", false};
    return opt;
}

} // namespace

bool GetShowNand() {
    return ShowNandOption().Get();
}

// the root device list is built once per server start.
void SetShowNand(bool enable) {
    if (GetShowNand() != enable) {
        ShowNandOption().Set(enable);
        if (App::GetFtpEnable()) {
            Exit();
            Init();
        }
    }
}

} // namespace sphaira::ftpsrv

// the reads of "bis:" (patch_ftpsrv_nand.cmake). only the FTP thread calls it.
extern "C" u32 sphaira_nand_read(FsStorage* storage, s64 off, void* buf, u64 size, s64 total, u64* out) {
    static u8 block[sphaira::NAND_BLOCK_SIZE];
    s64 done{};
    const u32 rc = sphaira::ReadNand(off, buf, size, total, block, &done, [storage](s64 offset, void* dst, s64 length) {
        return fsStorageRead(storage, offset, dst, length);
    });
    *out = done;
    return rc;
}
