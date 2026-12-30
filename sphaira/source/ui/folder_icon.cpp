#include "ui/folder_icon.hpp"

#include "app.hpp"
#include "app_paths.hpp"
#include "defines.hpp"
#include "device_last_path.hpp"
#include "folder_icon_index.hpp"
#include "i18n.hpp"
#include "image.hpp"
#include "log.hpp"
#include "ui/error_box.hpp"
#include "ui/file_icon.hpp"
#include "ui/icon_source.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/homebrew_internal.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/sidebar.hpp"
#include "ui/vector_icon.hpp"

#include <algorithm>
#include <map>
#include <optional>

namespace sphaira::ui::folder_icon {
namespace {

const auto DIR = paths::DATA_ROOT + "/folder_icons";
const auto INDEX = DIR + "/index.txt";

constexpr size_t KEEP = 96;       // textures: more than two screens of the smallest tiles
constexpr int A_FRAME = 3;        // read in one frame: the list must not stop
constexpr u64 FRAME_MS = 12;

struct Texture {
    int image;
    u64 used;
};

std::map<u32, Texture> g_textures; // by the number of the picture; 0: it cannot be read
std::optional<folder_icons::Index> g_index;
bool g_unread{}; // the file is there but cannot be read: a save would lose the icons of the user

auto Index() -> folder_icons::Index& {
    if (!g_index) {
        const auto text = menu::homebrew::LoadText(INDEX);
        g_unread = !text;
        g_index = folder_icons::Parse(text.value_or(""));
    }
    return *g_index;
}

auto PathOf(u32 id) -> fs::FsPath {
    return fs::FsPath{DIR + "/" + std::to_string(id) + ".jpg"};
}

void Forget(u32 id) {
    if (const auto it = g_textures.find(id); it != g_textures.end()) {
        if (it->second.image > 0) {
            nvgDeleteImage(App::GetVg(), it->second.image);
        }
        g_textures.erase(it);
    }
}

// keeps the changed index; false: nothing changed on the card, and the user knows
auto Save(folder_icons::Index index) -> bool {
    const Result rc = g_unread ? static_cast<Result>(Result_FsUnknownStdioError) : menu::settings::detail::WriteTextFile(INDEX, folder_icons::Format(index));
    if (R_FAILED(rc)) {
        App::PushErrorBox(rc, "Failed to save the icon"_i18n);
        return false;
    }
    g_index = std::move(index);
    return true;
}

void DeletePictures(const std::vector<u32>& ids) {
    for (const auto id : ids) {
        Forget(id);
        fs::FsNativeSd().DeleteFile(PathOf(id));
    }
}

void Set(const std::string& key, const std::vector<u8>& jpeg) {
    auto index = Index();
    const auto id = folder_icons::NextId(index);
    fs::FsNativeSd fs;
    fs.CreateDirectoryRecursively(fs::FsPath{DIR});
    if (const auto rc = fs.write_entire_file(PathOf(id), jpeg); R_FAILED(rc)) {
        App::PushErrorBox(rc, "Failed to save the icon"_i18n);
        return;
    }
    // only this folder: the ones below keep theirs
    std::vector<u32> old;
    if (const auto it = std::ranges::find(index, key, &folder_icons::Entry::key); it != index.end()) {
        old.push_back(std::exchange(it->id, id));
    } else {
        index.push_back({id, key});
    }
    if (Save(std::move(index))) {
        DeletePictures(old);
        App::Notify("Folder icon changed"_i18n);
    } else {
        fs.DeleteFile(PathOf(id));
    }
}

void Remove(const std::string& key) {
    auto index = Index();
    const auto id = folder_icons::Find(index, key);
    std::erase_if(index, [id](const auto& e) { return e.id == id; });
    if (Save(std::move(index))) {
        DeletePictures({id});
        App::Notify("Icon removed"_i18n);
    }
}

} // namespace

auto KeyOf(const menu::filebrowser::FsEntry& source, const fs::FsPath& path) -> std::string {
    using Type = menu::filebrowser::FsType;
    switch (source.type) {
        case Type::Sd: return SdKey(path.toString());
        case Type::Stdio: return folder_icons::Key(device_last_path::Key(source.name.s), source.root.s, path.s);
        case Type::Network: return folder_icons::Key(source.url.s, source.root.s, path.s);
        default: return {};
    }
}

auto SdKey(const std::string& path) -> std::string {
    return folder_icons::Key("sd", "/", path, true);
}

auto PlatformKey(const std::string& console) -> std::string {
    return folder_icons::Key("platform", "", console);
}

auto Any() -> bool {
    return !Index().empty();
}

auto Has(const std::string& key) -> bool {
    return folder_icons::Find(Index(), key) != 0;
}

auto Get(const std::string& key) -> int {
    const auto id = folder_icons::Find(Index(), key);
    if (!id) {
        return 0;
    }
    const auto now = armTicksToNs(armGetSystemTick()) / 1'000'000;
    if (const auto it = g_textures.find(id); it != g_textures.end()) {
        it->second.used = now;
        return it->second.image;
    }

    static u64 s_frame{};
    static int s_read{};
    if (now - s_frame >= FRAME_MS) {
        s_frame = now;
        s_read = 0;
    }
    if (s_read++ >= A_FRAME) {
        return COMES;
    }
    if (g_textures.size() >= KEEP) {
        Forget(std::ranges::min_element(g_textures, {}, [](const auto& t) { return t.second.used; })->first);
    }
    std::vector<u8> data;
    int image{};
    if (R_SUCCEEDED(fs::FsNativeSd().read_entire_file(PathOf(id), data))) {
        if (const auto icon = ImageLoadIcon(data); !icon.data.empty()) {
            image = std::max(0, nvgCreateImageRGBA(App::GetVg(), icon.w, icon.h, 0, icon.data.data()));
        }
    }
    g_textures[id] = {image, now};
    return image;
}

void Moved(const std::string& from, const std::string& to) {
    if (!Any()) {
        return;
    }
    auto index = Index();
    bool moved{};
    const auto gone = folder_icons::Move(index, from, to, moved);
    if (moved && Save(std::move(index))) {
        DeletePictures(gone);
    }
}

void Deleted(const std::string& key) {
    if (!Any()) {
        return;
    }
    auto index = Index();
    if (const auto gone = folder_icons::Drop(index, key); !gone.empty() && Save(std::move(index))) {
        DeletePictures(gone);
    }
}

void AddOptions(Sidebar* options, const std::string& key, const std::string& name) {
    if (key.empty()) {
        return;
    }
    options->Add<SidebarEntryCallback>("Change icon"_i18n, [key, name]() {
        icon_source::Show(name, [key](std::vector<u8> jpeg, std::string) { Set(key, jpeg); });
    }, true, "A picture, an NRO, a frame of a video, the cover of a song or SteamGridDB."_i18n)->SetIcon(ThemeEntryID_ICON_IMAGE);
    if (Has(key)) {
        options->Add<SidebarEntryCallback>("Remove icon"_i18n, [key]() {
            Remove(key);
        }, true, "Show the usual picture of the folder again."_i18n)->SetIcon(ActionIcon::Undo);
    }
}

void Draw(NVGcontext* vg, const Theme* theme, const Vec4& dest, int image, bool row) {
    const auto side = std::min(dest.w, dest.h);
    const Vec4 square{dest.x + (dest.w - side) / 2.f, dest.y + (dest.h - side) / 2.f, side, side};
    file_icon::DrawCover(vg, square, image, row ? 6.f : 8.f);
    const auto s = row ? 22.f : 36.f;
    const auto x = row ? square.x - 3.f : square.x + 6.f;
    const auto y = square.y + side - (row ? 19.f : 42.f);
    gfx::drawRect(vg, Vec4{x, y, s, s}, nvgRGBA(0x0d, 0x15, 0x1b, 0xdd), s * 0.24f);
    gfx::drawVectorIcon(vg, x + s * 0.14f, y + s * 0.14f, s * 0.72f, gfx::VectorIcon::Folder,
        theme->onyx ? file_icon::TypeColour(theme, ThemeEntryID_ICON_FOLDER) : nvgRGB(255, 255, 255));
}

} // namespace sphaira::ui::folder_icon
