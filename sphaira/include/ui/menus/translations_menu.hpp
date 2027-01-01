#pragma once

namespace sphaira::ui::menu::translations {

// "Game translations": the installed games that have a translation in one of the catalogs. A opens its page.
void Open();

// Once per run, with the Ukrainian interface: tells that a translation the user asked to update is updated, or that an
// installed game has a new one. Call it every frame while the network is up; the games are read on a worker.
void CheckInBackground();
// at exit: waits for that worker
void StopCheck();

} // namespace sphaira::ui::menu::translations
