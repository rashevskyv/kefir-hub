#include "ui/menus/emulators_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/file_icon.hpp"
#include "ui/folder_icon.hpp"
#include "ui/list.hpp"
#include "ui/marks.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/platform_icon.hpp"
#include "ui/remote_input.hpp"
#include "ui/sidebar.hpp"
#include "ui/vector_icon.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "option.hpp"
#include "rom_collections_ui.hpp"
#include "rom_files.hpp"
#include "rom_library.hpp"
#include "rom_thumbs.hpp"

#include <algorithm>

namespace sphaira::ui::menu::emulators {
namespace {

// "Contra (USA)" for "Contra (USA).nes"; a folder keeps its whole name
auto TitleOf(const rom::Game& game) -> std::string {
    return game.dir ? game.name : rom::WithoutExtension(game.name);
}

struct Games final : grid::Menu {
private:
    struct Item {
        rom::Game game;
        std::string title, size;
        std::string key; // of its cover
        std::string folder; // folder_icon::SdKey() of a folder
        bool selected{};
    };

    // above its users: they need its type
    auto Mark() {
        return [this](size_t i) -> bool& { return m_all[m_view[i]].selected; };
    }

    std::vector<Item> m_all;
    std::vector<size_t> m_view; // indexes into m_all

public:
    Games(const Platform& platform, const std::vector<rom::Game>& games, std::shared_ptr<Shared> shared)
    : grid::Menu{platform.name, MenuFlag_None}, m_platform{platform}, m_shared{std::move(shared)} {
        SetAction(Button::B, Action{"Back"_i18n, [this]() {
            if (marks::Count(m_view.size(), Mark())) {
                marks::SetAll(m_view.size(), false, Mark());
                return;
            }
            SetPop();
        }});
        SetAction(Button::X, Action{"Select"_i18n, [this]() {
            if (const auto next = marks::Toggle(m_view.size(), m_index, Mark()); next != m_index) {
                SetIndex(next);
                m_list->EnsureVisible(m_index, m_view.size());
            }
        }});
        SetAction(Button::Y, Action{"Invert"_i18n, [this]() { marks::OnY(m_view.size(), Mark()); }});
        SetAction(Button::START, Action{"Options"_i18n, [this]() { Options(); }});
        grid::FixStoredLayout(m_layout);
        OnLayoutChange(m_list, m_layout.Get());
        SetGames(games);
    }

    auto GetShortTitle() const -> const char* override { return "Emulators"; }
    auto IsMarkRow() -> bool override { return marks::Count(m_view.size(), Mark()) > 0; }

    void Update(Controller* controller, TouchInfo* touch) override {
        MenuBase::Update(controller, touch);
        m_list->OnUpdate(controller, touch, m_index, m_view.size(), [this](bool touch, auto i) {
            if (touch && m_index == i) {
                FireAction(Button::A);
            } else {
                App::PlaySoundEffect(SoundEffect_Focus);
                SetIndex(i);
            }
        }, this);
        WantCovers();
        m_shared->covers.Poll();
    }

    void Draw(NVGcontext* vg, Theme* theme) override {
        MenuBase::Draw(vg, theme);
        if (m_view.empty()) { // the filter hides every game
            gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Empty..."_i18n.c_str());
            return;
        }
        const auto layout = m_layout.Get();
        const bool any_marked = IsMarkRow();
        m_list->Draw(vg, theme, m_view.size(), m_index, [this, layout, any_marked](auto* vg, auto* theme, auto v, auto pos) {
            const auto& item = m_all[m_view[pos]];
            const auto* sub = layout == grid::LayoutType_List ? item.game.name.c_str() : m_platform.name.c_str();
            const auto rect = DrawEntryNoImage(vg, theme, layout, v, pos == m_index, item.title.c_str(), sub, item.size.c_str(), item.selected);
            const bool strip = layout == grid::LayoutType_Grid && !item.size.empty();
            const auto own = item.folder.empty() ? 0 : folder_icon::Get(item.folder);
            const auto* cover = m_shared->covers.Get(item.key);
            if (own) {
                gfx::drawRect(vg, rect, TILE, TileRadius(theme, layout));
                file_icon::DrawCover(vg, rect, own, TileRadius(theme, layout));
            } else if (item.game.dir && !cover) {
                DrawFolder(vg, rect, TileRadius(theme, layout));
            } else {
                DrawCover(vg, rect, TileRadius(theme, layout), cover, strip ? gfx::tileStripHeight(false) : 0.f);
            }
            if (strip) gfx::drawTileStrip(vg, rect, TileRadius(theme, layout), item.size.c_str(), nullptr, own);
            DrawSelectionMark(vg, theme, layout, v, rect, item.selected, any_marked);
        });
    }

private:
    static constexpr NVGcolor TILE{{{0x0d / 255.f, 0x1a / 255.f, 0x22 / 255.f, 1.f}}};

    // a folder in the colour of the system, its icon inside
    void DrawFolder(NVGcontext* vg, const Vec4& v, float radius) const {
        const auto s = std::min(v.w, v.h);
        const auto x = v.x + (v.w - s) / 2, y = v.y + (v.h - s) / 2;
        const auto rgb = m_platform.look.rgb;
        gfx::drawRect(vg, v, nvgRGB(rgb >> 16, (rgb >> 8) & 255, rgb & 255), radius);
        gfx::drawVectorIcon(vg, x + s * 0.2f, y + s * 0.08f, s * 0.6f, gfx::VectorIcon::Folder, nvgRGB(255, 255, 255));
        gfx::drawPlatformIcon(vg, x + s * 0.36f, y + s * 0.29f, s * 0.28f, m_platform.look.icon);
    }

    void DrawCover(NVGcontext* vg, const Vec4& v, float radius, const Cover* cover, float strip) const {
        if (!cover) {
            gfx::drawPlatformTile(vg, v, {m_platform.look.icon, 0x33222a}, radius, strip, 0.55f);
            return;
        }
        // the whole cover in its own shape
        const auto scale = std::min(v.w / cover->w, v.h / cover->h);
        const auto w = cover->w * scale, h = cover->h * scale;
        gfx::drawRect(vg, v, TILE, radius);
        gfx::drawImage(vg, v.x + (v.w - w) / 2, v.y + (v.h - h) / 2, w, h, cover->image, v.w - w < radius * 2 && v.h - h < radius * 2 ? radius : 0.f);
    }

    void SetGames(const std::vector<rom::Game>& games) {
        m_all.clear();
        for (const auto& g : games) {
            m_all.push_back({g, TitleOf(g), g.dir ? "folder"_i18n : g.bytes ? grid::FormatBytes(g.bytes) : "", rom::ThumbKey(m_platform.console, g.name),
                g.dir ? folder_icon::SdKey(rom::RomsDir(m_platform.console) + g.name) : ""});
        }
        Refresh(m_index);
    }

    // the shown games
    void Refresh(s64 index) {
        m_view.clear();
        for (size_t i = 0; i < m_all.size(); i++) {
            if (rom::MatchesWords(m_all[i].title, m_filter)) {
                m_view.push_back(i);
            } else {
                m_all[i].selected = false; // a hidden mark would join a later delete unseen
            }
        }
        m_wanted = -1;
        SetIndex(index);
    }

    void SetIndex(s64 index) {
        m_index = m_view.empty() ? 0 : std::clamp<s64>(index, 0, m_view.size() - 1);
        if (!m_index) m_list->SetYoff(0);
        SetSubHeading(std::to_string(m_view.empty() ? 0 : m_index + 1) + " / " + std::to_string(m_view.size()));
        const bool folder = !m_view.empty() && Current().dir && m_platform.console != "wiiu";
        SetAction(Button::A, Action{folder ? "Open"_i18n : "Launch"_i18n, [this]() {
            if (!m_view.empty()) rom::Launch(m_platform.console, Current());
        }});
    }

    auto Current() const -> const rom::Game& { return m_all[m_view[m_index]].game; }

    // the covers in sight first, then the page after them and the one before
    void WantCovers() {
        const auto row = static_cast<s64>(m_list->GetYoff() / m_list->GetMaxY());
        if (row == m_wanted) return;
        m_wanted = row;
        const auto count = static_cast<s64>(m_view.size()), page = m_list->GetPage();
        const auto first = row * m_list->GetRow();
        std::vector<Covers::Item> items;
        const auto add = [&](s64 from, s64 to) {
            for (auto i = std::max<s64>(from, 0); i < std::min(to, count); i++) {
                const auto& item = m_all[m_view[i]];
                items.push_back({item.key, m_platform.console, item.game.name, rom::RomsDir(m_platform.console) + item.game.name});
            }
        };
        add(first, first + page * 2);
        add(first - page, first);
        m_shared->covers.Want(items, true);
    }

    void Options() {
        auto options = std::make_unique<Sidebar>(m_platform.name, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        if (!m_view.empty()) {
            const auto rows = marks::Targets(m_view.size(), m_index, Mark());
            std::vector<rom::Game> targets;
            std::vector<std::string> files;
            bool has_dir = false; // goes with everything in it, saves too
            for (const auto i : rows) {
                targets.push_back(m_all[m_view[i]].game);
                if (targets.back().dir) has_dir = true;
                else files.push_back(targets.back().name);
            }
            const bool folder = has_dir && rows.size() == 1;
            options->Add<SidebarEntryHeader>(folder ? "THIS FOLDER"_i18n : "ACTIONS"_i18n);
            if (folder) {
                const auto& item = m_all[m_view[rows.front()]];
                folder_icon::AddOptions(options.get(), item.folder, item.title);
            }
            if (rows.size() == 1) {
                options->Add<SidebarEntryCallback>("About the game"_i18n, [this, item = m_all[m_view[rows.front()]]]() { About(item); }, true)->SetIcon(ActionIcon::Info);
            }
            const auto count = targets.size() > 1 ? " (" + std::to_string(targets.size()) + ")" : std::string{};
            options->Add<SidebarEntryCallback>("Delete"_i18n + count, [this, targets]() {
                rom::ConfirmDelete(m_platform.console, targets, [this]() { Reload(); });
            }, true, has_dir ? std::string{} : "Deletes the game with all of its files. The saves stay."_i18n)->SetIcon(ActionIcon::Delete);
            rom::AddFrontendOptions(options.get(), m_platform.console, files, rom::RomsFolder(m_platform.console));
        }
        options->Add<SidebarEntryHeader>("THIS SCREEN"_i18n);
        const SidebarEntryArray::Items layouts{"List"_i18n, "Icon"_i18n, "Grid"_i18n};
        options->Add<SidebarEntryArray>("Layout"_i18n, layouts, [this](s64& i) {
            m_layout.Set(i);
            OnLayoutChange(m_list, i);
            m_wanted = -1;
            SetIndex(0);
        }, m_layout.Get(), "Choose how games are displayed on screen."_i18n)->SetIcon(ActionIcon::Layout);
        options->Add<SidebarEntryCallback>("Search"_i18n, [this]() {
            remote_input::Options opts{};
            opts.title = opts.guide = "Search games"_i18n;
            opts.placeholder = "zelda";
            opts.default_text = m_filter;
            opts.min_length = 0;
            remote_input::PromptTextInput(opts, [this](const std::string& text) {
                m_filter = text;
                Refresh(0);
            });
        }, true, m_filter.empty() ? "Show only games whose name contains what you type."_i18n : "Searching for: "_i18n + m_filter)->SetIcon(ActionIcon::Search);
        if (!m_filter.empty()) {
            options->Add<SidebarEntryCallback>("Clear search"_i18n, [this]() {
                m_filter.clear();
                Refresh(0);
            }, true, "Show every game again."_i18n)->SetIcon(ActionIcon::Undo);
        }
    }

    // the card was read again after a delete; an empty folder leaves
    void Reload() {
        m_shared->changes++;
        SetGames(rom::ListGames(m_platform.console));
        if (m_all.empty()) SetPop();
    }

    void About(const Item& item) {
        auto text = item.title;
        for (const auto& line : rom::GamePreview(m_platform.console, item.game.name, item.game.bytes).lines) text += "\n" + line;
        const auto* cover = m_shared->covers.Get(item.key);
        App::Push<OptionBox>(text, "OK"_i18n, [](auto) {}, cover ? cover->image : 0);
    }

    Platform m_platform;
    std::shared_ptr<Shared> m_shared;
    std::string m_filter;
    s64 m_index{};
    s64 m_wanted{-1}; // the row at the top when the covers were asked for
    std::unique_ptr<List> m_list;
    option::OptionLong m_layout{"emulators", "games_layout", grid::LayoutType_Grid};
};

} // namespace

auto FirstCovers(const std::string& console, const std::vector<rom::Game>& games) -> std::vector<Covers::Item> {
    std::vector<Covers::Item> out;
    for (const auto& g : games) {
        if (out.size() == PAGE) break;
        out.push_back({rom::ThumbKey(console, g.name), console, g.name, rom::RomsDir(console) + g.name});
    }
    return out;
}

auto TileRadius(const Theme* theme, int layout) -> float {
    return layout == grid::LayoutType_List ? (theme->onyx ? 8.f : 4.f) : gfx::cardRadius(theme, 5.f);
}

void OpenGames(const Platform& platform, const std::vector<rom::Game>& games, std::shared_ptr<Shared> shared) {
    App::Push<Games>(platform, games, std::move(shared));
}

} // namespace sphaira::ui::menu::emulators
