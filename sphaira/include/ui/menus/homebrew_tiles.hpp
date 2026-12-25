#pragma once

// Download tiles of the Homebrew tab: apps that are not on the card show a grey icon; the download runs
// in the background and fills the icon with colour. The state lives outside the menu rows, because a
// rescan builds the rows again while a download runs.

#include "ui/menus/kefir/kefir_apps_state.hpp"
#include "ui/types.hpp"
#include "nro.hpp"

#include <array>
#include <atomic>
#include <functional>
#include <iterator>
#include <memory>
#include <stop_token>
#include <string>
#include <vector>

struct NVGcontext;

namespace sphaira::ui::menu::homebrew {

class Tiles {
public:
    ~Tiles();

    // a row for every tile app the card does not have and the user did not remove
    void AddRows(std::vector<NroEntry>& entries);
    // the app of a download tile; nullptr for every other row (also the Kefir Updater tile)
    static auto AppOf(const NroEntry& e) -> const kefir::GithubApp*;
    // never a tile again (until the ini key is deleted)
    void Remove(const kefir::GithubApp& app);

    // the picture of a row: the grey icon of a tile, else the row's own image
    auto Image(NVGcontext* vg, const NroEntry& e) -> int;
    // the colour icon over `image` (same rect and radius), from the bottom up to the progress of `visible`
    void DrawFill(NVGcontext* vg, const NroEntry& e, const Vec4& image, const Vec4& visible, float radius);
    // what a row without a file says about itself
    auto Caption(const NroEntry& e) const -> std::string;
    // "45%" during the download of this row, else empty
    auto Percent(const NroEntry& e) const -> std::string;

    // one download at a time
    void Start(const kefir::GithubApp& app);
    void Cancel();
    auto Busy() const -> bool { return m_active; }
    auto IsActive(const kefir::GithubApp& app) const -> bool { return m_active == &app; }
    // downloaded and installed, the icon is filling up to the top
    auto Finishing() const -> bool { return m_finishing; }

    // once per frame of the menu; returns the app to launch now
    auto Tick() -> const kefir::GithubApp*;

    // the download ended or was stopped: rows and actions changed
    std::function<void()> on_change{};

private:
    struct Progress {
        std::atomic<s64> now{};
        std::atomic<s64> total{};
    };
    struct Textures {
        int colour{};
        int grey{};
        bool tried{};
    };

    void Load(NVGcontext* vg, const kefir::GithubApp& app);
    auto TexturesOf(const kefir::GithubApp& app) -> Textures& { return m_textures[&app - kefir::GITHUB_APPS]; }
    void Done(const kefir::GithubApp& app, bool success, long code);
    void Reset();

    std::array<Textures, std::size(kefir::GITHUB_APPS)> m_textures{};
    const kefir::GithubApp* m_active{};
    std::shared_ptr<Progress> m_progress{};
    std::stop_source m_stop{};
    float m_shown{};
    u64 m_frame_tick{};
    bool m_finishing{};
};

} // namespace sphaira::ui::menu::homebrew
