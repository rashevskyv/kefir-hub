#pragma once

// The folder last open on a USB drive or a phone, remembered by the device's name: mount
// names (ums0:/, mtp0:/) change from plug to plug, the name does not. libnx-free: host test
// tests/test_device_last_path.cpp.
#include <string>
#include <string_view>

namespace device_last_path {

// an ini key from a device name: letters and digits stay, everything else becomes '_'
// (minIni reads '=' and ':' in a key as the end of the key).
inline auto Key(std::string_view name) -> std::string {
    std::string key{"dev_"};
    for (const char c : name) {
        const bool keep = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        key += keep ? c : '_';
    }
    return key;
}

// "mtp0:/Download/Games" under "mtp0:/" -> "Download/Games"; "" for the root or another mount.
inline auto Relative(std::string_view root, std::string_view path) -> std::string {
    if (!path.starts_with(root)) {
        return {};
    }
    path.remove_prefix(root.size());
    while (!path.empty() && path.front() == '/') {
        path.remove_prefix(1);
    }
    while (!path.empty() && path.back() == '/') {
        path.remove_suffix(1);
    }
    return std::string{path};
}

// the saved folder under this plug's mount: "Download/Games" + "mtp1:/" -> "mtp1:/Download/Games".
inline auto Join(std::string_view root, std::string_view relative) -> std::string {
    std::string out{root};
    if (relative.empty()) {
        return out;
    }
    if (!out.empty() && out.back() != '/') {
        out += '/';
    }
    out += relative;
    return out;
}

} // namespace device_last_path
