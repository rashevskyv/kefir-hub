#pragma once

namespace sphaira::ui::menu::kefir {

// A new official firmware that the installed Kefir does not support, or a Kefir that supports it: one box per
// firmware. Called when the network is there; safe to call again (one request chain at a time, one answer per run).
void CheckFirmwareWatch();

} // namespace sphaira::ui::menu::kefir
