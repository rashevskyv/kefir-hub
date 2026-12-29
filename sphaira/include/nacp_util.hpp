#pragma once

#include "nacp_titles.hpp"
#include <switch.h>
#include <cstddef>
#include <cstdint>

namespace sphaira::nacp_util {
namespace detail {

template<typename T>
auto GetLanguageEntries(T& nacp) {
    if constexpr (requires(T value) { value.lang_data.lang; }) {
        return &nacp.lang_data.lang[0];
    } else {
        return &nacp.lang[0];
    }
}

} // namespace detail

// Unpacks FW 21.0.0+ compressed title entries (titles_data_format == 1) in place
// so libnx nacpGetLanguageEntry() and GetLanguageEntry() read plain text entries.
inline bool EnsurePlainTitles(NacpStruct& nacp) {
    static_assert(sizeof(NacpStruct) == nacp_titles::NACP_SIZE);
    static_assert(sizeof(NacpLanguageEntry) == nacp_titles::ENTRY_SIZE);
    static_assert(offsetof(NacpStruct, titles_data_format) == nacp_titles::OFF_TITLES_DATA_FORMAT);
    return nacp_titles::UnpackNacp(reinterpret_cast<std::uint8_t*>(&nacp), sizeof(nacp));
}

inline auto GetLanguageEntry(NacpStruct& nacp, std::size_t index = 0) -> NacpLanguageEntry& {
    return detail::GetLanguageEntries(nacp)[index];
}

inline auto GetLanguageEntry(const NacpStruct& nacp, std::size_t index = 0) -> const NacpLanguageEntry& {
    return detail::GetLanguageEntries(nacp)[index];
}

inline auto GetName(const NacpStruct& nacp, std::size_t index = 0) -> const char* {
    return GetLanguageEntry(nacp, index).name;
}

inline auto GetAuthor(const NacpStruct& nacp, std::size_t index = 0) -> const char* {
    return GetLanguageEntry(nacp, index).author;
}

inline auto GetDisplayVersion(const NacpStruct& nacp) -> const char* {
    return nacp.display_version;
}

} // namespace sphaira::nacp_util
