// Console Transfer over a USB cable: the parts shared by console_files_transfer.cpp,
// console_files_cable.cpp and console_games_cable.cpp.
#pragma once

#include "files_transfer_plan.hpp"
#include "fs.hpp"
#include "ui/progress_box.hpp"

#include <functional>
#include <string>
#include <vector>

namespace sphaira::yati::source {
struct Usb;
}

namespace sphaira::ui::menu::console_files {

auto SendDir() -> fs::FsPath;
auto RecvDir() -> fs::FsPath;

// a downloaded item goes to its place: a packed folder is unpacked, a file is renamed.
Result PlaceReceived(ProgressBox* pbox, fs::Fs& sd, const files_transfer::Item& item, const fs::FsPath& tmp, const std::string& folder, bool unpack);

// the package that BuildPackage made, to a console that waits on the cable (this console is the USB host).
void SendByCable();
// receive files from the console on the cable (this console is the USB device).
void ReceiveByCable();

// waits on the cable until the other console sends the list of what it offers.
Result WaitForSender(ProgressBox* pbox, yati::source::Usb& usb, std::vector<std::string>& names);

// gives usb:ds to `work`: MTP and USB storage release the port and come back after it.
void RunWithUsbDevice(std::function<Result(ProgressBox*)> work, std::function<void(Result)> done);

} // namespace sphaira::ui::menu::console_files
