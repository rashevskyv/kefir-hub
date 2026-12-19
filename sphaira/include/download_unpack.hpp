#pragma once

// Unpacks downloaded game archives (rar, 7z, tar...) on one background thread while the next files
// of the list download. Only the game files go to the games folder (rom_unpack.hpp); the archive is
// deleted after the files are in place, kept when anything fails.

#include <switch.h>

#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <string>

namespace sphaira::ui { struct ProgressBox; }

namespace sphaira::jobs {

struct UnpackStats {
    int unpacked{};
    int kept{};            // archives left as they are: no game file found, no room, an error
    std::string last_kept; // the name of the last one
};

class Unpacker {
public:
    // `on_unpacked` gets the path of an archive that is unpacked and deleted (the list on the card forgets it)
    Unpacker(ui::ProgressBox* pbox, std::function<void(const std::string&)> on_unpacked);
    ~Unpacker();

    Unpacker(const Unpacker&) = delete;
    Unpacker& operator=(const Unpacker&) = delete;

    void Push(const std::string& archive_path);
    // waits until every pushed archive is done, then stops the thread
    auto Finish() -> UnpackStats;

private:
    void Loop();
    void Process(const std::string& path);
    void Keep(const std::string& path, const char* why);

    ui::ProgressBox* m_pbox;
    std::function<void(const std::string&)> m_on_unpacked;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<std::string> m_queue;
    bool m_closing{};
    bool m_started{};
    UnpackStats m_stats;
    Thread m_thread{};
};

} // namespace sphaira::jobs
