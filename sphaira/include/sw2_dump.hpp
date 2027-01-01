#pragma once

// Switch 2 game dump, the KaiDump way: the system decrypts, the Hub copies the
// files out. No keys and no tickets are needed (es is dead there).
// Extracted: /dumps/<title> [<APPID>]/{base,game}/{exefs,romfs}, dlc/<ID>/0/romfs.
// NUP: one archive /dumps/<title> [<APPID>].nup (layout in nup_layout.hpp).

#include <switch.h>
#include "npdm_memory.hpp"
#include <memory>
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

// "RM 128 MiB · SR 64 MiB" from the game's main.npdm (the update's when one is installed), "-" when unreadable.
auto MemoryText(u64 app_id) -> std::string;
auto Memory(u64 app_id) -> npdm::Memory;

// The ExeFS or RomFS of one installed component in the file browser (sw2_browse.cpp).
void Browse(u64 app_id, u64 meta_id, const std::string& title);
void CloseBrowse(); // before the exit of the Hub

// NUP hash cache (sw2_nup.cpp). The collector is a corner badge that hashes every game
// without a cache that the system opens without a license: on a game card, or the game the Hub
// runs inside. Another game gets its cache from a NUP dump. It runs only while MTP and its Games drive are on.
void StartNupHasher();
void StopNupHasher();

// a game's .nup for the MTP Games drive, built from the cache; the game is opened on the first data read.
struct NupFile;
// 0 while any part of the game has no cache yet.
auto NupSize(u64 app_id) -> s64;
auto OpenNup(u64 app_id) -> std::shared_ptr<NupFile>;
// short reads at file boundaries: callers loop on *read.
Result NupRead(NupFile& f, s64 off, void* buf, u64 size, u64* read);

} // namespace sphaira::sw2dump
