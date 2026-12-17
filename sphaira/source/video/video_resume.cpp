#include "video_resume_store.hpp"
#include "defines.hpp"

#include <cstdio>
#include <ctime>

namespace sphaira::video_resume {
namespace {

constexpr const char* FILE_PATH = "/config/kefir/video_resume.txt";

Mutex g_mutex{};
std::vector<Entry> g_list;
bool g_loaded{};

// g_mutex held
void Load() {
    if (g_loaded) {
        return;
    }
    g_loaded = true;
    std::string data;
    if (const auto f = std::fopen(FILE_PATH, "rb")) {
        char buf[4096];
        size_t got;
        while ((got = std::fread(buf, 1, sizeof(buf), f)) > 0) {
            data.append(buf, got);
        }
        std::fclose(f);
    }
    g_list = Parse(data);
}

} // namespace

auto Lookup(std::string_view path) -> std::optional<Entry> {
    SCOPED_MUTEX(&g_mutex);
    Load();
    if (const auto e = Find(g_list, path)) {
        return *e;
    }
    return std::nullopt;
}

void Remember(const std::string& path, double position, double duration) {
    SCOPED_MUTEX(&g_mutex);
    Load();
    Update(g_list, {path, position, duration, static_cast<uint64_t>(std::time(nullptr))});
    if (const auto f = std::fopen(FILE_PATH, "wb")) {
        const auto text = Serialize(g_list);
        std::fwrite(text.data(), 1, text.size(), f);
        std::fclose(f);
    }
}

} // namespace sphaira::video_resume
