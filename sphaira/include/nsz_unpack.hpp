#pragma once

// NSZ -> NSP on the card (nsz_stream.hpp knows the format).

#include <switch.h>

#include <string>

namespace sphaira::ui { struct ProgressBox; }

namespace sphaira::nsz {

// "x.nsz" or "x.nsz.001" -> "x.nsp"
std::string NspPath(std::string path);

// writes the NSP beside `path` and checks every NCA against its name. `verified`: they all match, and the NSZ
// and its parts are deleted. Not so (a dump converted after its files were named, or a damaged one): both stay.
// On any failure, and on a cancel, the NSZ stays and no NSP is left.
Result Unpack(ui::ProgressBox* pbox, const std::string& path, bool& verified);

// deletes the NSZ and its numbered parts
Result Remove(const std::string& path);

} // namespace sphaira::nsz
