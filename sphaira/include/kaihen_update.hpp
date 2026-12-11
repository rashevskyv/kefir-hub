#pragma once

// kaiHEN (Switch 2 homebrew enabler, github.com/ouncebrew/kaihen) on the microSD card: at the Hub's start the
// newest release is compared with sdmc:/kaihen/system.json and, when newer, the Hub offers to put its sdcard/
// folder on the card. kaiHEN does not say how it was started, so the user decides: an exploit tool that copies
// kaiHEN to the card by itself needs its own update instead.

#include <cctype>
#include <functional>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::kaihen_update {

inline constexpr const char* REPO = "ouncebrew/kaihen";
inline constexpr const char* HEN_PATH = "/kaihen/bin/hen/main";   // kaiHEN is on the card
inline constexpr const char* SYSTEM_JSON = "/kaihen/system.json"; // its "version" is the release tag
inline constexpr const char* SKIP_PATH = "/config/kefir/kaihen_skip.txt";

// Where a release zip entry goes on the card: only sdcard/<path> entries, at /<path>. When the Hub itself is
// /hbmenu.nro, kaiHEN's hbmenu goes to /switch/hbmenu.nro, where the Hub keeps the hbmenu it replaced.
inline auto MapEntry(std::string_view entry, bool hub_is_hbmenu) -> std::optional<std::string> {
    constexpr std::string_view PREFIX{"sdcard/"};
    if (!entry.starts_with(PREFIX) || entry.ends_with('/') || entry.find('\\') != std::string_view::npos) {
        return std::nullopt;
    }
    const auto rel = entry.substr(PREFIX.size());
    if (rel.empty() || rel == ".." || rel.starts_with("../") || rel.find("/../") != std::string_view::npos ||
        rel.ends_with("/..")) {
        return std::nullopt;
    }
    if (hub_is_hbmenu && rel == "hbmenu.nro") {
        return std::string{"/switch/hbmenu.nro"};
    }
    return "/" + std::string{rel};
}

// The zip's SHA-256 from the release text ("SHA-256: <64 hex>"), lower case; empty when it is not there.
inline auto Sha256FromBody(std::string_view body) -> std::string {
    constexpr std::string_view KEY{"SHA-256:"};
    const auto pos = body.rfind(KEY);
    if (pos == std::string_view::npos) {
        return {};
    }
    auto p = pos + KEY.size();
    while (p < body.size() && (body[p] == ' ' || body[p] == '`')) {
        ++p;
    }
    std::string out;
    while (p < body.size() && std::isxdigit(static_cast<unsigned char>(body[p]))) {
        out += static_cast<char>(std::tolower(static_cast<unsigned char>(body[p++])));
    }
    return out.size() == 64 ? out : std::string{};
}

// A build the Hub can install: a GitHub repository whose releases have the official zip layout.
struct Build {
    std::string repo;        // "owner/name"
    std::string description;
};

inline constexpr const char* REPO_PATH = "/config/kefir/kaihen_repo.txt";   // the repo the Hub installed last
inline constexpr const char* FORKS_PATH = "/config/kefir/kaihen_forks.txt"; // the user's own: "owner/name<TAB>description"

// "https://github.com/owner/name[.git][/anything]" or "owner/name"
inline auto ParseRepo(std::string_view link) -> std::optional<std::string> {
    while (!link.empty() && (link.back() == ' ' || link.back() == '/' || link.back() == '\r' || link.back() == '\n')) {
        link.remove_suffix(1);
    }
    while (!link.empty() && link.front() == ' ') {
        link.remove_prefix(1);
    }
    const bool had_scheme = link.starts_with("https://") || link.starts_with("http://");
    if (had_scheme) {
        link.remove_prefix(link.find("//") + 2);
    }
    const bool had_host = link.starts_with("github.com/");
    if (had_host) {
        link.remove_prefix(11);
    } else if (had_scheme) {
        return std::nullopt; // another site
    }
    const auto slash = link.find('/');
    if (slash == std::string_view::npos) {
        return std::nullopt;
    }
    const auto owner = link.substr(0, slash);
    auto name = link.substr(slash + 1);
    if (const auto more = name.find('/'); more != std::string_view::npos) {
        if (!had_host) {
            return std::nullopt;
        }
        name = name.substr(0, more);
    }
    if (name.ends_with(".git")) {
        name.remove_suffix(4);
    }
    const auto ok = [](std::string_view s) {
        if (s.empty() || s == "." || s == "..") {
            return false;
        }
        for (const char c : s) {
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_' && c != '.') {
                return false;
            }
        }
        return true;
    };
    if (!ok(owner) || !ok(name)) {
        return std::nullopt;
    }
    return std::string{owner} + "/" + std::string{name};
}

// the lines of FORKS_PATH; a line whose repo does not parse is dropped (the file may be edited on a PC)
inline auto ParseForks(std::string_view text) -> std::vector<Build> {
    std::vector<Build> out;
    while (!text.empty()) {
        const auto nl = text.find('\n');
        const auto line = text.substr(0, nl);
        text = nl == std::string_view::npos ? std::string_view{} : text.substr(nl + 1);
        const auto tab = line.find('\t');
        if (const auto repo = ParseRepo(line.substr(0, tab))) {
            auto description = tab == std::string_view::npos ? std::string{} : std::string{line.substr(tab + 1)};
            while (!description.empty() && description.back() == '\r') {
                description.pop_back();
            }
            out.push_back({*repo, std::move(description)});
        }
    }
    return out;
}

// SKIP_PATH holds the tag for the official repo (as before the forks) and "repo@tag" for a fork
inline auto SkipKey(std::string_view repo, std::string_view tag) -> std::string {
    return repo == REPO ? std::string{tag} : std::string{repo} + "@" + std::string{tag};
}

#ifdef __SWITCH__
// Looks for a newer kaiHEN in the background and offers it; nothing when kaiHEN is not on the card.
void Check();
auto SelectedRepo() -> std::string;     // the build on the card, as far as the Hub knows; the official one by default
auto InstalledVersion() -> std::string; // system.json's version, "?" when it is not there
void InstallFrom(const std::string& repo); // the user chose this build: ask, then put its newest release on the card
auto Builds() -> std::vector<Build>;    // the known ones, then the user's own
void AddFork(std::stop_token token, const std::function<void()>& done); // done is not called after token stops
void RemoveFork(const std::function<void()>& done);

// kaihen_reload.cpp: replace the running kaiHEN with the one on the card, without a console restart
auto HenCanReload() -> bool; // the running one can
auto CanReload() -> bool;    // and the one on the card can be reloaded into
void Reload();               // the Hub closes to the HOME Menu afterwards
#endif

} // namespace sphaira::kaihen_update
