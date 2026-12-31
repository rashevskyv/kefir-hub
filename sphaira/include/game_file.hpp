#pragma once

// A Switch 1 game file (NSP / NSZ / XCI / XCZ, whole or split): the NCAs inside it, decrypted in
// software. Also the icon of a Switch 2 NUP. The Games tab and the file manager read it.

#include "fs.hpp"
#include "nup_split_reader.hpp"
#include "yati/container/base.hpp"
#include "yati/nx/keys.hpp"
#include "yati/nx/nca.hpp"

#include <memory>
#include <span>
#include <string>
#include <vector>

namespace sphaira::game_file {

// reads a dump split into numbered files as one; `fs` must outlive the reader
auto SplitReader(fs::Fs& fs, const std::string& path, s64 size) -> nup_split::Reader;

// one game file: the NCAs and tickets inside it
struct Dump {
    std::shared_ptr<yati::source::Base> file;
    yati::container::Collections files;
};

Result LoadKeys(keys::Keys& out);
Result OpenDump(fs::Fs& fs, const std::string& path, Dump& out);
Result ReadHeader(const Dump& dump, const yati::container::CollectionEntry& f, const keys::Keys& keys, nca::Header& out);
Result OpenNca(const Dump& dump, const yati::container::CollectionEntry& f, const nca::Header& header, const keys::Keys& keys, std::unique_ptr<nca::NcaReader>& out);
// the first of `names` in the romfs of a Control NCA
Result ReadRomfsFile(nca::NcaReader& reader, const nca::Header& header, std::span<const char* const> names, std::vector<u8>& out);
// the first of `names` that the Control NCA of the dump has
Result ReadControlFile(const std::string& path, std::span<const char* const> names, std::vector<u8>& out);

// the picture of the game in the file (jpeg or png), empty when there is none. Any path: card or USB.
auto ReadIcon(const std::string& path) -> std::vector<u8>;

} // namespace sphaira::game_file
