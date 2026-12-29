#pragma once

// Programs that open game files (Cachalote, Toronja). They are not part of the Hub or of the Kefir package:
// the Hub offers to download one when a game needs it, and the Updater keeps it current.

#include "ui/menus/kefir/kefir_apps_state.hpp"

#include <switch.h>
#include <functional>
#include <string>

namespace sphaira::ui {
struct ProgressBox;
}

namespace sphaira::launcher_apps {

// downloads the newest release and puts the program on the card
auto Install(ui::ProgressBox* pbox, const ui::menu::kefir::GithubApp& app) -> Result;

// true: `path` is such a program and it is not on the card, so the user was asked; `then` runs after the install
auto OfferInstall(const std::string& path, std::function<void()> then) -> bool;

} // namespace sphaira::launcher_apps
