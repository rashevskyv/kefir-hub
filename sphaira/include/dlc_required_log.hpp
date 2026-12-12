#pragma once

// /config/kefir/dlc_required.txt: the game version a DLC asked for before the Hub lowered it to the
// installed one ("Reset required version"). One line "<DLC id, 16 hex>=<version>". The first value
// stays: a second reset must not hide what the DLC really asked for.
// Pure logic, host-tested in tests/test_dlc_required_log.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

namespace sphaira::dlc_required {

inline constexpr const char* LOG_PATH = "/config/kefir/dlc_required.txt";

// `text` with the line for `id` added; unchanged when that DLC has a line already.
inline auto AddOriginal(std::string text, std::uint64_t id, std::uint32_t original) -> std::string {
    char line[48]{};
    std::snprintf(line, sizeof(line), "%016llX=", static_cast<unsigned long long>(id));
    const std::string key{line};
    if (text.starts_with(key) || text.find("\n" + key) != std::string::npos) {
        return text;
    }
    if (!text.empty() && text.back() != '\n') {
        text += '\n';
    }
    return text + key + std::to_string(original) + "\n";
}

// reads `path`, adds the line, writes it back (only when something was added). Best effort: the reset
// goes on when the file can not be written.
inline void Remember(const char* path, std::uint64_t id, std::uint32_t original) {
    std::string text;
    if (FILE* f = std::fopen(path, "rb")) {
        char buf[512];
        std::size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
            text.append(buf, n);
        }
        std::fclose(f);
    }
    const auto next = AddOriginal(text, id, original);
    if (next == text) {
        return;
    }
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path{path}.parent_path(), ec);
    if (FILE* f = std::fopen(path, "wb")) {
        std::fwrite(next.data(), 1, next.size(), f);
        std::fclose(f);
    }
}

} // namespace sphaira::dlc_required
