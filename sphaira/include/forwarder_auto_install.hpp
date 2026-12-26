#pragma once

#include "owo.hpp"

#include <functional>
#include <string>

namespace sphaira::forwarder_auto {

// Applet Mode cannot do an install (UI thread). `with_icon` runs when the Hub has a HOME Menu icon.
// Without one the user is asked, once per run, to add it (`headline` says why); `without_icon` runs
// when that way is closed.
void LeadToHomeIcon(const std::string& headline, std::function<void()> with_icon, std::function<void()> without_icon);

// The options of the Hub's own HOME icon. Not the user's homebrew forwarder settings: with some of
// them (42-bit) the icon does not start.
auto HubIconOptions() -> ForwarderOptions;

void StartCheck();
void StopCheck();
// Shows a notice that was held back while the first-start page was open (in the chosen language).
void ShowDeferredNotice();

// Before the owner deletes the second copy of Kefir Hub: the HOME icon of Kefir Hub (if there
// is one) is installed again with /hbmenu.nro as its target, so it cannot point at the copy.
// Succeeds when there is no such icon or it was reinstalled; otherwise returns the error.
auto PointHubForwarderAtHbmenu() -> Result;
auto IsHubForwarderInstalled() -> bool;

} // namespace sphaira::forwarder_auto
