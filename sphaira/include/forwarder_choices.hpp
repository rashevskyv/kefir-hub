#pragma once

#include <iterator>

namespace sphaira {

// "Address space" of new forwarders, in the order of the stored value (App::GetForwarderAddressSpace).
// One table for the settings page, the sidebar and the clamp of the stored value.
inline constexpr const char* FORWARDER_ADDRESS_SPACE_LABELS[] = {
    "Automatic", "36-bit", "39-bit", "32-bit", "32-bit (no alias)", "42-bit",
};

} // namespace sphaira
