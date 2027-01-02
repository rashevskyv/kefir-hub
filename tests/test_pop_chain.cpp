// Back returns to the menu that opened the widget; using the widget closes that menu.
#include "ui/pop_chain.hpp"

#include <cassert>
#include <memory>
#include <vector>

namespace {

struct W {
    bool m_pop{};
    bool m_pop_after_child{};
    bool ShouldPop() const { return m_pop; }
    void SetPop() { m_pop = true; }
};

// stack from the bottom: '.' stays, 'w' waits for what it opened, 'x' closes already
auto Make(const char* s) {
    std::vector<std::unique_ptr<W>> v;
    for (; *s; s++) {
        v.push_back(std::make_unique<W>());
        v.back()->m_pop = *s == 'x';
        v.back()->m_pop_after_child = *s == 'w';
    }
    return v;
}

// pops the top the way App::Update does, returns how many widgets are left
auto Close(const char* s, bool back) {
    auto v = Make(s);
    v.pop_back();
    sphaira::ui::CloseWaitingMenus(v, back);
    while (!v.empty() && v.back()->m_pop) {
        v.pop_back();
    }
    return v.size();
}

} // namespace

int main() {
    assert(Close(".w.", true) == 2);   // Back from a submenu: the menu stays
    assert(Close(".w.", false) == 1);  // a row used in the submenu: both close
    assert(Close(".ww.", true) == 3);  // two levels, one step back
    assert(Close(".ww.", false) == 1); // two levels, used: the whole chain closes
    assert(Close(".wx.", true) == 2);  // a second dialog left with Back: the menu stays
    assert(Close(".wx.", false) == 1); // a dialog, then its progress box ends: all close
    assert(Close(".xw.", true) == 1);  // the page under the menu was replaced: no stale menu
    assert(Close(".xww.", true) == 1);
    assert(Close("...", true) == 2);   // nothing waited: only the top goes
}
