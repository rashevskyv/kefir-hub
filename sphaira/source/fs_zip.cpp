#include "fs_zip.hpp"
#include "minizip_helper.hpp"
#include "log.hpp"

#include <minizip/unzip.h>
#include <sys/stat.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <memory>
#include <vector>

namespace fs {
namespace {

// a bigger entry does not go to memory: a 5 GB game inside a zip does not fit there.
constexpr s64 MAX_IN_MEMORY = 64 * 1024 * 1024;

auto OpenZip(const std::string& path) -> unzFile {
    zlib_filefunc64_def file_func;
    sphaira::mz::FileFuncStdio(&file_func);
    return unzOpen2_64(path.c_str(), &file_func);
}

Result OpenEntry(unzFile zf, u64 dir_pos, u64 num_file) {
    unz64_file_pos pos{};
    pos.pos_in_zip_directory = dir_pos;
    pos.num_of_file = num_file;
    R_UNLESS(UNZ_OK == unzGoToFilePos64(zf, &pos), Result_ArchiveDamaged);
    R_UNLESS(UNZ_OK == unzOpenCurrentFile(zf), Result_ArchiveDamaged);
    R_SUCCEED();
}

// reads exactly `size` bytes of the open entry.
Result ReadEntry(unzFile zf, u8* out, u64 size) {
    while (size) {
        const auto got = unzReadCurrentFile(zf, out, static_cast<unsigned>(std::min<u64>(size, 0x4000000))); // 64 MiB chunks
        if (got <= 0) {
            log_write("[FS-ZIP] entry ends early: %d, %lu bytes left\n", got, size);
            R_THROW(Result_ArchiveDamaged);
        }
        out += got;
        size -= got;
    }
    R_SUCCEED();
}

// after the last byte: also compares the checksum.
Result CloseEntry(unzFile zf) {
    R_UNLESS(UNZ_OK == unzCloseCurrentFile(zf), Result_ArchiveDamaged);
    R_SUCCEED();
}

// per-open-file state.
struct ZipOpenFile {
    s64 size{};
    // a small entry: decompressed whole, served from memory.
    std::vector<u8> data{};
    // a big one: decompressed while it is read, through its own handle. Forward reads are
    // cheap, a read that goes back starts the entry again (copy, install and mtp go forward).
    unzFile zf{};
    s64 pos{};

    ~ZipOpenFile() {
        if (zf) {
            unzClose(zf); // closes the entry too
        }
    }

    // after an error `pos` is at the end, so the next read starts the entry again.
    Result Advance(u8* out, u64 n) {
        const auto rc = ReadEntry(zf, out, n);
        pos = R_SUCCEEDED(rc) ? pos + static_cast<s64>(n) : size;
        return rc;
    }

    Result ReadStream(s64 off, u8* out, u64 n) {
        if (off < pos) {
            unzCloseCurrentFile(zf);
            pos = 0;
            R_UNLESS(UNZ_OK == unzOpenCurrentFile(zf), Result_ArchiveDamaged);
        }

        std::vector<u8> skip(std::min<s64>(off - pos, 1024 * 1024));
        while (pos < off) {
            const auto step = std::min<s64>(off - pos, skip.size());
            R_TRY(Advance(skip.data(), step));
        }

        R_TRY(Advance(out, n));
        if (pos == size) {
            R_TRY(CloseEntry(zf));
        }
        R_SUCCEED();
    }
};

auto MakeTimestamp(const unz_file_info64& info) -> FsTimeStampRaw {
    std::tm tm{};
    tm.tm_sec = info.tmu_date.tm_sec;
    tm.tm_min = info.tmu_date.tm_min;
    tm.tm_hour = info.tmu_date.tm_hour;
    tm.tm_mday = info.tmu_date.tm_mday;
    tm.tm_mon = info.tmu_date.tm_mon;
    tm.tm_year = static_cast<int>(info.tmu_date.tm_year) - 1900; // tmu_date holds the full year
    tm.tm_isdst = -1;

    FsTimeStampRaw ts{};
    const auto t = std::mktime(&tm);
    if (t != static_cast<std::time_t>(-1)) {
        ts.is_valid = true;
        ts.created = ts.modified = ts.accessed = static_cast<u64>(t);
    }
    return ts;
}

} // namespace

FsZip::FsZip(const FsPath& zip_path)
: m_zip_path{zip_path.s} {
    mutexInit(&m_mutex);

    m_zip = OpenZip(m_zip_path);
    if (!m_zip) {
        const int open_errno = errno; // tells a read error from a broken file
        // "path not found" only when it is: a cut-off or broken zip is a damaged archive
        struct stat st{};
        const bool exists = !stat(m_zip_path.c_str(), &st);
        log_write_error("[FS-ZIP] failed to open %s, size %lld, errno %d",
            m_zip_path.c_str(), exists ? (long long)st.st_size : -1LL, open_errno);
        m_open_result = exists ? static_cast<Result>(Result_ArchiveDamaged) : static_cast<Result>(FsError_PathNotFound);
        return;
    }

    m_open_result = BuildIndex();
}

FsZip::~FsZip() {
    if (m_zip) {
        unzClose(static_cast<unzFile>(m_zip));
        m_zip = nullptr;
    }
}

Result FsZip::BuildIndex() {
    auto zf = static_cast<unzFile>(m_zip);

    unz_global_info64 ginfo;
    R_UNLESS(UNZ_OK == unzGetGlobalInfo64(zf, &ginfo), FsError_PathNotFound);

    AddDir("/"); // root always exists, even for an empty archive.

    if (UNZ_OK != unzGoToFirstFile(zf)) {
        R_SUCCEED();
    }

    do {
        unz_file_info64 info;
        char name_buf[1024];
        if (UNZ_OK != unzGetCurrentFileInfo64(zf, &info, name_buf, sizeof(name_buf), nullptr, 0, nullptr, 0)) {
            log_write("[FS-ZIP] failed to read entry info, skipping\n");
            continue;
        }
        name_buf[sizeof(name_buf) - 1] = '\0';

        const auto len = std::strlen(name_buf);
        const bool is_dir = len && (name_buf[len - 1] == '/' || name_buf[len - 1] == '\\');

        const auto key = Normalize(name_buf);
        if (key == "/") {
            continue;
        }

        if (is_dir) {
            AddDir(key);
        } else {
            unz64_file_pos pos{};
            unzGetFilePos64(zf, &pos);

            m_pos[key] = ZipPos{pos.pos_in_zip_directory, pos.num_of_file};
            AddFile(key, static_cast<s64>(info.uncompressed_size), MakeTimestamp(info));
        }
    } while (UNZ_OK == unzGoToNextFile(zf));

    log_write("[FS-ZIP] indexed %zu files, %zu dirs\n", m_files.size(), m_dirs.size());
    R_SUCCEED();
}

Result FsZip::DecompressFile(const std::string& key, std::vector<u8>& out) {
    out.clear();
    R_UNLESS(m_zip, FsError_NotImplemented);

    const auto it = m_pos.find(key);
    R_UNLESS(it != m_pos.end(), FsError_PathNotFound);
    const s64 size = m_files.at(key).size;
    R_UNLESS(size <= MAX_IN_MEMORY, Result_ArchiveNoMemory);

    auto zf = static_cast<unzFile>(m_zip);

    mutexLock(&m_mutex);
    ON_SCOPE_EXIT(mutexUnlock(&m_mutex));

    R_TRY(OpenEntry(zf, it->second.dir_pos, it->second.num_file));
    ON_SCOPE_EXIT(unzCloseCurrentFile(zf)); // after an error; does nothing when it is closed

    out.resize(size);
    R_TRY(ReadEntry(zf, out.data(), size));
    return CloseEntry(zf);
}

Result FsZip::read_entire_file(const FsPath& path, std::vector<u8>& out) {
    return DecompressFile(Normalize(path), out);
}

Result FsZip::vOpenFile(const FsPath& path, u32 mode, File* f) {
    R_UNLESS(!(mode & FsOpenMode_Write), FsError_NotImplemented);

    const auto key = Normalize(path);
    const auto it = m_pos.find(key);
    R_UNLESS(it != m_pos.end(), FsError_PathNotFound);

    auto handle = std::make_unique<ZipOpenFile>();
    handle->size = m_files.at(key).size;
    if (handle->size <= MAX_IN_MEMORY) {
        R_TRY(DecompressFile(key, handle->data));
    } else {
        handle->zf = OpenZip(m_zip_path);
        R_UNLESS(handle->zf, FsError_PathNotFound);
        R_TRY(OpenEntry(handle->zf, it->second.dir_pos, it->second.num_file));
    }
    f->m_virtual = handle.release();
    R_SUCCEED();
}

Result FsZip::vReadFile(File* f, s64 off, void* buf, u64 read_size, u32 option, u64* bytes_read) {
    *bytes_read = 0;
    auto h = static_cast<ZipOpenFile*>(f->m_virtual);
    R_UNLESS(h, FsError_NotImplemented);

    if (off < 0 || off >= h->size) {
        R_SUCCEED(); // EOF
    }

    const u64 n = std::min<u64>(read_size, h->size - off);
    if (h->zf) {
        R_TRY(h->ReadStream(off, static_cast<u8*>(buf), n));
    } else {
        std::memcpy(buf, h->data.data() + off, n);
    }
    *bytes_read = n;
    R_SUCCEED();
}

Result FsZip::vGetFileSize(File* f, s64* out) {
    auto h = static_cast<ZipOpenFile*>(f->m_virtual);
    R_UNLESS(h, FsError_NotImplemented);
    *out = h->size;
    R_SUCCEED();
}

void FsZip::vCloseFile(File* f) {
    delete static_cast<ZipOpenFile*>(f->m_virtual);
    f->m_virtual = nullptr;
}

} // namespace fs
