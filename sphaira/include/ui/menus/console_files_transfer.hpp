#pragma once

// Console Transfer → files and folders between two consoles (Wi-Fi).
//   Send: the chosen files are copied, each chosen folder is packed into a .zip, both into one package folder
//         on the microSD, and the console's web server offers that folder.
//   Receive: the other console is found as for games (console_finder.hpp); the user ticks what to take, picks where it goes
//         (back where it was, or another folder) and whether the folders are unpacked or kept as .zip.
// Pure parts (manifest, target paths) live in files_transfer_plan.hpp.

#include "fs.hpp"

#include <switch.h>
#include <string>
#include <vector>

namespace sphaira::ui { struct ProgressBox; }

namespace sphaira::ui::menu::console_files {

// downloads `url` into a new file of `size` bytes. sized at once: a full card fails here, and a file
// from 4 GiB gets the big-file flag.
Result DownloadSized(ProgressBox* pbox, fs::Fs& sd, const std::string& url, const fs::FsPath& path, s64 size);

// tells the sending console that everything arrived, so its "send" window closes.
void TellSenderReceived(const std::string& base_url);

// how many files and folders the console at this address offers; 0 = none, or no such console.
auto CountOffered(ProgressBox* pbox, const std::string& base_url) -> size_t;

// Receive files from a console whose address is known. With `games_tried` it does not go back to games.
void ReceiveFrom(const std::string& base_url, bool games_tried = false);

// absolute microSD paths of files and folders.
void Send(std::vector<std::string> paths);

// opens the file browser to pick one folder, then sends it.
void PickFolderAndSend();

void Receive();

} // namespace sphaira::ui::menu::console_files
