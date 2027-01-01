#include "archive_extract.hpp"
#include "archive_extract_native.hpp"
#include "archive_extract_plan.hpp"
#include "archive_volumes.hpp"
#include "defines.hpp"
#include "fs_diag.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "rar_reader.hpp"

#include <archive.h>
#include <archive_entry.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::archive {
namespace {

// libarchive reads through fs::File so sd, usb drives and network mounts all work,
// and 7z / rar can seek. A split archive (name.part1.rar, name.7z.001...) is read as one
// stream: libarchive asks for the next volume through OnSwitch.
struct Source {
    struct Volume {
        Source* source{};
        size_t index{};
    };

    fs::Fs* fs{};
    std::vector<fs::FsPath> paths{};
    std::vector<s64> sizes{};
    std::vector<Volume> volumes{};
    s64 total{};

    fs::File file{};
    s64 size{}; // of the current volume
    s64 off{};  // inside the current volume
    s64 base{}; // bytes in the volumes before the current one
    bool read_failed{};
    std::vector<u8> buf = std::vector<u8>(256 * 1024);
    NativeExtract* native{};
    ui::InstallProgress* progress{};
    s64 bytes_read{};

    // progress over every volume.
    s64 Done() const { return base + off; }

    Result OpenVolume(size_t i) {
        file.Close();
        R_TRY(fs->OpenFile(paths[i], FsOpenMode_Read, &file));
        R_TRY(file.GetSize(&size));
        off = 0;
        base = 0;
        for (size_t j = 0; j < i; j++) {
            base += sizes[j];
        }
        R_SUCCEED();
    }

    // finds the volumes next to `archive_path` and opens the first.
    Result Open(const fs::FsPath& archive_path) {
        std::string_view full{archive_path.s};
        const auto slash = full.find_last_of('/');
        const auto dir = slash == full.npos ? std::string{} : std::string{full.substr(0, slash + 1)};
        const auto leaf = std::string{slash == full.npos ? full : full.substr(slash + 1)};

        std::vector<std::string> siblings;
        fs::Dir d;
        std::vector<FsDirectoryEntry> entries;
        if (R_SUCCEEDED(fs->OpenDirectory(dir.empty() ? fs::FsPath{"/"} : fs::FsPath{dir.c_str()}, FsDirOpenMode_ReadFiles, &d)) && R_SUCCEEDED(d.ReadAll(entries))) {
            for (const auto& e : entries) {
                siblings.emplace_back(e.name);
            }
        }

        for (const auto& name : Volumes(leaf, siblings)) {
            paths.emplace_back((dir + name).c_str());
        }
        for (const auto& p : paths) {
            if (native) {
                R_TRY(native->Check());
            }
            fs::File f;
            s64 sz{};
            R_TRY(fs->OpenFile(p, FsOpenMode_Read, &f));
            R_TRY(f.GetSize(&sz));
            sizes.emplace_back(sz);
            total += sz;
        }

        for (size_t i = 0; i < paths.size(); i++) {
            volumes.push_back({this, i});
        }
        return OpenVolume(0);
    }
};

la_ssize_t OnRead(struct archive* a, void* user, const void** out) {
    auto src = static_cast<Source::Volume*>(user)->source;
    if (src->native && R_FAILED(src->native->Check())) {
        archive_set_error(a, ECANCELED, "extraction stopped");
        return -1;
    }
    u64 bytes{};
    const auto start = src->native ? armGetSystemTick() : 0;
    const auto rc = src->file.Read(src->off, src->buf.data(), src->buf.size(), 0, &bytes);
    if (src->native) {
        src->native->source_read_ticks += armGetSystemTick() - start;
    }
    if (R_FAILED(rc)) {
        src->read_failed = true;
        if (src->native) {
            src->native->Fail(Result_ArchiveSourceRead);
        }
        archive_set_error(a, EIO, "read failed");
        return -1;
    }
    if (src->native && src->bytes_read < src->total) {
        src->bytes_read += std::min<s64>(bytes, src->total - src->bytes_read);
        src->progress->UpdateInstallTransfer(src->bytes_read, src->total);
    }
    src->off += bytes;
    *out = src->buf.data();
    return static_cast<la_ssize_t>(bytes);
}

la_int64_t OnSeek(struct archive*, void* user, la_int64_t offset, int whence) {
    auto src = static_cast<Source::Volume*>(user)->source;
    const s64 base = whence == SEEK_CUR ? src->off : whence == SEEK_END ? src->size : 0;
    src->off = std::clamp<s64>(base + offset, 0, src->size);
    return src->off;
}

int OnSwitch(struct archive* a, void*, void* next) {
    const auto v = static_cast<Source::Volume*>(next);
    if (v->source->native && R_FAILED(v->source->native->Check())) {
        archive_set_error(a, ECANCELED, "extraction stopped");
        return ARCHIVE_FATAL;
    }
    if (R_FAILED(v->source->OpenVolume(v->index))) {
        v->source->read_failed = true;
        if (v->source->native) {
            v->source->native->Fail(Result_ArchiveSourceRead);
        }
        archive_set_error(a, EIO, "volume missing");
        return ARCHIVE_FATAL;
    }
    return ARCHIVE_OK;
}

// the most specific reason libarchive stopped: our own drive read, no memory, or bad data.
Result Failure(struct archive* a, const Source& src, Result otherwise) {
    Result rc = otherwise;
    if (src.read_failed) {
        rc = Result_ArchiveSourceRead;
    } else if (archive_errno(a) == ENOMEM) {
        rc = Result_ArchiveNoMemory;
    } else if (IsSolidRar(archive_error_string(a))) {
        rc = Result_ArchiveSolidRar;
    }
    return src.native ? src.native->Fail(rc) : rc;
}

// a file where the entry needs a folder one level up: the error names it
Result CreateEntry(fs::Fs* fs, const fs::FsPath& dest, s64 size) {
    const Result rc = fs->CreateFile(dest, 0, CreateOption(size));
    return rc == FsError_PathNotFound ? fs_diag::ExplainMakeFolder(nullptr, dest, rc) : rc;
}

Result WriteEntry(ui::InstallProgress* pbox, struct archive* a, fs::Fs* fs, const fs::FsPath& dest, const Source& src, s64 file_size) {
    R_TRY(fs->CreateDirectoryRecursivelyWithPath(dest));
    fs->DeleteFile(dest);
    R_TRY(CreateEntry(fs, dest, file_size));
    fs::File out;
    R_TRY(fs->OpenFile(dest, FsOpenMode_Write | FsOpenMode_Append, &out));

    const void* block;
    size_t size;
    la_int64_t offset;
    while (true) {
        R_TRY(pbox->CheckCancelled());
        const auto r = archive_read_data_block(a, &block, &size, &offset);
        if (r == ARCHIVE_EOF) {
            R_SUCCEED();
        }
        if (r < ARCHIVE_WARN) {
            log_write_error("[ARCHIVE] data: %s", archive_error_string(a));
            R_THROW(Failure(a, src, Result_ArchiveDamaged));
        }
        R_TRY(out.Write(offset, block, size, FsWriteOption_None));
        pbox->UpdateInstallTransfer(src.Done(), src.total);
    }
}

Result QueueEntry(struct archive* a, const Source& src, const fs::FsPath& dest, s64 file_size) {
    auto& native = *src.native;
    R_TRY(native.BeginFile(dest, file_size));
    while (true) {
        R_TRY(native.Check());
        const void* data{};
        size_t size{};
        la_int64_t offset{};
        const auto status = archive_read_data_block(a, &data, &size, &offset);
        if (status == ARCHIVE_EOF) {
            return native.EndFile();
        }
        if (status != ARCHIVE_OK) {
            const auto rc = Failure(a, src, Result_ArchiveDamaged);
            log_write_error("[ARCHIVE] data: %s", archive_error_string(a));
            return rc;
        }
        R_TRY(native.Fail(native.WriteData(offset, data, size)));
    }
}

// where an entry goes, or nullopt to skip it; `is_dir` entries only make their folder.
// `mtime`: unix seconds, 0 = not stored.
using Place = std::function<std::optional<fs::FsPath>(const char* name, bool raw, bool is_dir, s64 mtime, NativeExtract*)>;

// the first volume of a .rar set as a path UnRAR can fopen(), or nullopt: not a rar, or
// a drive stdio cannot reach (UnRAR opens files by name). Stdio mounts (network, usb) are
// already stdio paths; the sd card is newlib's default device.
std::optional<std::string> RarPath(fs::Fs* fs, const fs::FsPath& archive_path) {
    if (fs->IsVirtual()) {
        return std::nullopt;
    }
    if (fs->IsNative()) {
        const auto sd = fsdevGetDeviceFileSystem("sdmc:");
        if (!sd || static_cast<fs::FsNative*>(fs)->m_fs.s.session != sd->s.session) {
            return std::nullopt;
        }
    }
    auto first = VolumePaths(archive_path.s).front();
    if (!rar::IsRarName(first)) {
        return std::nullopt;
    }
    return first;
}

// the unpacked size of every file: the progress total (reading headers is cheap).
Result RarTotal(const std::string& path, s64* total, NativeExtract* native) {
    rar::Reader r;
    R_TRY(RarResult(r.Open(path, false)));
    while (true) {
        if (native) {
            R_TRY(native->Check());
        }
        rar::Entry e;
        bool end{};
        R_TRY(RarResult(r.Next(&e, &end)));
        if (end) {
            R_SUCCEED();
        }
        *total += e.is_file ? e.size : 0;
        R_TRY(RarResult(r.Skip({})));
    }
}

// RAR through UnRAR: solid RAR4, RAR5 and split sets. Entries are written as UnRAR pushes
// their data; cancel and write errors stop it from inside the data callback.
Result RunRar(ui::InstallProgress* pbox, fs::Fs* fs, const std::string& path, const Place& place,
              NativeExtract* native) {
    s64 total{}, done{};
    if (const auto rc = RarTotal(path, &total, native); R_FAILED(rc)) {
        log_write("[ARCHIVE] rar list %s: 0x%X\n", path.c_str(), rc);
        R_THROW(rc);
    }
    rar::Reader r;
    R_TRY(RarResult(r.Open(path, true)));
    pbox->UpdateInstallTransfer(0, total);

    Result sink_rc{};
    fs::File out;
    s64 off{};
    // a solid archive decompresses the entries it skips too: count them, let cancel stop it.
    const rar::Reader::Sink skip = [&](const void*, size_t n) {
        done += n;
        pbox->UpdateInstallTransfer(done, total);
        sink_rc = native ? native->Check() : pbox->CheckCancelled();
        return R_SUCCEEDED(sink_rc);
    };
    const rar::Reader::Sink write = [&](const void* data, size_t n) {
        sink_rc = native ? native->WriteData(off, data, n) : pbox->CheckCancelled();
        if (R_FAILED(sink_rc) || (!native && R_FAILED(sink_rc = out.Write(off, data, n, FsWriteOption_None)))) {
            return false;
        }
        off += n;
        done += n;
        pbox->UpdateInstallTransfer(done, total);
        return true;
    };
    const auto check = [&](rar::Error e) -> Result {
        const auto rc = e == rar::Error::Stopped ? sink_rc : RarResult(e);
        const auto first = native ? native->Fail(rc) : rc;
        if (e != rar::Error::None) {
            log_write_error("[ARCHIVE] rar %s: error %d", path.c_str(), static_cast<int>(e));
        }
        return first;
    };

    while (true) {
        R_TRY(native ? native->Check() : pbox->CheckCancelled());
        rar::Entry e;
        bool end{};
        R_TRY(check(r.Next(&e, &end)));
        if (end) {
            if (native) pbox->UpdateInstallTransfer(total, total);
            R_SUCCEED();
        }

        const auto dest = (e.is_file || e.is_dir) ? place(e.name.c_str(), false, e.is_dir, static_cast<s64>(e.mtime), native) : std::nullopt;
        if (native) {
            R_TRY(native->Check());
        }
        if (!dest || e.is_dir) {
            if (!dest) {
                log_write("[ARCHIVE] skipping %s\n", e.name.c_str());
            } else {
                R_TRY(fs->CreateDirectoryRecursively(*dest));
            }
            R_TRY(check(r.Skip(skip)));
            if (!r.solid && e.is_file) {
                done += e.size;
            }
            continue;
        }

        if (native) {
            R_TRY(native->BeginFile(*dest, e.size));
            off = 0;
            R_TRY(check(r.Read(write)));
            R_TRY(native->EndFile());
            continue;
        }
        R_TRY(fs->CreateDirectoryRecursivelyWithPath(*dest));
        fs->DeleteFile(*dest);
        R_TRY(CreateEntry(fs, *dest, static_cast<s64>(e.size)));
        R_TRY(fs->OpenFile(*dest, FsOpenMode_Write | FsOpenMode_Append, &out));
        off = 0;
        const auto rc = check(r.Read(write));
        out.Close();
        R_TRY(rc);
    }
}

Result ReadArchive(ui::InstallProgress* pbox, fs::Fs* fs, const fs::FsPath& archive_path, const Place& place,
                   NativeExtract* native) {
    if (const auto rar_path = RarPath(fs, archive_path)) {
        return RunRar(pbox, fs, *rar_path, place, native);
    }

    Source src;
    src.fs = fs;
    src.native = native;
    src.progress = pbox;
    R_TRY(src.Open(archive_path));

    auto a = archive_read_new();
    R_UNLESS(a, Result_ArchiveNoMemory);
    ON_SCOPE_EXIT(archive_read_free(a));
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);
    // last resort: a bare .gz/.xz/.bz2 holds one unnamed stream.
    if (AllowRaw(archive_path.s)) {
        archive_read_support_format_raw(a);
    }
    archive_read_set_read_callback(a, OnRead);
    archive_read_set_seek_callback(a, OnSeek);
    archive_read_set_switch_callback(a, OnSwitch);
    archive_read_set_callback_data(a, &src.volumes.front());
    for (size_t i = 1; i < src.volumes.size(); i++) {
        archive_read_append_callback_data(a, &src.volumes[i]);
    }
    if (native) {
        pbox->UpdateInstallTransfer(0, src.total);
    }
    if (archive_read_open1(a) != ARCHIVE_OK) {
        const auto rc = Failure(a, src, Result_ArchiveUnsupported);
        log_write_error("[ARCHIVE] open %s: %s", archive_path.s, archive_error_string(a));
        R_THROW(rc);
    }

    if (!native) {
        pbox->UpdateInstallTransfer(0, src.total);
    }
    struct archive_entry* entry;
    while (true) {
        R_TRY(native ? native->Check() : pbox->CheckCancelled());
        const auto r = archive_read_next_header(a, &entry);
        if (r == ARCHIVE_EOF) {
            break;
        }
        if (r < ARCHIVE_WARN || (native && r == ARCHIVE_RETRY)) {
            const auto rc = Failure(a, src, Result_ArchiveDamaged);
            log_write_error("[ARCHIVE] header: %s", archive_error_string(a));
            R_THROW(rc);
        }

        // skipped entries write nothing, and a listing skips all of them: move the bar here too.
        if (!native) {
            pbox->UpdateInstallTransfer(src.Done(), src.total);
        }

        const char* name = archive_entry_pathname_utf8(entry);
        if (!name) {
            name = archive_entry_pathname(entry);
        }
        const bool raw = archive_format(a) == ARCHIVE_FORMAT_RAW;
        const auto type = archive_entry_filetype(entry);
        const s64 mtime = archive_entry_mtime_is_set(entry) ? archive_entry_mtime(entry) : 0;
        const auto dest = (type == AE_IFREG || type == AE_IFDIR) ? place(name ? name : "", raw, type == AE_IFDIR, mtime, native) : std::nullopt;
        if (native) {
            R_TRY(native->Check());
        }
        if (!dest) {
            const auto status = archive_read_data_skip(a);
            if (native && status < ARCHIVE_OK) {
                R_THROW(Failure(a, src, Result_ArchiveDamaged));
            }
            continue;
        }

        if (type == AE_IFDIR) {
            R_TRY(fs->CreateDirectoryRecursively(*dest));
        } else if (native) {
            const s64 size = archive_entry_size_is_set(entry) ? archive_entry_size(entry) : -1;
            R_TRY(QueueEntry(a, src, *dest, size));
        } else {
            R_TRY(WriteEntry(pbox, a, fs, *dest, src, archive_entry_size_is_set(entry) ? archive_entry_size(entry) : -1));
        }
    }
    if (native) {
        pbox->UpdateInstallTransfer(src.total, src.total);
    }

    R_SUCCEED();
}

Result Run(ui::InstallProgress* progress, fs::Fs* fs, const fs::FsPath& archive_path, const Place& place, bool pipelined = false) {
    // one result code covers every entry: an error report has to name the archive and the entry.
    std::string entry;
    const Place named = [&](const char* name, bool raw, bool is_dir, s64 mtime, NativeExtract* native) {
        entry = name;
        return place(name, raw, is_dir, mtime, native);
    };
    Result rc;
    if (pipelined && fs->IsNative()) {
        NativeExtract native{*static_cast<fs::FsNative*>(fs), *progress};
        rc = native.Run([&] { return ReadArchive(progress, fs, archive_path, named, &native); });
    } else {
        rc = ReadArchive(progress, fs, archive_path, named, nullptr);
    }
    if (R_FAILED(rc) && rc != Result_TransferCancelled) {
        // with several writers the reader is ahead: the writer logs the file it failed on itself.
        log_write_error("[ARCHIVE] failed 0x%X: %s, last entry read: %s", rc, archive_path.s, entry.c_str());
    }
    return rc;
}

} // namespace

Result RarResult(rar::Error e) {
    switch (e) {
        case rar::Error::None: R_SUCCEED();
        case rar::Error::SourceRead: return Result_ArchiveSourceRead;
        case rar::Error::Unsupported: return Result_ArchiveUnsupported;
        case rar::Error::NoMemory: return Result_ArchiveNoMemory;
        case rar::Error::Password: return Result_ArchivePassword;
        case rar::Error::NotFound: return FsError_PathNotFound;
        case rar::Error::Stopped: return Result_TransferCancelled;
        case rar::Error::Damaged: break;
    }
    return Result_ArchiveDamaged;
}

Result Extract(ui::ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& archive_path, const fs::FsPath& out_dir,
               const WriteFilter& write, bool pipelined) {
    pbox->NewTransfer("Extracting "_i18n);
    const auto place = [&](const char* name, bool raw, bool is_dir, s64 mtime, NativeExtract* native) -> std::optional<fs::FsPath> {
        const auto rel = OutputPath(name, raw, archive_path.s);
        if (!rel) {
            return std::nullopt;
        }
        auto dest = fs::AppendPath(out_dir, rel->c_str());
        if (native && R_FAILED(native->WaitForPath(dest))) {
            return std::nullopt;
        }
        if (!is_dir && write && !write(*rel, dest, mtime)) {
            return std::nullopt;
        }
        pbox->SetTransfer(*rel);
        return dest;
    };
    return Run(pbox, fs, archive_path, place, pipelined);
}

Result ExtractMapped(ui::InstallProgress* progress, fs::Fs* fs, const fs::FsPath& archive_path,
                     const EntryMap& map, bool pipelined, const DestinationFilter& write) {
    const auto place = [&](const char* name, bool, bool is_dir, s64, NativeExtract* native) -> std::optional<fs::FsPath> {
        if (is_dir) {
            return std::nullopt; // folders come with their files
        }
        const auto dest = map(name);
        if (!dest) {
            return std::nullopt;
        }
        const fs::FsPath path{*dest};
        if ((native && R_FAILED(native->WaitForPath(path))) || (write && !write(*dest))) {
            return std::nullopt;
        }
        return path;
    };
    return Run(progress, fs, archive_path, place, pipelined);
}

Result List(ui::InstallProgress* progress, fs::Fs* fs, const fs::FsPath& archive_path, std::vector<std::string>& names) {
    if (const auto rar_path = RarPath(fs, archive_path)) {
        rar::Reader r;
        R_TRY(RarResult(r.Open(*rar_path, false)));
        while (true) {
            R_TRY(progress->CheckCancelled());
            rar::Entry e;
            bool end{};
            R_TRY(RarResult(r.Next(&e, &end)));
            if (end) {
                R_SUCCEED();
            }
            if (e.is_file) {
                names.push_back(e.name);
            }
            R_TRY(RarResult(r.Skip({})));
        }
    }
    // nothing is placed, so every entry is skipped: only the headers are read.
    return Run(progress, fs, archive_path, [&names](const char* name, bool raw, bool is_dir, s64, NativeExtract*) -> std::optional<fs::FsPath> {
        if (!raw && !is_dir) {
            names.emplace_back(name);
        }
        return std::nullopt;
    });
}

} // namespace sphaira::archive
