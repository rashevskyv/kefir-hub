#pragma once

#include <switch.h>

namespace sphaira {

// fires when a game card goes in or out: fs OpenGameCardDetectionEventNotifier (501), as the game card menu
// uses it (gc_menu_internal.hpp).
class GameCardWatch {
public:
    GameCardWatch() {
        m_ok = R_SUCCEEDED(serviceDispatch(fsGetServiceSession(), 501, .out_num_objects = 1, .out_objects = &m_notifier.s));
        if (m_ok && R_FAILED(fsEventNotifierGetEventHandle(&m_notifier, &m_event, true))) {
            fsEventNotifierClose(&m_notifier);
            m_ok = false;
        }
        Changed(); // a signal already pending at open is not a change
    }
    ~GameCardWatch() {
        if (m_ok) {
            eventClose(&m_event);
            fsEventNotifierClose(&m_notifier);
        }
    }
    GameCardWatch(const GameCardWatch&) = delete;
    GameCardWatch& operator=(const GameCardWatch&) = delete;

    // true once per insert or removal (the event clears itself)
    bool Changed() {
        return m_ok && R_SUCCEEDED(eventWait(&m_event, 0));
    }

private:
    FsEventNotifier m_notifier{};
    Event m_event{};
    bool m_ok{};
};

} // namespace sphaira
