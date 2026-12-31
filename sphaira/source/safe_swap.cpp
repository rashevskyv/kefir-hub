#include "safe_swap.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <vector>

namespace sphaira::safe_swap {

namespace {

auto Exists(const std::string& p) -> bool {
    struct stat st{};
    return stat(p.c_str(), &st) == 0;
}

auto IsDir(const std::string& p) -> bool {
    struct stat st{};
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

auto EndsWith(const std::string& s, const char* suffix) -> bool {
    const auto n = std::strlen(suffix);
    return s.size() > n && s.compare(s.size() - n, n, suffix) == 0;
}

} // namespace

auto Swap(const std::string& dest, const std::string& next, const Discard& discard) -> bool {
    const auto old = dest + OLD_SUFFIX;
    if (Exists(old)) {
        // left by an earlier cut: when dest is gone it is the only original, so it goes back first
        if (!Exists(dest)) {
            std::rename(old.c_str(), dest.c_str());
        } else {
            discard(old);
        }
    }

    // no stat() here: fsdev stat() opens a file for its size, so a file that someone writes "does not
    // exist" for it, and the move then failed with "already exists" (issue 63). The rename tells both.
    const bool had = std::rename(dest.c_str(), old.c_str()) == 0;
    if (!had && errno != ENOENT) {
        return false;
    }
    if (std::rename(next.c_str(), dest.c_str()) != 0) {
        if (had) {
            std::rename(old.c_str(), dest.c_str());
        }
        return false;
    }
    if (had) {
        discard(old);
    }
    return true;
}

auto Sweep(const std::string& dir, int depth, const Discard& discard) -> std::size_t {
    // names first: the folder must not change while it is read
    std::vector<std::string> names;
    if (auto* d = opendir(dir.c_str())) {
        while (auto* ent = readdir(d)) {
            if (std::strcmp(ent->d_name, ".") && std::strcmp(ent->d_name, "..")) {
                names.emplace_back(ent->d_name);
            }
        }
        closedir(d);
    }

    std::size_t handled = 0;
    const auto base_dir = dir == "/" ? std::string{} : dir;
    for (const auto& name : names) {
        const auto path = base_dir + "/" + name;
        if (EndsWith(name, OLD_SUFFIX)) {
            const auto original = path.substr(0, path.size() - std::strlen(OLD_SUFFIX));
            if (Exists(original)) {
                discard(path);
            } else {
                std::rename(path.c_str(), original.c_str());
            }
            handled++;
        } else if (EndsWith(name, NEW_SUFFIX)) {
            discard(path);
            handled++;
        } else if (depth > 0 && IsDir(path)) {
            handled += Sweep(path, depth - 1, discard);
        }
    }
    return handled;
}

} // namespace sphaira::safe_swap
