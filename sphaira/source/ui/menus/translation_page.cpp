#include "ui/menus/translation_page.hpp"

#include "ui/menus/ownfoil_title_internal.hpp" // pictures: FetchImage, CreateTexture, ScreenshotViewer
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "net.hpp"
#include "report/report.hpp"
#include "translation_news.hpp"
#include "utils/utils.hpp"
#include "web.hpp"
#include "web_favorites.hpp"

#include <algorithm>
#include <cstdio>
#include <ctime>

namespace sphaira::ui::menu::translations {
namespace {

using mods::GameVersion;
using mods::Mark;

constexpr float SCROLL_STEP = 180.f; // one press
constexpr float STICK_STEP = 10.f;   // one frame
constexpr size_t MAX_PICTURES = 12;
constexpr size_t MAX_CODES = 3;
// a picture is 720 wide on the page, 1080 pixels on a TV
constexpr int PICTURE_W = 1080, PICTURE_H = 608;

auto Translator(const std::string& kind) -> std::string {
    return kind == "manual" ? "Person"_i18n : kind == "ai" ? "AI"_i18n : kind == "manual_ai" ? "Person and AI"_i18n : std::string{};
}

auto DateText(s64 time) -> std::string {
    char date[16]{};
    const auto t = static_cast<std::time_t>(time);
    std::tm tm{};
    if (time <= 0 || !localtime_r(&t, &tm) || !std::strftime(date, sizeof(date), "%Y%m%d", &tm)) {
        return {};
    }
    return ownfoil::FormatDate(date);
}

// the label of a site ("1.0.5 (v196608)") only when there is no version; empty: any version fits, or the site does not say it
auto GameVersionText(const mods::Build& build) -> std::string {
    return build.game_version.empty() ? build.game_label : build.game_version == "*" ? std::string{} : build.game_version;
}

// the number of the update on its own line: on one line with the name the column cuts it off
auto UpdateBelow(std::string s) -> std::string {
    if (const auto at = s.rfind(" (v"); at != s.npos) {
        s[at] = '\n';
    }
    return s;
}

auto HexId(u64 game) -> std::string {
    char id[17];
    std::snprintf(id, sizeof(id), "%016lX", game);
    return id;
}

// the page draws pictures at one size: a full-size copy of every one would take 4 MB each
auto Shrink(ImageResult image) -> ImageResult {
    if (image.data.empty() || (image.w <= PICTURE_W && image.h <= PICTURE_H)) {
        return image;
    }
    const auto scale = std::min(PICTURE_W / static_cast<float>(image.w), PICTURE_H / static_cast<float>(image.h));
    return ImageResize(image.data, image.w, image.h, std::max(1, static_cast<int>(image.w * scale)), std::max(1, static_cast<int>(image.h * scale)));
}

auto RequestKey(u64 game, const mods::CatalogTranslation& copy, const std::string& version) -> std::string {
    return HexId(game) + " " + copy.passport.id + " " + version + "\n";
}

auto ReadRequests() -> std::string {
    std::vector<u8> data;
    fs::FsNativeSd().read_entire_file(mods::TRANSLATION_REQUESTS, data);
    return {data.begin(), data.end()};
}

void SaveRequest(const std::string& key) {
    const auto text = ReadRequests() + key;
    fs::FsNativeSd().write_entire_file(mods::TRANSLATION_REQUESTS, {text.begin(), text.end()});
}

} // namespace

Page::Page(u64 game, const std::string& name, std::string version, std::vector<mods::Copies> tabs, size_t tab)
: MenuBase{name, tabs.size() > 1 ? MenuFlag_TabBar : MenuFlag_None}
, m_game{game}, m_name{name}, m_version{std::move(version)}, m_tabs{std::move(tabs)} {
    SetAction(Button::B, Action{"Back"_i18n, [this] { SetPop(); }});
    ShowTab(tab);
    Load();
}

Page::~Page() {
    m_stop.request_stop();
    m_loader.reset(); // joins: the thread fills the textures
    for (const auto& p : m_pictures) {
        ownfoil::DeleteTexture(p.texture);
    }
    for (const auto& [url, texture] : m_codes) {
        ownfoil::DeleteTexture(texture);
    }
}

void Page::Load() {
    std::string cover;
    bool on_swuk{};
    for (const auto& copies : m_tabs) {
        for (const auto& copy : copies) {
            cover = cover.empty() ? copy.cover : cover;
            on_swuk |= copy.passport.index_url == mods::SWUK_URL;
        }
    }
    m_loader = std::make_unique<utils::Async>([this, token = m_stop.get_token(), cover, on_swuk, game = m_game] {
        const auto send = [token](std::function<void()>&& callback) { // to the main thread, which owns nanovg
            evman::push(evman::CallbackEventData{std::move(callback), token}, false);
        };
        auto details = on_swuk ? mods::ReadDetails(game, token) : std::nullopt;
        std::vector<std::string> urls;
        if (details) {
            urls = details->pictures;
        }
        if (urls.empty() && !cover.empty()) {
            urls.push_back(cover);
        }
        urls.resize(std::min(urls.size(), MAX_PICTURES));
        send([this, urls, details = std::move(details)]() mutable {
            m_details = std::move(details);
            for (auto& url : urls) {
                m_pictures.push_back({std::move(url)});
            }
            m_loaded = true;
            Build();
        });
        fs::FsNativeSd().CreateDirectoryRecursively(ownfoil::CACHE_PATH);
        for (const auto& url : urls) {
            if (token.stop_requested()) {
                return;
            }
            auto image = Shrink(ownfoil::FetchImage({}, HexId(game), {.url = url}, "translation", token));
            send([this, url, image = std::move(image)] {
                const auto it = std::ranges::find(m_pictures, url, &Picture::url);
                if (it == m_pictures.end()) {
                    return;
                }
                it->texture = ownfoil::CreateTexture(image);
                if (!it->texture) { // no picture: no place for it
                    m_pictures.erase(it);
                    m_picture = std::clamp<s64>(m_picture, 0, std::max<s64>(0, m_pictures.size() - 1));
                    BuildActions();
                    m_dirty = true;
                }
            });
        }
    });
}

void Page::OnFocusGained() {
    MenuBase::OnFocusGained();
    Refresh(); // back from an install
}

void Page::ShowTab(size_t tab) {
    m_tab = std::min(tab, m_tabs.size() - 1);
    m_chosen.reset();
    m_scroll = m_scroll_target = 0;
    if (m_tabs.size() > 1) {
        std::vector<std::string> names;
        for (size_t i = 0; i < m_tabs.size(); i++) {
            names.push_back("Translation"_i18n + " " + std::to_string(i + 1));
        }
        RemoveAction(Button::L);
        RemoveAction(Button::R);
        SetTabBar(std::move(names), m_tab, [this](s64 i) { m_next = i; });
    }
    Refresh();
}

void Page::Refresh() {
    m_mods.clear();
    for (const auto& m : mods::Load(m_game)) {
        m_mods.push_back(m.passport);
    }
    m_offer = mods::MakeOffer(Copies(), m_mods, m_version, m_chosen);
    if (m_request != Request::Sending) {
        const auto requests = ReadRequests();
        const auto asked = [this, &requests](const std::string& version) {
            return requests.find(RequestKey(m_game, Copies()[0], version)) != std::string::npos;
        };
        // an older Hub wrote the version without the number of its update
        m_request = !mods::IsBehind(Copies(), m_version) || mods::IsOutdatedGame(Copies(), m_version) ? Request::None :
            asked(m_version) || asked(std::string{mods::SplitUpdate(m_version).first}) ? Request::Sent : Request::Offered;
    }
    Build();
}

void Page::Build() {
    const auto& copy = Copy();
    const auto& build = *m_offer.build;
    const auto passport = mods::PassportOf(copy, build);
    const auto old = mods::FindTranslation(m_game, Copies());
    const auto same_copy = m_offer.mod && m_offer.mod->id == copy.passport.id;

    m_chips.clear();
    switch (m_offer.mark) {
        case Mark::Update: m_chips.push_back({"Updates"_i18n, "Update"}); break;
        case Mark::Installed: m_chips.push_back({"Installed"_i18n, "LayeredFS"}); break;
        case Mark::OtherVersion: m_chips.push_back({"Other version"_i18n, ""}); break;
        case Mark::None: break;
    }
    m_chips.push_back({copy.voice ? "Text and voice"_i18n : "Text only"_i18n, "NAND"});
    if (copy.status == "wip") {
        m_chips.push_back({"In progress"_i18n, "NAND"});
    } else if (copy.status == "beta") {
        m_chips.push_back({"Beta"_i18n, "NAND"});
    }

    std::string others;
    for (const auto& c : Copies()) {
        if (&c != &copy) {
            others += (others.empty() ? "" : ", ") + c.source.name;
        }
    }
    auto version = build.version;
    if (m_offer.mark == Mark::Update && !m_offer.mod->version.empty() && m_offer.mod->version != version) {
        version += " (" + "you have"_i18n + " " + m_offer.mod->version + ")";
    }
    m_about = {};
    m_about.Add("Source"_i18n, copy.source.name);
    m_about.Add("Also on"_i18n, others, Facts::Row::Tone::Plain, 1, true);
    m_about.Add("Author"_i18n, copy.author, Facts::Row::Tone::Plain, 2);
    m_about.Add("Ported by"_i18n, copy.port, Facts::Row::Tone::Plain, 1, true);
    m_about.Add("Translated by"_i18n, Translator(copy.kind), Facts::Row::Tone::Plain, 1, true);
    m_about.Add("Version"_i18n, version);
    m_about.Add("Updated"_i18n, DateText(build.updated_at), Facts::Row::Tone::Plain, 1, true);

    const auto fits = mods::CompareGame(m_version, build.game_version);
    m_warning = fits == GameVersion::Older ? "Your game is older than this translation needs."_i18n + " " + "Update the game to the required version."_i18n :
        fits == GameVersion::Newer ? "Your game is newer than this translation."_i18n :
        fits == GameVersion::Differs ? "Your game has another version."_i18n : std::string{};
    m_versions = {};
    m_versions.Add("Required game version"_i18n, UpdateBelow(GameVersionText(build)), Facts::Row::Tone::Plain, 2);
    m_versions.Add("Your game version"_i18n, UpdateBelow(m_version), fits == GameVersion::Same ? Facts::Row::Tone::Good :
        m_warning.empty() ? Facts::Row::Tone::Plain : Facts::Row::Tone::Bad, 2);

    m_button = (m_offer.mark == Mark::Update ? "Update"_i18n : same_copy ? "Reinstall"_i18n : "Install"_i18n);
    m_action = m_button;
    if (build.size > 0) {
        m_button += " · " + utils::formatSizeStorage(build.size);
    }

    // the left side. What the site tells is for the whole translation, whichever copy of it is chosen.
    m_sections.clear();
    const mods::Details::Translation* site{};
    for (const auto& c : Copies()) {
        if (m_details && m_details->translations.contains(c.passport.id)) {
            site = &m_details->translations.at(c.passport.id);
        }
    }
    const auto add = [this](Section&& section) {
        if (!section.text.empty() || !section.facts.rows.empty() || !section.links.empty()) {
            m_sections.push_back(std::move(section));
        }
    };
    Section about{.heading = "About the translation"_i18n, .text = site ? site->about : ""};
    about.facts.Add("Force language"_i18n, mods::ForcesLanguage(m_game, passport, old));
    for (const auto& name : mods::TurnsOff(m_game, passport, old)) {
        about.facts.Add("Will be turned off"_i18n, name);
    }
    add(std::move(about));
    if (site && site->changes.contains(build.archive_sha256)) {
        add({.heading = "What's new in version"_i18n + " " + build.version, .text = site->changes.at(build.archive_sha256)});
    }
    if (m_details) {
        Section game{.heading = "About the game"_i18n, .text = m_details->text};
        game.facts.Add("Developer"_i18n, m_details->developer);
        game.facts.Add("Publisher"_i18n, m_details->publisher);
        game.facts.Add("Release date"_i18n, m_details->released);
        game.facts.Add("Genre"_i18n, m_details->genres);
        add(std::move(game));
    }
    Section links{.heading = "Links"_i18n};
    const auto link = [this, &links](const std::string& label, const std::string& url) {
        if (url.starts_with("http") && url.size() <= 78 && links.links.size() < MAX_CODES) { // what QrCode holds
            auto& code = m_codes[url];
            code = code ? code : CreateQrImage(url);
            links.links.push_back({label, web::HostOf(url), code});
        }
    };
    link("Page of the translation"_i18n, copy.source.url);
    for (const auto& l : site ? site->links : std::vector<mods::Details::Link>{}) {
        link(l.label, l.url);
    }
    if (!links.links.empty()) {
        links.text = "Point the camera of your phone at the code."_i18n;
        add(std::move(links));
    }

    BuildActions();
    m_dirty = true;
}

void Page::BuildActions() {
    const auto set = [this](bool on, Button button, Action&& action) {
        if (on) {
            SetAction(button, std::move(action));
        } else {
            RemoveAction(button);
        }
    };
    SetAction(Button::A, Action{m_action, [this] { Install(); }});
    set(Copies().size() > 1, Button::X, Action{"Source"_i18n, [this] { ChooseSource(); }});
    set(m_loaded && !m_pictures.empty(), Button::Y, Action{"Enlarge"_i18n, [this] { OpenPicture(); }});
    set(m_request == Request::Offered, Button::START, Action{"Request an update"_i18n, [this] { AskRequest(); }});
    // type 0, in the footer only: Update() reads the directions itself
    set(m_pictures.size() > 1, Button::LEFT, Action{u8{0}, "Pictures"_i18n, "\uE0ED / \uE0EE", [] {}});
}

void Page::Install() {
    const auto& copy = Copy();
    const auto build = *m_offer.build;
    const auto passport = mods::PassportOf(copy, build);
    const auto old = mods::FindTranslation(m_game, Copies());
    const auto run = [this, token = GetToken(), game = m_game, copies = Copies(), passport, build, version = m_version] {
        // from the queue it ends while the user looks at this page, so no focus says that it did
        mods::InstallTranslation(game, copies, passport, build, version, [this, token] {
            if (!token.stop_requested()) {
                Refresh();
            }
        });
    };
    const auto misfit = !m_warning.empty();
    if (!misfit && mods::TurnsOff(m_game, passport, old).empty()) {
        run();
        return;
    }
    auto message = misfit ? "The game version is different. Install anyway?"_i18n : "Install this translation?"_i18n;
    auto shown = passport;
    shown.game_version = build.game_version; // with the number of the update: it may be all that differs
    message += "\n\n" + mods::DescribeInstall(m_game, shown, old, m_version, false).text;
    message.pop_back();
    App::Push<OptionBox>(message, "Back"_i18n, "Install"_i18n, misfit ? 0 : 1, [run](auto op) {
        if (op && *op) {
            run();
        }
    });
}

void Page::ChooseSource() {
    PopupList::Items names;
    std::vector<std::string> about;
    for (const auto& c : Copies()) {
        const auto& build = *mods::PickBuild(c.builds, m_version, "");
        names.push_back(c.source.name);
        auto& line = about.emplace_back();
        for (const auto& part : {build.version, DateText(build.updated_at), GameVersionText(build).empty() ? "" : "Made for game version"_i18n + " " + GameVersionText(build)}) {
            line += (line.empty() || part.empty() ? "" : " · ") + part;
        }
    }
    auto list = std::make_unique<PopupList>("Where to get the translation from?"_i18n, std::move(names), [this](std::optional<s64> op) {
        if (op && *op >= 0) {
            m_chosen = *op;
            Refresh();
        }
    }, static_cast<s64>(m_offer.copy));
    list->SetMenuStyle(true).SetDescriptions(std::move(about));
    App::Push(std::move(list));
}

void Page::OpenPicture() {
    std::vector<ownfoil::api::ShopImage> images;
    std::vector<int> previews;
    for (const auto& p : m_pictures) {
        images.push_back({.url = p.url});
        previews.push_back(p.texture);
    }
    App::Push<ownfoil::ScreenshotViewer>(sphaira::ownfoil::Config{}, HexId(m_game), std::move(images), std::move(previews), m_picture);
}

void Page::AskRequest() {
    App::Push<OptionBox>("Ask for an update of this translation?\n\nKefir Hub sends the name and the version of the game and the name of the translation to its developer. It also sends the versions of Kefir Hub and of the console software, the language, and whether emuMMC or applet mode is on."_i18n,
        "Back"_i18n, "Send"_i18n, 1, [this](auto op) {
            if (!op || !*op) {
                return;
            }
            const auto& copy = Copies()[0]; // newest source first: the one that is asked
            const auto& build = *mods::PickBuild(copy.builds, m_version, "");
            m_request = Request::Sending;
            Build();
            report::SendNote("Translation update: " + m_name + " " + m_version + " [" + HexId(m_game) + "], translation " + copy.passport.id + " " + build.version +
                " for game " + build.game_version + ", " + copy.source.name + " " + copy.source.url,
                [this, token = m_stop.get_token(), key = RequestKey(m_game, copy, m_version)](const std::string& id) {
                    if (!id.empty()) {
                        SaveRequest(key);
                    }
                    App::Notify(id.empty() ? "The request was not sent. Try again later."_i18n : "Request sent"_i18n);
                    if (!token.stop_requested()) { // the page is still here
                        m_request = Request::None;
                        Refresh();
                    }
                });
        });
}

void Page::StepPicture(s64 step) {
    const auto next = std::clamp<s64>(m_picture + step, 0, std::max<s64>(0, static_cast<s64>(m_pictures.size()) - 1));
    if (next != m_picture) {
        App::PlaySoundEffect(SoundEffect_Scroll);
        m_picture = next;
    }
}

void Page::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    if (m_next) { // not in the action itself: this replaces the actions
        const auto tab = *m_next;
        m_next.reset();
        ShowTab(tab);
    }

    const auto press = [this](float step) {
        m_stick = false;
        if (const auto from = m_scroll_target; ScrollTo(from + step), m_scroll_target != from) {
            App::PlaySoundEffect(SoundEffect_Scroll);
        }
    };
    const Vec4 view{54.f, ClipTop(), 742.f, 640.f - ClipTop()};
    if (controller->GotHeld(Button::RS_DOWN | Button::RS_UP)) {
        m_stick = true;
        ScrollTo(m_scroll_target + (controller->GotHeld(Button::RS_DOWN) ? STICK_STEP : -STICK_STEP));
    } else if (controller->GotDown(Button::DPAD_DOWN | Button::LS_DOWN)) {
        press(SCROLL_STEP);
    } else if (controller->GotDown(Button::DPAD_UP | Button::LS_UP)) {
        press(-SCROLL_STEP);
    } else if (controller->GotDown(Button::DPAD_LEFT | Button::LS_LEFT)) {
        StepPicture(-1);
    } else if (controller->GotDown(Button::DPAD_RIGHT | Button::LS_RIGHT)) {
        StepPicture(1);
    } else if (touch->is_scroll && (m_dragging || (touch->initial.x >= view.x && touch->initial.x <= view.x + view.w && touch->initial.y >= view.y && touch->initial.y <= view.y + view.h))) {
        if (!m_dragging) {
            m_dragging = true;
            m_drag_from = m_scroll_target;
        }
        ScrollTo(m_drag_from + static_cast<float>(touch->initial.y) - static_cast<float>(touch->cur.y));
        m_scroll = m_scroll_target;
    } else if (touch->is_clicked) {
        if (touch->in_range(m_button_pos)) {
            FireAction(Button::A);
        } else if (m_request == Request::Offered && touch->in_range(m_request_pos)) {
            FireAction(Button::START);
        } else if (touch->in_range(view) && !m_pictures.empty()) {
            if (touch->in_range(Vec4{65.f, Top() - m_scroll, 720.f, 405.f})) {
                FireAction(Button::Y);
            }
            for (s64 i = 0; i < static_cast<s64>(m_pictures.size()); i++) {
                if (const auto v = ThumbRect(i); v.w > 0 && touch->in_range(v)) {
                    StepPicture(i - m_picture);
                    break;
                }
            }
        }
    }
    m_dragging &= touch->is_scroll;

    if (m_scroll != m_scroll_target) {
        m_scroll += (m_scroll_target - m_scroll) * (m_stick ? 0.3f : 0.12f);
        if (std::abs(m_scroll_target - m_scroll) < 0.5f) {
            m_scroll = m_scroll_target;
        }
    }
}

void OpenFor(u64 game, const std::string& name, const mods::Passport& passport) {
    net::RequireConnection([game, name, passport] {
        mods::ForgetCatalogs(); // "Check for a new version": the user asks for what is new now
        auto catalogs = std::make_shared<mods::Catalogs>();
        auto version = std::make_shared<std::string>();
        App::Push<ProgressBox>(0, "Checking..."_i18n, passport.name, [=](auto pbox) -> Result {
            *version = mods::InstalledVersion(game);
            return mods::ReadCatalogs(pbox, *catalogs, passport.index_url);
        }, [=](Result rc) {
            if (rc == Result_TransferCancelled) {
                return;
            }
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "The catalog of translations cannot be read."_i18n);
                return;
            }
            std::vector<mods::Passport> installed;
            for (const auto& m : mods::Load(game)) {
                installed.push_back(m.passport);
            }
            const auto show = [&](std::vector<mods::Copies> tabs) {
                mods::SortTabs(tabs, installed, *version);
                const auto it = std::ranges::find_if(tabs, [&passport](const auto& c) { return mods::Has(c, passport.id); });
                if (it == tabs.end()) {
                    return false;
                }
                if (const auto offer = mods::MakeOffer(*it, installed, *version); offer.mark == Mark::Update) {
                    mods::RememberUpdates({offer.mod->sha256}, true);
                }
                const auto tab = it - tabs.begin();
                App::Push<Page>(game, name, *version, std::move(tabs), tab);
                return true;
            };
            if (show(mods::Group(catalogs->games[game]))) {
                return;
            }
            for (const auto& [other, translations] : catalogs->games) { // a catalog can have it under the id of another region
                if (std::ranges::any_of(translations, [&passport](const auto& t) { return t.passport.id == passport.id; })) {
                    show(mods::Group(translations));
                    return;
                }
            }
            App::Push<OptionBox>("The catalog does not have this translation any more."_i18n, "OK"_i18n);
        });
    });
}

} // namespace sphaira::ui::menu::translations
