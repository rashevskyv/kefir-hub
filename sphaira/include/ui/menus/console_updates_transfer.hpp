#pragma once

#include "fs.hpp"

namespace sphaira::ui::menu::updates_transfer {

// Console Transfer → Send game update: pick an installed update, choose Wi-Fi or the USB cable, hand it over.
void Send();
// the same for one specific game.
void Send(u64 app_id, std::string name);
// the other console asked for it over the network: no question.
void SendOverWifi(u64 app_id, std::string name);
// the same with an update file (.nsp). `fs` must outlive the transfer.
void SendFile(fs::Fs* fs, const fs::FsPath& path);

// Console Transfer → Receive game update: look for the sending console or wait on the cable, show the update, install it.
void Receive();
// Switch 2 automatic handoff: ask the sending console's HTTP /games server to switch to ShareBridge for `app_id_hex`.
void ReceiveFromHttpGame(const std::string& base_url, std::string app_id_hex, std::string name);

} // namespace sphaira::ui::menu::updates_transfer
