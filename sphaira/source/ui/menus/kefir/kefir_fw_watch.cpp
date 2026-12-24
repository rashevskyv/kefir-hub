// One look, once per Hub run (again when the network returns after a failed try), at two public files:
// nx-links.json (which Kefir supports which firmware) and the firmware store index (newest official firmware).
// A box says "do not update yet" or "update Kefir", once per firmware. Not Kefir (no version file): nothing is shown.
#include "ui/menus/kefir/kefir_fw_watch.hpp"
#include "ui/menus/kefir/kefir_fw_guard.hpp"
#include "ui/menus/kefir/kefir_firmware.hpp"
#include "ui/menus/kefir/kefir_internal.hpp"
#include "ui/menus/kefir_menu.hpp"
#include "ui/option_box.hpp"
#include "app.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "hats_version.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <yyjson.h>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

namespace sphaira::ui::menu::kefir {
namespace {

constexpr const char* STORE_INDEX_URL = "https://raw.githubusercontent.com/kefircfw/nx-firmware/main/index.json";
constexpr const char* SEEN_PATH = "/config/kefir/fw_watch.txt";

std::atomic<bool> g_running{};
std::atomic<bool> g_done{};

auto ReadText(const char* path) -> std::string {
    std::string text;
    if (auto* f = std::fopen(path, "r")) {
        char buf[96]{};
        std::fread(buf, 1, sizeof(buf) - 1, f);
        std::fclose(f);
        text = buf;
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.pop_back();
    }
    return text;
}

// the highest "version" of the store index
auto NewestOfIndex(const std::vector<u8>& data) -> std::string {
    std::string newest;
    auto* doc = yyjson_read(reinterpret_cast<const char*>(data.data()), data.size(), 0);
    if (!doc) {
        return newest;
    }
    auto* versions = yyjson_obj_get(yyjson_doc_get_root(doc), "versions");
    size_t i, max;
    yyjson_val* it;
    yyjson_arr_foreach(versions, i, max, it) {
        auto* v = yyjson_obj_get(it, "version");
        if (v && yyjson_is_str(v)) {
            const std::string s = yyjson_get_str(v);
            if (newest.empty() || version::IsLower(newest, s)) {
                newest = s;
            }
        }
    }
    yyjson_doc_free(doc);
    return newest;
}

void Show(fwguard::Notice notice, const std::string& newest) {
    const auto title = "New official firmware"_i18n + " " + newest + ": ";
    if (notice == fwguard::Notice::Hold) {
        App::Push<ui::OptionBox>(title + "this Kefir does not support it yet. Do not update the system firmware: the console may not start."_i18n, "OK"_i18n);
        return;
    }
    App::Push<ui::OptionBox>(title + "a new Kefir supports it. Update Kefir first, then the firmware."_i18n,
        "Later"_i18n, "Updater"_i18n, 1, [](auto op_index) {
            if (op_index && *op_index == 1) {
                App::Push<Menu>(std::nullopt, UpdaterTab::Kefir);
            }
        });
}

} // namespace

void CheckFirmwareWatch() {
#ifdef __SWITCH2__
    return; // no Kefir on Switch 2
#endif
    if (g_done || g_running.exchange(true)) {
        return;
    }
    const auto installed_release = detail::ReadFirstLine(KEFIR_VERSION_PATH);
    if (!fwguard::IsVersion(installed_release)) {
        g_done = true; // not Kefir
        g_running = false;
        return;
    }
    const auto current = hats::getSystemFirmware();

    // the list goes to the same cache the Updater uses, so the install guard reads it too
    fs::FsNativeSd().CreateDirectoryRecursively(CACHE_DIR);
    if (!curl::Api().ToFileAsync(curl::Url{NXLINKS_URL}, curl::Path{NXLINKS_CACHE}, curl::Flags{curl::Flag_Cache}, curl::StopToken{}, curl::OnComplete{[=](auto& links) {
        std::string newest_release;
        const auto list = detail::ReadKefirSupportList(&newest_release);
        // not knowing what the Kefirs support must not become a "Hold" box that is remembered
        if (!links.success || list.empty()) {
            log_write("[fwwatch] no support list (code %ld)\n", links.code);
            g_running = false; // tried again when the network returns
            return false;
        }
        if (!curl::Api().ToMemoryAsync(curl::Url{STORE_INDEX_URL}, curl::StopToken{}, curl::OnComplete{[=](auto& index) {
            const auto newest = index.success ? NewestOfIndex(index.data) : std::string{};
            if (newest.empty()) {
                log_write("[fwwatch] store index unreadable (code %ld)\n", index.code);
                g_running = false;
                return false;
            }
            const auto latest_supported = version::IsLower(newest_release, installed_release)
                ? std::string{}
                : fwguard::SupportedByList(list, newest_release);
            const auto notice = fwguard::Watch(current, newest, detail::ReadCurrentKefirSupportedFirmware(), latest_supported);
            const auto key = fwguard::SeenKey(notice, newest);
            g_done = true;
            g_running = false;
            if (notice == fwguard::Notice::None || ReadText(SEEN_PATH) == key) {
                return true;
            }
            fs::FsNativeSd().CreateDirectoryRecursively("/config/kefir");
            if (auto* f = std::fopen(SEEN_PATH, "w")) {
                std::fwrite(key.data(), 1, key.size(), f);
                std::fclose(f);
            }
            log_write("[fwwatch] %s\n", key.c_str());
            Show(notice, newest);
            return true;
        }})) {
            g_running = false;
        }
        return true;
    }})) {
        g_running = false;
    }
}

} // namespace sphaira::ui::menu::kefir
