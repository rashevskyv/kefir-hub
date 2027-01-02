#pragma once

#include <iterator>

namespace sphaira::ui {

// A menu that opened something (a submenu, a list, a dialog, a page) waits for it
// (m_pop_after_child). Left with Back, that returns to the menu, on the same row.
// Used, it closes the menu too. `stack` is what is left once that widget is gone,
// `back` says how it was left.
template<class Stack>
void CloseWaitingMenus(Stack& stack, bool back) {
    for (auto it = stack.rbegin(); it != stack.rend(); ++it) {
        auto& w = **it;
        if (w.ShouldPop()) {
            continue; // closing already
        }
        if (!w.m_pop_after_child) {
            break; // never waited: it and what is under it stay
        }

        if (back) {
            // stays, unless the page it was opened on is gone (a list drawn again as a new page)
            auto under = std::next(it);
            while (under != stack.rend() && !(*under)->ShouldPop() && (*under)->m_pop_after_child) {
                ++under;
            }
            if (under == stack.rend() || !(*under)->ShouldPop()) {
                break;
            }
        }

        w.SetPop();
    }
}

} // namespace sphaira::ui
