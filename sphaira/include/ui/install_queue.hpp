#pragma once

#include "ui/progress_box.hpp"

#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sphaira::ui {

// installs run one after the other. the running one is the app's transfer box (App::PushTransfer):
// R3 puts it in the corner badge, and the next titles are queued from wherever the user goes.
//
// everything here is touched from the main thread only: the box's worker thread never reaches the
// queue, and the box's done callback runs in its destructor, which App destroys on the main thread.
class InstallQueue final {
public:
    enum class State { Waiting, Running, Done, Failed, Cancelled };

    struct Job {
        std::string name{};
        int image{};
        ProgressBoxCallback callback{};
        // when the job ends, whatever the result: pages that show what is installed ask the console again
        std::function<void()> finished{};
        State state{State::Waiting};
        Result rc{};
        u64 id{};
        // what the job puts on the console, one key per file; a key that waits or runs is not queued again.
        std::vector<std::string> keys{};
        // `finished` tells the result itself: the queue shows no message of its own.
        bool reports{};
    };

    static auto Get() -> InstallQueue&;

    // queues a job, starting it right away when nothing runs.
    // `keys` name what the job installs, one per file: a job whose keys all wait or run already is refused.
    // callers drop the files that IsPending() reports before they build the job, so a file is not fetched twice.
    void Add(const std::string& name, int image, const ProgressBoxCallback& callback, const std::function<void()>& finished = {}, const std::vector<std::string>& keys = {}, bool reports = false);
    // true when a waiting or running job installs this key.
    auto IsPending(const std::string& key) const -> bool;
    // Running or Waiting when a job installs this key, else nothing. catalog cards badge from it.
    auto GetPendingState(const std::string& key) const -> std::optional<State>;

    // called once per frame by the app: starts the next waiting job when the transfer slot is free.
    void Update();
    // stops the running install and drops what waits, on exit.
    void Shutdown();

    // true while an install runs or waits.
    auto IsBusy() const -> bool;
    auto GetPendingCount() const -> size_t;

    // the queue screen.
    void ShowMenu();

private:
    void Start(Job& job);
    void CancelRunning(u64 id);
    auto GetRunning() -> Job*;
    auto Find(u64 id) -> Job*;
    static auto StateName(State state) -> std::string;

private:
    std::deque<Job> m_jobs{};
    // the running job's box. App owns it; null once its done callback ran.
    ProgressBox* m_box{};
    u64 m_next_id{1};
    bool m_minimized{};      // the running box is in the corner badge (read each frame, the callback needs it)
    bool m_cancel_pending{}; // the running job was cancelled by the user
    bool m_shutdown{};
};

} // namespace sphaira::ui
