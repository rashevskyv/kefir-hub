// The picture of a row of the Apps tab: the icon of the app's nro on the card, or a folder for a folder sync.
#include "ui/menus/kefir/kefir_apps.hpp"
#include "ui/vector_icon.hpp"
#include "app.hpp"

#include <algorithm>

namespace sphaira::ui::menu::kefir {

AppsTab::~AppsTab() {
    file_icon::FreeMosaic(m_icons);
}

void AppsTab::DrawRowIcon(NVGcontext* vg, Theme* theme, const Vec4& dest, const AppRow& row, bool& may_load) {
    if (row.source == AppSource::Sync) {
        DrawElement(dest, ThemeEntryID_ICON_FOLDER);
        return;
    }
    if (row.source == AppSource::Translation) { // not an app: no nro to read
        gfx::drawVectorIcon(vg, dest.x, dest.y, dest.w, gfx::VectorIcon::Translations, theme->GetColour(ThemeEntryID_TEXT));
        return;
    }
    auto it = std::ranges::find_if(m_icons.cells, [&row](const auto& c) { return row.path == c.path.s; });
    if (it == m_icons.cells.end()) {
        it = m_icons.cells.insert(it, file_icon::Cell{.path = row.path, .ext = "nro"});
    }
    if (may_load && !it->image) { // one icon a frame: reading an nro takes time
        may_load = false;
        file_icon::TryLoadCell(*it, nullptr);
    }
    file_icon::DrawFileThumb(vg, theme, dest, it->image, it->ext);
}

} // namespace sphaira::ui::menu::kefir
