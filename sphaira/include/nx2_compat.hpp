#pragma once

// The Switch 2's own modules for Switch 1 games (nnCompatTrampoline, nnCompatThin, nnCompat), found in
// this process and made into the files NX2 Flow's game loader reads. The console maps them only into a
// Switch 1 title's process, so they can be taken only while the Hub is open over such a game.
// Ported from NX2 Flow (github.com/Olmectron/nx2-flow, GPL-2.0-or-later): menu/source/compat_core.c.
// The modules are console code: they stay on the user's own card.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::nx2_compat {

inline constexpr std::uint32_t PERM_R = 1, PERM_W = 2, PERM_X = 4;
// in the order of compat0, compat1, compat2
inline constexpr std::array<std::string_view, 3> NAMES{"nnCompatTrampoline", "nnCompatThin", "nnCompat"};

// a piece of the process's code, as the kernel's map has it
struct Piece {
    const std::uint8_t* at;
    std::uint64_t addr, size;
    std::uint32_t perm;
};

// one module: code, read-only data and data in one run of memory at base
struct Module {
    const std::uint8_t* base{};
    std::uint32_t text_size{}, ro_size{}, data_size{}, bss_size{};
    std::uint32_t dynstr_off{}, dynstr_size{}, dynsym_off{}, dynsym_size{};
    bool started{}; // its relocations are applied: the data is no longer as loaded
};

namespace detail {

template<typename T>
T Read(const std::uint8_t* p) {
    T v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

// the module's name, as the SDK puts it at the start of its read-only data: length at +0x10, text at +0x14
inline int NameOf(const Piece& ro) {
    if (ro.size < 0x100 || (ro.perm & 7) != PERM_R) return -1;
    const auto n = Read<std::uint32_t>(ro.at + 0x10);
    if (n == 0 || n >= 0x80) return -1;
    std::string_view name{reinterpret_cast<const char*>(ro.at + 0x14), n};
    while (!name.empty() && name.back() == 0) name.remove_suffix(1);
    for (std::size_t k = 0; k < NAMES.size(); k++) {
        if (name == NAMES[k]) return static_cast<int>(k);
    }
    return -1;
}

// the module whose code is p[0], with its read-only data and data right after it. Nothing else is read.
inline bool Make(std::span<const Piece> p, Module& m) {
    if (p.size() < 3) return false;
    if ((p[0].perm & 7) != (PERM_R | PERM_X) || (p[1].perm & 7) != PERM_R || (p[2].perm & 7) != (PERM_R | PERM_W)) return false;
    if (p[1].addr != p[0].addr + p[0].size || p[2].addr != p[1].addr + p[1].size ||
        p[1].at != p[0].at + p[0].size || p[2].at != p[1].at + p[1].size) return false;

    const auto* img = p[0].at;
    const std::uint64_t size = p[0].size + p[1].size + p[2].size;
    const std::uint64_t ro_off = p[0].size, data_off = ro_off + p[1].size;
    if (size < 0x100 || size > (1u << 30)) return false;

    // MOD0: where the dynamic table and the zeros are
    const std::uint64_t mod0 = Read<std::uint32_t>(img + 4);
    if (mod0 > size - 0x1C || std::memcmp(img + mod0, "MOD0", 4)) return false;
    const auto at = [&](std::size_t off) { return static_cast<std::int64_t>(mod0) + Read<std::int32_t>(img + mod0 + off); };
    const std::int64_t dyn = at(4), bss_start = at(8), bss_end = at(12);
    if (bss_start < static_cast<std::int64_t>(data_off) || bss_end < bss_start || static_cast<std::uint64_t>(bss_end) > size) return false;
    if (dyn < 0 || static_cast<std::uint64_t>(dyn) > size - 16) return false;

    std::uint64_t tag[40]{}, seen{};
    for (std::uint64_t k = dyn; k + 16 <= size; k += 16) {
        const auto t = Read<std::int64_t>(img + k);
        if (t == 0) break;
        if (t > 0 && t < 40 && !(seen >> t & 1)) {
            tag[t] = Read<std::uint64_t>(img + k + 8);
            seen |= 1ULL << t;
        }
    }
    const auto has = [&](int t) { return (seen >> t & 1) != 0; };
    // 4 the hash table, 5 strings, 6 symbols, 7 and 8 the relocations, 10 the strings' size
    if (!has(5) || !has(6) || !has(10)) return false;
    const std::uint64_t strtab = tag[5], symtab = tag[6], strsz = tag[10];
    if (symtab < ro_off || strtab < ro_off || symtab >= size || strtab > size || strsz > size - strtab) return false;
    std::uint64_t nsym = strtab > symtab ? (strtab - symtab) / 24 : 0;
    if (has(4) && tag[4] <= size - 8) nsym = Read<std::uint32_t>(img + tag[4] + 4);

    // a relative relocation's slot holds an address once applied; as loaded it is zero
    m.started = false;
    if (has(7) && has(8) && tag[7] <= size && tag[8] <= size - tag[7]) {
        for (std::uint64_t k = tag[7]; k + 24 <= tag[7] + tag[8]; k += 24) {
            const auto slot = Read<std::uint64_t>(img + k);
            if (static_cast<std::uint32_t>(Read<std::uint64_t>(img + k + 8)) == 0x403 && slot <= size - 8 &&
                Read<std::uint64_t>(img + slot)) m.started = true;
        }
    }

    m.base = img;
    m.text_size = p[0].size;
    m.ro_size = p[1].size;
    m.data_size = bss_start - data_off;
    m.bss_size = bss_end - bss_start;
    m.dynsym_off = symtab - ro_off;
    m.dynsym_size = nsym * 24;
    m.dynstr_off = strtab - ro_off;
    m.dynstr_size = strsz;
    return true;
}

} // namespace detail

// all three modules among the pieces (in address order), else false and why
inline bool FindModules(std::span<const Piece> pieces, std::array<Module, 3>& out, std::string& why) {
    std::array<bool, 3> found{};
    for (std::size_t i = 0; i + 1 < pieces.size(); i++) {
        if ((pieces[i].perm & 7) != (PERM_R | PERM_X)) continue;
        const int k = detail::NameOf(pieces[i + 1]);
        if (k < 0 || found[k]) continue;
        if (detail::Make(pieces.subspan(i), out[k])) {
            found[k] = true;
        } else {
            why = std::string{NAMES[k]} + " cannot be read";
        }
    }
    for (std::size_t k = 0; k < found.size(); k++) {
        if (!found[k]) {
            if (why.empty()) why = std::string{NAMES[k]} + " is not in this process";
            return false;
        }
        if (out[k].started) {
            why = "the running game has used them already";
            return false;
        }
    }
    return true;
}

// an uncompressed NSO: a 0x100 byte header, then code, read-only data and data as they are.
// The build id (0x40, 32 bytes) is left zero: the caller puts the SHA-256 of everything after the header there.
inline std::vector<std::uint8_t> MakeNso(const Module& m) {
    const std::uint32_t text = m.text_size, ro = m.ro_size, data = m.data_size;
    std::vector<std::uint8_t> nso(0x100 + std::size_t{text} + ro + data);
    const auto put = [&nso](std::size_t at, std::uint32_t v) { std::memcpy(nso.data() + at, &v, sizeof(v)); };
    std::memcpy(nso.data(), "NSO0", 4);
    // segments at 0x10, 0x20, 0x30: file offset, memory offset, size
    const std::uint32_t segments[3][3]{{0x100, 0, text}, {0x100 + text, text, ro}, {0x100 + text + ro, text + ro, data}};
    for (int k = 0; k < 3; k++) {
        for (int j = 0; j < 3; j++) put(0x10 + 0x10 * k + 4 * j, segments[k][j]);
        put(0x60 + 4 * k, segments[k][2]); // stored size: not compressed
    }
    put(0x3C, m.bss_size);
    put(0x90, m.dynstr_off);
    put(0x94, m.dynstr_size);
    put(0x98, m.dynsym_off);
    put(0x9C, m.dynsym_size);
    std::memcpy(nso.data() + 0x100, m.base, nso.size() - 0x100);
    return nso;
}

// The loader reads a module as a Zstandard frame with the content size in its header. This one keeps the bytes
// as they are (raw blocks): the Hub's zstd has no compressor.
inline std::vector<std::uint8_t> ZstdStore(std::span<const std::uint8_t> in) {
    constexpr std::size_t BLOCK = 128 * 1024;
    std::vector<std::uint8_t> out;
    out.reserve(9 + in.size() + 3 * (in.size() / BLOCK + 1));
    const auto put = [&out](std::size_t v, int bytes) {
        for (int k = 0; k < bytes; k++) out.push_back(static_cast<std::uint8_t>(v >> (8 * k)));
    };
    put(0xFD2FB528, 4);
    put(0xA0, 1); // one segment, a 4 byte content size
    put(in.size(), 4);
    std::size_t at = 0;
    do {
        const auto n = std::min(BLOCK, in.size() - at);
        put(n << 3 | (at + n == in.size()), 3); // bit 0: the last block
        out.insert(out.end(), in.begin() + at, in.begin() + at + n);
        at += n;
    } while (at < in.size());
    return out;
}

} // namespace sphaira::nx2_compat
