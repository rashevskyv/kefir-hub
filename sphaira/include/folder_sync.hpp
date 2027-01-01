#pragma once

// Folder sync: a folder of a GitHub repository kept on the card ("Updater -> Apps -> Options -> Add folder sync").
// The pure part: the link, the paths and the plan of one sync. libnx-free, tests/test_folder_sync.cpp runs it on the host.
// The list file is a JSON array a PC can edit: [{"name","repo","branch","remote_dir","local_dir"}].

#include "sd_name.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::folder_sync {

struct Entry {
    std::string name;       // shown in the Apps tab
    std::string repo;       // owner/name on github.com
    std::string branch;
    std::string remote_dir; // a folder of the repo, no slash at the ends; empty: the whole repo
    std::string local_dir;  // on the card, "/switch/x"
};

inline constexpr std::string_view LIST_PATH = "/config/kefir/folder_sync.json";
inline constexpr std::string_view STATE_DIR = "/config/kefir/folder_sync"; // one manifest per entry
// a mod ships its own file here (one entry or an array); the Hub moves it into the list
inline constexpr std::string_view DROP_DIR = "/config/kefir/folder_sync.d";

// equal when only the letter case differs: a FAT path and a GitHub owner/name are the same then
inline auto SameText(std::string_view a, std::string_view b) -> bool {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) {
        return std::tolower(x) == std::tolower(y);
    });
}

// false when the list already keeps that folder of that repo in that card folder, whatever its name
inline auto AddNew(std::vector<Entry>& list, const Entry& entry) -> bool {
    for (const auto& e : list) {
        // remote_dir is a path in git: there the case counts
        if (SameText(e.repo, entry.repo) && e.remote_dir == entry.remote_dir && SameText(e.local_dir, entry.local_dir)) {
            return false;
        }
    }
    list.push_back(entry);
    return true;
}

inline auto Segments(std::string_view path) -> std::vector<std::string> {
    std::vector<std::string> out;
    size_t pos = 0;
    while (pos <= path.size()) {
        auto next = path.find('/', pos);
        if (next == std::string_view::npos) {
            next = path.size();
        }
        if (next > pos) {
            out.emplace_back(path.substr(pos, next - pos));
        }
        pos = next + 1;
    }
    return out;
}

// a path that stays inside its folder: no "..", no ".", no backslash or colon, not empty
inline auto SafeRelPath(std::string_view path) -> bool {
    if (path.empty() || path.find_first_of("\\:") != std::string_view::npos) {
        return false;
    }
    for (const auto& s : Segments(path)) {
        if (s == "." || s == "..") {
            return false;
        }
    }
    return !Segments(path).empty();
}

// the console's own folders: a sync of mods or translations never writes below them (FAT: any letter case)
inline auto ProtectedTopDir(std::string_view name) -> bool {
    // FAT drops a trailing dot or space, and a short name (NINTEN~1) is the same folder: refuse both
    while (!name.empty() && (name.back() == '.' || name.back() == ' ')) {
        name.remove_suffix(1);
    }
    if (name.find('~') != std::string_view::npos) {
        return true;
    }
    for (const std::string_view p : {"nintendo", "emummc", "bootloader"}) {
        if (name.size() == p.size() && std::equal(name.begin(), name.end(), p.begin(), [](char a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) == b;
            })) {
            return true;
        }
    }
    return false;
}

// "sdmc:/switch/x/" -> "/switch/x"; empty when it is not a folder below the root or is below a protected one
inline auto CleanLocalDir(std::string_view dir) -> std::string {
    if (dir.starts_with("sdmc:")) {
        dir.remove_prefix(5);
    }
    if (!SafeRelPath(dir)) {
        return {};
    }
    std::string out;
    for (const auto& s : Segments(dir)) {
        if (out.empty() && ProtectedTopDir(s)) {
            return {};
        }
        out += "/" + s;
    }
    return out;
}

inline auto Join(const std::vector<std::string>& v, size_t from, size_t to) -> std::string {
    std::string out;
    for (size_t i = from; i < to && i < v.size(); i++) {
        out += (out.empty() ? "" : "/") + v[i];
    }
    return out;
}

// "https://github.com/owner/repo/tree/main/files/content" -> repo, branch "main", remote_dir "files/content".
// A branch name with a slash is not told from a folder: the first segment is the branch.
// "https://github.com/owner/repo" or "owner/repo" gives the default branch "main" and the whole repo.
inline auto ParseLink(std::string_view link) -> std::optional<Entry> {
    while (!link.empty() && (link.back() == ' ' || link.back() == '\n' || link.back() == '/')) {
        link.remove_suffix(1);
    }
    while (!link.empty() && link.front() == ' ') {
        link.remove_prefix(1);
    }
    for (const std::string_view prefix : {"https://github.com/", "http://github.com/", "github.com/"}) {
        if (link.starts_with(prefix)) {
            link.remove_prefix(prefix.size());
            break;
        }
    }
    if (link.find_first_of("?#:\\") != std::string_view::npos) {
        return std::nullopt;
    }
    const auto seg = Segments(link);
    if (seg.size() < 2) {
        return std::nullopt;
    }
    Entry e;
    e.repo = seg[0] + "/" + seg[1];
    e.name = seg[1]; // the repository's name, whatever folder of it is kept
    e.branch = "main";
    std::string folder = seg[1];
    if (seg.size() > 2) {
        if (seg[2] != "tree" || seg.size() < 4) {
            return std::nullopt; // /blob/, /releases/... are not folders
        }
        e.branch = seg[3];
        e.remote_dir = Join(seg, 4, seg.size());
        if (!e.remote_dir.empty() && !SafeRelPath(e.remote_dir)) {
            return std::nullopt;
        }
        if (!e.remote_dir.empty()) {
            folder = seg.back();
        }
    }
    e.local_dir = "/switch/" + folder;
    return e;
}

// the link ParseLink reads back as this entry's repo, branch and remote folder
inline auto EntryLink(const Entry& e) -> std::string {
    auto link = "https://github.com/" + e.repo;
    if (!e.remote_dir.empty() || e.branch != "main") {
        link += "/tree/" + e.branch;
        if (!e.remote_dir.empty()) {
            link += "/" + e.remote_dir;
        }
    }
    return link;
}

// a path segment for a URL: the bytes outside A-Za-z0-9-._~ become %XX ('/' stays)
inline auto UrlEncodePath(std::string_view path) -> std::string {
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    for (const unsigned char c : path) {
        if (std::isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~' || c == '/') {
            out += static_cast<char>(c);
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

// the newest commit that touched the folder: its sha is the version of the folder
inline auto CommitsUrl(const Entry& e) -> std::string {
    auto url = "https://api.github.com/repos/" + e.repo + "/commits?per_page=1&sha=" + UrlEncodePath(e.branch);
    if (!e.remote_dir.empty()) {
        url += "&path=" + UrlEncodePath(e.remote_dir);
    }
    return url;
}

inline auto TreeUrl(const Entry& e, const std::string& commit) -> std::string {
    return "https://api.github.com/repos/" + e.repo + "/git/trees/" + commit + "?recursive=1";
}

// the files are fetched at the commit, not at the branch: a push between the check and the download changes nothing
inline auto RawUrl(const Entry& e, const std::string& commit, const std::string& repo_path) -> std::string {
    return "https://raw.githubusercontent.com/" + e.repo + "/" + commit + "/" + UrlEncodePath(repo_path);
}

inline auto ShortSha(const std::string& sha) -> std::string {
    return sha.substr(0, 7);
}

struct TreeFile {
    std::string path; // in the repo
    std::string sha;  // the blob
    std::int64_t size = -1; // bytes; -1: the answer did not say
};

// git names a blob by the SHA-1 of this text and the content after it
inline auto BlobHeader(std::int64_t size) -> std::string {
    return "blob " + std::to_string(size) + '\0';
}

// is the file on the card that blob. card_size: -1 when there is no file. hash: the SHA-1 of BlobHeader and the card file,
// empty when it could not be read; it is asked only for a file of the right size.
inline auto SameBlob(const TreeFile& f, std::int64_t card_size, const std::function<std::string()>& hash) -> bool {
    return f.size >= 0 && card_size == f.size && hash() == f.sha;
}

using Manifest = std::map<std::string, std::string>; // path below remote_dir -> blob sha

struct Plan {
    std::vector<TreeFile> fetch;      // path below remote_dir; not downloaded when the card has the same blob (SameBlob)
    std::vector<std::string> remove;  // in the old manifest, gone from the repo
    Manifest next;                    // the manifest when every fetch is done
};

// tree: the blobs of the repo. old: what the last sync wrote. exists: is that file on the card.
// A file is fetched when it is new, changed or gone from the card. Only a file the last sync wrote is ever removed.
inline auto MakePlan(const std::vector<TreeFile>& tree, const std::string& remote_dir, const Manifest& old,
                     const std::function<bool(const std::string&)>& exists) -> Plan {
    Plan plan;
    const auto prefix = remote_dir.empty() ? std::string{} : remote_dir + "/";
    for (const auto& f : tree) {
        if (!f.path.starts_with(prefix)) {
            continue;
        }
        const auto rel = f.path.substr(prefix.size());
        if (!SafeRelPath(rel)) {
            continue; // a path that could leave the folder is not ours to write
        }
        plan.next[rel] = f.sha;
        const auto it = old.find(rel);
        if (it == old.end() || it->second != f.sha || !exists(rel)) {
            plan.fetch.push_back({rel, f.sha, f.size});
        }
    }
    for (const auto& [rel, sha] : old) {
        if (!plan.next.contains(rel)) {
            plan.remove.push_back(rel);
        }
    }
    return plan;
}

// the manifest of a sync that stopped after the first `done` files of plan.fetch: the next run goes on from it.
// A file that was not reached keeps its old line, because only a file of a manifest is ever removed.
inline auto StoppedManifest(Manifest old, const Plan& plan, size_t done) -> Manifest {
    for (size_t i = 0; i < done && i < plan.fetch.size(); i++) {
        old[plan.fetch[i].path] = plan.fetch[i].sha;
    }
    return old;
}

inline auto JsonEscape(std::string_view s) -> std::string {
    std::string out;
    for (const char c : s) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (static_cast<unsigned char>(c) < 0x20) {
            out += ' ';
        } else {
            out += c;
        }
    }
    return out;
}

inline auto EntriesToJson(const std::vector<Entry>& entries) -> std::string {
    std::string out = "[";
    for (size_t i = 0; i < entries.size(); i++) {
        const auto& e = entries[i];
        out += std::string(i ? ",\n" : "\n") + "  {\"name\": \"" + JsonEscape(e.name) + "\", \"repo\": \"" + JsonEscape(e.repo) +
            "\", \"branch\": \"" + JsonEscape(e.branch) + "\", \"remote_dir\": \"" + JsonEscape(e.remote_dir) +
            "\", \"local_dir\": \"" + JsonEscape(e.local_dir) + "\"}";
    }
    return out + "\n]\n";
}

inline auto ManifestToJson(const std::string& commit, const Manifest& files) -> std::string {
    std::string out = "{\"commit\": \"" + JsonEscape(commit) + "\", \"files\": {";
    bool first = true;
    for (const auto& [path, sha] : files) {
        out += std::string(first ? "\n" : ",\n") + "  \"" + JsonEscape(path) + "\": \"" + JsonEscape(sha) + "\"";
        first = false;
    }
    return out + "\n}}\n";
}

inline auto PathSafeName(std::string out) -> std::string {
    for (auto& c : out) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') {
            c = '_';
        }
    }
    return out;
}

// tells apart names that PathSafeName turns into the same text
using sd_name::ShortHash;

// the file name of an entry's manifest: repo, remote folder, name and the local folder, without anything a
// path would not take, cut to fit a FAT name, and a hash of the raw text. The local folder is in it: two entries
// of one repo for two folders keep two manifests.
inline auto StateName(const Entry& e) -> std::string {
    const auto raw = e.repo + "_" + e.remote_dir + "_" + e.name + "_" + e.local_dir;
    return PathSafeName(raw).substr(0, 120) + "_" + ShortHash(raw);
}

// the name before v0.14.604 (no local folder): its file is moved to the new name once, at load
inline auto LegacyStateName(const Entry& e) -> std::string {
    return PathSafeName(e.repo + "_" + e.remote_dir + "_" + e.name);
}

} // namespace sphaira::folder_sync
