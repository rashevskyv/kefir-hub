// An NSZ unpacked back to its NSP (include/nsz_stream.hpp): solid and block data, encrypted sections.
// zstd and AES are stand-ins: what is tested is where every byte goes.
#include "nsz_stream.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira;

namespace {

using Bytes = std::vector<uint8_t>;

void Put(Bytes& out, uint64_t v, int bytes) {
    for (int i = 0; i < bytes; i++) out.push_back(static_cast<uint8_t>(v >> (8 * i)));
}

void Append(Bytes& out, const Bytes& more) {
    out.insert(out.end(), more.begin(), more.end());
}

Bytes Pfs0(const std::vector<std::pair<std::string, Bytes>>& files) {
    Bytes out{'P', 'F', 'S', '0'}, names, table, data;
    for (const auto& [name, content] : files) {
        Put(table, data.size(), 8);
        Put(table, content.size(), 8);
        Put(table, names.size(), 4);
        Put(table, 0, 4);
        names.insert(names.end(), name.begin(), name.end());
        names.push_back(0);
        Append(data, content);
    }
    Put(out, files.size(), 4);
    Put(out, names.size(), 4);
    Put(out, 0, 4);
    Append(out, table);
    Append(out, names);
    Append(out, data);
    return out;
}

// the stand-in for zstd: pairs of (count, byte)
Bytes Pack(const Bytes& in) {
    Bytes out;
    for (size_t i = 0; i < in.size();) {
        size_t n = 1;
        while (i + n < in.size() && n < 255 && in[i + n] == in[i]) n++;
        out.push_back(static_cast<uint8_t>(n));
        out.push_back(in[i]);
        i += n;
    }
    return out;
}

struct Unpacker {
    int count = -1, left = 0;
    uint8_t byte = 0;

    nsz::Codec Codec() {
        return {[this] { count = -1; left = 0; },
            [this](const uint8_t* in, size_t in_size, size_t& in_at, uint8_t* out, size_t out_size, size_t& out_at) {
                while (out_at < out_size) {
                    if (left) {
                        out[out_at++] = byte;
                        left--;
                        continue;
                    }
                    if (in_at == in_size) break;
                    if (count < 0) {
                        count = in[in_at++];
                    } else {
                        byte = in[in_at++];
                        left = count;
                        count = -1;
                    }
                }
                return true;
            }};
    }
};

void Xor(const nsz::Section& s, uint64_t offset, uint8_t* data, size_t size) {
    assert(offset % 16 == 0);
    for (size_t i = 0; i < size; i++) data[i] ^= static_cast<uint8_t>(s.key[0] + s.counter[0] + (offset + i) * 7);
}

nsz::Section MakeSection(uint64_t offset, uint64_t size, uint64_t crypto) {
    nsz::Section s{offset, size, crypto, 0, {}, {}};
    s.key[0] = 0x5A;
    s.counter[0] = 3;
    return s;
}

// an NCA of `size` bytes as the dump holds it, and the NCZ made of it
struct Nca {
    Bytes nca, ncz;
};

Nca Make(size_t size, size_t block_log2) {
    const std::vector<nsz::Section> sections{MakeSection(0x4000, 0x6000, 3), MakeSection(0xA000, 0x1000, 1), MakeSection(0xB000, size - 0xB000, 4)};
    Bytes plain(size);
    for (size_t i = 0; i < size; i++) plain[i] = static_cast<uint8_t>(i / 64);
    // one stretch that does not pack: such a block is stored as it is
    for (size_t i = 0x8000; i < 0xC000 && i < size; i++) plain[i] = static_cast<uint8_t>(i * 31 + (i >> 8));

    Nca out;
    out.nca = plain;
    for (const auto& s : sections) {
        if (s.crypto == 3 || s.crypto == 4) Xor(s, s.offset, out.nca.data() + s.offset, s.size);
    }
    out.ncz.assign(out.nca.begin(), out.nca.begin() + 0x4000);
    Append(out.ncz, {'N', 'C', 'Z', 'S', 'E', 'C', 'T', 'N'});
    Put(out.ncz, sections.size(), 8);
    for (const auto& s : sections) {
        const auto* p = reinterpret_cast<const uint8_t*>(&s);
        out.ncz.insert(out.ncz.end(), p, p + sizeof(s));
    }
    const Bytes body(plain.begin() + 0x4000, plain.end());
    if (!block_log2) {
        Append(out.ncz, Pack(body));
        return out;
    }
    const size_t block = size_t{1} << block_log2, blocks = (body.size() + block - 1) / block;
    Append(out.ncz, {'N', 'C', 'Z', 'B', 'L', 'O', 'C', 'K', 2, 1, 0, static_cast<uint8_t>(block_log2)});
    Put(out.ncz, blocks, 4);
    Put(out.ncz, body.size(), 8);
    Bytes data;
    size_t raw = 0;
    for (size_t i = 0; i < blocks; i++) {
        const Bytes one(body.begin() + i * block, body.begin() + std::min(body.size(), (i + 1) * block));
        auto packed = Pack(one);
        if (packed.size() >= one.size()) {
            packed = one;
            raw++;
        }
        Put(out.ncz, packed.size(), 4);
        Append(data, packed);
    }
    assert(raw && raw < blocks); // both kinds are tried
    Append(out.ncz, data);
    return out;
}

void Check(size_t block_log2, size_t chunk, size_t ask) {
    const auto big = Make(0x19000, block_log2);
    const Bytes tik(0x2C0, 9);
    const auto nsz_file = Pfs0({{"0123456789abcdef0123456789abcdef.ncz", big.ncz}, {"x.tik", tik}});
    const auto nsp = Pfs0({{"0123456789abcdef0123456789abcdef.nca", big.nca}, {"x.tik", tik}});

    Unpacker unpacker;
    nsz::Stream stream{[&](void* out, uint64_t off, size_t size) {
        if (off > nsz_file.size() || size > nsz_file.size() - off) return false;
        std::memcpy(out, nsz_file.data() + off, size);
        return true;
    }, unpacker.Codec(), Xor, chunk};
    assert(stream.Open());
    assert(stream.Size() == nsp.size());
    assert(stream.Entries()[0].packed && stream.Entries()[0].name.ends_with(".nca") && !stream.Entries()[1].packed);

    Bytes out, buf(ask);
    for (;;) {
        const auto n = stream.Next(buf.data(), buf.size());
        assert(n >= 0);
        if (!n) break;
        out.insert(out.end(), buf.begin(), buf.begin() + n);
    }
    assert(out == nsp);
}

} // namespace

int main() {
    Check(0, 0x100, 0x333);       // one stream, small steps
    Check(0, 1 << 20, 1 << 20);   // all at once
    Check(14, 0x100, 0x7000);     // blocks of 16 KiB
    Check(14, 0x6000, 0x111);

    // a cut file is refused or ends in an error, never in wrong bytes with no error
    auto cut = Pfs0({{"a.ncz", Make(0x19000, 0).ncz}});
    cut.resize(cut.size() - 100);
    Unpacker unpacker;
    nsz::Stream stream{[&](void* out, uint64_t off, size_t size) {
        if (off > cut.size() || size > cut.size() - off) return false;
        std::memcpy(out, cut.data() + off, size);
        return true;
    }, unpacker.Codec(), Xor, 0x1000};
    assert(stream.Open());
    Bytes buf(0x1000);
    int64_t n;
    while ((n = stream.Next(buf.data(), buf.size())) > 0) {}
    assert(n < 0);

    std::puts("nsz_stream: ok");
}
