#include "ui/icon_source.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "image.hpp"
#include "media_picture.hpp"
#include "nro.hpp"
#include "path_util.hpp"
#include "ui/menus/file_picker.hpp"
#include "ui/menus/filebrowser/filebrowser_internal.hpp"
#include "ui/menus/music_menu.hpp"
#include "ui/menus/video_menu.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/steamgriddb_icon.hpp"

#include <functional>
#include <memory>
#include <utility>

namespace sphaira::ui::icon_source {
namespace {

using Picker = menu::filepicker::Menu;
using Source = menu::filebrowser::FsEntry;
using Stop = std::function<bool()>;

auto ReadFile(const fs::FsPath& path, const Source& source, const Stop& stop) -> ImageResult {
    const auto ext = path::Extension(path.s);
    if (media::IsMusic(ext)) {
        return media::ReadCover(path, stop);
    }
    if (path::EqualsIC(ext, "nro")) {
        const auto fs = menu::filebrowser::OpenFs(source, true);
        const auto icon = nro_get_icon(path, fs.get());
        return icon.empty() ? ImageResult{} : ImageLoadIcon(icon);
    }
    const bool jpeg = path::EqualsIC(ext, "jpg") || path::EqualsIC(ext, "jpeg");
    return ImageLoadFromFile(path, jpeg ? ImageFlag_JPEG : ImageFlag_None);
}

// Reads a picture and opens the crop. slow: behind a progress box.
void Crop(std::string name, bool slow, std::function<ImageResult(const Stop&)> read, std::string none, Callback on_icon) {
    const auto finish = [name, none, on_icon](ImageResult&& image) {
        if (image.data.empty() || image.w <= 0 || image.h <= 0) {
            App::Notify(none);
        } else {
            image_crop::Show(std::move(image), name, on_icon);
        }
    };
    if (!slow) {
        finish(read([]() { return false; }));
        return;
    }
    const auto image = std::make_shared<ImageResult>();
    auto box = std::make_unique<ProgressBox>(0, "Loading"_i18n, name, [read, image](auto pbox) -> Result {
        *image = read([pbox]() { return pbox->ShouldExit(); });
        R_UNLESS(!pbox->ShouldExit(), Result_TransferCancelled);
        R_SUCCEED();
    }, [finish, image](Result rc) {
        if (R_SUCCEEDED(rc)) {
            finish(std::move(*image));
        }
    }, 1, PRIO_PREEMPTIVE, media::PICTURE_STACK);
    box->SetCancelWithoutConfirm(true);
    App::Push(std::move(box));
}

// The picker is below every screen of the choice, so it outlives them. It stays open until the icon is there.
void OpenFile(Picker* picker, const fs::FsPath& path, const Source& source, const Callback& on_icon) {
    const auto name = path.toString().substr(std::string_view{path.s}.rfind('/') + 1);
    const auto ext = path::Extension(path.s);

    if (media::IsVideo(ext)) {
        const auto slot = std::make_shared<menu::video::Menu*>();
        auto player = std::make_unique<menu::video::Menu>(path, [slot, picker, path, name, on_icon](double time) {
            Crop(name + ", " + menu::video::FormatClock(time), true,
                [path, time](const Stop& stop) { return media::ReadFrame(path, time, stop); },
                "The selected icon is not a valid image"_i18n,
                [slot, picker, on_icon](std::vector<u8> icon, std::string from) {
                    on_icon(std::move(icon), std::move(from));
                    (*slot)->SetPop();
                    picker->SetPop();
                });
        });
        *slot = player.get();
        App::Push(std::move(player));
        return;
    }

    const auto music = media::IsMusic(ext);
    const auto none = music ? "This file has no cover"_i18n
        : path::EqualsIC(ext, "nro") ? "The selected file has no icon"_i18n : "The selected icon is not a valid image"_i18n;
    Crop(name, music || source.type != menu::filebrowser::FsType::Sd,
        [path, source](const Stop& stop) { return ReadFile(path, source, stop); }, none,
        [picker, on_icon](std::vector<u8> icon, std::string from) {
            on_icon(std::move(icon), std::move(from));
            picker->SetPop();
        });
}

void PickFile(const Callback& on_icon) {
    std::vector<std::string> filter{"png", "jpg", "jpeg", "bmp", "gif", "nro"};
    filter.insert(filter.end(), std::begin(menu::video::EXTENSIONS), std::end(menu::video::EXTENSIONS));
    filter.insert(filter.end(), std::begin(menu::music::EXTENSIONS), std::end(menu::music::EXTENSIONS));

    const auto slot = std::make_shared<Picker*>();
    auto picker = std::make_unique<Picker>(menu::filepicker::LocationCallback{[slot, on_icon](const fs::FsPath& path, const Source& source) {
        OpenFile(*slot, path, source, on_icon);
        return false;
    }}, filter);
    *slot = picker.get();
    picker->SetTitle("Choose a file"_i18n);
    picker->OfferEverySource();
    App::Push(std::move(picker));
}

} // namespace

void Show(std::string query, Callback on_icon, std::vector<u8> default_icon, int preview) {
    const auto cb = [query, on_icon, default_icon](auto index) {
        if (!index) {
            return;
        }
        if (*index == 0) {
            PickFile(on_icon);
        } else if (*index == 1) {
            steamgriddb::ShowIconPicker(query, [on_icon](std::vector<u8> icon) { on_icon(std::move(icon), "SteamGridDB"); });
        } else {
            on_icon(default_icon, "Default icon"_i18n);
        }
    };
    auto box = default_icon.empty()
        ? std::make_unique<OptionBox>("Choose Icon Source"_i18n, "Local File"_i18n, "SteamGridDB"_i18n, cb, preview)
        : std::make_unique<OptionBox>("Choose Icon Source"_i18n, "Local File"_i18n, "SteamGridDB"_i18n, "Default icon"_i18n, 0, cb, preview);
    box->SetCancel();
    App::Push(std::move(box));
}

} // namespace sphaira::ui::icon_source
