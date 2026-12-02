#pragma once

// "saves:" -- the game saves as a devoptab device, for FTP (a stdio root device)
// and the web server (FsStdio). Same tree as the MTP "Saves" drive:
// saves:/<game>/<save type>/<files>. Every change inside a save is committed.

namespace sphaira::devoptab::saves {

constexpr const char* MOUNT = "saves:/";

// mounts the device (once; cheap afterwards). the saves are rescanned each
// time saves:/ itself is listed. false if it cannot be mounted.
bool Mount();

// true while FTP or the web server has a save mounted (a file or folder open).
bool IsBusy();

} // namespace sphaira::devoptab::saves
