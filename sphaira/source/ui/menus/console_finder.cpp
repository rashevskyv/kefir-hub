#include "ui/menus/console_finder.hpp"
#include "ui/menus/console_files_transfer.hpp"
#include "ui/menus/install_share.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"

#include "app.hpp"
#include "console_find.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "net.hpp"
#include "swkbd.hpp"
#include "utils/ownfoil_discovery.hpp"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <switch.h>
#include <vector>
#include <yyjson.h>

namespace sphaira::ui::menu {
namespace {

static_assert(console_find::ASK_PORT == NXLINK_SERVER_PORT && console_find::ANSWER_PORT == NXLINK_CLIENT_PORT);

Result Search(ProgressBox* pbox, const ConsoleProbe& probe, std::vector<ConsoleOffer>& out) {
    const auto targets = ownfoil::discovery::BroadcastTargets();
    u32 own{};
    nifmGetCurrentIpAddress(&own);
    const auto stop = [pbox] { return pbox->ShouldExit(); };
    while (!stop()) {
        // the round after the first hit is for a second console that offers something at the same time
        const bool last = !out.empty();
        for (const auto& address : console_find::AskHubs(targets, own, 700, stop)) {
            if (stop() || std::ranges::find(out, address, &ConsoleOffer::address) != out.end()) {
                continue;
            }
            ConsoleOffer offer{address};
            if (probe(pbox, offer)) {
                log_write("[FIND] %s offers %s\n", address.c_str(), offer.what.c_str());
                out.push_back(std::move(offer));
            }
        }
        if (last) {
            break;
        }
    }
    return pbox->ShouldExitResult();
}

auto GetJson(ProgressBox* pbox, const std::string& url) -> yyjson_doc* {
    curl::Api api;
    api.SetOption(curl::Url{url});
    api.SetOption(curl::Timeout{2, 5});
    api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
    const auto res = curl::ToMemory(api);
    return res.success && res.code == 200 && !res.data.empty()
        ? yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0) : nullptr;
}

// the Hub's web server takes port 80, or the first free one of 8080-8090.
bool ProbeShare(ProgressBox* pbox, ConsoleShare kind, ConsoleOffer& offer) {
    for (u16 port = 80; port <= 8090; port = port == 80 ? 8080 : port + 1) {
        if (pbox->ShouldExit()) {
            return false;
        }
        if (!console_find::PortOpen(offer.address, port, 300)) {
            continue;
        }
        offer.where = "http://" + offer.address + (port == 80 ? "" : ":" + std::to_string(port));
        if (kind == ConsoleShare::Anything) {
            auto* doc = GetJson(pbox, offer.where + "/list");
            ON_SCOPE_EXIT(yyjson_doc_free(doc));
            if (yyjson_is_arr(yyjson_obj_get(yyjson_doc_get_root(doc), "entries"))) {
                return true;
            }
            continue;
        }
        auto* doc = GetJson(pbox, offer.where + "/games");
        ON_SCOPE_EXIT(yyjson_doc_free(doc));
        auto* games = yyjson_obj_get(yyjson_doc_get_root(doc), "games");
        if (const auto count = yyjson_arr_size(games)) {
            const char* name = yyjson_get_str(yyjson_obj_get(yyjson_arr_get_first(games), "name"));
            offer.what = count == 1 && name ? name : "Games: "_i18n + std::to_string(count);
            return true;
        }
        if (const auto count = yyjson_is_arr(games) ? console_files::CountOffered(pbox, offer.where) : 0) {
            offer.what = "Files: "_i18n + std::to_string(count);
            return true;
        }
    }
    return false;
}

// the address typed by hand: for a console that the search does not see (an old Hub, a router that keeps
// the consoles apart).
void ConnectTyped(std::function<void(const std::string& base_url)> on_connected) {
    u32 ip{};
    std::string initial_prefix;
    if (R_SUCCEEDED(nifmGetCurrentIpAddress(&ip)) && ip != 0) {
        char prefix[32]{};
        std::snprintf(prefix, sizeof(prefix), "%u.%u.%u.",
            ip & 0xFF, (ip >> 8) & 0xFF, (ip >> 16) & 0xFF);
        initial_prefix = prefix;
    }

    std::string input;
    if (R_FAILED(swkbd::ShowText(input, "Enter sending console IP address"_i18n.c_str(),
            initial_prefix.empty() ? nullptr : initial_prefix.c_str())) || input.empty()) {
        return;
    }
    while (!input.empty() && (input.front() == ' ' || input.front() == '\t' || input.front() == '\r' || input.front() == '\n')) {
        input.erase(input.begin());
    }
    while (!input.empty() && (input.back() == ' ' || input.back() == '\t' || input.back() == '\r' || input.back() == '\n')) {
        input.pop_back();
    }
    if (input.empty()) {
        return;
    }

    auto responding_url = std::make_shared<std::string>();
    auto probed_ok = std::make_shared<bool>(false);

    App::Push<ProgressBox>(
        0,
        "Testing Connection..."_i18n,
        input,
        [input, responding_url, probed_ok](auto pbox) -> Result {
            std::string base_input = input;
            while (!base_input.empty() && (base_input.back() == '/' || base_input.back() == '\\')) {
                base_input.pop_back();
            }

            std::vector<std::string> candidate_urls;
            if (base_input.rfind("http://", 0) == 0 || base_input.rfind("https://", 0) == 0) {
                candidate_urls.push_back(base_input);
            } else if (base_input.find(':') != std::string::npos) {
                candidate_urls.push_back("http://" + base_input);
            } else {
                candidate_urls.push_back("http://" + base_input);
                for (u16 port = 8080; port <= 8090; ++port) {
                    candidate_urls.push_back("http://" + base_input + ":" + std::to_string(port));
                }
            }

            for (const auto& url : candidate_urls) {
                if (pbox->ShouldExit()) {
                    return pbox->ShouldExitResult();
                }
                pbox->SetTransfer(url);
                curl::Api api;
                api.SetOption(curl::Url{url + "/list"});
                api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) {
                    return !pbox->ShouldExit();
                }});
                const auto res = curl::ToMemory(api);
                if (pbox->ShouldExit()) {
                    return pbox->ShouldExitResult();
                }
                if (res.success && res.code == 200 && !res.data.empty()) {
                    yyjson_doc* doc = yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0);
                    if (doc) {
                        yyjson_val* root = yyjson_doc_get_root(doc);
                        if (yyjson_is_obj(root)) {
                            yyjson_val* entries = yyjson_obj_get(root, "entries");
                            if (yyjson_is_arr(entries)) {
                                *responding_url = url;
                                *probed_ok = true;
                                yyjson_doc_free(doc);
                                break;
                            }
                        }
                        yyjson_doc_free(doc);
                    }
                }
            }

            return (*probed_ok && !responding_url->empty()) ? Result{0} : static_cast<Result>(Result_FsEmpty);
        },
        [responding_url, probed_ok, on_connected](Result rc) {
            if (rc == Result_TransferCancelled) {
                return;
            }
            if (!*probed_ok || responding_url->empty()) {
                App::Push<OptionBox>(
                    "The connection to the other console was lost or refused. Check that both consoles are on the same Wi-Fi, keep the Hub open on both, and try again."_i18n
                        + "\n\n" + "The Send window must be open on the other console."_i18n,
                    "OK"_i18n
                );
                return;
            }
            if (on_connected) {
                on_connected(*responding_url);
            }
        }
    );
}

} // namespace

void FindConsole(ConsoleProbe probe, std::function<void(const ConsoleOffer&)> chosen, std::function<void()> by_address) {
    struct State {
        std::vector<ConsoleOffer> found;
        bool typed{};
    };
    auto s = std::make_shared<State>();
    auto box = std::make_unique<ProgressBox>(0, "Looking for the other console..."_i18n, "The Send window must be open on the other console."_i18n,
        [s, probe = std::move(probe)](ProgressBox* pbox) -> Result {
            return Search(pbox, probe, s->found);
        }, [s, chosen = std::move(chosen), by_address = std::move(by_address)](Result rc) {
            if (s->typed) {
                by_address();
                return;
            }
            if (R_FAILED(rc) || s->found.empty()) {
                return; // B
            }
            if (s->found.size() == 1) {
                chosen(s->found.front());
                return;
            }
            PopupList::Items items;
            std::vector<std::string> addresses;
            for (const auto& offer : s->found) {
                items.push_back(offer.what.empty() ? offer.address : offer.what);
                addresses.push_back(offer.address);
            }
            items.push_back("Enter an address"_i18n);
            addresses.emplace_back();
            auto list = std::make_unique<PopupList>("What to receive?"_i18n + " · " + "Consoles found: "_i18n + std::to_string(s->found.size()),
                std::move(items), [s, chosen, by_address](auto op_index) {
                if (op_index && *op_index < static_cast<s64>(s->found.size())) {
                    chosen(s->found[*op_index]);
                } else if (op_index) {
                    by_address();
                }
            });
            list->SetMenuStyle(true).SetDescriptions(std::move(addresses));
            App::Push(std::move(list));
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    box->SetCancelWithoutConfirm(true);
    box->SetAction(Button::X, Action{"Enter an address"_i18n, [s, raw = box.get()] {
        s->typed = true;
        raw->RequestExit();
    }});
    App::Push(std::move(box));
}

void AskConsoleLink(const std::string& what, std::function<void()> wifi, std::function<void()> cable, std::function<void()> back) {
    if (!cable) {
        wifi();
        return;
    }
    PopupList::Items items{"Wi-Fi (same network)"_i18n, "USB cable"_i18n};
    auto list = std::make_unique<PopupList>("How is the other console connected?"_i18n + (what.empty() ? "" : " · " + what), std::move(items),
        [wifi = std::move(wifi), cable = std::move(cable)](auto op_index) {
            if (op_index) {
                *op_index ? cable() : wifi();
            }
        });
    list->SetOnCancel(std::move(back));
    App::Push(std::move(list));
}

void ConnectConsoleTransfer(std::function<void(const std::string& base_url)> on_connected, ConsoleShare kind) {
#if DOCS_DEMO
    // docs screenshots: the fictional sending console is taken as found; its replies are http fixtures
    // (demo_http.cpp).
    on_connected("http://192.168.0.51:8080");
    return;
#endif
    net::RequireConnection([on_connected = std::move(on_connected), kind] {
        FindConsole([kind](ProgressBox* pbox, ConsoleOffer& offer) { return ProbeShare(pbox, kind, offer); },
            [on_connected](const ConsoleOffer& offer) { on_connected(offer.where); },
            [on_connected] { ConnectTyped(on_connected); });
    });
}

} // namespace sphaira::ui::menu
