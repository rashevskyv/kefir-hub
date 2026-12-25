#include "ui/menus/homebrew_tiles.hpp"
#include "ui/menus/homebrew_tiles_state.hpp"
#include "ui/menus/homebrew_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/option_box.hpp"
#include "ui/nvg_util.hpp"
#include "app.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "image.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <minIni.h>
#include <algorithm>
#include <cstdio>

namespace sphaira::ui::menu::homebrew {

namespace {

constexpr const char* INI_SECTION = "homebrew";

auto HiddenKey(const kefir::GithubApp& app) -> std::string {
    return "tile_hidden_" + std::string(app.name);
}

// not ".nro" and not in /switch/<app>: the folder check must never show a half-written app
auto TempPath(const kefir::GithubApp& app) -> fs::FsPath {
    return fs::FsPath{"/switch/sphaira/cache/tile_" + std::string(app.name) + ".temp"};
}

// curl reports a finished transfer also for a page that is not the app: look into the file
auto InstallNro(const kefir::GithubApp& app, const fs::FsPath& temp) -> bool {
    NroEntry nro{};
    if (R_FAILED(nro_parse(temp, nro))) {
        return false;
    }
    s64 size{};
    {
        fs::FsNativeSd fs;
        fs::File file;
        if (R_FAILED(fs.OpenFile(temp, FsOpenMode_Read, &file)) || R_FAILED(file.GetSize(&size))) {
            return false;
        }
    } // closed before the move
    if (!IsWholeNro(nro.is_nacp_valid, size, nro.size)) {
        return false;
    }
    return R_SUCCEEDED(settings::detail::MovePath(temp.toString(), std::string(app.nro_path))) &&
        fs::FsNativeSd().FileExists(fs::FsPath{std::string(app.nro_path)});
}

} // namespace

Tiles::~Tiles() {
    m_stop.request_stop();
    const auto vg = App::GetVg();
    for (auto& t : m_textures) {
        nvgDeleteImage(vg, t.colour);
        nvgDeleteImage(vg, t.grey);
    }
}

void Tiles::AddRows(std::vector<NroEntry>& entries) {
#ifndef __SWITCH2__ // these apps release Switch 1 builds
    for (const auto& app : kefir::GITHUB_APPS) {
        if (!app.tile || ini_getbool(INI_SECTION, HiddenKey(app).c_str(), false, App::CONFIG_PATH) ||
            std::ranges::any_of(entries, [&app](const auto& e) { return IsTileApp(app, e.path.s, e.GetName()); })) {
            continue;
        }
        NroEntry entry{};
        entry.path = std::string(app.nro_path).c_str(); // the final path: virtual folders keep the tile
        entry.is_tile = true;
        entry.has_star = false;
        std::snprintf(entry.nacp.lang.name, sizeof(entry.nacp.lang.name), "%.*s", int(app.name.size()), app.name.data());
        entries.emplace_back(entry);
    }
#endif
}

auto Tiles::AppOf(const NroEntry& e) -> const kefir::GithubApp* {
    return e.is_tile && !IsKefirUpdaterStub(e) ? kefir::FindGithubApp(e.path.s) : nullptr;
}

void Tiles::Remove(const kefir::GithubApp& app) {
    if (IsActive(app)) {
        Cancel();
    }
    ini_putl(INI_SECTION, HiddenKey(app).c_str(), 1, App::CONFIG_PATH);
}

void Tiles::Load(NVGcontext* vg, const kefir::GithubApp& app) {
    auto& t = TexturesOf(app);
    if (t.tried) {
        return;
    }
    t.tried = true;

    std::vector<u8> jpeg;
    // romfs is mounted only around reads
    if (R_SUCCEEDED(romfsInit())) {
        if (auto f = std::fopen(std::string(app.icon).c_str(), "rb")) {
            u8 chunk[4096];
            for (size_t n; (n = std::fread(chunk, 1, sizeof(chunk), f)) > 0;) {
                jpeg.insert(jpeg.end(), chunk, chunk + n);
            }
            std::fclose(f);
        }
        romfsExit();
    }

    auto image = ImageLoadIcon(jpeg);
    if (image.data.empty()) {
        log_write("[homebrew] tile icon failed to load: %s\n", std::string(app.icon).c_str());
        return;
    }
    t.colour = nvgCreateImageRGBA(vg, image.w, image.h, 0, image.data.data());
    for (size_t i = 0; i + 3 < image.data.size(); i += 4) {
        GreyPixel(&image.data[i]);
    }
    t.grey = nvgCreateImageRGBA(vg, image.w, image.h, 0, image.data.data());
}

auto Tiles::Image(NVGcontext* vg, const NroEntry& e) -> int {
    const auto app = AppOf(e);
    if (!app) {
        return e.image;
    }
    Load(vg, *app);
    return TexturesOf(*app).grey;
}

void Tiles::DrawFill(NVGcontext* vg, const NroEntry& e, const Vec4& image, const Vec4& visible, float radius) {
    const auto app = AppOf(e);
    if (!app || !IsActive(*app) || m_shown <= 0.f) {
        return;
    }
    const auto colour = TexturesOf(*app).colour;
    if (!colour) { // no picture: a pattern without one paints a white block
        return;
    }
    const float h = visible.h * m_shown;
    nvgSave(vg);
    nvgIntersectScissor(vg, visible.x, visible.y + visible.h - h, visible.w, h); // keeps the list's clip
    gfx::drawImage(vg, image, colour, radius);
    nvgRestore(vg);
}

auto Tiles::Caption(const NroEntry& e) const -> std::string {
    const auto app = AppOf(e);
    if (!app) {
        return "Run to update Kefir"_i18n;
    }
    if (!IsActive(*app)) {
        return i18n::get(app->description) + " " + "Press to download."_i18n;
    }
    auto text = "Downloading..."_i18n;
    const auto percent = Percent(e);
    if (!percent.empty()) {
        text += " " + percent;
    }
    const s64 now = m_progress->now;
    const s64 total = m_progress->total;
    if (now > 0) {
        text += "  " + grid::FormatBytes(now);
        if (total >= TILE_MIN_TOTAL) {
            text += " / " + grid::FormatBytes(total);
        }
    }
    return text;
}

auto Tiles::Percent(const NroEntry& e) const -> std::string {
    const auto app = AppOf(e);
    if (!app || !IsActive(*app)) {
        return {};
    }
    const float p = m_finishing ? 1.f : TileProgress(m_progress->now, m_progress->total);
    return p > 0.f ? std::to_string(static_cast<int>(p * 100.f)) + "%" : std::string{};
}

void Tiles::Start(const kefir::GithubApp& app) {
    if (Busy()) {
        return;
    }
    m_active = &app;
    m_stop = std::stop_source{};
    m_progress = std::make_shared<Progress>();

    const bool queued = curl::Api().ToFileAsync(
        curl::Url{kefir::GithubDownloadUrl(app)},
        curl::Path{TempPath(app)},
        curl::StopToken{m_stop.get_token()},
        // on the download thread: it touches only the shared numbers
        curl::OnProgress{[progress = m_progress](s64 dltotal, s64 dlnow, s64, s64) -> bool {
            progress->total = dltotal;
            progress->now = dlnow;
            return true;
        }},
        // on the main thread, and not at all after a stop (the destructor stops)
        curl::OnComplete{[this, &app](auto& result) {
            Done(app, result.success, result.code);
        }}
    );
    if (!queued) {
        Done(app, false, 0);
    }
}

void Tiles::Cancel() {
    if (!Busy() || m_finishing) {
        return;
    }
    m_stop.request_stop();
    fs::FsNativeSd().DeleteFile(TempPath(*m_active));
    Reset();
}

void Tiles::Reset() {
    m_active = nullptr;
    m_progress.reset();
    m_finishing = false;
    m_shown = 0.f;
    if (on_change) {
        on_change();
    }
}

void Tiles::Done(const kefir::GithubApp& app, bool success, long code) {
    const bool seen = TileMayLaunch(armTicksToNs(armGetSystemTick()), armTicksToNs(m_frame_tick));
    const auto temp = TempPath(app);
    const auto name = std::string(app.name);
    if (!success || !InstallNro(app, temp)) {
        log_write("[homebrew] tile download failed: %s (code: %ld)\n", name.c_str(), code);
        fs::FsNativeSd().DeleteFile(temp);
        Reset();
        if (seen) {
            App::Push<OptionBox>(name + "\n\n" + "Download failed"_i18n, "OK"_i18n);
        } else { // no box over another screen
            App::Notify(name + ": " + "Download failed"_i18n);
        }
        return;
    }
    if (!seen) {
        Reset();
        App::Notify(name + ": " + "ready to start"_i18n);
        return;
    }
    m_finishing = true;
    m_frame_tick = armGetSystemTick(); // the install above may be slow: it is not an absence of the user
}

auto Tiles::Tick() -> const kefir::GithubApp* {
    const auto now = armGetSystemTick();
    const bool seen = TileMayLaunch(armTicksToNs(now), armTicksToNs(m_frame_tick));
    m_frame_tick = now;
    if (!Busy()) {
        return nullptr;
    }
    if (m_finishing && !seen) { // the user left during the last fill
        const auto name = std::string(m_active->name);
        Reset();
        App::Notify(name + ": " + "ready to start"_i18n);
        return nullptr;
    }
    m_shown = TileEase(m_shown, m_finishing ? 1.f : TileProgress(m_progress->now, m_progress->total));
    if (!m_finishing || m_shown < 1.f) {
        return nullptr;
    }
    const auto app = m_active;
    Reset();
    return app;
}

} // namespace sphaira::ui::menu::homebrew
