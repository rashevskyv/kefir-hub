#pragma once

#ifndef __SWITCH2__
#include <switch.h>
#include <string>

namespace sphaira::launch32 {

// Main thread only. Finish runs after the App has been destroyed.
auto Prepare(const std::string& path, const std::string& argv) -> Result;
void Cleanup();
void Finish();

} // namespace sphaira::launch32
#endif
