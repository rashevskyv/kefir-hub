#pragma once

#include "fs.hpp"
#include "defines.hpp"
#include "log.hpp"
#include <string>
#include <string_view>
#include <switch.h>

// What errors.txt needs to explain a card error: which file, which step, and who holds the file.
namespace sphaira::fs_diag {

// the card answers "locked" for a moment while the system closes a file (Atmosphère retries it the same way):
// up to a second, then the error is real.
template<typename Op>
inline Result RetryLocked(const Op& op) {
    auto rc = op();
    for (int i = 0; i < 10 && rc == FsError_TargetLocked; i++) {
        svcSleepThread(100'000'000);
        rc = op();
    }
    return rc;
}

// Writes the failed step to errors.txt: path, code, what is at the path now, and for a locked file
// the files the Hub itself has open, the other programs that run and what ran before. Opens files: not for hot paths.
void LogFailure(const char* job, const char* step, fs::Fs* fs, const fs::FsPath& path, Result rc);

// Returns Result_FsHeldByModules for a lock that a running system module or mod causes, else rc. That code
// has its own error box text: "restart the console" does not help there.
auto ExplainLocked(const fs::FsPath& path, Result rc) -> Result;

// The folder lists this name but nothing opens by it: the console cannot read the name (reports 59 and 90).
auto ListedButMissing(fs::Fs* fs, const fs::FsPath& path) -> bool;

// For a long job where one error code covers many steps and files: name each step as it starts, call
// Done() when the job ends well. A job that returns early writes its last step to errors.txt.
class JobStep {
public:
    explicit JobStep(const char* job) : m_job{job} {}
    ~JobStep() {
        if (!m_step.empty()) {
            log_write_error("[%s] stopped at: %s", m_job, m_step.c_str());
        }
    }
    void operator()(std::string step) { m_step = std::move(step); }
    void Done() { m_step.clear(); }

private:
    const char* m_job;
    std::string m_step{};
};

// the ids of the running programs that are not part of the system, for a lock the Hub cannot name otherwise.
auto RunningPrograms() -> std::string;

// A folder can not be made. When the folder above it is a FILE, remembers the file for the error box and
// returns Result_FsFileInFolderPath. Else returns rc. Both cases write a line to errors.txt.
auto ExplainMakeFolder(FsFileSystem* fs, const fs::FsPath& path, Result rc) -> Result;
auto BlockingFile() -> std::string;

// Writes what is in the folder of a missing file, and where in /switch a file with the same name is.
void LogMissing(const fs::FsPath& path);

// Writes one line when the Hub itself moves or deletes an app: an .nro, or a folder in /switch. An app that is
// missing at its next launch then shows whether the Hub took it away. `to` is empty for a deleted one.
void AppChanged(std::string_view path, std::string_view to = {});

// fs::File tells which native files are open, so LogFailure can name the Hub as the holder.
void Opened(const fs::File* file, const fs::FsPath& path, u32 mode);
void Closed(const fs::File* file);

} // namespace sphaira::fs_diag
