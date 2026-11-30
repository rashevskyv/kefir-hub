#pragma once

// Switch 2 game dump, the KaiDump way: the system decrypts, the Hub copies the
// files out. No keys and no tickets are needed (es is dead there).
// Extracted: /dumps/<title> [<APPID>]/{base,game}/{exefs,romfs}, dlc/<ID>/0/romfs.
// NUP: one archive /dumps/<title> [<APPID>].nup (layout in nup_layout.hpp).

#include <switch.h>
#include <string>
#include <vector>

namespace sphaira::sw2dump {

enum class Format { Extracted, Nup };

struct Job {
    u64 app_id{};
    std::string name;
    std::vector<u64> ids; // meta ids to dump; empty = every installed component
};

// pushes a progress box; base, update and DLC are supported (no DLC update yet).
void Dump(std::vector<Job> jobs, Format format);

} // namespace sphaira::sw2dump
