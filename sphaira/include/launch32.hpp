#pragma once

#ifndef __SWITCH2__
#include <switch.h>
#include <string>
#include "fs.hpp"
#include "launch32_plan.hpp"

namespace sphaira::launch32 {

// Main thread only. Finish runs after the App has been destroyed.
auto Prepare(const std::string& path, const std::string& argv) -> Result;
void Cleanup();
void Finish();

// The memory layout a 32-bit NRO on the SD card asks for. None for any other file.
auto ReadLayout(const fs::FsPath& path) -> Layout;

} // namespace sphaira::launch32
#endif
