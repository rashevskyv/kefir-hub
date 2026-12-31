// Grouping a Switch 1 game with its update and DLC, and reading a PFS0 table (include/nsp_dump.hpp).
#include "nsp_dump.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::nsp_dump;

namespace {

void Put(std::vector<uint8_t>& out, uint64_t v, int bytes) {
    for (int i = 0; i < bytes; i++) out.push_back(static_cast<uint8_t>(v >> (8 * i)));
}

// a PFS0 with these files, one after another
std::vector<uint8_t> Pfs0(const std::vector<std::pair<std::string, size_t>>& files) {
    std::vector<uint8_t> out{'P', 'F', 'S', '0'}, names, table;
    uint64_t at = 0;
    for (const auto& [name, size] : files) {
        Put(table, at, 8);
        Put(table, size, 8);
        Put(table, names.size(), 4);
        Put(table, 0, 4);
        names.insert(names.end(), name.begin(), name.end());
        names.push_back(0);
        at += size;
    }
    Put(out, files.size(), 4);
    Put(out, names.size(), 4);
    Put(out, 0, 4);
    out.insert(out.end(), table.begin(), table.end());
    out.insert(out.end(), names.begin(), names.end());
    out.insert(out.end(), at, 0xAB);
    return out;
}

Read From(const std::vector<uint8_t>& data) {
    return [&data](void* out, uint64_t off, size_t size) {
        if (off > data.size() || size > data.size() - off) return false;
        std::memcpy(out, data.data() + off, size);
        return true;
    };
}

} // namespace

int main() {
    // the ids of Age of Calamity: the game, its update, a DLC
    assert(KindOf(0x01002B00111A2000) == Kind::Base);
    assert(KindOf(0x01002B00111A2800) == Kind::Update);
    assert(KindOf(0x01002B00111A3002) == Kind::Dlc);
    assert(KindOf(0x01002B00111A3800) == Kind::Dlc);
    assert(AppOf(0x01002B00111A2800) == 0x01002B00111A2000);
    assert(AppOf(0x01002B00111A3002) == 0x01002B00111A2000);

    const auto nsp = Pfs0({{"aa.nca", 100}, {"0100ae00096ea800000000000000000b.tik", 0x2C0}});
    Table table;
    assert(ReadTable(From(nsp), table));
    assert(table.files.size() == 2 && table.files[0].name == "aa.nca" && table.files[0].size == 100);
    assert(table.files[1].offset == table.head.size() + 100);
    assert(table.end == nsp.size());
    assert(TicketTitle(table) == 0x0100AE00096EA800);
    // several contents in one file: the game's own ticket wins, whatever the order
    Table multi;
    assert(ReadTable(From(Pfs0({{"01002b00111a2800000000000000000b.tik", 1}, {"01002b00111a2000000000000000000b.tik", 1}})), multi));
    assert(TicketTitle(multi) == 0x01002B00111A2000);
    // a half copy: the table reads, the end is past what there is
    const std::vector<uint8_t> half(nsp.begin(), nsp.begin() + table.head.size() + 50);
    assert(ReadTable(From(half), table) && table.end > half.size());
    assert(!ReadTable(From(std::vector<uint8_t>(64, 'x')), table));

    // the card of the report: DE with no id in a name, AoC with ids, an update of another folder
    const std::vector<Dump> dumps{
        {"/g", "de.nsp", "de", 0x0100AE00096EA000, false},
        {"/g", "[update] de.nsp", "[update] de", 0x0100AE00096EA800, false},
        {"/a", "aoc.nsz", "aoc", 0x01002B00111A2000, false},
        {"/a", "aoc dlc.nsz", "aoc dlc", 0x01002B00111A3002, false},
        {"/elsewhere", "upd.nsp", "upd", 0x01002B00111A2800, false},
        {"/g", "de.nsp.update.nsp", "de.nsp.update", 0, true},
        {"/g", "other [dlc].nsp", "other", 0, true},
        {"/g", "noid.nsp", "noid", 0, false},
    };
    const auto of = Group(dumps);
    assert(of[0] == -1 && of[1] == 0 && of[2] == -1 && of[3] == 2);
    assert(of[4] == -1); // NX2 Flow would not see it
    assert(of[5] == 0);  // by name
    assert(of[6] == -1 && of[7] == -1);

    // the badges do not depend on the order of the files in the folder: a game listed after its update
    const std::vector<Dump> late{{"/g", "upd.nsp", "upd", 0x0100AE00096EA800, false}, {"/g", "de.nsp", "de", 0x0100AE00096EA000, false}};
    const auto badges = Tally({{false, true, 0}, {}}, Group(late));
    assert(badges[1].base && badges[1].update && !badges[1].dlc);

    std::puts("nsp_dump: ok");
}
