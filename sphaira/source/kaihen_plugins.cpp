// kaiHEN's settings and plugins (Switch 2 build only). See kaihen_plugins.hpp.
#include "kaihen_plugins.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"

#include <minIni.h>
#include <switch.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <strings.h>

namespace sphaira::kaihen_update {
auto OpenHen(Service* out) -> Result; // kaihen_reload.cpp
} // namespace sphaira::kaihen_update

namespace sphaira::kaihen_plugins {
namespace {

constexpr const char* CONFIG_PATH = "/kaihen/config/kaihen.ini"; // kaiHEN reads it when it starts
constexpr const char* PLUGIN_DIR = "/kaihen/plugins";

constexpr u32 HEN_GET_STATUS = 0;
constexpr u32 HEN_RUN_PLUGIN_ACTION = 100;
constexpr u32 HEN_GET_PLUGIN_ACTION_STATUS = 101;
constexpr u32 HEN_GET_RUNNING_PLUGIN_NAME = 102;
constexpr u32 HEN_GET_PLUGIN_PROCESS = 103;

constexpr u64 ACTION_TIMEOUT_NS = 30'000'000'000ULL;

struct Plugin {
    std::string name;
    u32 state{State_Stopped};
    bool on_sd{};     // one that is running can be gone from the card
    bool autostart{}; // no flags/manual.flag
};

auto PluginFile(const std::string& name, const char* file) -> std::string {
    return std::string{PLUGIN_DIR} + "/" + name + "/" + file;
}

auto ToName(const std::string& name) -> PluginName {
    PluginName out{};
    std::snprintf(out.name, sizeof(out.name), "%s", name.c_str());
    return out;
}

auto GetState(Service* hen, const std::string& name) -> u32 {
    const auto in = ToName(name);
    PluginProcess process{};
    const Result rc = serviceDispatchInOut(hen, HEN_GET_PLUGIN_PROCESS, in, process);
    if (R_FAILED(rc)) {
        log_write("[kaiHEN] state of %s: 0x%X\n", name.c_str(), rc);
        return State_Stopped;
    }
    return process.state;
}

// those on the card, and those that are running
auto ListPlugins(Service* hen) -> std::vector<Plugin> {
    std::vector<Plugin> plugins;
    const auto add = [&plugins](std::string_view name, bool on_sd) {
        if (IsPluginName(name) && std::ranges::none_of(plugins, [name](const auto& p) { return path::EqualsIC(p.name, name); })) {
            plugins.push_back({std::string{name}, State_Stopped, on_sd});
        }
    };

    fs::FsNativeSd fs;
    fs::Dir dir;
    std::vector<FsDirectoryEntry> entries;
    if (R_SUCCEEDED(fs.OpenDirectory(PLUGIN_DIR, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir)) && R_SUCCEEDED(dir.ReadAll(entries))) {
        for (const auto& e : entries) {
            const std::string_view name{e.name};
            if (e.type == FsDirEntryType_Dir) {
                const std::string folder{name};
                if (fs.FileExists(PluginFile(folder, (folder + ".nso").c_str()).c_str())) {
                    add(name, true);
                }
            } else if (path::EndsWithIC(name, ".nso")) {
                add(name.substr(0, name.size() - 4), true); // kaiHEN moves it into a folder when it starts it
            }
        }
    }
    for (u32 i = 0; i < 128; i++) {
        PluginName name{};
        if (R_FAILED(serviceDispatchInOut(hen, HEN_GET_RUNNING_PLUGIN_NAME, i, name))) {
            break;
        }
        add({name.name, strnlen(name.name, sizeof(name.name))}, false);
    }

    for (auto& p : plugins) {
        p.state = GetState(hen, p.name);
        p.autostart = p.on_sd && !fs.FileExists(PluginFile(p.name, "flags/manual.flag").c_str());
    }
    std::ranges::sort(plugins, [](const auto& a, const auto& b) { return strcasecmp(a.name.c_str(), b.name.c_str()) < 0; });
    return plugins;
}

auto StateText(const Plugin& plugin) -> std::string {
    std::string text;
    switch (plugin.state) {
        case State_Stopped: text = "Stopped"_i18n; break;
        case State_Running: text = "Running"_i18n; break;
        case State_Closing: text = "Closing"_i18n; break;
        default: text = "Unknown"_i18n; break;
    }
    if (plugin.on_sd && !plugin.autostart) {
        text += ", " + "manual start"_i18n;
    }
    return text;
}

auto SetAutostart(const std::string& name, bool enable) -> Result {
    fs::FsNativeSd fs;
    const auto flag = PluginFile(name, "flags/manual.flag");
    Result rc;
    if (enable) {
        rc = fs.DeleteFile(flag.c_str());
    } else {
        fs.CreateDirectoryRecursivelyWithPath(flag.c_str());
        rc = fs.CreateFile(flag.c_str());
    }
    if (R_FAILED(rc)) {
        log_write_error("[kaiHEN] autostart %d of %s: 0x%X", enable, flag.c_str(), rc);
    }
    return rc;
}

auto RunAction(const std::string& name, u32 action) -> Result {
    Service hen;
    R_TRY(kaihen_update::OpenHen(&hen));
    ON_SCOPE_EXIT(serviceClose(&hen));

    const ActionRequest request{ToName(name), action, 0};
    R_TRY(serviceDispatchIn(&hen, HEN_RUN_PLUGIN_ACTION, request));

    ActionStatus status{};
    const auto start = armGetSystemTick();
    do {
        R_UNLESS(armTicksToNs(armGetSystemTick() - start) < ACTION_TIMEOUT_NS, MAKERESULT(Module_Libnx, LibnxError_Timeout));
        svcSleepThread(100'000'000);
        R_TRY(serviceDispatchOut(&hen, HEN_GET_PLUGIN_ACTION_STATUS, status));
    } while (status.phase != PHASE_FINISHED);

    log_write("[kaiHEN] plugin %s action %u: stage %u result 0x%X outcome %u\n",
        name.c_str(), action, status.stage, status.result, status.outcome);
    return status.result;
}

void Act(ui::SidebarEntryTextBase* entry, std::shared_ptr<Plugin> plugin, u32 action) {
    const auto label = action == Action_Start ? "Start"_i18n :
        action == Action_Stop || action == Action_ForceStop ? "Stop"_i18n : "Restart"_i18n;
    App::Push<ui::ProgressBox>(0, label, plugin->name, [name = plugin->name, action](auto) -> Result {
        return RunAction(name, action);
    }, [entry, plugin, action](Result rc) {
        if (Service hen; R_SUCCEEDED(kaihen_update::OpenHen(&hen))) {
            plugin->state = GetState(&hen, plugin->name);
            serviceClose(&hen);
        }
        entry->SetValue(StateText(*plugin));

        if (rc == RESULT_STILL_RUNNING && (action == Action_Stop || action == Action_Restart)) {
            App::Push<ui::OptionBox>("The plugin did not close. Stop it at once?"_i18n, "No"_i18n, "Yes"_i18n, 0,
                [entry, plugin, action](auto op) {
                    if (op && *op == 1) {
                        Act(entry, plugin, action == Action_Stop ? Action_ForceStop : Action_ForceRestart);
                    }
                });
            return;
        }
        if (R_FAILED(rc)) {
            log_write_error("[kaiHEN] plugin %s action %u failed: 0x%X", plugin->name.c_str(), action, rc);
        }
        App::PushErrorBox(rc, "The plugin action failed."_i18n);
    });
}

void ShowActions(ui::SidebarEntryTextBase* entry, std::shared_ptr<Plugin> plugin) {
    ui::PopupList::Items items;
    std::vector<u32> actions; // 0: start with kaiHEN, or not
    const auto add = [&](std::string label, u32 action) {
        items.push_back(std::move(label));
        actions.push_back(action);
    };
    if (plugin->state == State_Stopped) {
        if (plugin->on_sd) {
            add("Start"_i18n, Action_Start);
        }
    } else {
        if (plugin->on_sd) {
            add("Restart"_i18n, Action_Restart);
        }
        add("Stop"_i18n, Action_Stop);
    }
    if (plugin->on_sd) {
        add(plugin->autostart ? "Do not start with kaiHEN"_i18n : "Start with kaiHEN"_i18n, 0);
    }

    if (items.empty()) {
        return; // it ran without a file on the card and is stopped now
    }

    auto popup = std::make_unique<ui::PopupList>(plugin->name, items, [entry, plugin, actions](std::optional<s64> index) {
        if (!index) {
            return;
        }
        if (const auto action = actions[*index]) {
            Act(entry, plugin, action);
        } else if (const Result rc = SetAutostart(plugin->name, !plugin->autostart); R_SUCCEEDED(rc)) {
            plugin->autostart = !plugin->autostart;
            entry->SetValue(StateText(*plugin));
        } else {
            App::PushErrorBox(rc, "Could not save the setting."_i18n);
        }
    });
    popup->SetMenuStyle(true);
    App::Push(std::move(popup));
}

void WriteSetting(const char* section, const char* key, const char* value) {
    fs::FsNativeSd().CreateDirectoryRecursivelyWithPath(CONFIG_PATH);
    if (!ini_puts(section, key, value, CONFIG_PATH)) {
        log_write_error("[kaiHEN] %s: [%s] %s=%s not saved", CONFIG_PATH, section, key, value);
        App::Notify("Could not save the setting."_i18n);
        return;
    }
    App::Notify("Reload kaiHEN or restart the console to apply it."_i18n);
}

} // namespace

auto IsSupported() -> bool {
    Service hen;
    if (R_FAILED(kaihen_update::OpenHen(&hen))) {
        return false;
    }
    ON_SCOPE_EXIT(serviceClose(&hen));
    HenStatus status{};
    return R_SUCCEEDED(serviceDispatchOut(&hen, HEN_GET_STATUS, status)) && status.protocol_version >= PROTOCOL_1_0_0;
}

void ShowSettings() {
    auto list = std::make_unique<ui::Sidebar>("kaiHEN settings"_i18n, ui::Sidebar::Side::RIGHT);
    const auto add = [&list](const std::string& title, const char* section, const char* key, bool fallback, const std::string& info) {
        return list->Add<ui::SidebarEntryBool>(title, ini_getbool(section, key, fallback, CONFIG_PATH) != 0, [section, key](bool& value) {
            WriteSetting(section, key, value ? "1" : "0");
        }, info);
    };
    // kaiHEN's LayeredFS is what adds plugin access and crash reports to games.
    // read once: Depends is asked on every frame.
    auto mods = std::make_shared<bool>(ini_getbool("layeredfs", "enabled", 1, CONFIG_PATH) != 0);
    const auto needs_mods = [mods] { return *mods; };
    list->Add<ui::SidebarEntryBool>("Game mods (LayeredFS)"_i18n, *mods, [mods](bool& value) {
        *mods = value;
        WriteSetting("layeredfs", "enabled", value ? "1" : "0");
    }, "");
    add("Plugin access to games"_i18n, "modules", "attach", true, "Plugins such as cheat tools can read and change the running game."_i18n)
        ->Depends(needs_mods, "Game mods have to be on."_i18n);
    add("kaiHEN crash reports"_i18n, "modules", "creport", true, "")
        ->Depends(needs_mods, "Game mods have to be on."_i18n);
    add("kaiHEN log file"_i18n, "log", "sd", false, "/kaihen/hen-log.txt");

    // in the order of BUTTON_NAMES
    using ui::gfx::getButton;
    const ui::SidebarEntryArray::Items buttons{
        getButton(Button::R), getButton(Button::L), getButton(Button::R2), getButton(Button::L2),
        getButton(Button::A), getButton(Button::B), getButton(Button::X), getButton(Button::Y),
        getButton(Button::UP), getButton(Button::DOWN), getButton(Button::LEFT), getButton(Button::RIGHT),
        getButton(Button::START), getButton(Button::SELECT), getButton(Button::L3), getButton(Button::R3),
    };
    char name[16]{};
    ini_gets("hbloader", "override_key", BUTTON_NAMES[0], name, sizeof(name), CONFIG_PATH);
    list->Add<ui::SidebarEntryArray>("Homebrew menu button"_i18n, buttons, [](s64& index) {
        WriteSetting("hbloader", "override_key", BUTTON_NAMES[index]);
    }, ButtonIndex(name), "Hold this button while a game starts to open the homebrew menu."_i18n);

    App::Push(std::move(list));
}

void ShowPlugins() {
    Service hen;
    if (const Result rc = kaihen_update::OpenHen(&hen); R_FAILED(rc)) {
        App::PushErrorBox(rc, "The plugin action failed."_i18n);
        return;
    }
    auto plugins = ListPlugins(&hen);
    serviceClose(&hen);
    if (plugins.empty()) {
        App::Notify("There are no plugins in /kaihen/plugins."_i18n);
        return;
    }

    auto list = std::make_unique<ui::Sidebar>("kaiHEN plugins"_i18n, ui::Sidebar::Side::RIGHT);
    for (auto& p : plugins) {
        auto plugin = std::make_shared<Plugin>(std::move(p));
        auto* entry = list->Add<ui::SidebarEntryTextBase>(plugin->name, StateText(*plugin), [](){}, "");
        entry->SetCallback([entry, plugin]() { ShowActions(entry, plugin); });
    }
    App::Push(std::move(list));
}

} // namespace sphaira::kaihen_plugins
