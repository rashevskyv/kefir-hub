// The file icons, the tiles of the Tools tab and the App Store marks as shapes: they stay sharp at any size,
// also in the dock, where the screen has 1.5 times more pixels. Every icon lives in a 100x100 box.
#include "ui/vector_icon.hpp"

#include <cstddef>
#include <initializer_list>

namespace sphaira::ui::gfx {
namespace {

constexpr float BACK = 0.5f; // how solid the back layer is

struct Corner {
    float x, y;
    float r{}; // how round it is
};

struct Pen {
    NVGcontext* vg;
    NVGcolor colour;

    void Begin() const {
        nvgBeginPath(vg);
    }

    void Fill(float alpha = 1.f) const {
        auto c = colour;
        c.a *= alpha;
        nvgFillColor(vg, c);
        nvgFill(vg);
    }

    void Poly(std::initializer_list<Corner> corners) const {
        const auto* c = corners.begin();
        const auto n = corners.size();
        nvgMoveTo(vg, (c[n - 1].x + c[0].x) / 2.f, (c[n - 1].y + c[0].y) / 2.f);
        for (std::size_t i = 0; i < n; i++) {
            const auto& next = c[(i + 1) % n];
            nvgArcTo(vg, c[i].x, c[i].y, next.x, next.y, c[i].r);
        }
        nvgClosePath(vg);
    }

    void Rect(float x0, float y0, float x1, float y1, float r) const {
        nvgRoundedRect(vg, x0, y0, x1 - x0, y1 - y0, r);
    }

    void Circle(float x, float y, float r) const {
        nvgCircle(vg, x, y, r);
    }

    // the shape before it is cut out of the layer
    void Hole() const {
        nvgPathWinding(vg, NVG_HOLE);
    }

    void Line(float width, std::initializer_list<Corner> points) const {
        nvgBeginPath(vg);
        nvgMoveTo(vg, points.begin()->x, points.begin()->y);
        for (const auto* p = points.begin() + 1; p != points.end(); p++) {
            nvgLineTo(vg, p->x, p->y);
        }
        Stroke(width);
    }

    void Stroke(float width) const {
        nvgLineCap(vg, NVG_ROUND);
        nvgLineJoin(vg, NVG_ROUND);
        nvgStrokeWidth(vg, width);
        nvgStrokeColor(vg, colour);
        nvgStroke(vg);
    }

    // a sparkle with four points
    void Sparkle(float x, float y, float r) const {
        const float in = r * 0.27f;
        Poly({{x, y - r, 1.f}, {x + in, y - in, 2.f}, {x + r, y, 1.f}, {x + in, y + in, 2.f},
              {x, y + r, 1.f}, {x - in, y + in, 2.f}, {x - r, y, 1.f}, {x - in, y - in, 2.f}});
    }

    void FolderBack(float alpha) const {
        Begin();
        Poly({{6, 15, 9}, {38, 15, 7}, {48, 26, 7}, {94, 26, 9}, {94, 86, 10}, {6, 86, 10}});
        Fill(alpha);
    }

    // a sheet with a folded corner; the caller adds to the front layer and fills it
    void Sheet() const {
        Begin();
        Poly({{18, 7, 10}, {57, 7, 5}, {82, 32, 5}, {82, 93, 10}, {18, 93, 10}});
        Fill(BACK);
        Begin();
        Poly({{57, 7, 3}, {82, 32, 3}, {57, 32, 7}});
    }

    // the round ground of an App Store mark; the sign on it is white
    void Mark(const NVGcolor& ground) {
        colour = ground;
        Begin();
        Circle(50, 50, 50);
        Fill();
        colour = nvgRGB(255, 255, 255);
    }
};

void Draw(Pen p, VectorIcon icon) {
    auto* vg = p.vg;
    switch (icon) {
        case VectorIcon::Audio:
            p.Begin(); p.Rect(12, 12, 88, 88, 16); p.Fill(BACK);
            p.Begin();
            p.Circle(38, 66, 9.5f); p.Circle(63, 60, 9.5f);
            p.Rect(41.5f, 35, 47.5f, 66, 0); p.Rect(66.5f, 29, 72.5f, 60, 0);
            p.Poly({{41.5f, 33, 3}, {72.5f, 25, 3}, {72.5f, 36, 1}, {41.5f, 44, 1}});
            p.Fill();
            break;

        case VectorIcon::Video:
            p.Begin(); p.Rect(7, 16, 93, 84, 12); p.Fill(BACK);
            p.Begin(); p.Poly({{39, 33, 5}, {69, 50, 5}, {39, 67, 5}}); p.Fill();
            break;

        case VectorIcon::Image:
            p.Begin(); p.Rect(7, 16, 93, 84, 12); p.Fill(BACK);
            p.Begin();
            p.Circle(31, 37, 8);
            p.Poly({{13, 78, 3}, {36, 53, 5}, {48, 65, 3}, {63, 44, 5}, {87, 78, 3}});
            p.Fill();
            break;

        case VectorIcon::File:
            p.Sheet(); p.Rect(30, 47, 70, 53, 3); p.Rect(30, 60, 70, 66, 3); p.Rect(30, 73, 57, 79, 3); p.Fill();
            break;

        case VectorIcon::Folder:
            nvgTranslate(vg, 0.f, -6.f); // the body (26 to 86) is in the middle, the tab sticks out above it
            p.FolderBack(0.55f);
            p.Begin(); p.Rect(6, 37, 94, 86, 10); p.Fill();
            break;

        case VectorIcon::Zip:
            p.Sheet();
            for (int i = 0; i < 4; i++) { // the teeth
                const float x = i % 2 ? 44.f : 50.f;
                p.Rect(x, 40.f + i * 7.f, x + 6.f, 46.5f + i * 7.f, 1.2f);
            }
            p.Rect(43, 69, 57, 87, 5); p.Rect(47.5f, 76, 52.5f, 83, 2.5f); p.Hole();
            p.Fill();
            break;

        case VectorIcon::Nro: // a console with its two controllers
            p.Begin(); p.Rect(25, 22, 75, 78, 3); p.Fill(BACK);
            p.Begin();
            p.Poly({{3, 22, 16}, {21, 22, 2}, {21, 78, 2}, {3, 78, 16}});
            p.Poly({{79, 22, 2}, {97, 22, 16}, {97, 78, 16}, {79, 78, 2}});
            p.Circle(12, 37, 4.8f); p.Hole();
            p.Circle(88, 63, 4.8f); p.Hole();
            for (const auto& [x, y, r] : {Corner{12, 58, 2.3f}, {12, 68, 2.3f}, {7, 63, 2.3f}, {17, 63, 2.3f},
                                          {88, 32, 2.3f}, {88, 42, 2.3f}, {83, 37, 2.3f}, {93, 37, 2.3f}}) {
                p.Circle(x, y, r); p.Hole();
            }
            p.Fill();
            break;

        case VectorIcon::FileBrowser: // a folder and a magnifier
            p.FolderBack(BACK);
            p.Begin(); p.Circle(54, 54, 14); p.Stroke(8);
            p.Line(10, {{66, 66}, {78, 78}});
            break;

        case VectorIcon::Games:
            p.Begin();
            p.Poly({{21, 25, 18}, {79, 25, 18}, {97, 80, 9}, {80, 82, 8}, {66, 66, 7}, {34, 66, 7}, {20, 82, 8}, {3, 80, 9}});
            p.Fill(BACK);
            p.Begin();
            p.Rect(22, 42, 43, 49, 2.5f); p.Rect(29, 35, 36, 56, 2.5f);
            p.Circle(67.5f, 37, 4.6f); p.Circle(67.5f, 54, 4.6f); p.Circle(59, 45.5f, 4.6f); p.Circle(76, 45.5f, 4.6f);
            p.Fill();
            break;

        case VectorIcon::Themes: // a palette
            p.Begin();
            nvgMoveTo(vg, 50, 8);
            nvgBezierTo(vg, 26.8f, 8, 8, 26.8f, 8, 50);
            nvgBezierTo(vg, 8, 73.2f, 26.8f, 92, 50, 92);
            nvgBezierTo(vg, 54, 92, 57.5f, 88.8f, 57.5f, 84.7f);
            nvgBezierTo(vg, 57.5f, 82.8f, 56.8f, 81.1f, 55.6f, 79.8f);
            nvgBezierTo(vg, 54.5f, 78.5f, 53.8f, 76.9f, 53.8f, 75);
            nvgBezierTo(vg, 53.8f, 71, 57, 67.7f, 61, 67.7f);
            nvgLineTo(vg, 70, 67.7f);
            nvgBezierTo(vg, 82, 67.7f, 92, 57.8f, 92, 45.5f);
            nvgBezierTo(vg, 92, 24.8f, 73.2f, 8, 50, 8);
            nvgClosePath(vg);
            p.Fill(BACK);
            p.Begin(); p.Circle(26, 50, 7); p.Circle(38, 28, 7); p.Circle(62, 28, 7); p.Circle(75, 48, 7); p.Fill();
            break;

        case VectorIcon::Updater: // an arrow into a tray
            p.Begin();
            p.Poly({{8, 54, 6}, {26, 54, 6}, {34, 72, 6}, {66, 72, 6}, {74, 54, 6}, {92, 54, 6}, {92, 92, 12}, {8, 92, 12}});
            p.Fill(BACK);
            p.Line(10, {{50, 13}, {50, 56}});
            p.Line(10, {{32, 40}, {50, 58}, {68, 40}});
            break;

        case VectorIcon::Software: // four apps, one of them new
            p.Begin(); p.Rect(10, 10, 45, 45, 9); p.Rect(10, 55, 45, 90, 9); p.Rect(55, 55, 90, 90, 9); p.Fill(BACK);
            nvgTranslate(vg, 73, 27);
            nvgRotate(vg, NVG_PI / 4.f);
            p.Begin(); p.Rect(-16.5f, -16.5f, 16.5f, 16.5f, 6); p.Fill();
            break;

        case VectorIcon::Tools: // a wrench over a screwdriver
            nvgTranslate(vg, 50, 50);
            nvgRotate(vg, -NVG_PI / 4.f);
            p.Begin(); p.Rect(-9, 4, 9, 50, 8); p.Rect(-3.5f, -40, 3.5f, 8, 1); p.Rect(-6, -50, 6, -34, 2); p.Fill(BACK);
            nvgRotate(vg, NVG_PI / 2.f);
            p.Begin();
            p.Rect(-8, -24, 8, 50, 8);
            // the head: a disc with a mouth at its top
            nvgMoveTo(vg, 7.5f, -34);
            nvgArcTo(vg, 7.5f, -30, 0, -26, 4);
            nvgArcTo(vg, 0, -26, -7.5f, -30, 2);
            nvgArcTo(vg, -7.5f, -30, -7.5f, -34, 4);
            nvgLineTo(vg, -7.5f, -49);
            nvgArc(vg, 0, -31, 20, -NVG_PI * 0.622f, -NVG_PI * 0.378f, NVG_CCW);
            nvgClosePath(vg);
            p.Fill();
            break;

        case VectorIcon::KefirSettings: // sliders
            p.Begin(); p.Rect(7, 19, 93, 27, 4); p.Rect(7, 46, 93, 54, 4); p.Rect(7, 73, 93, 81, 4); p.Fill(BACK);
            p.Begin(); p.Circle(64, 23, 11.5f); p.Circle(32, 50, 11.5f); p.Circle(72, 77, 11.5f); p.Fill();
            break;

        case VectorIcon::Settings: // a gear
            nvgTranslate(vg, 50, 50);
            p.Begin();
            p.Circle(0, 0, 33);
            for (int i = 0; i < 4; i++) {
                p.Poly({{-10, -45, 4}, {10, -45, 4}, {13, 0, 0}, {10, 45, 4}, {-10, 45, 4}, {-13, 0, 0}});
                nvgRotate(vg, NVG_PI / 4.f);
            }
            p.Fill(BACK);
            p.Begin(); p.Circle(0, 0, 15.5f); p.Stroke(9);
            break;

        case VectorIcon::Transfer: // two devices and the way between them
            p.Begin(); p.Rect(6, 12, 52, 44, 8); p.Rect(48, 56, 94, 88, 8); p.Fill(BACK);
            p.Line(7.5f, {{64, 24}, {78, 24}, {78, 42}});
            p.Line(7.5f, {{67.5f, 34}, {78, 44.5f}, {88.5f, 34}});
            p.Line(7.5f, {{36, 76}, {22, 76}, {22, 58}});
            p.Line(7.5f, {{11.5f, 66}, {22, 55.5f}, {32.5f, 66}});
            break;

        case VectorIcon::Saves: // a floppy disk
            p.Begin(); p.Poly({{10, 10, 10}, {70, 10, 7}, {90, 30, 7}, {90, 90, 10}, {10, 90, 10}}); p.Fill(BACK);
            p.Begin();
            p.Rect(27, 10, 63, 35, 4); p.Rect(50, 15, 57, 30, 2); p.Hole();
            p.Rect(23, 52, 77, 90, 6); p.Rect(33, 62, 67, 67, 2.5f); p.Hole(); p.Rect(33, 74, 55, 79, 2.5f); p.Hole();
            p.Fill();
            break;

        case VectorIcon::Cheats: // a magic wand
            p.Begin(); p.Sparkle(28, 25, 17); p.Sparkle(80, 74, 15); p.Fill(BACK);
            p.Line(11, {{16, 84}, {50, 50}});
            p.Begin(); p.Sparkle(67, 33, 26); p.Fill();
            break;

        case VectorIcon::Emulators: // a retro handheld
            p.Begin(); p.Poly({{21, 5, 9}, {79, 5, 9}, {79, 95, 20}, {21, 95, 9}}); p.Fill(BACK);
            p.Begin();
            p.Rect(30, 14, 70, 47, 5);
            p.Rect(28, 64, 49, 71, 2.5f); p.Rect(35, 57, 42, 78, 2.5f);
            p.Circle(69, 61, 5); p.Circle(58, 72, 5);
            p.Fill();
            break;

        case VectorIcon::Shops: // a shop with an awning
            p.Begin(); p.Poly({{15, 40, 0}, {85, 40, 0}, {85, 91, 8}, {15, 91, 8}}); p.Fill(BACK);
            p.Begin();
            p.Poly({{19, 9, 6}, {81, 9, 6}, {94, 34, 4}, {94, 40, 0}, {6, 40, 0}, {6, 34, 4}});
            p.Circle(17, 40, 11); p.Circle(39, 40, 11); p.Circle(61, 40, 11); p.Circle(83, 40, 11);
            p.Poly({{54, 62, 5}, {74, 62, 5}, {74, 91, 0}, {54, 91, 0}});
            p.Rect(26, 62, 45, 78, 4);
            p.Fill();
            break;

        case VectorIcon::Translations: // a globe
            p.Begin(); p.Circle(50, 50, 42); p.Fill(BACK);
            p.Begin(); p.Circle(50, 50, 38.5f); p.Stroke(7);
            p.Begin(); nvgEllipse(vg, 50, 50, 17, 38.5f); p.Stroke(6);
            p.Line(6, {{14, 37}, {86, 37}}); p.Line(6, {{14, 63}, {86, 63}});
            break;

        case VectorIcon::MarkGet:
            p.Mark(nvgRGB(152, 152, 152));
            p.Line(10, {{50, 24}, {50, 72}}); p.Line(10, {{30, 54}, {50, 74}, {70, 54}});
            break;

        case VectorIcon::MarkInstalled:
        case VectorIcon::MarkLocal:
            p.Mark(icon == VectorIcon::MarkLocal ? nvgRGB(97, 182, 104) : nvgRGB(0, 195, 227));
            p.Line(11, {{28, 52}, {44, 68}, {73, 35}});
            break;

        case VectorIcon::MarkUpdate:
            p.Mark(nvgRGB(255, 69, 84));
            p.Begin(); nvgArc(vg, 50, 50, 23, -NVG_PI * 0.25f, NVG_PI * 1.25f, NVG_CW); p.Stroke(9);
            p.Begin(); p.Poly({{77, 18, 2}, {77, 44, 2}, {51, 44, 2}}); p.Fill();
            break;

        case VectorIcon::Count:
            break;
    }
}

} // namespace

void drawVectorIcon(NVGcontext* vg, float x, float y, float size, VectorIcon icon, const NVGcolor& colour) {
    nvgSave(vg);
    nvgTranslate(vg, x, y);
    nvgScale(vg, size / 100.f, size / 100.f);
    Draw({vg, colour}, icon);
    nvgRestore(vg);
}

} // namespace sphaira::ui::gfx
