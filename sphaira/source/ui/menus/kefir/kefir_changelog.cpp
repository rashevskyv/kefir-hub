#include "ui/menus/kefir/kefir_changelog.hpp"
#include "ui/menus/kefir/kefir_firmware.hpp"
#include "utils/utils.hpp"

#include "ui/error_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "auto_update.hpp"
#include "i18n.hpp"
#include "safe_swap.hpp"
#include "sd_bundle_rules.hpp"
#include "download.hpp"
#include "threaded_file_transfer.hpp"
#include "ui/list.hpp"

#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cmath>



namespace sphaira::ui::menu::kefir {

namespace {
constexpr const char* KEFIR_CHANGELOG_URL = "https://raw.githubusercontent.com/rashevskyv/kefir/master/changelog_full";
constexpr const char* KEFIR_VERSION_PATH = "/switch/kefir-updater/version";
constexpr const char* CACHE_DIR = "/config/kefir-updater";
constexpr const char* AMS_ZIP = "/config/kefir-updater/atmo.zip";
constexpr const char* KEFIR_PATH = "/kefir";
constexpr const char* COPY_FILES_TXT = "/config/kefir-updater/copy_files.txt";
constexpr const char* STAGED_COPY_FILES_TXT = "/kefir/config/kefir-updater/copy_files.txt";
}


namespace detail {

auto ExtractChangelogSection(const std::string& raw, bool ukrainian) -> std::string {
    return auto_update::ExtractChangelogSection(raw, ukrainian);
}

auto ParseKefirChangelogVersion(const std::string& version) -> int {
    std::string number;
    for (const auto c : version) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            number += c;
        } else if (!number.empty()) {
            break;
        }
    }

    if (number.empty()) {
        return 0;
    }

    return std::strtol(number.c_str(), nullptr, 10);
}

auto IsUkrainianLanguage() -> bool {
    return i18n::IsUkrainian();
}

// Copy next to the target, then swap: a cut or a full card leaves the old file whole, never half a new one.
auto SafeCopy(ProgressBox* pbox, fs::FsNativeSd& fs, const fs::FsPath& src, const fs::FsPath& dst) -> Result {
    const fs::FsPath next{dst.toString() + safe_swap::NEW_SUFFIX};
    fs.DeleteFile(next);
    pbox->NewTransfer("Copying"_i18n + " " + dst.toString());
    R_TRY(pbox->CopyFile(&fs, src, next, true));
    if (!safe_swap::Swap(dst.s, next.s, [&fs](const std::string& p) { fs.DeleteFile(fs::FsPath{p}); })) {
        fs.DeleteFile(next);
        R_THROW(fsdevGetLastResult());
    }
    R_SUCCEED();
}

// `skip` (a file of src_dir's tree) is left for the caller: the update boot entry goes in last.
auto MergeDirectory(ProgressBox* pbox, fs::FsNativeSd& fs, const fs::FsPath& src_dir, const fs::FsPath& dst_dir, const char* skip = nullptr) -> Result {
    if (!fs.DirExists(src_dir)) {
        R_SUCCEED();
    }

    if (!fs.DirExists(dst_dir)) {
        R_TRY(fs.CreateDirectoryRecursively(dst_dir));
    }

    fs::Dir dir;
    R_TRY(fs.OpenDirectory(src_dir, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir));

    std::vector<FsDirectoryEntry> entries;
    R_TRY(dir.ReadAll(entries));

    for (const auto& entry : entries) {
        fs::FsPath src_path{src_dir.toString() + "/" + entry.name};
        fs::FsPath dst_path{dst_dir.toString() + "/" + entry.name};

        if (entry.type == FsDirEntryType_Dir) {
            R_TRY(MergeDirectory(pbox, fs, src_path, dst_path, skip));
        } else if (!skip || src_path.toString() != skip) {
            R_TRY(SafeCopy(pbox, fs, src_path, dst_path));
        }
    }

    R_SUCCEED();
}

// The update boot entry (/kefir/bootloader/hekate_ipl.ini) replaces the user's hekate_ipl.ini.
// update.te keeps the [config] block of the user's file (Kefir's boot entries win), so the file is
// saved first. The newest user file wins over an older save. Never saved: the boot entry of this
// package, the final Kefir file (an earlier try put it there), and an older boot entry (it has
// autoboot_list=1 and the !kefir_updater.ini entry is still on the card; autoboot_list=1 alone is a
// normal hekate setting).
void KeepUserHekateIni(fs::FsNativeSd& fs) {
    constexpr const char* KEEP = "/config/kefir/keep/hekate_ipl.ini";

    std::vector<u8> user, boot, final_file;
    if (R_FAILED(fs.read_entire_file("/bootloader/hekate_ipl.ini", user))) {
        return;
    }
    fs.read_entire_file("/kefir/bootloader/hekate_ipl.ini", boot);
    fs.read_entire_file("/kefir/bootloader/hekate_ipl_.ini", final_file);
    if (user == boot || user == final_file) {
        return;
    }
    const std::string text{user.begin(), user.end()};
    const bool list_autoboot = text.starts_with("autoboot_list=1") || text.find("\nautoboot_list=1") != std::string::npos;
    if (list_autoboot && fs.FileExists("/bootloader/ini/!kefir_updater.ini")) {
        return;
    }

    fs.CreateDirectoryRecursivelyWithPath(KEEP);
    log_write("[KEFIR] saved the user's hekate_ipl.ini: 0x%X\n", fs.write_entire_file(KEEP, user));
}

auto CopyIfExists(ProgressBox* pbox, fs::FsNativeSd& fs, const fs::FsPath& src, const fs::FsPath& dst) -> Result {
    if (!fs.FileExists(src)) {
        R_SUCCEED();
    }

    R_TRY(fs.CreateDirectoryRecursivelyWithPath(dst));
    return SafeCopy(pbox, fs, src, dst);
}

auto CopyListedFiles(ProgressBox* pbox, fs::FsNativeSd& fs, const char* list_path) -> Result {
    FILE* file = std::fopen(list_path, "r");
    if (!file) {
        R_SUCCEED();
    }
    ON_SCOPE_EXIT(std::fclose(file));

    char line[FS_MAX_PATH * 2]{};
    while (std::fgets(line, sizeof(line), file)) {
        std::string entry{line};
        while (!entry.empty() && (entry.back() == '\n' || entry.back() == '\r')) {
            entry.pop_back();
        }
        if (entry.empty()) {
            continue;
        }

        const auto sep = entry.find('|');
        if (sep == std::string::npos) {
            continue;
        }

        fs::FsPath src{entry.substr(0, sep)};
        fs::FsPath dst{entry.substr(sep + 1)};
        if (!fs.FileExists(src) && src.s[0] == '/') {
            src = std::string{KEFIR_PATH} + src.s;
        }
        // the list may come from an archive: only Kefir's own folders are written
        // (a backslash is refused as it is written: the check reads it as a slash, the card does not)
        if (std::string_view{dst.s}.find('\\') != std::string_view::npos || std::string_view{src.s}.find('\\') != std::string_view::npos ||
            !sd_bundle::IsCopyListTarget(dst.s) || !sd_bundle::IsCopyListSource(src.s)) {
            log_write("[KEFIR] copy list: refused %s\n", entry.c_str());
            continue;
        }
        R_TRY(CopyIfExists(pbox, fs, src, dst));
    }

    R_SUCCEED();
}

auto DownloadAndInstallKefir(ProgressBox* pbox, const UpdaterEntry& entry) -> Result {
    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());

    R_TRY(fs.CreateDirectoryRecursively(CACHE_DIR));

    // TegraExplorer and Lockpick first: the update and the key dump after it need them on the card.
    // A failure is logged and does not stop the update (the pack brings its own copies).
    utils::stageKefirPayloads();

    if (fs.FileExists(AMS_ZIP)) {
        fs.DeleteFile(AMS_ZIP);
    }

    pbox->NewTransfer("Downloading"_i18n + " " + entry.name);
    const auto result = curl::Api().ToFile(
        curl::Url{entry.url},
        curl::Path{AMS_ZIP},
        curl::OnProgress{pbox->OnDownloadProgressCallback()}
    );
    if (!result.success) {
        if (pbox->ShouldExit()) {
            R_THROW(Result_TransferCancelled);
        }
        R_THROW(curl::FailureResult(result, Result_AppstoreFailedZipDownload));
    }

    // the Kefir payload installs from /kefir at the next boot: a broken archive or a Stop half-way
    // must leave the old /kefir whole. Extract next to it, swap only after a complete extract.
    constexpr fs::FsPath KEFIR_STAGING{"/kefir.new"};
    if (fs.DirExists(KEFIR_STAGING)) {
        R_TRY(fs.DeleteDirectoryRecursively(KEFIR_STAGING));
    }
    ON_SCOPE_EXIT(
        if (fs.DirExists(KEFIR_STAGING)) {
            fs.DeleteDirectoryRecursively(KEFIR_STAGING);
        }
    );
    R_TRY(fs.CreateDirectoryRecursively(KEFIR_STAGING));

    pbox->NewTransfer("Extracting to /kefir..."_i18n);
    R_TRY(thread::TransferUnzipAll(pbox, AMS_ZIP, &fs, KEFIR_STAGING));

    // From here the steps are short and a half-done update is worse than a finished one: a confirmed
    // Stop waits for the end. Before this point Stop still leaves the card as it was.
    pbox->SetCancelDeferred(true);
    ON_SCOPE_EXIT(pbox->SetCancelDeferred(false));
    R_TRY(pbox->ShouldExitResult()); // a Stop confirmed before the shield went up

    // the old /kefir goes aside (kefir.khub_old) until the new one is in place; the Hub restores it at
    // its next start if a cut comes in between
    const auto discard = [&fs](const std::string& p) { fs.DeleteDirectoryRecursively(fs::FsPath{p}); };
    if (!safe_swap::Swap(KEFIR_PATH, KEFIR_STAGING.s, discard)) {
        const auto rc = fsdevGetLastResult();
        R_THROW(R_SUCCEEDED(rc) ? MAKERESULT(Module_Libnx, LibnxError_IoError) : rc);
    }
    // a failed discard must not survive: update.te removes /kefir, and the next start would restore it
    if (fs.DirExists("/kefir.khub_old")) {
        discard("/kefir.khub_old");
    }
    R_TRY(fs.Commit());

    KeepUserHekateIni(fs);

    // Every file is copied next to its target and swapped in (SafeCopy). The files that start the update
    // at the next boot (hekate_ipl.ini, the !kefir_updater.ini entry) go last: a cut before them
    // leaves the card booting normally (some bootloader files may already be new), and a retry is safe.
    if (fs.FileExists("/kefir/payload.bin")) {
        R_TRY(SafeCopy(pbox, fs, "/kefir/payload.bin", "/payload.bin"));
    }

    if (fs.DirExists("/kefir/bootloader")) {
        R_TRY(MergeDirectory(pbox, fs, "/kefir/bootloader", "/bootloader", "/kefir/bootloader/hekate_ipl.ini"));
    }

    R_TRY(CopyIfExists(pbox, fs, "/kefir/bootloader/res/ku.bmp", "/bootloader/res/ku.bmp"));
    R_TRY(CopyListedFiles(pbox, fs, COPY_FILES_TXT));
    R_TRY(CopyListedFiles(pbox, fs, STAGED_COPY_FILES_TXT));
    R_TRY(CopyIfExists(pbox, fs, "/kefir/config/kefir-updater/kefir_updater.ini", "/bootloader/ini/!kefir_updater.ini"));
    R_TRY(CopyIfExists(pbox, fs, "/kefir/bootloader/hekate_ipl.ini", "/bootloader/hekate_ipl.ini"));

    if (fs.FileExists(AMS_ZIP)) {
        fs.DeleteFile(AMS_ZIP);
    }
    R_TRY(fs.Commit());

    R_SUCCEED();
}

} // namespace detail


KefirChangelogBox::KefirChangelogBox(UpdaterEntry entry, Callback callback, std::optional<Vec4> page)
: m_page{page.has_value()}
, m_entry{std::move(entry)}
, m_callback{std::move(callback)} {
    m_current_version = detail::ReadFirstLine(KEFIR_VERSION_PATH);
    m_target_version = detail::ExtractKefirVersion(m_entry.name, m_entry.url);

    if (const auto version = detail::ParseKefirChangelogVersion(m_target_version)) {
        m_title = "Kefir " + std::to_string(version) + " changelog";
    } else {
        m_title = "Kefir changelog";
    }

    if (m_page) {
        // in the Updater page: A comes from the owner (Activate), B and L/R stay with the Updater and its tabs
        m_pos = *page;
        SetActions(
            std::make_pair(Button::UP, Action{static_cast<u8>(ActionType::DOWN | ActionType::HELD), [this](){
                ScrollBy(-CHANGELOG_SCROLL_STEP);
            }}),
            std::make_pair(Button::DOWN, Action{static_cast<u8>(ActionType::DOWN | ActionType::HELD), [this](){
                ScrollBy(CHANGELOG_SCROLL_STEP);
            }}),
            std::make_pair(Button::LEFT | Button::L2, Action{[this](){
                if (m_page_time.GetNs() >= PAGE_MIN_NS) {
                    m_page_time.Update();
                    ScrollBy(-m_text_area.h + CHANGELOG_SCROLL_STEP);
                }
            }}),
            std::make_pair(Button::RIGHT | Button::R2, Action{[this](){
                if (m_page_time.GetNs() >= PAGE_MIN_NS) {
                    m_page_time.Update();
                    ScrollBy(m_text_area.h - CHANGELOG_SCROLL_STEP);
                }
            }})
        );
        LoadChangelog();
        return;
    }

    m_pos = Vec4{70.f, 42.f, 1140.f, 636.f};
    SetUiButtonPos({m_pos.x + m_pos.w - 30.f, m_pos.y + m_pos.h - 49.f});

    SetActions(
        std::make_pair(Button::A, Action{"Install"_i18n, [this](){
            if (m_loading || !m_unlocked || m_installing || !m_button_focused) {
                App::PlaySoundEffect(SoundEffect_Limit);
                return;
            }

            m_installing = true;
            m_callback();
            SetPop();
        }}),
        std::make_pair(Button::B, Action{"Cancel"_i18n, [this](){
            SetPop();
        }}),
        // the D-pad: Up/Down by a line (held: repeats), Left/Right by a page; the sticks glide in Update
        std::make_pair(Button::UP, Action{static_cast<u8>(ActionType::DOWN | ActionType::HELD), [this](){
            if (m_button_focused) {
                m_button_focused = false;
                App::PlaySoundEffect(SoundEffect_Focus);
            } else {
                ScrollBy(-CHANGELOG_SCROLL_STEP);
            }
        }}),
        std::make_pair(Button::DOWN, Action{static_cast<u8>(ActionType::DOWN | ActionType::HELD), [this](){
            if (!m_button_focused) {
                if (m_scroll >= m_max_scroll - 0.5f) {
                    if (m_unlocked) {
                        m_button_focused = true;
                        App::PlaySoundEffect(SoundEffect_Focus);
                    } else {
                        App::PlaySoundEffect(SoundEffect_Limit);
                    }
                } else {
                    ScrollBy(CHANGELOG_SCROLL_STEP);
                }
            } else {
                App::PlaySoundEffect(SoundEffect_Limit);
            }
        }}),
        std::make_pair(Button::LEFT | Button::L | Button::L2, Action{[this](){
            if (!m_button_focused && m_page_time.GetNs() >= PAGE_MIN_NS) {
                m_page_time.Update();
                ScrollBy(-m_text_area.h + CHANGELOG_SCROLL_STEP); // a line of the old page stays in sight
            }
        }}),
        std::make_pair(Button::RIGHT | Button::R | Button::R2, Action{[this](){
            if (!m_button_focused && m_page_time.GetNs() >= PAGE_MIN_NS) {
                m_page_time.Update();
                ScrollBy(m_text_area.h - CHANGELOG_SCROLL_STEP);
            }
        }})
    );

    LoadChangelog();
}

void KefirChangelogBox::Update(Controller* controller, TouchInfo* touch) {
    Widget::Update(controller, touch);

    // either stick: the text glides at a pace that follows how far it is pushed, capped
    const auto dt = static_cast<float>(m_stick_time.GetNs()) / 1e9f;
    m_stick_time.Update();
    if (controller && !m_button_focused && !m_loading && m_max_scroll > 0.f) {
        const int ly = controller->m_stick_l.y, ry = controller->m_stick_r.y;
        const int y = std::abs(ly) >= std::abs(ry) ? ly : ry; // up is positive on the stick
        const int mag = std::min(std::abs(y), STICK_MAX);
        if (mag > STICK_DEAD_ZONE) {
            const float t = static_cast<float>(mag - STICK_DEAD_ZONE) / static_cast<float>(STICK_MAX - STICK_DEAD_ZONE);
            m_stick_rest += (y > 0 ? -1.f : 1.f) * t * t * STICK_MAX_SPEED * std::min(dt, 0.1f); // t*t: a light touch is gentle
            const float whole = std::trunc(m_stick_rest);
            if (whole != 0.f) {
                m_stick_rest -= whole;
                m_scroll = std::clamp(m_scroll + whole, 0.f, m_max_scroll);
            }
        } else {
            m_stick_rest = 0.f;
        }
    }

    // a finger drag moves the text (as in AboutBox); no scroll sound, it would play every frame. is_scroll (as in List):
    // a tap's jitter must not move the text off the end, or the tap on the button would show the "read to the end" notice
    if (touch && touch->is_scroll && !m_loading && touch->in_range(m_text_area)) {
        const auto y = static_cast<float>(touch->cur.y);
        if (m_touch_dragging) {
            m_scroll = std::clamp(m_scroll + m_touch_last_y - y, 0.f, m_max_scroll);
        }
        m_touch_dragging = true;
        m_touch_last_y = y;
    } else {
        m_touch_dragging = false;
    }

    if (m_page) {
        // the button scrolls with the text: a tap counts only while all of it is in sight
        const auto& b = m_install_button_rect;
        if (touch && touch->is_clicked && touch->in_range(b) && b.y >= m_text_area.y && b.y + b.h <= m_text_area.y + m_text_area.h) {
            Activate();
        }
        return;
    }

    if (touch && touch->is_clicked) {
        if (m_unlocked && touch->in_range(m_install_button_rect)) {
            if (!m_installing) {
                m_installing = true;
                m_callback();
                SetPop();
            }
        }
    }
}

void KefirChangelogBox::Draw(NVGcontext* vg, Theme* theme) {
    if (m_page) {
        DrawPage(vg, theme);
        return;
    }

    gfx::dimBackground(vg);
    gfx::drawDialog(vg, theme, m_pos);

    gfx::drawText(vg, m_pos.x + m_pos.w / 2.f, m_pos.y + 28.f, 27.f,
        theme->GetColour(ThemeEntryID_TEXT_SELECTED), m_title.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP);

    const auto target = m_target_version.empty() ? "Unknown" : m_target_version;
    const std::string current_lbl = "Current:"_i18n;
    const std::string target_lbl = "Target:"_i18n;

    nvgSave(vg);
    gfx::fontSize(vg, 17.f);
    nvgFillColor(vg, theme->GetColour(ThemeEntryID_TEXT_INFO));

    // Draw "Current:" bold, version normal
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
    nvgText(vg, m_pos.x + 42.f, m_pos.y + 70.f, current_lbl.c_str(), nullptr);
    nvgText(vg, m_pos.x + 42.f + 1.f, m_pos.y + 70.f, current_lbl.c_str(), nullptr);

    float current_bounds[4]{};
    nvgTextBounds(vg, m_pos.x + 42.f, m_pos.y + 70.f, current_lbl.c_str(), nullptr, current_bounds);
    float current_width = current_bounds[2] - current_bounds[0];

    nvgText(vg, m_pos.x + 42.f + current_width + 7.f, m_pos.y + 70.f, m_current_version.c_str(), nullptr);

    // Draw "Target:" bold, version normal
    nvgTextAlign(vg, NVG_ALIGN_RIGHT | NVG_ALIGN_TOP);
    float target_bounds[4]{};
    nvgTextBounds(vg, m_pos.x + m_pos.w - 42.f, m_pos.y + 70.f, target.c_str(), nullptr, target_bounds);
    float target_width = target_bounds[2] - target_bounds[0];

    nvgText(vg, m_pos.x + m_pos.w - 42.f, m_pos.y + 70.f, target.c_str(), nullptr);

    nvgText(vg, m_pos.x + m_pos.w - 42.f - target_width - 7.f, m_pos.y + 70.f, target_lbl.c_str(), nullptr);
    nvgText(vg, m_pos.x + m_pos.w - 42.f - target_width - 7.f + 1.f, m_pos.y + 70.f, target_lbl.c_str(), nullptr);
    nvgRestore(vg);

    gfx::drawChromeLine(vg, theme, m_pos.x, m_pos.y + 102.f, m_pos.w, ThemeEntryID_LINE_SEPARATOR);
    gfx::drawChromeLine(vg, theme, m_pos.x, m_pos.y + m_pos.h - 82.f, m_pos.w, ThemeEntryID_LINE_SEPARATOR);

    m_text_area = Vec4{m_pos.x + 48.f, m_pos.y + 122.f, m_pos.w - 118.f, m_pos.h - 232.f};
    if (m_loading) {
        gfx::drawText(vg, m_pos.x + m_pos.w / 2.f, m_text_area.y + m_text_area.h / 2.f, 24.f,
            theme->GetColour(ThemeEntryID_TEXT_INFO), "Loading changelog..."_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    } else {
        DrawChangelogText(vg, theme);
    }

    const auto footer = m_loading ? "Loading changelog..."_i18n :
        (m_unlocked ? (m_button_focused ? "Press A to Install."_i18n : "Scroll down to select Install."_i18n) : "Scroll to the bottom to unlock Install."_i18n);
    // Draw button centered horizontally
    m_install_button_rect = Vec4{m_pos.x + (m_pos.w - 220.f) / 2.f, m_pos.y + m_pos.h - 64.f, 220.f, 46.f};

    // the hint shares the row with the button: wrap it in the space left of the button,
    // centred on the button, so a long translation never runs under it.
    const float hint_x = m_pos.x + 42.f;
    const float hint_w = m_install_button_rect.x - hint_x - 16.f;
    float hint_bounds[4]{};
    nvgSave(vg);
    gfx::fontSize(vg, 17.f);
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
    nvgTextBoxBounds(vg, hint_x, 0.f, hint_w, footer.c_str(), nullptr, hint_bounds);
    nvgRestore(vg);
    const float hint_h = hint_bounds[3] - hint_bounds[1];
    gfx::drawTextBox(vg, hint_x, m_install_button_rect.y + (m_install_button_rect.h - hint_h) / 2.f, 17.f, hint_w,
        theme->GetColour(m_unlocked ? ThemeEntryID_TEXT_INFO : ThemeEntryID_ERROR), footer.c_str());

    nvgSave(vg);
    if (m_button_focused) {
        // Focused - Green
        const auto btn_color = nvgRGBA(46, 125, 50, 255);
        gfx::drawRect(vg, m_install_button_rect, btn_color, gfx::cardRadius(theme, 4.f));
        gfx::drawRectOutline(vg, theme, 4.f, m_install_button_rect);
        gfx::drawText(vg, m_install_button_rect.x + m_install_button_rect.w / 2.f,
            m_install_button_rect.y + m_install_button_rect.h / 2.f, 18.f,
            nvgRGBA(255, 255, 255, 255), "Install"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    } else {
        // Unfocused (always gray, whether unlocked or not)
        const auto btn_color = nvgRGBA(60, 60, 64, 255);
        gfx::drawRect(vg, m_install_button_rect, btn_color, gfx::cardRadius(theme, 4.f));
        gfx::drawText(vg, m_install_button_rect.x + m_install_button_rect.w / 2.f,
            m_install_button_rect.y + m_install_button_rect.h / 2.f, 18.f,
            theme->GetColour(ThemeEntryID_TEXT_INFO), "Install"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
    nvgRestore(vg);

    Widget::Draw(vg, theme);
}

void KefirChangelogBox::LoadChangelog() {
    if (!detail::ParseKefirChangelogVersion(m_target_version)) {
        bool dummy = false;
        m_text = detail::BuildKefirChangelogText({}, m_current_version, m_target_version, dummy);
        m_loading = false;
        return;
    }

    const auto queued = curl::Api().ToMemoryAsync(
        curl::Url{KEFIR_CHANGELOG_URL},
        curl::StopToken{this->GetToken()},
        curl::OnComplete{[this](auto& result) {
            bool should_skip = false;
            if (!result.success || result.data.empty()) {
                m_text = detail::BuildKefirChangelogText({}, m_current_version, m_target_version, should_skip);
            } else {
                const std::string raw{reinterpret_cast<const char*>(result.data.data()), result.data.size()};
                m_text = detail::BuildKefirChangelogText(raw, m_current_version, m_target_version, should_skip);
            }

            m_scroll = 0.f;
            m_max_scroll = 0.f;
            m_unlocked = false;
            m_loading = false;
        }}
    );

    if (!queued) {
        m_text = "Failed to queue changelog download.";
        m_loading = false;
    }
}

void KefirChangelogBox::ScrollBy(float amount) {
    if (m_loading || m_max_scroll <= 0.f) {
        return;
    }

    const auto old_scroll = m_scroll;
    m_scroll = std::clamp(m_scroll + amount, 0.f, m_max_scroll);
    if (old_scroll != m_scroll) {
        App::PlaySoundEffect(SoundEffect_Scroll);
    } else {
        App::PlaySoundEffect(SoundEffect_Limit);
    }
}

void KefirChangelogBox::DrawChangelogText(NVGcontext* vg, Theme* theme) {
    if (m_text.empty()) {
        m_text = "No changelog entries found.";
    }

    nvgSave(vg);
    m_text_height = detail::RenderChangelogText(vg, theme, m_text, Vec4{0.f, 0.f, m_text_area.w, m_text_area.h}, 0.f, false,
        CHANGELOG_FONT_SIZE, CHANGELOG_LINE_HEIGHT, CHANGELOG_HEADER_FONT_SIZE, CHANGELOG_PREAMBLE_FONT_SIZE);
    m_max_scroll = std::max(0.f, m_text_height - m_text_area.h + 14.f);
    m_scroll = std::clamp(m_scroll, 0.f, m_max_scroll);

    if (m_max_scroll <= 0.5f || m_scroll >= m_max_scroll - 1.f) {
        m_unlocked = true;
    }

    nvgScissor(vg, m_text_area.x, m_text_area.y, m_text_area.w, m_text_area.h);
    detail::RenderChangelogText(vg, theme, m_text, m_text_area, m_scroll, true,
        CHANGELOG_FONT_SIZE, CHANGELOG_LINE_HEIGHT, CHANGELOG_HEADER_FONT_SIZE, CHANGELOG_PREAMBLE_FONT_SIZE);
    nvgRestore(vg);

    const auto count = std::max<s64>(1, static_cast<s64>(std::ceil(m_text_height / CHANGELOG_SCROLL_STEP)));
    const auto page = std::max<s64>(1, static_cast<s64>(std::ceil(m_text_area.h / CHANGELOG_SCROLL_STEP)));
    const auto index = std::min<s64>(std::max<s64>(0, count - page), static_cast<s64>(std::ceil(m_scroll / CHANGELOG_SCROLL_STEP)));
    gfx::drawScrollbar2(vg, theme, m_text_area.x + m_text_area.w + 20.f, m_text_area.y, m_text_area.h, index, count, 1, page);
}

} // namespace sphaira::ui::menu::kefir
