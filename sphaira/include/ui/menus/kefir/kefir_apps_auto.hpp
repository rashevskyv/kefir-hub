#pragma once

// The background check of the Updater's Apps tab: Settings -> About Hub -> Auto-update -> "Apps and folders".
// Off (default): nothing. Silent: every app and folder with an update is updated at the start, no question.
// Ask: a box lists them: Later (asks again at the next start), Skip this update (until a newer version), Update.
// The Hub itself has its own "When to install" and is never part of this.

namespace sphaira::ui::menu::kefir {

auto AppsUpdateMode() -> long; // 0 Off, 1 Silent, 2 Ask
void SetAppsUpdateMode(long mode);

// Once per run, when the console is online; a no-op while the mode is Off.
void CheckAppsInBackground();

} // namespace sphaira::ui::menu::kefir
