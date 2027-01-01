#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/settings/settings_kefir.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "ui/menus/settings/settings_tweaks.hpp"

#include "app.hpp"
#include "app_paths.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "net.hpp"
#include "ui/nvg_util.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {
namespace {

using namespace detail;

constexpr const char* DBI_TRANSLATIONS_URL = "https://github.com/rashevskyv/DBI_watcher/raw/main/output/package.ini";

auto BuildDbiItems(bool online) -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    const auto translations = ParseDbiTranslations(DBI_TRANSLATIONS_PACKAGE);
    const bool has_translations = !translations.empty();

    items.emplace_back(MakePackageAction({
        "Reset DBI config"_i18n,
        "Download a clean DBI config from Kefir."_i18n,
        [](auto pbox) -> Result {
            R_TRY(DownloadFile(
                pbox,
                "Resetting DBI Config..."_i18n,
                "https://github.com/rashevskyv/DBI/releases/latest/download/dbi.config",
                "/switch/DBI/dbi.config_new"
            ));
            R_TRY(MovePath("/switch/DBI/dbi.config_new", "/switch/DBI/dbi.config"));
            R_SUCCEED();
        },
        true,
        "This will replace your current DBI config with the default Kefir config."_i18n,
        0.5f,
    }));

    if (has_translations) {
        items.emplace_back(MakeHeader("Languages"_i18n));

        for (const auto& entry : translations) {
            items.emplace_back(MakePackageAction({
                entry.name,
                "Install DBI fan translation."_i18n,
                [entry](auto pbox) -> Result {
                    return InstallDbiTranslation(pbox, entry);
                },
            }));
        }
    } else {
        // no saved list yet: say so, the list comes in by itself when the network is back
        items.emplace_back(MakeHeader("Languages"_i18n));
        items.emplace_back(MakeHeader(online ? "Loading the list of languages..."_i18n
                                             : net::OfflineLine("No internet. The list of languages loads when the network is back."_i18n)));
    }

    return items;
}


} // namespace

DbiMenu::DbiMenu() : MenuBase{"DBI", MenuFlag_None} {
    m_last_online = net::IsConnectedCached();
    m_items = BuildDbiItems(m_last_online);
    m_has_languages = !ParseDbiTranslations(DBI_TRANSLATIONS_PACKAGE).empty();
    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            OnSelect();
        }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){
            SetPop();
        }})
    );

    m_list = std::make_unique<List>(1, 7, Vec4{75.f, 132.f, 1145.f, 462.f}, Vec4{75.f, 132.f, 1130.f, 66.f});
    m_list->SetCaption([this](s64 i){ return m_items[i].kind == SettingsItemKind::Header; });
    SetIndex(0);

    FetchLanguages();
}

// the language list is fetched on every open; a changed list replaces the saved one and the page
// is rebuilt, a failed fetch keeps the saved list (or the "no internet" line, and Update tries again)
void DbiMenu::FetchLanguages() {
    if (m_fetching.exchange(true)) {
        return;
    }
    m_next_try = armGetSystemTick() + armNsToTicks(5'000'000'000ull);
    const auto tmp = paths::DOWNLOADS + "/dbi.package.ini";
    fs::FsNativeSd().CreateDirectoryRecursively(fs::FsPath{paths::DOWNLOADS});
    if (!curl::Api().ToFileAsync(curl::Url{DBI_TRANSLATIONS_URL}, curl::Path{tmp}, curl::StopToken{this->GetToken()},
        curl::OnComplete{[this, tmp](auto& result) {
            if (result.success && !ParseDbiTranslations(tmp).empty() &&
                ReadTextFile(tmp) != ReadTextFile(DBI_TRANSLATIONS_PACKAGE) && R_SUCCEEDED(MovePath(tmp, DBI_TRANSLATIONS_PACKAGE))) {
                Rebuild();
            }
            m_fetching = false;
        }})) {
        m_fetching = false;
    }
}

DbiMenu::~DbiMenu() = default;

void DbiMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    Rebuild();
}

void DbiMenu::Rebuild() {
    std::string item_label;
    if (!m_items.empty()) {
        item_label = m_items[m_index].label;
    }
    m_last_online = net::IsConnectedCached();
    m_items = BuildDbiItems(m_last_online);
    m_has_languages = !ParseDbiTranslations(DBI_TRANSLATIONS_PACKAGE).empty();
    auto it = std::find_if(m_items.cbegin(), m_items.cend(), [&](const auto& item) {
        return item.label == item_label;
    });
    SetIndex(it == m_items.cend() ? m_index : std::distance(m_items.cbegin(), it));
}

void DbiMenu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    // the line under "Languages" follows the network: "no internet" turns into "loading" and back
    if (!m_has_languages && net::IsConnectedCached() != m_last_online) {
        Rebuild();
    }
    // still no list: when the network comes back (or the line says "loading"), try again every 5 s
    if (!m_has_languages && !m_fetching && net::IsConnectedCached() && armGetSystemTick() >= m_next_try) {
        FetchLanguages();
    }
    m_list->OnUpdate(controller, touch, m_index, m_items.size(), [this](bool touch, auto i) {
        if (touch && i < static_cast<s64>(m_items.size()) && m_items[i].kind == SettingsItemKind::Header) {
            return;
        }
        if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);
}

void DbiMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    FitActionList(vg, m_list, m_items, m_index);
    m_list->Draw(vg, theme, m_items.size(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, m_items[i], m_index == i);
    });
}

void DbiMenu::SetIndex(s64 index) {
    if (m_items.empty()) {
        m_index = 0;
        return;
    }
    m_index = ResolveItemIndex(m_items, index, m_index);
    if (!m_index) {
        m_list->SetYoff(0);
    } else {
        m_list->EnsureVisible(m_index, m_items.size());
    }
    SetTitleSubHeading(m_items[m_index].description, true);
    SetSubHeading("");
}

void DbiMenu::OnSelect() {
    if (!m_items.empty() && m_items[m_index].action) {
        m_items[m_index].action();
    }
}


} // namespace sphaira::ui::menu::settings
