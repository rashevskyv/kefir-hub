#pragma once

#include "nanovg.h"

namespace sphaira::ui::gfx {

// The icons of Kefir Hub that are drawn as shapes, not loaded as pictures.
enum class VectorIcon : unsigned char {
    // files, in the order of ThemeEntryID_ICON_AUDIO ... ThemeEntryID_ICON_NRO
    Audio,
    Video,
    Image,
    File,
    Folder,
    Zip,
    Nro,

    // tiles of the Tools tab and of Game Tools
    FileBrowser,
    Games,
    Themes,
    Updater,
    Software,
    Tools,
    KefirSettings,
    Settings,
    Transfer,
    Saves,
    Cheats,
    Emulators,
    Shops,
    Translations,

    // marks of the App Store; they have their own colours
    MarkGet,
    MarkInstalled,
    MarkLocal,
    MarkUpdate,

    Count,
};

// size x size at x, y. The icon has two layers of the colour: a see-through back and a solid front.
void drawVectorIcon(NVGcontext* vg, float x, float y, float size, VectorIcon icon, const NVGcolor& colour);

} // namespace sphaira::ui::gfx
