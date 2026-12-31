#pragma once

#include <string>
#include <string_view>

namespace sphaira::smb {

// splits "smb://server/share". a share typed with a slash at the end is the same share.
inline void SplitUrl(std::string_view url, std::string& server, std::string& share) {
    constexpr std::string_view SCHEME{"smb://"};
    if (!url.starts_with(SCHEME)) {
        return;
    }
    url.remove_prefix(SCHEME.size());
    while (url.ends_with('/')) {
        url.remove_suffix(1);
    }
    const auto slash = url.find('/');
    server = url.substr(0, slash);
    share = slash == url.npos ? std::string_view{} : url.substr(slash + 1);
}

// "smb2:/dir/file" -> "dir/file": libsmb2 paths start at the share and have no slash at either end.
inline auto RelativePath(std::string_view path) -> std::string {
    if (const auto colon = path.find(':'); colon != path.npos) {
        path.remove_prefix(colon + 1);
    }
    while (path.starts_with('/')) {
        path.remove_prefix(1);
    }
    while (path.ends_with('/')) {
        path.remove_suffix(1);
    }
    return std::string{path};
}

} // namespace sphaira::smb
