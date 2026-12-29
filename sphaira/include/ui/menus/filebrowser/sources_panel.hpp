#pragma once

#include "ui/list.hpp"
#include "ui/menus/filebrowser_entry.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/widget.hpp"
#include "utils/thread.hpp"

#include <atomic>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sphaira::ui {
class Sidebar;
}

namespace sphaira::ui::menu::filebrowser {

struct Menu;

struct SourceSpace {
    s64 free{};
    s64 total{};
};

// The sources (the card, USB drives, phones, network) on the left of the file browser, about a
// quarter of the screen. The list stays there while there is more than the card to choose from.
// With two panels it is hidden, and opens over the active panel when asked for.
struct SourcesPanel final : Widget {
    static constexpr float WIDTH = 310.f;
    static constexpr float SHRINK = 80.f; // how much narrower it is while the cursor is with the files

    explicit SourcesPanel(Menu* menu);

    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

    // reads the list again. take_port: see LoadSources(). images: also offer the album storages.
    void Load(bool take_port, bool images = false);
    // every frame: takes the sizes the thread has read, and adds a drive that was opened from elsewhere.
    void Poll();
    void MeasureSpace();
    void MeasureNetworkSpace(const FsEntry& entry); // right after the connection was made
    void SelectOpen(); // puts the cursor on the source of the files on the right
    void SetPlace(float x);
    void SetShrink(float px); // 0: full WIDTH
    void DisplayOptions();

    // is there anything to choose besides the card?
    auto HasExtra() const -> bool;

private:
    void Open();
    void SetIndex(s64 index);
    auto OpenEntry() const -> const FsEntry&;
    auto Find(const FsEntry& entry) const -> s64; // -1: not in the list
    void AddNetworkLocationOptions(Sidebar* options, const std::string& loc_name);

private:
    Menu* m_menu{};
    std::vector<FsEntry> m_entries{};
    s64 m_index{};
    bool m_images{};
    std::unique_ptr<List> m_list{};
    ScrollingText m_scroll_name{};
    ScrollingText m_scroll_info{};
    std::unordered_map<std::string, SourceSpace> m_space{};

    // a big drive can take seconds to count its free space, so a thread does it. m_measured is the
    // thread's until m_space_done. The thread is the last member: it ends before the rest goes.
    std::vector<std::pair<FsEntry, SourceSpace>> m_measured{};
    std::atomic_bool m_space_done{};
    bool m_measure_again{};
    std::unique_ptr<utils::Async> m_space_thread{};
};

} // namespace sphaira::ui::menu::filebrowser
