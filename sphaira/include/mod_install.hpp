#pragma once

#include "fs.hpp"

#include <string>

namespace sphaira::mods {

// "Install as mod": asks which game and what name, then installs `source`, an archive or a
// folder on the memory card. `inner` limits an archive to one folder inside it.
void StartInstall(const fs::FsPath& source, bool is_archive, const std::string& inner = {});

} // namespace sphaira::mods
