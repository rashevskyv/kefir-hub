#pragma once

#include "ui/types.hpp"
#include "ui/vector_icon.hpp"
#include "ui/motion.hpp"
#include "nanovg.h"
#include <initializer_list>
#include <string>
#include <utility>

namespace sphaira::ui {
struct Widget;
struct ScrollingText;
}

// The look of the Onyx theme (Theme::onyx) and the state of the animations.
// Every shape helper here draws exactly the old shape for the other themes.
namespace sphaira::ui::gfx {

// true while the Onyx theme is on, for the code that has no Theme at hand
bool isOnyx();

// Onest, the typeface of Onyx Shell. The files are ours: with their ascent and descent MIDDLE centres the capitals.
void loadOnyxFonts(NVGcontext* vg); // romfs has to be mounted
void addOnyxFallback(NVGcontext* vg, int font); // for the letters and button glyphs that Onest has not
void useThemeFont(NVGcontext* vg, const Theme& theme); // once per frame, nvgBeginFrame() resets the font
bool useBoldFont(NVGcontext* vg, bool bold); // false: the theme has no bold face

// the text, cut with "…" where it gets wider than w at the current font size
auto fitText(NVGcontext* vg, const std::string& text, float w) -> std::string;

// Onyx: every card, row and tile has one radius. Other themes: the radius that the caller had.
auto cardRadius(const Theme* theme, float fallback) -> float;

// text of a row that cannot be used now
auto disabledColour(const Theme* theme) -> NVGcolor;

// a dialog in the middle of the screen
void drawDialog(NVGcontext* vg, const Theme* theme, const Vec4& v, float fallback = 5.f);

// a panel at an edge of the screen: Onyx rounds the corners that look into the screen, other themes keep it square.
void drawSheet(NVGcontext* vg, const Theme* theme, const Vec4& v, ThemeEntryID id);

// the line under a header or above a footer. Onyx has none: a panel lies on top of the page, what scrolls out fades away.
void drawChromeLine(NVGcontext* vg, const Theme* theme, float x, float y, float w, ThemeEntryID id = ThemeEntryID_LINE);

// the focus ring of Onyx Shell: the colour wheel of the Switch 2 cursor behind a dark gap, no glow. false (nothing drawn) for the other themes.
bool drawCursorOnyx(NVGcontext* vg, const Theme* theme, float size, const Vec4& v, float radius);

// where the tabs of a tab bar are. Onyx: a capsule in the middle of the bar, other themes: the whole bar.
auto tabBody(const Vec4& bar, s64 count) -> Vec4;
constexpr float TAB_GAP = 4.f;
void drawTabCapsule(NVGcontext* vg, const Theme* theme, const Vec4& body, const char* const* labels, s64 count, s64 selected);

// the top right corner of Onyx Shell: clock, Wi-Fi, battery. Ends at right, centred on cy, returns the left edge.
struct StatusRow {
    const char* clock;
    int wifi; // 0 to 3 bars, -1 = no Wi-Fi connection
    unsigned battery; // %
    bool charging;
};
auto drawStatusRow(NVGcontext* vg, const Theme* theme, float right, float cy, const StatusRow& status) -> float;

// a game tile: the shadow under the selected one and the name below each of them
void drawTileShadow(NVGcontext* vg, const Vec4& tile);
void drawTileName(NVGcontext* vg, const Theme* theme, ScrollingText& scroll, const Vec4& tile, bool selected, const char* name);

// a card with a picture at its left: the picture, and the texts beside it as one block in the middle of the height (Onyx only)
auto cardPicture(const Theme* theme, const Vec4& card) -> Vec4;
void drawToolIcon(NVGcontext* vg, const Theme* theme, const Vec4& picture, VectorIcon icon); // the picture of a tile of the Tools tab (all themes)
struct CardText {
    std::string text;
    float size;
    NVGcolor colour;
};
void drawCardTexts(NVGcontext* vg, const Vec4& card, std::initializer_list<CardText> texts);

// an On/Off switch, its right end at x. The knob slides when the value under the cursor changes.
void drawToggle(NVGcontext* vg, const Theme* theme, float x, float cy, bool on, bool focused);

// 0 to 1 over the first moments an image is on screen
auto imageFade(int image) -> float;

// sets the accent colours of the theme to the one picked in Onyx Shell (its theme.ini on the SD card)
void applyOnyxAccent(Theme& theme);

} // namespace sphaira::ui::gfx

namespace sphaira::ui::motion {

// once per drawn frame: measures the time since the last one
void BeginFrame();
auto FrameDelta() -> float; // seconds

// steps the animation of the item under the cursor and keeps 60 fps until it is at rest
void StepFocus(Focus& focus);

// around the drawing of the item under the cursor: scales it while it is pressed and tells the ring how far it popped
struct FocusScope {
    FocusScope(NVGcontext* vg, const Focus& focus, Cursor& cursor, const Vec4& v);
    ~FocusScope();
    FocusScope(const FocusScope&) = delete;
private:
    NVGcontext* const m_vg;
    Cursor* const m_old_cursor;
};

// Only the outline moves; the selected item's content remains at its real position.
auto OutlineRect(const Vec4& target) -> Vec4;

// For focused controls drawn without List; nested list scopes restore this cursor.
struct CursorScope {
    explicit CursorScope(Cursor& cursor);
    ~CursorScope();
    CursorScope(const CursorScope&) = delete;
private:
    Cursor* const m_old_cursor;
};

// how far the item that is drawn now rose since the cursor landed on it, 0 to 1
auto FocusLift() -> float;

// draws with a part of the opacity. Scopes inside each other multiply.
struct Fade {
    Fade(NVGcontext* vg, float alpha);
    ~Fade();
    Fade(const Fade&) = delete;
private:
    NVGcontext* const m_vg;
    const float m_old;
};

// other colours for a while: what is drawn on a dialog or in a row reads them from the theme
struct Recolour {
    explicit Recolour(Theme* theme) : m_theme{theme} {}
    ~Recolour();
    Recolour(const Recolour&) = delete;
    void Set(ThemeEntryID id, const NVGcolor& colour);
private:
    Theme* const m_theme;
    std::pair<ThemeEntryID, NVGcolor> m_old[3]{};
    size_t m_count{};
};

// Onyx: around one item of a list. A row is a translucent card instead of text between two lines,
// an item that leaves the view fades out.
struct ItemScope {
    enum Kind { Tile, Line, Card };
    ItemScope(NVGcontext* vg, Theme* theme, const Vec4& item, const Vec4& view, Kind kind, bool focused);
private:
    Fade m_fade;
    Recolour m_colours;
};

// around the drawing of a widget: a page rises, a dialog grows, a panel slides in from its edge.
// Onyx: the rows and cards on a dialog or a panel are lighter than it, on a page they are dark glass.
struct OpenScope {
    OpenScope(NVGcontext* vg, Theme* theme, Widget& widget);
    ~OpenScope();
    OpenScope(const OpenScope&) = delete;
private:
    NVGcontext* const m_vg;
    const float m_alpha;
    Recolour m_colours;
};

// Onyx: a dialog or a panel fades out after it closed, and the page under a closed page comes in again.
// Closed() keeps only the place of the widget. Call it before the widget goes, Revealed() for the one that is on top now.
// All themes: a progress box that follows another one takes its place without an animation.
void Closed(const Widget& widget);
void Revealed(Widget& widget);
void DrawClosed(NVGcontext* vg, const Theme* theme);

// Onyx: how visible the key hints of a main page are. They go away after 3.5 s without input and come back with it.
auto HintFade(bool input) -> float;

// how far the page that is drawn now still has to rise. Its background cancels it: only the content moves.
auto PageOffset() -> float;

} // namespace sphaira::ui::motion
