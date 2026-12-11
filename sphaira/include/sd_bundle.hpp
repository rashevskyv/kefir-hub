#pragma once

#include "fs.hpp"
#include "sd_bundle_rules.hpp"
#include "ui/install_progress.hpp"
#include "yati/source/base.hpp"

namespace sphaira::sd_bundle {

// Length for a stream whose transport does not say how big the file is (MTP, FTP). The tar end
// blocks then end the read; a cut transfer fails in libarchive where data is missing.
inline constexpr s64 STREAM_SIZE_UNKNOWN = INT64_MAX;

// Reads a microSD bundle (sd_bundle_rules.hpp) of `size` bytes (or STREAM_SIZE_UNKNOWN) from `source`
// as one forward stream and writes its files to the microSD. Archives in it are extracted with their rules.
// Policy::Plain (a mod archive, not a .kefir-sd.*) writes only into IsPlainWritable folders; `refused`,
// when given, grows by the files that were not written.
Result Receive(ui::InstallProgress* progress, yati::source::Base* source, s64 size,
               Policy policy = Policy::Bundle, u32* refused = nullptr);

// The same for an archive that already is on the microSD: extracts the entries `rules` map,
// with the rules Receive has for what may be written.
Result ExtractLocal(ui::InstallProgress* progress, const fs::FsPath& archive_path, const std::vector<Rule>& rules);

// A whole bundle that is on the microSD (the inbox, sd_bundle_rules.hpp): a .kefir-sd.tar is read
// like Receive reads it; a .kefir-sd.zip with the same layout gets the same rules. Any other archive
// is a mod (Policy::Plain). `refused` counts the files that were not written.
Result ReceiveLocal(ui::InstallProgress* progress, const fs::FsPath& bundle_path, u32* refused = nullptr);

// Reads a save bundle (save_bundle_rules.hpp) the same way and writes it into the game's cache
// storages (Kind::Cache, `uid` unused) or into `uid`'s save (Kind::Account). A missing storage is
// created from the game's control data, a small one is grown. Cache files are replaced; a file
// already in the user's save is kept (a reinstall must not reset progress).
Result ReceiveSave(ui::InstallProgress* progress, yati::source::Base* source, s64 size,
                   bool cache, u64 app_id, const AccountUid& uid);

} // namespace sphaira::sd_bundle
