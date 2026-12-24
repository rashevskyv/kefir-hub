#pragma once

// microSD bundles and archives the PC copied to the console (sd_inbox_plan.hpp):
// bundles and archives in /_install are unpacked, other archives are offered for extraction.

#include <cstdint>
#include <string>
#include <vector>

namespace sphaira::sd_inbox {

// asks to delete or keep unpacked inbox archives; UI thread. `refused` = files of a mod archive
// that were not written; then the choice starts on Keep.
void AskDelete(std::vector<std::string> paths, std::uint32_t refused = 0);

// "Files not installed (only ... are allowed):", the folders of sd_bundle::IsPlainWritable.
auto RefusedText() -> std::string;

// a file MTP wrote in full (libhaze's object name); called on the MTP thread.
void NoteMtpWrite(const char* mtp_name);

// after an MTP batch (the MTP box closed): installs the bundles, offers the archives.
void OfferMtpDrops();

// at start: unpacks what waits in /_install/.
void OfferAtStartup();

} // namespace sphaira::sd_inbox
