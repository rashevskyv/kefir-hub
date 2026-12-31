#include "nsz_unpack.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "game_file.hpp"
#include "log.hpp"
#include "nsz_stream.hpp"
#include "nup_launch.hpp"
#include "threaded_file_transfer.hpp"

#include <strings.h>
#include <zstd.h>

#include <cstdio>
#include <vector>

namespace sphaira::nsz {
namespace {

// the SHA-256 of each unpacked NCA against its name: an NCA is named after the first half of its hash.
// Takes the NSP as it is written, in order.
struct Check {
    const std::vector<Entry>& entries;
    size_t index{};
    size_t checked{}, bad{};
    Sha256Context sha{};

    void Add(const u8* data, u64 off, u64 size) {
        const auto end = off + size;
        for (; index < entries.size(); index++) {
            const auto& e = entries[index];
            if (e.offset >= end) break;
            if (e.packed) {
                const auto from = std::max(off, e.offset), to = std::min(end, e.offset + e.size);
                if (from == e.offset) sha256ContextCreate(&sha);
                sha256ContextUpdate(&sha, data + (from - off), to - from);
            }
            if (end < e.offset + e.size) break;
            if (!e.packed) continue;
            u8 hash[SHA256_HASH_SIZE];
            sha256ContextGetHash(&sha, hash);
            char hex[33];
            for (int i = 0; i < 16; i++) std::snprintf(hex + i * 2, 3, "%02x", hash[i]);
            bad += strncasecmp(hex, e.name.c_str(), 32) != 0;
            checked++;
        }
    }
};

// the file and its numbered parts
auto Parts(fs::FsNativeSd& fs, const std::string& path) -> std::vector<std::string> {
    std::vector<std::string> out{path};
    if (!path.ends_with(".001")) return out;
    for (int n = 2; n < 1000; n++) {
        char number[8];
        std::snprintf(number, sizeof(number), "%03d", n);
        auto part = path.substr(0, path.size() - 3) + number;
        if (!fs.FileExists(fs::FsPath{part})) break;
        out.push_back(std::move(part));
    }
    return out;
}

} // namespace

std::string NspPath(std::string path) {
    if (path.ends_with(".001")) path.resize(path.size() - 4);
    if (!path.empty()) path.back() = path.back() == 'Z' ? 'P' : 'p';
    return path;
}

Result Remove(const std::string& path) {
    fs::FsNativeSd fs;
    for (const auto& p : Parts(fs, path)) {
        R_TRY(fs.DeleteFile(fs::FsPath{p}));
    }
    R_SUCCEED();
}

Result Unpack(ui::ProgressBox* pbox, const std::string& path, bool& verified) {
    fs::FsNativeSd fs;
    const auto out = NspPath(path);
    R_UNLESS(!fs.FileExists(fs::FsPath{out}), FsError_PathAlreadyExists);

    s64 first_size{};
    {
        fs::File first;
        R_TRY(fs.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &first));
        R_TRY(first.GetSize(&first_size));
    }
    auto source = game_file::SplitReader(fs, path, first_size);

    auto* dctx = ZSTD_createDCtx();
    R_UNLESS(dctx, Result_YatiNczZstdOutOfMemory);
    ON_SCOPE_EXIT(ZSTD_freeDCtx(dctx));
    if (App::IsApplication()) {
        ZSTD_DCtx_setParameter(dctx, ZSTD_d_windowLogMax, 30);
    }

    Codec codec{
        [dctx] { ZSTD_DCtx_reset(dctx, ZSTD_reset_session_only); },
        [dctx](const uint8_t* in, size_t in_size, size_t& in_at, uint8_t* to, size_t to_size, size_t& to_at) {
            ZSTD_inBuffer input{in, in_size, in_at};
            ZSTD_outBuffer output{to, to_size, to_at};
            const auto r = ZSTD_decompressStream(dctx, &output, &input);
            in_at = input.pos;
            to_at = output.pos;
            if (ZSTD_isError(r)) {
                log_write("[NSZ] zstd: %s\n", ZSTD_getErrorName(r));
                return false;
            }
            return true;
        }};
    const auto crypt = [](const Section& s, uint64_t offset, uint8_t* data, size_t size) {
        u8 counter[0x10];
        const u64 block = __builtin_bswap64(offset >> 4);
        std::memcpy(counter, s.counter, 8);
        std::memcpy(counter + 8, &block, 8);
        Aes128CtrContext ctx;
        aes128CtrContextCreate(&ctx, s.key, counter);
        aes128CtrCrypt(&ctx, data, data, size);
    };

    Stream stream{[&source](void* data, uint64_t off, size_t size) { return source.Read(off, data, size); }, std::move(codec), crypt};
    R_UNLESS(stream.Open(), Result_NspBadMagic);

    const auto part = out + ".part";
    fs.DeleteFile(fs::FsPath{part}); // a power loss leaves it at full size: free it before the space check

    s64 free_space{};
    R_TRY(fs.GetFreeSpace("/", &free_space));
    R_UNLESS(free_space > static_cast<s64>(stream.Size()), Result_GameMoveNotEnoughSpace);

    R_TRY(fs.CreateFile(fs::FsPath{part}, stream.Size(), 0));
    bool done{};
    ON_SCOPE_EXIT(if (!done) fs.DeleteFile(fs::FsPath{part}));

    Check check{stream.Entries()};
    {
        fs::File file;
        R_TRY(fs.OpenFile(fs::FsPath{part}, FsOpenMode_Write, &file));
        const auto emummc = App::IsFileBaseEmummc();
        R_TRY(thread::Transfer(pbox, stream.Size(),
            [&stream](void* data, s64 off, s64 size, u64* bytes_read) -> Result {
                const auto n = stream.Next(data, size);
                R_UNLESS(n >= 0, Result_YatiNczSectionNotFound);
                *bytes_read = static_cast<u64>(n);
                R_SUCCEED();
            },
            [&](const void* data, s64 off, s64 size) -> Result {
                check.Add(static_cast<const u8*>(data), off, size);
                R_TRY(file.Write(off, data, size, FsWriteOption_None));
                if (emummc) {
                    svcSleepThread(2'000'000);
                }
                R_SUCCEED();
            }));
    }

    size_t packed{};
    for (const auto& e : stream.Entries()) packed += e.packed;
    R_UNLESS(check.checked == packed, Result_YatiInvalidNcaSha256);
    R_TRY(fs.RenameFile(fs::FsPath{part}, fs::FsPath{out}));
    done = true;

    // the NSZ goes only now, and only when every NCA matched its name
    verified = !check.bad;
    if (verified) {
        R_TRY(Remove(path));
    }
    R_SUCCEED();
}

} // namespace sphaira::nsz
