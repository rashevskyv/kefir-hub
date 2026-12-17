#pragma once

// The store of video positions (/config/kefir/video_resume.txt), kept in memory after the first use.
// The format and the rules are in include/video_resume.hpp.

#include "video_resume.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace sphaira::video_resume {

auto Lookup(std::string_view path) -> std::optional<Entry>;
void Remember(const std::string& path, double position, double duration);

} // namespace sphaira::video_resume
