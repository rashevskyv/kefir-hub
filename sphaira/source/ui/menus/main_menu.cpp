#include "ui/menus/main_menu.hpp"

#include "ui/menus/homebrew.hpp"
#include "ui/menus/tools_menu.hpp"
#include "ui/menus/l_button.hpp"
#include "ui/menus/kefir_menu.hpp"
#include "ui/menus/kefir/kefir_firmware.hpp"
#include "ui/menus/kefir/kefir_fw_watch.hpp"
#include "ui/menus/kefir/kefir_apps_auto.hpp"
#include "ui/menus/translations_menu.hpp"
#include "ui/first_run_hint.hpp"
#include "ui/menus/users_menu.hpp"
#include "ui/menus/trash_menu.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/about_box.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/openpak_link_box.hpp"

#include "account/account_link.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include "auto_update.hpp"
#include "log.hpp"
#include "openpak_apply.hpp"
#include "download.hpp"
#include "download_queue.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "net.hpp"
#include "utils/utils.hpp"
#include "version_compare.hpp"

#include <yyjson.h>
#include <iomanip>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#ifdef __SWITCH2__
#include "sw2_dump.hpp"
#include "kaihen_update.hpp"
#include "ui/menus/kefir/kefir_sw2.hpp"
#endif

namespace sphaira::ui::menu::main {
namespace {

constexpr const char* GITHUB_URL{"https://api.github.com/repos/rashevskyv/kefir-hub/releases/latest"};
constexpr fs::FsPath CACHE_PATH{"/switch/sphaira/cache/sphaira_latest.json"};
constexpr long HTTP_NOT_FOUND{404};

#ifndef __SWITCH2__ // Switch 2: the profile page of the system links an account
void StartLaunchAccountLink() {
    App::Push<ProgressBox>(0, "Link Nintendo Account"_i18n, "Linking account..."_i18n,
        [](auto pbox) -> Result {
            pbox->NewTransfer("Applying Nintendo Account link"_i18n);
            u32 count = 0;
            R_TRY(account_link::LinkAllFromRomfsDonor(count));
            R_SUCCEED();
        },
        [](Result rc) {
            if (R_FAILED(rc)) {
                if (account_link::ConsumeAccountDaemonsTerminated()) {
                    utils::requestForcedReboot();
                    return;
                }
                App::Push<OptionBox>("Failed to link Nintendo Account."_i18n, "OK"_i18n);
            } else {
                utils::requestForcedReboot();
            }
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

void CheckLaunchAccountLinkPrompt() {
    if (!account_link::CanOfferLaunchLink()) {
        return;
    }
    account_link::SetLaunchLinkPrompted(true);

    // 3-button layout matches updates: top Minus = OpenPak; bottom B = Later (then "Don't remind again"), + = Link.
    // Without OpenPak in this build: Later and Link only.
    const auto message =
        "Some user profiles are not linked to a Nintendo Account.\n\n"
        "Kefir Hub can safely link them using built-in donors. Each unlinked profile receives a different donor. This does not delete or modify game saves. "
        "Some games require a linked Nintendo Account to start. Already linked profiles are left unchanged.\n\n"
        "The console will reboot after linking."_i18n;
    const auto on_choice = [](auto op) {
        if (!op) {
            return;
        }
        if (*op == (::sphaira::openpak::kEnabled ? 2 : 1)) {
            StartLaunchAccountLink();
        } else if (*op == 1) {
            openpak_link::PushGuide();
        } else {
            App::Push<OptionBox>(
                "You can link later in Tools → Users → Link Nintendo Account. Some games require a linked account to start."_i18n,
                "Close"_i18n, "Don't remind again"_i18n, 0,
                [](auto op) {
                    if (!op || *op != 1) {
                        return;
                    }
                    App::SetAccountLinkPromptSkip(true);
                    App::Push<OptionBox>(
                        "You won't be asked again at launch. To link manually later: Tools → Users → Link Nintendo Account."_i18n,
                        "OK"_i18n);
                });
        }
    };
    if (::sphaira::openpak::kEnabled) {
        // with OpenPak on, one A press must not link the profiles to donors
        App::Push<OptionBox>(message, "Later"_i18n, "Link through OpenPak"_i18n, "Link and reboot"_i18n,
            ::sphaira::openpak::Active() ? 1 : 2, on_choice);
    } else {
        App::Push<OptionBox>(message, "Later"_i18n, "Link and reboot"_i18n, 1, on_choice);
    }
}
#endif

} // namespace

// one look at the newest GitHub release; at the start, and again when the console gets a network after being offline
void MainMenu::CheckForUpdate() {
#ifdef __SWITCH2__
    kaihen_update::Check();
#endif
    kefir::CheckFirmwareWatch(); // a new official firmware, or a Kefir that supports it: one box per firmware
    const auto update_mode = static_cast<auto_update::Mode>(App::GetAutoUpdateMode());
    if (update_mode != auto_update::Mode::Off) {
        auto_update::SetJobState(auto_update::JobState::Checking);
        curl::Api().ToFileAsync(
            curl::Url{GITHUB_URL},
            curl::Path{CACHE_PATH},
            curl::Flags{curl::Flag_Cache},
            curl::StopToken{this->GetToken()},
            curl::Header{
                { "Accept", "application/vnd.github+json" },
            },
            curl::OnComplete{[this](auto& result){
                log_write("inside github download\n");
                m_update_state = UpdateState::Error;
                ON_SCOPE_EXIT( log_write("update status: %u\n", (u8)m_update_state) );

                if (!result.success) {
                    if (result.code == HTTP_NOT_FOUND) {
                        m_update_state = UpdateState::None;
                        auto_update::SetJobState(auto_update::JobState::Idle);
                        log_write("[UpdateCheck] no github release found for update check\n");
                        return true;
                    }
                    log_write("[UpdateCheck] github release request failed: code %ld\n", result.code);
                    auto_update::SetJobState(auto_update::JobState::Failed);
                    return false;
                }

                if (result.code != 200 && result.code != 304) {
                    log_write("[UpdateCheck] non-successful HTTP code: %ld, skipping update check\n", result.code);
                    m_update_state = UpdateState::None;
                    auto_update::SetJobState(auto_update::JobState::Idle);
                    return true;
                }

                auto_update::Release release;
                if (!auto_update::ReadRelease(CACHE_PATH, release)) {
                    log_write("[UpdateCheck] cached release JSON unreadable or without tag_name\n");
                    auto_update::SetJobState(auto_update::JobState::Failed);
                    return false;
                }
                const auto version = release.tag.c_str();

                if (!version::IsNewer(APP_VERSION, version)) {
                    log_write("[UpdateCheck] Installed %s >= remote %s; no update required\n", APP_VERSION, version);
                    m_update_state = UpdateState::None;
                    auto_update::SetJobState(auto_update::JobState::Idle);
                    return true;
                }

                log_write("[UpdateCheck] Found newer remote release %s (installed: %s)\n", version, APP_VERSION);

                const auto& body = release.body;
                const auto& assets = release.assets;

                m_update_version = version;
                m_update_description = body;
                m_update_state = UpdateState::Update;

                std::string url;
                const int best_idx = auto_update::SelectBestAsset(assets, App::GetExePath().s);
                if (best_idx >= 0 && best_idx < static_cast<int>(assets.size())) {
                    url = assets[best_idx].browser_download_url;
                    m_update_url = url;
                }

                if (url.empty()) {
                    // no NRO for this console in the release (a Switch 2 build and a Switch 1-only release): no update
                    log_write("[UpdateCheck] %s has no asset for this console\n", version);
                    auto_update::SetJobState(auto_update::JobState::Idle);
                    m_update_state = UpdateState::None;
                    return true;
                }

                if (version::IsEqual(App::GetAutoUpdateSkip(), version)) {
                    log_write("[UpdateCheck] %s skipped\n", version);
                    auto_update::SetJobState(auto_update::JobState::Idle);
                    m_update_state = UpdateState::None;
                    return true;
                }

                auto_update::SetAvailable(version, url);
                const auto mode = static_cast<auto_update::Mode>(App::GetAutoUpdateMode());
                if (mode == auto_update::Mode::Silent) {
                    auto_update::StartDownload();
                } else if (mode == auto_update::Mode::Notify && auto_update::ConsumeNotifyPrompt()) {
                    auto box = std::make_unique<OptionBox>(
                        "A new version is available. Update now?"_i18n + "\n" + APP_VERSION + " -> " + version,
                        "Later"_i18n, "Skip this update"_i18n, "Update"_i18n, 2,
                        [ver = std::string(version)](auto op) {
                            if (!op) {
                                return;
                            }
                            if (*op == 2) {
                                auto_update::StartDownload();
                            } else if (*op == 1) {
                                App::SetAutoUpdateSkip(ver);
                                auto_update::SetJobState(auto_update::JobState::Idle);
                            }
                        }
                    );
                    box->SetExtra("What's new"_i18n, [ver = std::string(version)]() {
                        App::Push<AboutBox>(std::string{APP_VERSION}, ver);
                    });
                    App::Push(std::move(box));
                } else {
                    log_write("[UpdateCheck] %s available (mode=%ld)\n", version, App::GetAutoUpdateMode());
                }

                return true;
            }
        });
    }
}

MainMenu::MainMenu() {
    // Launch account-link prompt is deferred to OnFocusGained: Push from this
    // constructor would emplace OptionBox before MainMenu is on the stack, so
    // MainMenu would cover the dialog and it would never receive input.

    CheckForUpdate();

    this->SetActions(
        std::make_pair(Button::START, Action{"Options"_i18n, [this](){
            if (m_current_menu) {
                m_current_menu->FireAction(Button::START);
            }
        }}),
        std::make_pair(Button::SELECT, Action{App::HandleMinus})
    );

    auto homebrew_menu = std::make_unique<homebrew::Menu>();
    homebrew_menu->on_open_updater = [this]{ StartUpdaterGuide(); };
    m_centre_menu = std::move(homebrew_menu);
    m_tools_menu = std::make_unique<tools::Menu>();
    m_current_menu = m_centre_menu.get();

    UpdateBackAction();
    AddOnLRPress();

    CopyActionsToCurrentMenu();
}

MainMenu::~MainMenu() {
    translations::StopCheck(); // its worker ends before the Hub takes its services down
}

void MainMenu::Update(Controller* controller, TouchInfo* touch) {
    // Update runs only while the Hub is on top, so a launch prompt shows first and the hint follows it.
    // the hint closed (Update runs again): the page slides a little to the left and back, so Tools shows behind it.
    if (m_peek_pending) {
        m_peek_pending = false;
        m_peek_frame = 0;
    } else if (m_peek_frame >= 0 && (m_peek_frame += frame_pacing::g_ticks) > PEEK_FRAMES) {
        m_peek_frame = -1;
    }

#ifndef __SWITCH2__ // Switch 2: no exosphère, no Kefir safe mode
    // Kefir's Safe Mode (hekate `safemode=1` → exosphere ConfigItem 65014): mods, modules, theme and translation are
    // off. Usually it is the way out of a Kefir that no longer boots after a firmware update, so say what to do now.
    if (!m_safe_mode_checked) {
        m_safe_mode_checked = true;
        u64 safe = 0;
        if (R_SUCCEEDED(splInitialize())) {
            if (R_FAILED(splGetConfig(static_cast<SplConfigItem>(65014), &safe))) {
                safe = 0; // an Atmosphère without the Kefir safe-mode item
            }
            splExit();
        }
        // hekate leaves this flag on a safe-mode boot for the Ultrahand notice, which deletes it; if Ultrahand did
        // not run, the flag must not show a stale notice on the next normal boot
        if (fs::FsNativeSd sd; sd.FileExists("/config/kefir/safemode_notice.flag")) {
            sd.DeleteFile("/config/kefir/safemode_notice.flag");
        }
        if (safe) {
            log_write("[SafeMode] Kefir safe mode is on\n");
            App::Push<OptionBox>(
                "Safe mode\n\nModules, mods, the theme and the translation are off.\n\n"
                "Update Kefir now. Until you do, the console may not start normally."_i18n,
                "Later"_i18n, "Open Updater"_i18n, 1,
                [](auto op_index) {
                    if (op_index && *op_index == 1) {
                        App::Push<menu::kefir::Menu>();
                    }
                });
            return;
        }
    }
#endif

    // a download the last session did not finish: go on, ask again next time, or delete it (once per start)
    if (dlqueue::PromptAtStart()) {
        return;
    }

    if (m_current_menu == m_centre_menu.get() && !InFolder() && hint::TakeFirst(FirstRunHint::Main)) {
        App::Push<HintBox>("Press R to open Tools. Games, saves, Kefir and firmware updates, themes and Kefir settings are there."_i18n,
                           m_current_menu->GetUiButtons(), Button::R);
        m_peek_pending = true;
    }

    // a tap on the page dots flips the page, like R / L
    if (touch && touch->is_clicked && touch->in_range(PageDotsRect()) && !InFolder()) {
        SwitchTo(m_current_menu == m_centre_menu.get() ? m_tools_menu.get() : m_centre_menu.get());
    }

    // A sideways drag moves the page with the finger, like the next tab on a phone; on release it settles on the
    // page it is closer to (a fifth of the way is enough), and Draw eases it there. Mostly-vertical drags stay
    // list scrolls; once a drag is sideways, the page below gets no touch until the finger is up.
    TouchInfo no_touch{};
    TouchInfo* child_touch = touch;
    if (touch && touch->is_touching && !touch->is_pinch) {
        const float dx = float((s32)touch->cur.x - (s32)touch->initial.x);
        const float dy = float((s32)touch->cur.y - (s32)touch->initial.y);
        if (!m_dragging && !InFolder() && std::abs(dx) > 30.f && std::abs(dx) > 2.f * std::abs(dy)) {
            m_dragging = true;
            m_drag_base = SlideRest();
        }
        if (m_dragging) {
            m_slide = std::clamp(m_drag_base - dx, 0.f, float(SCREEN_WIDTH));
            child_touch = &no_touch;
        }
    } else if (m_dragging) {
        m_dragging = false;
        child_touch = &no_touch; // the release ends the drag: not a tap or a fling in the list
        const bool to_tools = m_drag_base == 0.f ? m_slide > SCREEN_WIDTH * 0.2f : m_slide > SCREEN_WIDTH * 0.8f;
        auto* target = to_tools ? m_tools_menu.get() : m_centre_menu.get();
        if (target != m_current_menu) {
            SwitchTo(target);
        }
    }

    m_current_menu->Update(controller, child_touch);

    if (const bool in_folder = InFolder(); in_folder != m_in_folder) {
        m_in_folder = in_folder;
        AddOnLRPress();
        CopyActionsToCurrentMenu();
    }

    // offline at the start: the check failed. Look again when the network comes up (also after a later reconnect),
    // unless an update is already found, downloading or installed.
    const bool net_up = net::IsConnectedCached();
    if (net_up && !m_net_up) {
        kefir::CheckFirmwareWatch(); // a failed try is repeated only when the network returns, never every frame
    }
    if (net_up && !m_net_up && static_cast<auto_update::Mode>(App::GetAutoUpdateMode()) != auto_update::Mode::Off) {
        const auto state = auto_update::GetJob().state;
        if (state == auto_update::JobState::Failed || state == auto_update::JobState::Idle) {
            log_write("[UpdateCheck] network is up: checking again\n");
            CheckForUpdate();
        }
    }
    if (net_up) {
        kefir::CheckAppsInBackground(); // once per run, and only when "Apps and folders" is not Off
        translations::CheckInBackground(); // once per run, Ukrainian only
    }
    m_net_up = net_up;
}

void MainMenu::Draw(NVGcontext* vg, Theme* theme) {
    // m_slide: 0 = the main screen, SCREEN_WIDTH = Tools. Away from a drag it eases to the current page, so R / L,
    // the dots and a released swipe all slide. Eased here, not in Update: Update stops while a hint is on top.
    if (!m_dragging) {
        const float rest = SlideRest();
        if (m_slide != rest) {
            frame_pacing::MarkActive();
        }
        // a quarter of the way in 1/60 s. After a long frame the page goes on from where it was, it does not jump.
        m_slide = motion::Approach(m_slide, rest, std::min(motion::FrameDelta(), 1.f / 30.f), 17.f, 0.5f);
    }
    // the header title goes with the pages, see MenuBase::SetTitleSlide
    const bool in_tools = m_current_menu == m_tools_menu.get();
    const float tools_shown = std::clamp(m_slide / float(SCREEN_WIDTH), 0.f, 1.f);
    auto* other = tools_shown > 0.f && tools_shown < 1.f ? (in_tools ? m_centre_menu.get() : m_tools_menu.get()) : nullptr;
    m_current_menu->SetTitleSlide(other, in_tools ? tools_shown : 1.f - tools_shown, in_tools ? 1.f : -1.f);
    if (m_peek_frame >= 0) {
        frame_pacing::MarkActive(); // the Tools peek advances in Update
    }
    const float peek = m_peek_frame >= 0 && m_current_menu == m_centre_menu.get() && !m_dragging
        ? PEEK_DIST * std::sin(3.14159265f * m_peek_frame / PEEK_FRAMES) : 0.f;
    const float p = m_slide + peek;

    if (p < 0.5f) {
        m_centre_menu->Draw(vg, theme);
        if (m_warm_tools) {
            // The first draw of Tools takes 27 ms (glyphs, icons). Pay it at rest, off the screen, not in the first slide.
            m_warm_tools = false;
            nvgSave(vg);
            nvgTranslate(vg, SCREEN_WIDTH, 0.f);
            m_tools_menu->Draw(vg, theme);
            nvgRestore(vg);
        }
    } else if (p > SCREEN_WIDTH - 0.5f) {
        m_tools_menu->Draw(vg, theme);
    } else {
        nvgSave(vg);
        nvgTranslate(vg, -p, 0.f);
        m_centre_menu->Draw(vg, theme);
        nvgRestore(vg);
        nvgSave(vg);
        nvgTranslate(vg, SCREEN_WIDTH - p, 0.f);
        m_tools_menu->Draw(vg, theme);
        nvgRestore(vg);
    }

    if (InFolder()) {
        return;
    }

    // page strip, the same as under the Onyx Shell dock: one segment per page, the longer accent part moves with the page.
    const auto r = PageDotsRect();
    constexpr float H = 5.f, GAP = 6.f, SEG = 22.f, ON = 22.f;
    const float at = std::clamp(p / float(SCREEN_WIDTH), 0.f, 1.f);
    float x = r.x + (r.w - (2 * SEG + GAP + ON)) / 2.f;
    for (int i = 0; i < 2; i++) {
        const float on = std::max(0.f, 1.f - std::abs(at - i)), w = SEG + ON * on;
        auto col = nvgLerpRGBA(theme->GetColour(ThemeEntryID_TEXT), theme->GetColour(ThemeEntryID_HIGHLIGHT_1), on);
        col.a = .32f + .68f * on;
        gfx::drawRect(vg, Vec4{x, r.y + (r.h - H) / 2.f, w, H}, col, H / 2.f);
        x += w + GAP;
    }
}

// A on the old Kefir Updater tile: R is pressed, the page flips to Tools, the Updater tile pulses and opens.
// The tile is not needed after that: it leaves the list.
void MainMenu::StartUpdaterGuide() {
    App::Push<UpdaterGuide>(this, FooterButtonFrame(m_current_menu->GetUiButtons(), Button::R),
        [this]() {
            SwitchTo(m_tools_menu.get());
            return static_cast<tools::Menu&>(*m_tools_menu).FocusUpdater();
        },
        [this]() {
            static_cast<homebrew::Menu&>(*m_centre_menu).HideUpdaterStub();
#ifdef __SWITCH2__
            App::Push<menu::kefir::Sw2Menu>();
#else
            App::Push<menu::kefir::Menu>();
#endif
        });
}

auto MainMenu::SlideRest() const -> float {
    return m_current_menu == m_tools_menu.get() ? float(SCREEN_WIDTH) : 0.f;
}

auto MainMenu::InFolder() const -> bool {
    return m_current_menu == m_centre_menu.get() && static_cast<const homebrew::Menu&>(*m_centre_menu).InFolder();
}

auto MainMenu::PageDotsRect() -> Vec4 {
    return Vec4{SCREEN_WIDTH / 2.f - 50.f, 654.f, 100.f, 24.f}; // the strip sits at y 666, like in Onyx Shell
}

void MainMenu::OnFocusGained() {
    Widget::OnFocusGained();
    m_current_menu->OnFocusGained();
    // the L choice may have changed in Settings, which is opened on top of this menu
    AddOnLRPress();
    CopyActionsToCurrentMenu();

    if (!m_launch_link_prompt_checked && !App::NeedsLanguageSelection()) {
        m_launch_link_prompt_checked = true;
        settings::detail::SweepInterruptedFiles();
        trash_page::PurgeOnStart();
        save::StartAutoBackup();
        // after it: its box counts as a running job, which the auto backup does not start over
        game::ResetRequiredVersionsAfterFirmwareUpdate();
#ifdef __SWITCH2__
        sw2dump::StartNupHasher();
#else
        // with OpenPak on, its own reminder comes first: a donor link would make the profile unusable for it
        if (!users::OfferPendingRestore() && !openpak_link::RemindAccount()) {
            CheckLaunchAccountLinkPrompt();
        }
        // last = on top: the firmware the user wanted before a Kefir update (a box pushed in the constructor would sit under the menu)
        kefir::ResumeFirmwareAfterKefir();
#endif
    }
}

void MainMenu::OnFocusLost() {
    Widget::OnFocusLost();
    m_current_menu->OnFocusLost();
}

void MainMenu::SwitchTo(MenuBase* menu) {
    if (m_current_menu == menu) {
        return;
    }

    m_current_menu->OnFocusLost();
    m_current_menu = menu;
    UpdateBackAction();
    AddOnLRPress();
    m_current_menu->OnFocusGained();

    CopyActionsToCurrentMenu();
}

// The main screen keeps its own B: it clears a selection made with X / Y and only then exits.
// Copying "Exit" over it closed Kefir Hub with titles still selected.
void MainMenu::CopyActionsToCurrentMenu() {
    for (auto [button, action] : m_actions) {
        if (button == Button::START) {
            continue;
        }
        if (button == Button::B && m_current_menu == m_centre_menu.get()) {
            continue;
        }
        m_current_menu->SetAction(button, action);
    }
}

void MainMenu::UpdateBackAction() {
    if (m_current_menu == m_tools_menu.get()) {
        SetAction(Button::B, Action{"Back"_i18n, [this]{
            SwitchTo(m_centre_menu.get());
        }});
    } else {
        SetAction(Button::B, Action{"Exit"_i18n, App::ConfirmExit});
    }
}

void MainMenu::AddOnLRPress() {
    RemoveAction(Button::L);
    RemoveAction(Button::R);

    // CopyActionsToCurrentMenu only sets: a copy of an L that was since turned off would stay
    m_centre_menu->RemoveAction(Button::L);
    m_centre_menu->RemoveAction(Button::R);

    if (m_current_menu == m_centre_menu.get()) {
        if (!InFolder()) {
            SetAction(Button::R, Action{i18n::get(m_tools_menu->GetShortTitle()), [this]{
                SwitchTo(m_tools_menu.get());
            }});
        }
        // none chosen: no L action, so the list keeps L for turning the page
        if (const auto name = l_button::Label(); !name.empty()) {
            SetAction(Button::L, Action{name, []{ l_button::Run(); }});
        }
    } else {
        SetAction(Button::L, Action{i18n::get(m_centre_menu->GetShortTitle()), [this]{
            SwitchTo(m_centre_menu.get());
        }});
    }
}

auto MainMenu::IsMainScreen() const -> bool {
    return m_current_menu == m_centre_menu.get();
}

void MainMenu::OpenMainScreen() {
    SwitchTo(m_centre_menu.get());
}

} // namespace sphaira::ui::menu::main
