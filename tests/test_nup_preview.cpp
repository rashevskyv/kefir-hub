#include "nup_preview.hpp"
#include "nup_split_reader.hpp"

#include <cstdio>
#include <map>
#include <vector>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

using namespace sphaira;
using Bytes = std::vector<uint8_t>;

static void Put(Bytes& b, size_t at, uint64_t v, int n) {
    for (int i = 0; i < n; i++) b[at + i] = uint8_t(v >> (8 * i));
}

static Bytes Npdm(uint32_t rm_mib, uint32_t sr_mib) {
    Bytes h(0x80, 0);
    std::memcpy(h.data(), "META", 4);
    Put(h, 16, uint64_t(rm_mib) << 20, 4);
    Put(h, 20, uint64_t(sr_mib) << 20, 4);
    return h;
}

static void Fact(Bytes& meta, unsigned kind, const Bytes& data) {
    const size_t at = meta.size();
    meta.resize(at + 8 + data.size());
    Put(meta, at, kind, 2);
    Put(meta, at + 4, data.size(), 4);
    std::memcpy(meta.data() + at + 8, data.data(), data.size());
}

static Bytes Str(const char* s) {
    return Bytes(s, s + std::strlen(s));
}

struct Pack {
    uint64_t id;
    uint32_t version;
    uint8_t kind;
    Bytes meta;
};

// header, TOC with only the package table, a data byte, then each package's meta block
static Bytes Build(const std::vector<Pack>& packs) {
    const uint64_t toc = 0x80, toc_size = 48 + 64 * packs.size(), data_at = toc + toc_size;
    Bytes f(data_at + 16, 0);
    std::memcpy(f.data(), "NUP\1", 4);
    Put(f, 8, toc, 8);
    Put(f, 16, toc_size, 8);
    Put(f, 56, data_at, 8);
    Put(f, 72, packs.size(), 4);
    std::memcpy(f.data() + toc, "TOC\1", 4);
    Put(f, toc + 4, packs.size(), 4);
    for (size_t i = 0; i < packs.size(); i++) {
        const size_t p = toc + 48 + 64 * i;
        Put(f, p, packs[i].id, 8);
        Put(f, p + 20, packs[i].version, 4);
        f[p + 24] = packs[i].kind;
        Put(f, p + 32, f.size(), 8);
        Put(f, p + 40, packs[i].meta.size(), 4);
        f.insert(f.end(), packs[i].meta.begin(), packs[i].meta.end());
    }
    Put(f, 64, f.size(), 8); // declared size
    return f;
}

static nup_preview::ReadFn Reader(const Bytes& f, uint64_t limit) {
    return [&f, limit](uint64_t at, void* out, size_t n) {
        if (at > limit || n > limit - at) return false;
        std::memcpy(out, f.data() + at, n);
        return true;
    };
}

int main() {
    Bytes base, update;
    Bytes nacp(0x4000, 0);
    nacp[0x3078] = 0x5a; // the owner of the save
    Fact(base, 0, Npdm(64, 0));
    Fact(base, 1, nacp);
    Fact(base, 4, Str("Splatoon Raiders"));
    Fact(base, 5, Str("Nintendo"));
    Fact(base, 3, Str("1.0.0"));
    Fact(update, 0, Npdm(128, 20));
    Fact(update, 3, Str("1.0.1"));
    Fact(update, 2, Bytes{0xff, 0xd8, 0xff, 0xe0, 1, 2, 3});
    // the update is listed first: the order in the file does not matter, the version does
    const auto f = Build({{0x0400380020056800, 65536, 1, update}, {0x0400380020056000, 0, 0, base}});

    const auto p = nup_preview::Read(Reader(f, f.size()), f.size());
    CHECK(p.ok);
    CHECK(p.title_id == 0x0400380020056000);
    CHECK(p.title == "Splatoon Raiders");     // only the base has one
    CHECK(p.version == "1.0.1");              // the update's wins
    CHECK(p.memory.ok && p.memory.rm_mib == 128 && p.memory.sr_mib == 20);
    CHECK(p.icon_size == 7 && f[p.icon_at] == 0xff);
    CHECK(p.nacp_size == 0x4000 && f[p.nacp_at + 0x3078] == 0x5a); // the update has none: the base's
    CHECK(p.has_base && p.has_update && p.update_version == 65536 && p.dlc_count == 0);
    CHECK(p.publisher == "Nintendo");
    CHECK(p.parts.size() == 2 && p.parts[0].kind == 1 && p.parts[0].version == 65536 && p.parts[1].id == 0x0400380020056000);

    // base + two add-ons; and an update-only NUP has no base
    const auto d = Build({{0x0400380020056000, 0, 0, base}, {0x0400380020056001, 0, 2, {}}, {0x0400380020056002, 0, 2, {}}});
    const auto pd = nup_preview::Read(Reader(d, d.size()), d.size());
    CHECK(pd.has_base && !pd.has_update && pd.dlc_count == 2);
    const auto u = Build({{0x0400380020056800, 131072, 1, update}});
    const auto pu = nup_preview::Read(Reader(u, u.size()), u.size());
    CHECK(!pu.has_base && pu.has_update && pu.update_version == 131072 && pu.title_id == 0x0400380020056000);

    // a split NUP: the meta blocks are at the end, past the first part. The header still reads.
    const auto cut = nup_preview::Read(Reader(f, f.size() - update.size() - base.size()), f.size());
    CHECK(cut.ok && cut.title.empty() && !cut.memory.ok && !cut.icon_size);

    // The menu's reader must join parts even when the TOC and icon cross boundaries.
    const size_t split1 = 0x83, split2 = p.icon_at + 2;
    const std::map<std::string, Bytes> files{
        {"game.nup.001", Bytes(f.begin(), f.begin() + split1)},
        {"game.nup.002", Bytes(f.begin() + split1, f.begin() + split2)},
        {"game.nup.003", Bytes(f.begin() + split2, f.end())}, {"game.nup", f},
    };
    auto size_of = [&files](const std::string& name, uint64_t& size) {
        auto it = files.find(name);
        if (it == files.end()) return false;
        size = it->second.size();
        return true;
    };
    auto read_file = [&files](const std::string& name, uint64_t at, void* out, size_t n) {
        auto it = files.find(name);
        if (it == files.end() || at > it->second.size() || n > it->second.size() - at) return false;
        std::memcpy(out, it->second.data() + at, n);
        return true;
    };
    nup_split::Reader split{"game.nup.001", split1, size_of, read_file};
    CHECK(split.Size() == f.size());
    const auto read_split = [&split](uint64_t at, void* out, size_t n) { return split.Read(at, out, n); };
    const auto ps = nup_preview::Read(read_split, f.size());
    CHECK(ps.ok && ps.title == p.title && ps.publisher == p.publisher && ps.version == p.version);
    CHECK(ps.title_id == p.title_id && ps.memory.ok && ps.memory.rm_mib == p.memory.rm_mib && ps.memory.sr_mib == p.memory.sr_mib);
    CHECK(ps.icon_at == p.icon_at && ps.icon_size == p.icon_size && ps.parts.size() == p.parts.size());
    Bytes icon(ps.icon_size);
    CHECK(read_split(ps.icon_at, icon.data(), icon.size()));
    CHECK(std::equal(icon.begin(), icon.end(), f.begin() + p.icon_at));
    Bytes all(f.size());
    CHECK(read_split(0, all.data(), all.size()) && all == f);
    uint8_t byte{};
    CHECK(!read_split(f.size(), &byte, 1));
    nup_split::Reader whole{"game.nup", f.size(), size_of, read_file};
    CHECK(whole.Size() == f.size());
    CHECK(whole.Read(p.icon_at, icon.data(), icon.size()));
    CHECK(!whole.Read(f.size(), &byte, 1));
    auto missing = [&files](const std::string& name, uint64_t& size) {
        if (name == "game.nup.002") return false;
        auto it = files.find(name);
        if (it == files.end()) return false;
        size = it->second.size();
        return true;
    };
    nup_split::Reader incomplete{"game.nup.001", split1, missing, read_file};
    CHECK(incomplete.Size() == split1);
    CHECK(!incomplete.Read(split1 - 1, all.data(), 2));

    // Switch 1 containers use the same reader, including the read of an icon across parts.
    for (const auto* ext : {"xci", "nsp", "nsz"}) {
        const auto prefix = std::string{"game."} + ext;
        const std::map<std::string, Bytes> parts{
            {prefix + ".001", Bytes(f.begin(), f.begin() + split1)},
            {prefix + ".002", Bytes(f.begin() + split1, f.begin() + split2)},
            {prefix + ".003", Bytes(f.begin() + split2, f.end())},
        };
        const auto part_size = [&parts](const std::string& name, uint64_t& size) {
            const auto it = parts.find(name);
            if (it == parts.end()) return false;
            size = it->second.size();
            return true;
        };
        const auto part_read = [&parts](const std::string& name, uint64_t at, void* out, size_t n) {
            const auto it = parts.find(name);
            if (it == parts.end() || at > it->second.size() || n > it->second.size() - at) return false;
            std::memcpy(out, it->second.data() + at, n);
            return true;
        };
        nup_split::Reader source{prefix + ".001", split1, part_size, part_read};
        CHECK(source.Size() == f.size());
        CHECK(source.Read(0, all.data(), all.size()) && all == f);
        CHECK(source.Read(p.icon_at, icon.data(), icon.size()));
        CHECK(std::equal(icon.begin(), icon.end(), f.begin() + p.icon_at));
    }

    auto bad = f;
    bad[3] = 2;
    CHECK(!nup_preview::Read(Reader(bad, bad.size()), bad.size()).ok);
    CHECK(!nup_preview::Read(Reader(f, 0x40), 0x40).ok);

    // older BreRun builds numbered the facts from 1
    Bytes old;
    Fact(old, 1, Npdm(48, 0));
    Fact(old, 5, Str("Old"));
    const auto o = Build({{0x0400000000001000, 0, 0, old}});
    const auto po = nup_preview::Read(Reader(o, o.size()), o.size());
    CHECK(po.memory.ok && po.memory.rm_mib == 48 && po.title == "Old");

    using nup_preview::Fit;
    const npdm::Memory donor{true, 192, 64}, small{true, 64, 0}, none{};
    CHECK(nup_preview::Fits(p.memory, donor) == Fit::Fits);
    CHECK(nup_preview::Fits(p.memory, small) == Fit::TooSmall);
    CHECK(nup_preview::Fits(p.memory, none) == Fit::Unknown);

    std::printf("test_nup_preview: %d checks passed\n", g_checks);
    return 0;
}
