#pragma once

// FTP STOR over an existing file: the upload goes to "<name>.hubtmp" in the same folder and takes the place of the old
// file only when it is whole (source/ftpsrv_store.cpp). A .nro sent from the web page does the same (StoreNro in
// source/web_part_upload.cpp). No libnx: host-tested by tests/test_ftp_store.cpp.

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

// FTP APPE, and STOR after REST, go on from what is on the card: the reason to refuse, nullptr = append.
// cut: an upload over this file did not end, so the card has the old file and not the start of the new one. The client
// cannot know that: it takes the offset from the size of the old file. size: 0 = no file. offset: 0 = no REST.
constexpr const char* WhyNotResume(bool cut, unsigned long long size, unsigned long long offset) {
    if (cut) {
        return "the last upload was cut and the old file is still here, send the whole file again";
    }
    return offset && offset != size ? "the file does not end at the REST offset, send the whole file again" : nullptr;
}

// Puts the whole file tmp in the place of target. Horizon does not rename over a file: the old one steps aside and comes
// back if the new one cannot move in. rename(from, to) gives 0 or an error.
// 0 = replaced. Else the error: the old file is in its place and tmp is deleted. Only when the old file cannot come back
// do both files stay, under their side names.
template <class Exists, class Rename, class Remove>
auto Replace(const char* target, const char* tmp, const char* bak, Exists exists, Rename rename, Remove remove) {
    const bool had = exists(target);
    if (had) {
        remove(bak);
        if (const auto rc = rename(target, bak)) {
            remove(tmp);
            return rc;
        }
    }
    const auto rc = rename(tmp, target);
    if (!rc) {
        remove(bak); // not before: with no target, a bak left by a power loss is the only copy
    } else if (!had || !rename(bak, target)) {
        remove(tmp);
    }
    return rc;
}

} // namespace sphaira::ftp_store
