#pragma once

#include "ui/image_crop.hpp"

#include <string>
#include <vector>

// The choice of a picture for an icon, the same for a forwarder, a homebrew and a folder: a picture file, the icon
// of an NRO, a frame of a film, the cover of a song, SteamGridDB, then the crop.
namespace sphaira::ui::icon_source {

using Callback = image_crop::Callback; // a 256x256 JPEG and the name of what it came from

// query: the name to look for on SteamGridDB. default_icon: one more choice, given back as it is.
// preview: the picture of now, for the dialog.
void Show(std::string query, Callback on_icon, std::vector<u8> default_icon = {}, int preview = 0);

} // namespace sphaira::ui::icon_source
