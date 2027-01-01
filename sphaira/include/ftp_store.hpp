#pragma once

// FTP STOR over an existing file: the upload goes to "<name>.hubtmp" in the same folder and takes the place of the old
// file only when it is whole (source/ftpsrv_store.cpp). No libnx: host-tested by tests/test_ftp_store.cpp.

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string_view>

namespace sphaira::ftp_store {

// after the extension: the Hub must not take a half file for a .nro or a game.
inline constexpr std::string_view TMP = ".hubtmp";
inline constexpr std::string_view BAK = ".hubbak"; // the old file, between the two renames
inline constexpr std::size_t LONGEST_NAME = 255;

// "/sdmc:/hbmenu.nro" -> "/sdmc:/hbmenu.nro.hubtmp". A name with no room for the suffix loses its last characters.
// false = the folder alone fills the path.
inline bool SideName(std::string_view target, std::string_view suffix, char* out, std::size_t size) {
    const auto name = target.find_last_of("/:") + 1; // npos + 1 = 0
    if (size <= name + suffix.size() + 1) {
        return false;
    }
    auto len = std::min({target.size(), name + LONGEST_NAME - suffix.size(), size - 1 - suffix.size()});
    while (len > name && len < target.size() && (static_cast<unsigned char>(target[len]) & 0xC0) == 0x80) {
        len--; // not in the middle of a UTF-8 character
    }
    if (len == name) {
        return false;
    }
    std::snprintf(out, size, "%.*s%.*s", static_cast<int>(len), target.data(), static_cast<int>(suffix.size()), suffix.data());
    return true;
}

// finished: the client closed the data connection in the normal way. closed: the last write and the close worked.
// on_card: size of the temporary file, -1 = not there.
constexpr bool MayReplace(bool finished, bool closed, long long on_card, unsigned long long received) {
    return finished && closed && on_card >= 0 && static_cast<unsigned long long>(on_card) == received;
}

} // namespace sphaira::ftp_store
