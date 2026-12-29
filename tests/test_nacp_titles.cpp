// Host test for sphaira/include/nacp_titles.hpp
// LINK: -lz

#include "nacp_titles.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <zlib.h>

using namespace sphaira::nacp_titles;
using Bytes = std::vector<std::uint8_t>;

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

static void PutName(Bytes& table, std::size_t idx, const char* name) {
    std::snprintf(reinterpret_cast<char*>(&table[idx * ENTRY_SIZE]), NAME_SIZE, "%s", name);
}

static void PutAuthor(Bytes& table, std::size_t idx, const char* author) {
    std::snprintf(reinterpret_cast<char*>(&table[idx * ENTRY_SIZE + NAME_SIZE]), AUTHOR_SIZE, "%s", author);
}

static std::string GetName(const Bytes& block, std::size_t idx) {
    const char* s = reinterpret_cast<const char*>(&block[idx * ENTRY_SIZE]);
    return std::string(s, strnlen(s, NAME_SIZE));
}

static std::string GetAuthor(const Bytes& block, std::size_t idx) {
    const char* s = reinterpret_cast<const char*>(&block[idx * ENTRY_SIZE + NAME_SIZE]);
    return std::string(s, strnlen(s, AUTHOR_SIZE));
}

static Bytes PackBlock(const Bytes& table, std::size_t cut = 0) {
    Bytes block(BLOCK_SIZE, 0);
    z_stream z{};
    const int init_rc = deflateInit2(&z, 9, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY);
    if (init_rc != Z_OK) {
        return {};
    }
    z.next_in = const_cast<Bytef*>(table.data());
    z.avail_in = static_cast<uInt>(table.size());
    z.next_out = block.data() + sizeof(std::uint16_t);
    z.avail_out = static_cast<uInt>(BLOCK_SIZE - sizeof(std::uint16_t));
    const int def_rc = deflate(&z, Z_FINISH);
    const std::size_t total = z.total_out;
    deflateEnd(&z);
    if (def_rc != Z_STREAM_END || total < cut) {
        return {};
    }
    const auto size = static_cast<std::uint16_t>(total - cut);
    std::memcpy(block.data(), &size, sizeof(size));
    return block;
}

static Bytes MakeNacpFromBlock(const Bytes& block, std::uint8_t format = 1) {
    Bytes nacp(NACP_SIZE, 0);
    std::memcpy(nacp.data(), block.data(), BLOCK_SIZE);
    nacp[OFF_TITLES_DATA_FORMAT] = format;
    return nacp;
}

static int TestStandardUnpackAndIdempotence() {
    Bytes table(UNPACKED_SIZE, 0);
    PutName(table, 0, "The Legend of Zelda: Tears of the Kingdom");
    PutAuthor(table, 0, "Nintendo");
    PutName(table, 2, "\xE3\x82\xBC\xE3\x83\xAB\xE3\x83\x80");
    PutAuthor(table, 2, "Nintendo JP");
    PutName(table, 11, "\xD0\x97\xD0\xB5\xD0\xBB\xD1\x8C\xD0\xB4\xD0\xB0");
    PutName(table, 14, "\xE5\xA1\x9E\xE5\xB0\x94\xE8\xBE\xBE");
    // Author-only slot must be cleared so libnx does not select an empty-name entry.
    PutAuthor(table, 5, "Nintendo");
    // Full-width name and author without trailing NUL must be NUL-terminated.
    std::memset(&table[1 * ENTRY_SIZE], 'A', NAME_SIZE);
    std::memset(&table[1 * ENTRY_SIZE + NAME_SIZE], 'B', AUTHOR_SIZE);

    const Bytes packed = PackBlock(table);
    CHECK(!packed.empty());
    Bytes nacp = MakeNacpFromBlock(packed, 1);

    CHECK(UnpackNacp(nacp.data(), nacp.size()));
    CHECK(nacp[OFF_TITLES_DATA_FORMAT] == 0);
    CHECK(GetName(nacp, 0) == "The Legend of Zelda: Tears of the Kingdom");
    CHECK(GetAuthor(nacp, 0) == "Nintendo");
    CHECK(GetName(nacp, 2) == "\xE3\x82\xBC\xE3\x83\xAB\xE3\x83\x80");
    CHECK(GetAuthor(nacp, 2) == "Nintendo JP");
    CHECK(GetName(nacp, 11) == "\xD0\x97\xD0\xB5\xD0\xBB\xD1\x8C\xD0\xB4\xD0\xB0");
    CHECK(GetName(nacp, 14) == "\xE5\xA1\x9E\xE5\xB0\x94\xE8\xBE\xBE");
    CHECK(nacp[5 * ENTRY_SIZE] == 0 && nacp[5 * ENTRY_SIZE + NAME_SIZE] == 0);
    CHECK(nacp[1 * ENTRY_SIZE + NAME_SIZE - 1] == 0);
    CHECK(nacp[1 * ENTRY_SIZE + ENTRY_SIZE - 1] == 0);
    CHECK(GetName(nacp, 1).size() == NAME_SIZE - 1);
    CHECK(GetAuthor(nacp, 1).size() == AUTHOR_SIZE - 1);

    const Bytes after_first = nacp;
    CHECK(UnpackNacp(nacp.data(), nacp.size()));
    CHECK(nacp == after_first);
    return 0;
}

static int TestPlainAndEdgeCases() {
    // Plain NACP (titles_data_format == 0) is returned untouched.
    Bytes plain(NACP_SIZE, 0);
    PutName(plain, 0, "Metroid Dread");
    PutAuthor(plain, 0, "Nintendo");
    plain[OFF_TITLES_DATA_FORMAT] = 0;
    const Bytes plain_copy = plain;
    CHECK(UnpackNacp(plain.data(), plain.size()));
    CHECK(plain == plain_copy);

    Bytes table(UNPACKED_SIZE, 0);
    PutName(table, 0, "Zelda");
    PutAuthor(table, 0, "Nintendo");

    // Oversized buffer_size clamps to BLOCK_SIZE - 2.
    Bytes oversized = PackBlock(table);
    CHECK(!oversized.empty());
    oversized[0] = 0xFF;
    oversized[1] = 0xFF;
    CHECK(UnpackBlock(oversized.data()));
    CHECK(GetName(oversized, 0) == "Zelda");
    CHECK(GetAuthor(oversized, 0) == "Nintendo");

    // Missing final end-of-block byte when all 32 entries were already inflated.
    Bytes no_eos = PackBlock(table, 1);
    CHECK(!no_eos.empty());
    CHECK(UnpackBlock(no_eos.data()));
    CHECK(GetName(no_eos, 0) == "Zelda");

    // Title present only in extended FW 21+ slots (16..31) is promoted to slot 0.
    Bytes ext(UNPACKED_SIZE, 0);
    PutName(ext, 17, "Zelda PL");
    PutAuthor(ext, 17, "Nintendo");
    Bytes ext_packed = PackBlock(ext);
    CHECK(!ext_packed.empty());
    CHECK(UnpackBlock(ext_packed.data()));
    CHECK(GetName(ext_packed, 0) == "Zelda PL");
    CHECK(GetAuthor(ext_packed, 0) == "Nintendo");
    return 0;
}

static int TestFailureCasesLeaveBufferUnchanged() {
    auto expect_fail = [](Bytes block) -> bool {
        const Bytes before = block;
        return !UnpackBlock(block.data()) && block == before;
    };

    Bytes table(UNPACKED_SIZE, 0);
    PutName(table, 0, "Zelda");
    PutName(table, 2, "ゼルダ");
    PutName(table, 14, "塞尔达");

    // size == 0
    Bytes zero_size = PackBlock(table);
    CHECK(!zero_size.empty());
    zero_size[0] = 0;
    zero_size[1] = 0;
    CHECK(expect_fail(zero_size));

    // Truncated deflate stream
    Bytes truncated = PackBlock(table, 12);
    CHECK(!truncated.empty());
    CHECK(expect_fail(truncated));

    // All-zero uncompressed entries (no names)
    Bytes empty_entries = PackBlock(Bytes(UNPACKED_SIZE, 0));
    CHECK(!empty_entries.empty());
    CHECK(expect_fail(empty_entries));

    // Non-deflate garbage
    CHECK(expect_fail(Bytes(BLOCK_SIZE, 0x00)));
    CHECK(expect_fail(Bytes(BLOCK_SIZE, 0xFF)));

    // Null / too-small buffer in UnpackNacp
    CHECK(!UnpackNacp(nullptr, NACP_SIZE));
    Bytes small(NACP_SIZE - 1, 0);
    CHECK(!UnpackNacp(small.data(), small.size()));

    // UnpackNacp leaves format == 1 and contents untouched when block is corrupt.
    Bytes bad_nacp(NACP_SIZE, 0xAA);
    bad_nacp[OFF_TITLES_DATA_FORMAT] = 1;
    const Bytes bad_copy = bad_nacp;
    CHECK(!UnpackNacp(bad_nacp.data(), bad_nacp.size()));
    CHECK(bad_nacp == bad_copy);
    return 0;
}

int main() {
    if (TestStandardUnpackAndIdempotence() != 0) return 1;
    if (TestPlainAndEdgeCases() != 0) return 1;
    if (TestFailureCasesLeaveBufferUnchanged() != 0) return 1;

    std::printf("ok  nacp_titles: %d checks passed\n", g_checks);
    return 0;
}
