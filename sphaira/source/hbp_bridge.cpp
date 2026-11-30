// The one place Kefir Hub calls the hacBrewPackLZ engine. Built inside the hbp library with exceptions on:
// every engine call is wrapped here, and only strings and plain values go back to the app.
// Mirrors what the engine's own app does (switch/app/app_work.cpp: loadGame, estimateJob, compressInstalled).

#include "hbp_bridge.hpp"
#include "log.hpp"

#include "core/console.h"
#include "nx/nx_console.h"

#include <algorithm>
#include <mutex>
#include <optional>
#include <set>

namespace sphaira::hbp {
namespace {

using namespace ::hbp;

const std::string Folder = std::string("sdmc:") + DataFolder;
const std::string JournalFolder = Folder + "/journal";
const char* const KeyPaths[] = {"sdmc:/switch/prod.keys", "sdmc:/prod.keys"};

// storages this run already showed can read a compressed test copy; the check writes and mounts one, so once is enough.
std::mutex g_checked_mutex;
std::set<Storage> g_checked;

struct Sink final : JobSink {
    explicit Sink(const ProgressFn& fn) : m_fn{fn} { setSink(this); }
    ~Sink() override { setSink(nullptr); }

    void progress(const char* label, i64 done, i64 total, i64) override {
        if (m_fn && !m_fn(label, done, total)) {
            stop = true;
        }
    }
    void counting(const char* label, i64 sofar) override { progress(label, sofar, 0, 0); }
    void message(const std::string& text) override { log_write("[hbp] %s\n", text.c_str()); }
    void warning(const std::string& text) override { log_write("[hbp] warning: %s\n", text.c_str()); }

private:
    const ProgressFn& m_fn;
};

Keyset LoadKeys() {
    for (auto path : KeyPaths) {
        if (sys::exists(path)) {
            Keyset keyset;
            keyset.load(path);
            return keyset;
        }
    }
    throw ToolError("prod.keys not found in /switch. Dump it with Lockpick_RCM");
}

std::unique_ptr<ConsoleApi> OpenConsole() {
    std::string problem;
    auto console = openConsole(problem);
    if (!console) {
        throw ToolError(problem);
    }
    return console;
}

ConvertOptions Options() {
    ConvertOptions options;
    options.threads = sys::workerCount();
    options.tempDir = Folder + "/temp";
    // as the engine's own app (v1.5.6 app_saved.cpp convertOptions): the new copy is read back from the card and
    // checked (checkResult stays on); holding it in memory broke the heap up.
    options.holdInMemory = 0;
    options.keepSmallSections = std::min<i64>(sys::spareMemory(), 256LL << 20);
    return options;
}

// what compressing leaves as it is (the engine's app_work.cpp compressInstalled, ownDlcStays): a base already
// compressed or with nothing to gain; a DLC the same, or compressed beside a base that stays, or made by this engine.
bool BaseStays(const TitleSet& set, const ConvertOptions& options) {
    return std::any_of(set.jobs.begin(), set.jobs.end(), [&](const TitleJob& job) { return job.isBaseGame() && staysAsItIs(job, options, false, false); });
}

bool Stays(const TitleJob& job, const ConvertOptions& options, bool base_stays) {
    if (job.isBaseGame()) {
        return staysAsItIs(job, options, false, false);
    }
    return staysAsItIs(job, options, base_stays, false) || (isMadeByThisTool(job) && allCompressedAsItIs(job, options));
}

struct Loaded {
    InstalledGame game;
    std::shared_ptr<InstalledArchive> archive;
    std::unique_ptr<TitleSet> set;
};

std::unique_ptr<Loaded> LoadGame(ConsoleApi& console, const Keyset& keyset, u64 app_id) {
    auto loaded = std::make_unique<Loaded>();
    loaded->game = console.describe(app_id);
    if (!loaded->game.blocked.empty()) {
        throw ToolError(loaded->game.blocked);
    }
    loaded->archive = std::make_shared<InstalledArchive>(console, loaded->game);
    loaded->set = std::make_unique<TitleSet>(keyset);
    console.addTitleKeys(loaded->set->tickets(), keyset);
    loaded->set->add(loaded->archive);
    loaded->set->group();
    for (auto& problem : loaded->set->problems) {
        log_write("[hbp] %s\n", problem.message.c_str());
    }
    if (loaded->set->jobs.empty()) {
        throw ToolError(loaded->set->problems.empty() ? std::string("This game holds nothing that can be rebuilt") : loaded->set->problems[0].message);
    }
    const bool has_base = std::any_of(loaded->game.metas.begin(), loaded->game.metas.end(), [](const InstalledMeta& meta) { return meta.key.type == Cnmt::MetaApplication; });
    const bool base_loaded = std::any_of(loaded->set->jobs.begin(), loaded->set->jobs.end(), [](const TitleJob& job) { return job.isBaseGame(); });
    if (has_base && !base_loaded) {
        throw ToolError(loaded->set->problems.empty() ? std::string("Its base game can't be read") : loaded->set->problems[0].message);
    }
    return loaded;
}

Storage StorageOf(const InstalledGame& game) {
    for (auto& meta : game.metas) {
        if (meta.key.type == Cnmt::MetaApplication) {
            return meta.storage;
        }
    }
    return game.metas.empty() ? Storage::Sd : game.metas.front().storage;
}

template <typename F>
std::string Guard(const char* what, F&& work) {
    try {
        work();
        return {};
    } catch (const Cancelled&) {
        return Stopped;
    } catch (const std::exception& e) {
        log_write_error("[hbp] %s: %s\n", what, e.what());
        return e.what();
    } catch (...) {
        log_write_error("[hbp] %s: unknown error\n", what);
        return "Unknown error";
    }
}

} // namespace

std::string RecoverIfNeeded() {
    return Guard("recover", [] {
        if (!sys::isDirectory(JournalFolder) || sys::list(JournalFolder, false).empty()) {
            return;
        }
        auto console = OpenConsole();
        for (auto& line : Replacer(*console, JournalFolder).recover()) {
            log_write("[hbp] recover: %s\n", line.c_str());
        }
    });
}

std::string EstimateGame(u64 app_id, Estimate& out, const ProgressFn& progress) {
    return Guard("estimate", [&] {
        Sink sink{progress};
        const auto keyset = LoadKeys();
        auto console = OpenConsole();
        auto loaded = LoadGame(*console, keyset, app_id);
        const auto options = Options();

        out = {};
        out.already_compressed = true;
        const auto storage = StorageOf(loaded->game);
        out.on_sd = storage == Storage::Sd;
        out.free = console->freeBytes(storage);
        out.total = console->totalBytes(storage);
        const bool base_stays = BaseStays(*loaded->set, options);
        for (auto& job : loaded->set->jobs) {
            out.has_update |= job.update != nullptr;
            if (Stays(job, options, base_stays)) {
                out.now += job.inputBytes;
                out.after += job.inputBytes;
                continue;
            }
            out.already_compressed = false;
            const auto one = estimateTitle(job, options);
            out.now += one.inputBytes;
            out.after += one.outputBytes;
            out.margin += one.marginBytes;
        }
    });
}

std::string CompressGame(u64 app_id, s64& before, s64& after, const ProgressFn& progress) {
    return Guard("compress", [&] {
        Sink sink{progress};
        const auto keyset = LoadKeys();
        auto console = OpenConsole();
        const auto options = Options();
        sys::makeDirectories(JournalFolder);
        Replacer replacer(*console, JournalFolder);

        before = console->describe(app_id).totalBytes();
        // a title at a time, reading the console afresh each time, as the last one changed what is there.
        std::set<u64> done;
        // whether the base stays as it is, judged once, before anything is replaced.
        std::optional<bool> base_stays;
        while (true) {
            auto loaded = LoadGame(*console, keyset, app_id);
            if (!base_stays) {
                base_stays = BaseStays(*loaded->set, options);
            }
            const TitleJob* job{};
            for (auto& candidate : loaded->set->jobs) {
                if (!done.count(candidate.main->meta.titleId)) {
                    job = &candidate;
                    break;
                }
            }
            if (!job) {
                break;
            }
            done.insert(job->main->meta.titleId);
            if (Stays(*job, options, *base_stays)) {
                continue;
            }

            const auto storage = StorageOf(loaded->game);
            {
                std::scoped_lock lock{g_checked_mutex};
                if (!g_checked.count(storage)) {
                    replacer.checkConsole(storage, options, keyset);
                    g_checked.insert(storage);
                }
            }
            replacer.run(loaded->game, *job, options, keyset);
        }
        after = console->describe(app_id).totalBytes();
    });
}

} // namespace sphaira::hbp
