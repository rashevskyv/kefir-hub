// The ticket of a game bought in the eShop. es keeps it in a system save and has no
// command that gives it to apps (15 and 17 are gone since 5.0.0), so it is read from the
// save file on the SYSTEM partition, the way nxdumptool does. Read only.

#include "yati/nx/es.hpp"
#include "fat_file.hpp"
#include "raw_save.hpp"
#include "nand_read.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "utils/utils.hpp"

#include <algorithm>
#include <cstring>

namespace sphaira::es {

#ifndef __SWITCH2__
namespace {

constexpr u64 SLOT = 0x400;  // of one ticket in ticket.bin
constexpr u64 ENTRY = 0x20;  // of ticket_list.bin: rights id, ticket id, account id
constexpr u64 MAX_CERT = 0x1000;
constexpr u64 MAX_LIST = 0x1000000; // half a million tickets

// es keeps its saves open and fs refuses a second open (0xE02), so the file is read from
// the raw SYSTEM partition, past the filesystem.
struct EsSave {
    FsStorage storage{};
    bool is_open{};
    s64 size{};
    std::vector<u8> block = std::vector<u8>(NAND_BLOCK_SIZE);
    FatFile file;
    RawSave save;

    ~EsSave() {
        if (is_open) {
            fsStorageClose(&storage);
        }
    }

    bool Open(const char* path) {
        Result rc = fsOpenBisStorage(&storage, FsBisPartitionId_System);
        is_open = R_SUCCEEDED(rc);
        if (is_open) {
            rc = fsStorageGetSize(&storage, &size);
        }
        if (R_FAILED(rc)) {
            log_write_error("[ES] cannot open the SYSTEM partition: 0x%X", rc);
            return false;
        }

        const auto volume = [this](u64 off, void* out, u64 length) {
            s64 done{};
            const u32 err = ReadNand(off, out, length, size, block.data(), &done, [this](s64 at, void* dst, s64 n) {
                return fsStorageRead(&storage, at, dst, n);
            });
            if (err) {
                log_write_error("[ES] SYSTEM read at 0x%lX: 0x%X", off, err);
            }
            return !err && static_cast<u64>(done) == length;
        };
        if (!file.Open(volume, path)) {
            log_write_error("[ES] %s is not read from SYSTEM: %s", path, file.Why());
            return false;
        }

        const bool ok = save.Open(
            [this](u64 off, void* out, u64 length) { return file.Read(off, out, length); },
            [](const void* data, u64 length, u8* out) { sha256CalculateHash(out, data, length); });
        if (!ok) {
            log_write_error("[ES] %s is not a save this Hub can read: %s, size 0x%lX", path, save.Why(), file.Size());
        }
        return ok;
    }
};

Result ReadTicket(const FsRightsId& id, std::vector<u8>& out) {
    EsSave es;
    R_UNLESS(es.Open("save/80000000000000e2"), Result_EsNoCommonTicket);
    RawSave::File list, tickets;
    const bool has_list = es.save.Find("ticket_list.bin", list);
    const bool has_tickets = es.save.Find("ticket.bin", tickets);
    if (!has_list || !has_tickets || list.size > MAX_LIST) {
        log_write_error("[ES] the ticket save: ticket_list.bin %d size 0x%lX, ticket.bin %d", has_list, list.size, has_tickets);
        R_THROW(Result_EsNoCommonTicket);
    }

    // entry i of the list describes slot i of ticket.bin. A rights id of all 0xFF ends the list.
    FsRightsId end;
    std::memset(&end, 0xFF, sizeof(end));
    u64 count{};
    bool more = true;
    std::vector<u8> entries(0x4000);
    for (u64 off = 0; more && off < list.size; off += entries.size()) {
        const auto n = std::min<u64>(entries.size(), list.size - off);
        if (!es.save.Read(list, off, entries.data(), n)) {
            log_write_error("[ES] cannot read ticket_list.bin at 0x%lX of 0x%lX", off, list.size);
            R_THROW(Result_EsNoCommonTicket);
        }
        for (u64 i = 0; i + ENTRY <= n; i += ENTRY, count++) {
            if (!std::memcmp(entries.data() + i, &end, sizeof(end))) {
                more = false;
                break;
            }
            if (std::memcmp(entries.data() + i, &id, sizeof(id))) {
                continue;
            }

            TicketData data;
            u64 data_off{};
            out.resize(SLOT);
            const bool read = es.save.Read(tickets, count * SLOT, out.data(), SLOT);
            // an encrypted ("volatile") ticket does not parse either.
            // ponytail: its key sits in the memory of es; add that if a log shows such a ticket.
            const Result rc = read ? GetTicketData(out, &data) : Result_EsBadTicketSize;
            if (R_FAILED(rc) || std::memcmp(&data.rights_id, &id, sizeof(id))) {
                log_write_error("[ES] saved ticket %lu of %s does not read: %d 0x%X", count, utils::hexIdToStr(id).str, read, rc);
                continue;
            }
            R_TRY(GetTicketDataOffset(out, data_off));
            out.resize(std::min<u64>(SLOT, data_off + sizeof(data) + data.sect_total_size));
            R_SUCCEED();
        }
    }

    log_write_error("[ES] no saved ticket of %s among %lu", utils::hexIdToStr(id).str, count);
    R_THROW(Result_EsNoCommonTicket);
}

// the chain a ticket was signed with. Its issuer names it: "Root-CA00000003-XS00000020".
Result ReadCertificates(std::string_view issuer, std::vector<u8>& out) {
    EsSave es;
    R_UNLESS(es.Open("save/80000000000000e0"), Result_EsNoCommonTicket);
    if (!issuer.starts_with("Root-")) {
        log_write_error("[ES] unknown ticket issuer %.*s", static_cast<int>(issuer.size()), issuer.data());
        R_THROW(Result_EsNoCommonTicket);
    }
    issuer.remove_prefix(5);

    out.clear();
    while (!issuer.empty()) {
        const auto name = issuer.substr(0, issuer.find('-'));
        issuer.remove_prefix(std::min(issuer.size(), name.size() + 1));

        RawSave::File cert;
        const auto at = out.size();
        bool ok = es.save.Find(name, cert) && cert.size && cert.size <= MAX_CERT;
        if (ok) {
            out.resize(at + cert.size);
            ok = es.save.Read(cert, 0, out.data() + at, cert.size);
        }
        if (!ok) {
            log_write_error("[ES] no certificate %.*s, size 0x%lX", static_cast<int>(name.size()), name.data(), cert.size);
            R_THROW(Result_EsNoCommonTicket);
        }
    }

    R_UNLESS(!out.empty(), Result_EsNoCommonTicket);
    R_SUCCEED();
}

Result ReadSaved(const FsRightsId& id, std::vector<u8>& tik, std::vector<u8>* cert, bool as_common) {
    R_TRY(ReadTicket(id, tik));
    if (cert) {
        TicketData data;
        R_TRY(GetTicketData(tik, &data));
        const std::string_view own{data.issuer, ::strnlen(data.issuer, sizeof(data.issuer))};
        R_TRY(ReadCertificates(as_common ? std::string_view{COMMON_ISSUER} : own, *cert));
    }
    R_SUCCEED();
}

} // namespace
#endif

Result GetSavedTicket(const FsRightsId& id, std::vector<u8>& tik, std::vector<u8>* cert, bool as_common) {
#ifdef __SWITCH2__
    // es and its saves are unproven there.
    R_THROW(Result_EsNoCommonTicket);
#else
    if (R_SUCCEEDED(ReadSaved(id, tik, cert, as_common))) {
        R_SUCCEED();
    }
    // es can write its save while it is read: one more try.
    log_write_error("[ES] reading the saved ticket once more");
    return ReadSaved(id, tik, cert, as_common);
#endif
}

} // namespace sphaira::es
