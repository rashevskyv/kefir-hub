#pragma once

// /config/kefir/dlc_required.txt: the game version a DLC asked for before the Hub lowered it to the
// installed one ("Reset required version"). One line "<DLC id, 16 hex>=<version>". The highest value
// stays: a second reset must not hide what the DLC really asked for, and a newer DLC version that asks
// for more replaces an older, lower value. The DLC's own menu puts the value back
// ("Restore required version") and the line goes.
// Pure logic, host-tested in tests/test_dlc_required_log.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <charconv>
#include <optional>
#include <string>
#include <system_error>
#include <sys/stat.h>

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

// the value of the line for `id`: digits only, up to the end of the line; a line that is not a number is none
inline auto FindOriginal(const std::string& text, std::uint64_t id) -> std::optional<std::uint32_t> {
    const auto at = FindLine(text, id);
    if (at == std::string::npos) {
        return std::nullopt;
    }
    const auto from = at + Key(id).size();
    auto to = text.find('\n', from);
    if (to == std::string::npos) {
        to = text.size();
    }
    if (to > from && text[to - 1] == '\r') {
        to--;
    }
    std::uint32_t value{};
    const auto [end, ec] = std::from_chars(text.data() + from, text.data() + to, value);
    if (ec != std::errc{} || end != text.data() + to) {
        return std::nullopt;
    }
    return value;
}

// `text` with the line for `id` added. A DLC that has a line keeps the higher of the two values.
inline auto AddOriginal(std::string text, std::uint64_t id, std::uint32_t original) -> std::string {
    const auto at = FindLine(text, id);
    if (at != std::string::npos) {
        const auto kept = FindOriginal(text, id);
        if (kept && *kept >= original) {
            return text;
        }
        const auto from = at + Key(id).size();
        auto to = text.find('\n', from);
        if (to == std::string::npos) {
            to = text.size();
        }
        text.replace(from, to - from, std::to_string(original));
        return text;
    }
    if (!text.empty() && text.back() != '\n') {
        text += '\n';
    }
    return text + Key(id) + std::to_string(original) + "\n";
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
    // the folders of the path, one by one (an existing one is no error)
    const std::string full{path};
    for (auto at = full.find('/', 1); at != std::string::npos; at = full.find('/', at + 1)) {
        ::mkdir(full.substr(0, at).c_str(), 0777);
    }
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
