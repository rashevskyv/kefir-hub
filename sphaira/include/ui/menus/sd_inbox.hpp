#pragma once

// microSD bundles and archives the PC copied to the console (sd_inbox_plan.hpp):
// bundles are installed, other archives are offered for extraction.

namespace sphaira::sd_inbox {

// a file MTP wrote in full (libhaze's object name); called on the MTP thread.
void NoteMtpWrite(const char* mtp_name);

// after an MTP batch (the MTP box closed): installs the bundles, offers the archives.
void OfferMtpDrops();

// at start: offers the bundles waiting in /_install/.
void OfferAtStartup();

} // namespace sphaira::sd_inbox
