#pragma once

// Game updates handed from one console to another by the system itself (the "Match Version with
// Local Users" machinery of ns and nim), so the receiving console needs no keys and checks every
// hash and signature on its own. The offer format and the nim protocol were worked out by
// ShareBridge (https://github.com/Cristonimus/ShareBridge, MIT, (c) 2026 Cristonimus); an offer
// from the Hub is understood by ShareBridge in DIRECT mode and the other way round.
// Pure logic, host-tested in tests/test_update_share.cpp; sockets and ns are in update_share_net.cpp.

#include "ui/menus/install_plan.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::update_share {

inline constexpr uint16_t OFFER_PORT = 55555;
inline constexpr uint16_t CONTENT_PORT = 55556;
inline constexpr uint8_t META_TYPE_PATCH = 0x81;
inline constexpr size_t MAX_KEYS = 18;
inline constexpr size_t MAX_RECORDS = 16;

enum OfferFlag : uint8_t {
    OfferFlag_MarkChecked = 1, // the sender could read the game's Switch 2 mark
    OfferFlag_Marked = 2,      // the game has a separate Switch 2 version
    OfferFlag_FromFile = 4,    // served from an update file: no share records
};

// NcmContentMetaKey
struct MetaKey {
    uint64_t id;
    uint32_t version;
    uint8_t type;
    uint8_t install_type;
    uint8_t padding[2];
};
static_assert(sizeof(MetaKey) == 0x10);

// what the sender tells the receiver before anything is transferred (ShareBridge "SBR3").
struct Offer {
    char magic[4];
    uint8_t platform; // 1 Switch 1, 2 Switch 2
    uint8_t flags;    // OfferFlag
    uint8_t reserved[2];
    uint64_t token;
    uint64_t application_id;
    uint32_t update_version;
    uint32_t key_count;
    uint32_t record_count;
    char display[0x10];
    char name[0x100];
    MetaKey keys[MAX_KEYS];
    alignas(8) uint8_t records[MAX_RECORDS][0x100]; // NsApplicationDeliveryInfo, signed by the system
};
static_assert(offsetof(Offer, keys) == 0x138 && offsetof(Offer, records) == 0x258 && sizeof(Offer) == 0x1258);

// text from the other side: always terminated, and no control character can fake a line of ours.
inline void CleanText(char* text, size_t size) {
    text[size - 1] = '\0';
    for (; *text; text++) {
        if (static_cast<uint8_t>(*text) < 0x20 || *text == 0x7F) {
            *text = ' ';
        }
    }
}

// true when the offer is one plain update of one game; also cleans its texts.
inline bool CheckOffer(Offer& o) {
    CleanText(o.name, sizeof(o.name));
    CleanText(o.display, sizeof(o.display));
    if (std::memcmp(o.magic, "SBR3", 4) || !o.application_id || (o.application_id & 0xFFF)) {
        return false;
    }
    if (!o.key_count || o.key_count > MAX_KEYS || o.record_count > MAX_RECORDS) {
        return false;
    }
    if (!o.record_count && !(o.flags & OfferFlag_FromFile)) {
        return false;
    }
    return std::all_of(o.keys, o.keys + o.key_count, [&o](const MetaKey& k) {
        return k.type == META_TYPE_PATCH && k.id == (o.application_id | 0x800)
            && k.version != 0 && k.install_type == 0;
    });
}

using Id = std::array<uint8_t, 16>;

// "<32 hex digits>" -> 16 bytes
inline auto ParseId(std::string_view hex) -> std::optional<Id> {
    Id out{};
    if (hex.size() != out.size() * 2) {
        return std::nullopt;
    }
    for (size_t i = 0; i < out.size(); i++) {
        const auto* p = hex.data() + i * 2;
        if (std::from_chars(p, p + 2, out[i], 16).ptr != p + 2) {
            return std::nullopt;
        }
    }
    return out;
}

struct Entry { // a file inside the NSP
    std::string name;
    int64_t offset{};
    int64_t size{};
};

struct Content {
    Id id{};
    int64_t offset{};
    int64_t size{};
};

// an update file, ready to be served the way a sending console serves its own.
struct Package {
    MetaKey key{};
    uint8_t platform{1}; // 2: Switch 2 format, set by whoever read the metadata nca
    Content meta{};      // the .cnmt.nca
    std::array<uint8_t, 32> meta_hash{}; // its sha256, filled in by the caller
    std::vector<Content> contents{};     // the metadata nca included
    std::vector<Content> tickets{};      // id = rights id
    Content cert{};
    int64_t total{};

    auto AppId() const { return key.id & ~uint64_t{0x800}; }
};

enum class PackageError {
    None,
    NotAnUpdate,  // no metadata, several titles, a game or a DLC
    Compressed,   // NSZ
    NoIdentity,   // no .cnmt.xml, and no [id][vN] in the file name
    MissingFiles, // the NSP lacks a file its own list names
};

namespace detail {

// text of the first <tag> in `xml`; empty when there is none.
inline auto Tag(std::string_view xml, std::string_view tag) -> std::string_view {
    const auto open = "<" + std::string{tag} + ">";
    const auto from = xml.find(open);
    if (from == xml.npos) {
        return {};
    }
    const auto start = from + open.size();
    const auto end = xml.find("</" + std::string{tag} + ">", start);
    return end == xml.npos ? std::string_view{} : xml.substr(start, end - start);
}

template <typename T>
inline auto Number(std::string_view s, int base) -> std::optional<T> {
    if (base == 16 && (s.starts_with("0x") || s.starts_with("0X"))) {
        s.remove_prefix(2);
    }
    T v{};
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v, base);
    return !s.empty() && r.ec == std::errc{} && r.ptr == s.data() + s.size() ? std::optional{v} : std::nullopt;
}

} // namespace detail

// the .cnmt.xml of an NSP: the entry to read before BuildPackage(), or null.
inline auto FindXml(const std::vector<Entry>& entries) -> const Entry* {
    const auto it = std::ranges::find_if(entries, [](const Entry& e) {
        return e.name.ends_with(".cnmt.xml") && e.size > 0 && e.size <= 1024 * 1024;
    });
    return it == entries.end() ? nullptr : &*it;
}

// what an NSP holds, told without any key: which update it is comes from its .cnmt.xml, else from the
// file name; the console asks for the files by content id, which is their name in the NSP.
inline auto BuildPackage(const std::vector<Entry>& entries, std::string_view file_name, std::string_view xml, Package& out) -> PackageError {
    out = {};
    const Entry* meta{};
    for (const auto& e : entries) {
        if (e.offset < 0 || e.size < 0) {
            return PackageError::NotAnUpdate;
        }
        const std::string_view name{e.name};
        if (name.ends_with(".ncz")) {
            return PackageError::Compressed;
        } else if (name.ends_with(".cnmt.nca")) {
            if (meta) {
                return PackageError::NotAnUpdate; // several titles in one file
            }
            meta = &e;
            const auto id = ParseId(name.substr(0, name.size() - 9));
            if (!id) {
                return PackageError::NotAnUpdate;
            }
            out.meta = {*id, e.offset, e.size};
            out.contents.push_back(out.meta);
        } else if (name.ends_with(".nca")) {
            if (const auto id = ParseId(name.substr(0, name.size() - 4))) {
                out.contents.push_back({*id, e.offset, e.size});
            }
        } else if (name.ends_with(".tik")) {
            if (const auto id = ParseId(name.substr(0, name.size() - 4)); id && e.size <= 0x4000) {
                out.tickets.push_back({*id, e.offset, e.size});
            }
        } else if (name.ends_with(".cert") && !out.cert.size && e.size <= 0x4000) {
            out.cert = {{}, e.offset, e.size};
        }
    }
    if (!meta) {
        return PackageError::NotAnUpdate;
    }

    std::optional<uint64_t> id;
    std::optional<uint32_t> version;
    if (!xml.empty()) {
        const auto head = xml.substr(0, xml.find("<Content>"));
        id = detail::Number<uint64_t>(detail::Tag(head, "Id"), 16);
        version = detail::Number<uint32_t>(detail::Tag(head, "Version"), 10);
        if (id && version && detail::Tag(head, "Type") != "Patch") {
            return PackageError::NotAnUpdate;
        }
    }
    if (id && version) {
        for (auto pos = xml.find("<Content>"); pos != xml.npos; pos = xml.find("<Content>", pos + 1)) {
            const auto item = xml.substr(pos, xml.find("</Content>", pos) - pos);
            const auto type = detail::Tag(item, "Type");
            if (type == "Meta" || type == "DeltaFragment") { // a delta is never asked for
                continue;
            }
            const auto content = ParseId(detail::Tag(item, "Id"));
            if (!content || std::ranges::find(out.contents, *content, &Content::id) == out.contents.end()) {
                return PackageError::MissingFiles;
            }
        }
    } else {
        const auto named = ui::menu::dbi::ParseNameTitle(file_name);
        if (!named.id || !named.has_version) {
            return PackageError::NoIdentity;
        }
        id = named.id;
        version = named.version;
    }
    if ((*id & 0xFFF) != 0x800) {
        return PackageError::NotAnUpdate;
    }

    out.key = {*id, *version, META_TYPE_PATCH, 0, {}};
    for (const auto& c : out.contents) {
        out.total += c.size;
    }
    return PackageError::None;
}

// where Serve() gets its bytes and puts them. A false from any of them ends the transfer.
struct ServeIo {
    std::function<bool(void* buf, size_t size)> recv;
    std::function<bool(const void* buf, size_t size)> send;
    std::function<bool(void* buf, int64_t offset, size_t size)> read; // from the NSP
    std::function<void(int64_t served)> progress;
};

enum class ServeEnd {
    Finished, // the receiving system said it has everything
    Broken,   // the connection ended or the file could not be read
    Refused,  // a request that does not belong to this update
};

namespace detail {

struct MessageHead {
    char magic[4];
    uint8_t cmd;
    uint8_t reserved[3];
    uint64_t size;
};
static_assert(sizeof(MessageHead) == 0x10);

} // namespace detail

// answers the receiving system (nim) on one connection. `buf` is the caller's transfer buffer.
// Little-endian throughout, like both consoles.
inline auto Serve(const Package& p, const ServeIo& io, uint8_t* buf, size_t buf_size) -> ServeEnd {
    int64_t served{};
    const auto reply = [&io](uint8_t cmd, uint64_t size) {
        const detail::MessageHead head{{'L', 'D', 'R', 's'}, cmd, {}, size};
        return io.send(&head, sizeof(head));
    };
    const auto find = [](const std::vector<Content>& list, const uint8_t* id) -> const Content* {
        const auto it = std::ranges::find_if(list, [id](const Content& c) { return !std::memcmp(c.id.data(), id, c.id.size()); });
        return it == list.end() ? nullptr : &*it;
    };
    const auto send_file = [&](const Content& c, bool count) {
        for (int64_t off = 0; off < c.size;) {
            const auto part = static_cast<size_t>(std::min<int64_t>(buf_size, c.size - off));
            if (!io.read(buf, c.offset + off, part) || !io.send(buf, part)) {
                return false;
            }
            off += part;
            if (count) {
                served += part;
                io.progress(served);
            }
        }
        return true;
    };

    while (true) {
        detail::MessageHead head{};
        if (!io.recv(&head, sizeof(head))) {
            return ServeEnd::Broken;
        }
        const auto* payload = buf;
        if (std::memcmp(head.magic, "LDRq", 4) || head.size > std::min<size_t>(buf_size, 0x10000)) {
            return ServeEnd::Refused;
        }
        if (head.size && !io.recv(buf, head.size)) {
            return ServeEnd::Broken;
        }
        const bool has_id = head.size >= sizeof(Id);

        bool ok{};
        if (head.cmd == 0) {
            return ServeEnd::Finished;
        } else if (head.cmd == 1) { // the update's metadata: its hash and its NcmContentInfo
            if (head.size < 13 || std::memcmp(payload, &p.key, 13)) {
                return ServeEnd::Refused;
            }
            uint8_t info[56]{};
            std::memcpy(info, p.meta_hash.data(), 32);
            std::memcpy(info + 32, p.meta.id.data(), 16);
            for (int i = 0; i < 5; i++) {
                info[48 + i] = static_cast<uint8_t>(p.meta.size >> (8 * i));
            }
            ok = reply(1, sizeof(info)) && io.send(info, sizeof(info));
        } else if (head.cmd == 2) { // a content, as it is in the file
            const auto* c = has_id ? find(p.contents, payload) : nullptr;
            if (!c) {
                return ServeEnd::Refused;
            }
            ok = reply(2, c->size) && send_file(*c, true);
        } else if (head.cmd == 3) { // a ticket and its certificate
            const auto* t = has_id ? find(p.tickets, payload) : nullptr;
            if (!t) {
                return ServeEnd::Refused;
            }
            const uint32_t sizes[2]{static_cast<uint32_t>(t->size), static_cast<uint32_t>(p.cert.size)};
            ok = reply(3, sizeof(sizes) + t->size + p.cert.size) && io.send(sizes, sizeof(sizes))
                && send_file(*t, false) && send_file(p.cert, false);
        } else if (head.cmd == 4) {
            ok = reply(4, 0);
        } else {
            return ServeEnd::Refused;
        }
        if (!ok) {
            return ServeEnd::Broken;
        }
    }
}

} // namespace sphaira::update_share
