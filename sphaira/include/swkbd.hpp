#pragma once

#include <switch.h>
#include <string>

namespace sphaira::swkbd {

Result ShowText(std::string& out, const char* guide = nullptr, const char* initial = nullptr, s64 len_min = -1, s64 len_max = FS_MAX_PATH);
// typed characters are hidden
Result ShowPassword(std::string& out, const char* guide = nullptr, s64 len_min = -1, s64 len_max = 128);
Result ShowNumPad(s64& out, const char* guide = nullptr, const char* initial = nullptr, s64 len_min = -1, s64 len_max = FS_MAX_PATH);

// true once after the last keyboard was closed without an answer; reading it forgets it
bool TakeCancelled();

} // namespace sphaira::swkbd
