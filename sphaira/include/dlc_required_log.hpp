#pragma once

// /config/kefir/dlc_required.txt: the game version a DLC asked for before the Hub lowered it to the
// installed one ("Reset required version"). One line "<DLC id, 16 hex>=<version>". The first value
// stays: a second reset must not hide what the DLC really asked for. The DLC's own menu puts the
// value back ("Restore required version") and the line goes.
// Pure logic, host-tested in tests/test_dlc_required_log.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

namespace sphaira::dlc_required {

inline constexpr const char* LOG_PATH = "/config/kefir/dlc_required.txt";

inline auto Key(std::uint64_t id) -> std::string {
    char line[48]{};
    std::snprintf(line, sizeof(line), "%016llX=", static_cast<unsigned long long>(id));
    return line;
}

// start of the line for `id`, or npos
inline auto FindLine(const std::string& text, std::uint64_t id) -> std::size_t {
    const auto key = Key(id);
    if (text.starts_with(key)) {
        return 0;
    }
    const auto at = text.find("\n" + key);
    return at == std::string::npos ? at : at + 1;
}

// `text` with the line for `id` added; unchanged when that DLC has a line already.
inline auto AddOriginal(std::string text, std::uint64_t id, std::uint32_t original) -> std::string {
    if (FindLine(text, id) != std::string::npos) {
        return text;
    }
    if (!text.empty() && text.back() != '\n') {
        text += '\n';
    }
    return text + Key(id) + std::to_string(original) + "\n";
}

inline auto FindOriginal(const std::string& text, std::uint64_t id) -> std::optional<std::uint32_t> {
    const auto at = FindLine(text, id);
    if (at == std::string::npos) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(std::strtoul(text.c_str() + at + Key(id).size(), nullptr, 10));
}

inline auto RemoveOriginal(std::string text, std::uint64_t id) -> std::string {
    const auto at = FindLine(text, id);
    if (at == std::string::npos) {
        return text;
    }
    const auto end = text.find('\n', at);
    text.erase(at, end == std::string::npos ? std::string::npos : end + 1 - at);
    return text;
}

inline auto ReadText(const char* path) -> std::string {
    std::string text;
    if (FILE* f = std::fopen(path, "rb")) {
        char buf[512];
        std::size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
            text.append(buf, n);
        }
        std::fclose(f);
    }
    return text;
}

// best effort: a reset or a restore goes on when the file can not be written
inline void WriteText(const char* path, const std::string& text) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path{path}.parent_path(), ec);
    if (FILE* f = std::fopen(path, "wb")) {
        std::fwrite(text.data(), 1, text.size(), f);
        std::fclose(f);
    }
}

inline void Remember(const char* path, std::uint64_t id, std::uint32_t original) {
    const auto text = ReadText(path);
    const auto next = AddOriginal(text, id, original);
    if (next != text) {
        WriteText(path, next);
    }
}

inline void Forget(const char* path, std::uint64_t id) {
    const auto text = ReadText(path);
    const auto next = RemoveOriginal(text, id);
    if (next != text) {
        WriteText(path, next);
    }
}

} // namespace sphaira::dlc_required
