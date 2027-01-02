// Console Transfer, installed games over a USB cable: the receiver's side of the mods and the saves. The sender's
// list ends with EXTRAS_NAME; its content names their files, and each is asked for by its path on the sender.
#if ENABLE_NETWORK_INSTALL

#include "console_games_transfer_internal.hpp"

#include "ui/menus/save_menu.hpp"

#include "defines.hpp"
#include "threaded_file_transfer.hpp"
#include "yati/source/usb.hpp"

#include <algorithm>
#include <cstring>
#include <vector>

namespace sphaira::ui::menu::games_transfer {
namespace {

// the list on the cable has no sizes: the sender pads with zeros past the end.
constexpr u64 FIRST_READ = 0x10000;
constexpr u64 MAX_LIST = 16 * 1024 * 1024;

Result ReadList(yati::source::Usb& usb, std::vector<u8>& data) {
    usb.SetFileNameForTranfser(sphaira::games_transfer::EXTRAS_NAME);
    const auto read_up_to = [&](u64 end) -> Result {
        u64 off = data.size();
        data.resize(end);
        while (off < end) {
            u64 got{};
            R_TRY(usb.Read(data.data() + off, off, std::min<u64>(end - off, 1024 * 1024), &got));
            R_UNLESS(got, Result_FsInvalidType);
            off += got;
        }
        R_SUCCEED();
    };

    data.clear();
    R_TRY(read_up_to(FIRST_READ));
    u64 length{};
    std::memcpy(&length, data.data(), sizeof(length));
    R_UNLESS(length && length <= MAX_LIST, Result_FsInvalidType);
    if (const auto end = sizeof(length) + length; end > FIRST_READ) {
        R_TRY(read_up_to(end));
    }
    data.resize(sizeof(length) + length);
    data.erase(data.begin(), data.begin() + sizeof(length));
    R_SUCCEED();
}

} // namespace

Result ReceiveExtras(ProgressBox* pbox, yati::source::Usb& usb, std::vector<save::ReceivedSave>& out, std::vector<std::string>& report) {
    report.clear(); // a second try after the cable was lost
    std::vector<u8> data;
    R_TRY(ReadList(usb, data));
    yyjson_doc* doc = yyjson_read(reinterpret_cast<const char*>(data.data()), data.size(), 0);
    R_UNLESS(doc, Result_FsInvalidType);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));

    const Fetch fetch = [&usb](ProgressBox* box, fs::FsNativeSd& sd, const WireFile& wire, const fs::FsPath& to) -> Result {
        R_UNLESS(wire.size >= 0, Result_FsInvalidType);
        R_TRY(sd.CreateFile(to, wire.size, 0));
        if (!wire.size) {
            R_SUCCEED();
        }
        fs::File file;
        R_TRY(sd.OpenFile(to, FsOpenMode_Write, &file));
        usb.SetFileNameForTranfser(wire.path);
        return thread::Transfer(box, wire.size,
            [&](void* data, s64 off, s64 len, u64* bytes_read) { return usb.Read(data, off, len, bytes_read); },
            [&](const void* data, s64 off, s64 len) { return file.Write(off, data, len, FsWriteOption_None); });
    };

    size_t i, max;
    yyjson_val* v;
    yyjson_val* games = yyjson_obj_get(yyjson_doc_get_root(doc), "games");
    yyjson_arr_foreach(games, i, max, v) {
        const char* id = yyjson_get_str(yyjson_obj_get(v, "id"));
        const char* name = yyjson_get_str(yyjson_obj_get(v, "name"));
        if (!id || !*id) {
            continue;
        }
        RemoteGame game;
        game.id = id;
        game.name = name && *name ? name : id;
        ParseExtras(v, game);
        R_TRY(ReceiveMods(pbox, "", fetch, game, report));
        R_TRY(ReceiveSaves(pbox, fetch, game, out, report));
    }
    R_SUCCEED();
}

} // namespace sphaira::ui::menu::games_transfer

#endif
