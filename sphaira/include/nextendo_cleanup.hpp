#pragma once

// Nextendo shut down. The Hub only takes away what it, or the Prelude app, left on the card (docs/dev/OPENPAK.md).

#include <switch.h>

namespace sphaira::nextendo {

// true while the card still carries a Nextendo setup (hosts file or lines, patches, browser certificates).
auto HasLeftovers() -> bool;
// Removes all of it and brings the user's hosts file back. The console must restart afterwards.
auto RemoveLeftovers() -> Result;
// Drops the old browser check hosts line without asking.
auto DropBrowserCheckLine() -> Result;
// A box that asks to remove the leftovers. Shown at every start until they are gone (nextendo_cleanup_box.cpp).
void OfferCleanup();

} // namespace sphaira::nextendo
