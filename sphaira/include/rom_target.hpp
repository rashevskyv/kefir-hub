#pragma once

// Which emulator the downloaded games are for: Tico (/tico/roms/<system>/) or RetroArch (/roms/<system>/).
// The choice is asked once, kept in /config/kefir/roms_target.txt, and can be changed on the ROMS page.

#include <functional>

namespace sphaira::rom {

// reads the saved choice into rom::CurrentTarget(); false = nothing was chosen yet
bool LoadTarget();

// runs `next` at once when a target is chosen, else asks "Which emulator?", keeps the answer, then runs `next`
void EnsureTarget(std::function<void()> next);

// the same question for a change later; `done` runs after the answer
void ChooseTarget(std::function<void()> done);

} // namespace sphaira::rom
