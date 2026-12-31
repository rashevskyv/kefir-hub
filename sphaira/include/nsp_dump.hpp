#pragma once

// The table of a Switch 1 dump (PFS0: NSP, NSZ) and what its title id says, with no keys. It puts an update
// and DLC under their game, and tells a half-copied file. libnx-free: host test tests/test_nsp_dump.cpp.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::nsp_dump {

// reads exactly `size` bytes at `off`; false: they are not all there
using Read = std::function<bool(void* out, uint64_t off, size_t size)>;

struct File {
    std::string name;
    uint64_t offset; // from the start of the container
    uint64_t size;
};

struct Table {
    std::vector<uint8_t> head; // the header as it is in the file
    std::vector<File> files;
    uint64_t end{}; // where the last file ends: a shorter container is not whole
};

inline uint32_t U32(const uint8_t* p) {
    uint32_t v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

inline uint64_t U64(const uint8_t* p) {
    uint64_t v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

inline bool ReadTable(const Read& read, Table& out) {
    uint8_t h[16];
    if (!read(h, 0, sizeof(h)) || std::memcmp(h, "PFS0", 4)) return false;
    const uint64_t count = U32(h + 4), names = U32(h + 8);
    if (!count || count > 0x1000 || names > 0x40000) return false;
    out.head.resize(16 + count * 24 + names);
    if (!read(out.head.data(), 0, out.head.size())) return false;
    const auto* strings = reinterpret_cast<const char*>(out.head.data() + 16 + count * 24);
    out.files.clear();
    out.end = out.head.size();
    for (uint64_t i = 0; i < count; i++) {
        const auto* e = out.head.data() + 16 + i * 24;
        const auto offset = U64(e), size = U64(e + 8);
        const auto at = U32(e + 16);
        if (at >= names || offset >= (1ULL << 48) || size >= (1ULL << 48)) return false;
        const auto length = std::find(strings + at, strings + names, '\0') - (strings + at);
        out.files.push_back({std::string(strings + at, length), out.head.size() + offset, size});
        out.end = std::max(out.end, out.head.size() + offset + size);
    }
    return true;
}

// an application id is a multiple of 0x2000; its update is at +0x800, its DLC at +0x1001 and on
enum class Kind { Base, Update, Dlc };

inline Kind KindOf(uint64_t id) {
    return (id & 0x1FFF) == 0x800 ? Kind::Update : id & 0x1000 ? Kind::Dlc : Kind::Base;
}

// the title id from the ticket in the dump: a ticket is named after the rights id, which starts with it.
// A file with several contents gives the game's own. 0: there is no ticket (a cartridge dump, or one
// converted to standard crypto)
inline uint64_t TicketTitle(const Table& table) {
    uint64_t found = 0;
    for (const auto& f : table.files) {
        if (f.name.size() != 36 || (!f.name.ends_with(".tik") && !f.name.ends_with(".TIK"))) continue;
        uint64_t id = 0;
        size_t i = 0;
        for (; i < 16; i++) {
            const char c = f.name[i];
            const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (v < 0) break;
            id = id << 4 | static_cast<uint64_t>(v);
        }
        if (i < 16) continue;
        if (KindOf(id) == Kind::Base) return id;
        if (!found) found = id;
    }
    return found;
}

// the id of the game the title is of
inline uint64_t AppOf(uint64_t id) {
    switch (KindOf(id)) {
        case Kind::Update: return id - 0x800;
        case Kind::Dlc: return (id & ~uint64_t{0xFFF}) - 0x1000;
        default: return id;
    }
}

// what a row's badges say
struct Badges {
    bool base{}, update{};
    uint32_t dlc{};
};

// `own`: what each file is by itself. A game's row adds what went under it (`of` from Group), in any order
inline std::vector<Badges> Tally(std::vector<Badges> own, std::span<const int> of) {
    for (size_t i = 0; i < own.size(); i++) {
        if (of[i] < 0) continue;
        auto& game = own[of[i]];
        game.base = true;
        game.update |= own[i].update;
        game.dlc += own[i].dlc;
    }
    return own;
}

struct Dump {
    std::string_view folder;
    std::string_view whole; // the file name, lower case, with no number of a split part
    std::string_view name;  // the shown name of the game
    uint64_t id{};          // of the base, update or DLC in the file; 0: unknown
    bool part{};            // the file name says it is a part only (".update.", "[DLC]")
};

// For each dump: the index of the game it is an update or DLC of, or -1. Only a game in the same folder
// counts: NX2 Flow reads that folder alone, so what is shown as part of a game is what runs with it.
inline std::vector<int> Group(std::span<const Dump> dumps) {
    const auto base = [](const Dump& d) { return !d.part && (!d.id || KindOf(d.id) == Kind::Base); };
    std::vector<int> out(dumps.size(), -1);
    for (size_t i = 0; i < dumps.size(); i++) {
        const auto& d = dumps[i];
        if (base(d)) continue;
        for (size_t j = 0; j < dumps.size(); j++) {
            const auto& game = dumps[j];
            if (!base(game) || game.folder != d.folder) continue;
            const bool by_id = d.id && game.id && KindOf(d.id) != Kind::Base && AppOf(d.id) == game.id;
            // a part with no id to tell: "Game.nsp.update.nsp", or a "[DLC]" file named after the game
            const bool by_name = d.part && (!d.id || !game.id)
                && (d.whole.starts_with(std::string{game.whole} + ".") || d.name == game.name);
            if (by_id || by_name) {
                out[i] = static_cast<int>(j);
                break;
            }
        }
    }
    return out;
}

} // namespace sphaira::nsp_dump
