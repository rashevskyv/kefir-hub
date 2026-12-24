#pragma once

// Which meta key of a title is the installed one. An installer that adds an update and keeps
// the key of the old one leaves two keys with one id (Tears of the Kingdom, 1.4.3 and 1.5.0);
// ns names the version that is in use. Host-tested in tests/test_meta_key_pick.cpp.

#include <algorithm>
#include <cstdint>

namespace sphaira::ncm {

// the key of this version, the only key when there is one, else nullptr.
template<class Keys>
auto PickKey(const Keys& keys, std::uint32_t version) {
    const auto it = std::ranges::find_if(keys, [version](const auto& key) { return key.version == version; });
    if (it != std::ranges::end(keys)) {
        return &*it;
    }
    return std::ranges::size(keys) == 1 ? &*std::ranges::begin(keys) : nullptr;
}

} // namespace sphaira::ncm
