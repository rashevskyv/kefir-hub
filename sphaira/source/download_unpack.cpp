#include "download_unpack.hpp"
#include "archive_extract.hpp"
#include "archive_volumes.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "rom_unpack.hpp"
#include "ui/progress_box.hpp"

#include <algorithm>
#include <strings.h>
#include <unordered_map>
#include <vector>

namespace sphaira::jobs {
namespace {

constexpr u64 THREAD_STACK = 1024 * 1024; // libarchive and UnRAR read on this thread

// what the unpacking tells the box: only the cancel and the "Unpacking" line; the bars stay the download's
struct UnpackProgress final : ui::InstallProgress {
    explicit UnpackProgress(ui::ProgressBox* pbox, std::string name) : box{pbox}, label{std::move(name)} {}

    Result CheckCancelled() override { return box->CheckCancelled(); }
    UEvent* GetInstallCancelEvent() override { return box->GetInstallCancelEvent(); }
    void SetInstallTitle(const std::string&) override {}
    void SetInstallImage(std::vector<u8>&) override {}
    void SetInstallTransfer(const std::string&) override {}
    void UpdateInstallTransfer(s64 offset, s64 size) override {
        const auto now = armGetSystemTick();
        if (size <= 0 || now < next) return;
        next = now + armNsToTicks(1'000'000'000ull);
        box->SetAltLine("Unpacking"_i18n + ": " + label + " " + std::to_string(std::clamp<s64>(offset * 100 / size, 0, 100)) + "%");
    }
    void InstallYield() override { box->InstallYield(); }

    ui::ProgressBox* box;
    std::string label;
    u64 next{};
};

auto Normal(std::string s) -> std::string {
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

} // namespace

Unpacker::Unpacker(ui::ProgressBox* pbox, std::function<void(const std::string&)> on_unpacked)
    : m_pbox{pbox}, m_on_unpacked{std::move(on_unpacked)} {}

Unpacker::~Unpacker() {
    Finish();
}

void Unpacker::Push(const std::string& archive_path) {
    std::lock_guard lock{m_mutex};
    if (m_closing) return;
    m_queue.push_back(archive_path);
    if (!m_started) {
        // a worker like the others: preemptive, off the UI's core, so a long LZMA or RAR decode does not stall the screen
        auto rc = threadCreate(&m_thread, [](void* arg) { static_cast<Unpacker*>(arg)->Loop(); }, this, nullptr, THREAD_STACK, PRIO_PREEMPTIVE, 2);
        if (R_SUCCEEDED(rc)) {
            rc = threadStart(&m_thread);
            if (R_FAILED(rc)) threadClose(&m_thread);
        }
        if (R_FAILED(rc)) {
            log_write("[unpack] cannot start the thread: 0x%X\n", rc);
            m_queue.pop_back();
            return;
        }
        m_started = true;
    }
    m_cv.notify_one();
}

auto Unpacker::Finish() -> UnpackStats {
    bool join{};
    {
        std::lock_guard lock{m_mutex};
        m_closing = true;
        join = m_started;
        m_started = false;
    }
    m_cv.notify_all();
    if (join) {
        threadWaitForExit(&m_thread);
        threadClose(&m_thread);
    }
    std::lock_guard lock{m_mutex};
    return m_stats;
}

void Unpacker::Loop() {
    for (;;) {
        std::string path;
        {
            std::unique_lock lock{m_mutex};
            m_cv.wait(lock, [this] { return m_closing || !m_queue.empty(); });
            if (m_queue.empty()) return;
            path = std::move(m_queue.front());
            m_queue.pop_front();
        }
        Process(path);
    }
}

void Unpacker::Keep(const std::string& path, const char* why) {
    log_write("[unpack] %s stays as it is: %s\n", path.c_str(), why);
    std::lock_guard lock{m_mutex};
    m_stats.kept++;
    m_stats.last_kept = rom::BaseName(path);
}

void Unpacker::Process(const std::string& path) {
    if (m_pbox->ShouldExit()) return;
    fs::FsNativeSd fs;
    if (R_FAILED(fs.GetFsOpenResult())) {
        return Keep(path, "the card is not open");
    }

    const auto name = rom::BaseName(path);
    const auto dir = path.substr(0, path.rfind('/') + 1);
    const auto volumes = archive::VolumePaths(path); // one file, or every part of a split archive (the first one is `path`)
    UnpackProgress progress{m_pbox, name};
    ON_SCOPE_EXIT(m_pbox->SetAltLine(""));

    std::vector<std::string> entries;
    if (R_FAILED(archive::List(&progress, &fs, fs::FsPath{path}, entries))) {
        return Keep(path, "the archive cannot be read");
    }
    const auto plan = rom::PlanUnpack(entries, name);
    if (plan.empty()) {
        return Keep(path, "no single game file in it");
    }

    // the files are as big as the archive or bigger (an ISO packs 2-4 times): a card without that room keeps the archive
    s64 free{}, size{};
    for (const auto& v : volumes) {
        fs::File f;
        s64 part{};
        if (R_SUCCEEDED(fs.OpenFile(fs::FsPath{v}, FsOpenMode_Read, &f))) {
            f.GetSize(&part);
            size += part;
        }
    }
    if (R_SUCCEEDED(fs.GetFreeSpace(fs::FsPath{"/"}, &free)) && free < size * 4) {
        return Keep(path, "not enough room on the card");
    }

    // the files are written under a temporary name and renamed when all are there: a failed or cancelled unpack
    // leaves no half game, and a game of the same name that was already there stays until the new one is whole
    std::unordered_map<std::string, std::string> places;
    std::vector<std::string> outs, temps;
    for (const auto& p : plan) {
        const auto out = dir + p.out;
        if (strcasecmp(out.c_str(), path.c_str()) == 0) return Keep(path, "a game file is named like the archive");
        if (plan.size() > 1 && fs.FileExists(fs::FsPath{out})) return Keep(path, "a file of that name is already there");
        places[Normal(p.entry)] = out + ".unpack";
        outs.push_back(out);
        temps.push_back(out + ".unpack");
    }
    const auto rc = archive::ExtractMapped(&progress, &fs, fs::FsPath{path}, [&places](std::string_view entry) -> std::optional<std::string> {
        const auto it = places.find(Normal(std::string{entry}));
        if (it == places.end()) return std::nullopt;
        return it->second;
    }, true);

    bool whole = R_SUCCEEDED(rc);
    for (const auto& t : temps) {
        whole = whole && fs.FileExists(fs::FsPath{t});
    }
    if (!whole) {
        for (const auto& t : temps) fs.DeleteFile(fs::FsPath{t});
        return Keep(path, R_SUCCEEDED(rc) ? "a game file is missing after the unpack" : "the unpack failed");
    }
    for (size_t i = 0; i < outs.size(); i++) {
        fs.DeleteFile(fs::FsPath{outs[i]});
        if (R_FAILED(fs.RenameFile(fs::FsPath{temps[i]}, fs::FsPath{outs[i]}))) {
            for (const auto& t : temps) fs.DeleteFile(fs::FsPath{t});
            return Keep(path, "a game file cannot be renamed into place");
        }
    }

    for (const auto& v : volumes) fs.DeleteFile(fs::FsPath{v});
    log_write("[unpack] %s -> %zu file(s) in %s, the archive (%zu file(s)) is deleted\n", name.c_str(), outs.size(), dir.c_str(), volumes.size());
    {
        std::lock_guard lock{m_mutex};
        m_stats.unpacked++;
    }
    if (m_on_unpacked) {
        for (const auto& v : volumes) m_on_unpacked(v);
    }
}

} // namespace sphaira::jobs
