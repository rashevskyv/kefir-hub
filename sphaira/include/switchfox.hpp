#pragma once

// SwitchFox (github.com/ipungsx/SwitchFox): the Firefox browser as a homebrew. Experimental.
// Kefir Hub downloads its NRO and starts it; the NRO's own launcher gets its image and its updates.

namespace sphaira::switchfox {

// warns (experimental, full memory), downloads the NRO when it is missing, starts it.
void Open();

} // namespace sphaira::switchfox
