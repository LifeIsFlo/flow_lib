#include "flow_wl_input.h"
#include <flow_wl_context.h>
#include <flow_wl_window.h>

namespace flow::wayland
{
    std::array<input::Keys, 256> WaylandInput::g_evdevToKeys = make_evdev_to_keys();

    bool WaylandInput::connect()
    {
        m_seat = m_wlContext->bind<wl_seat>(wl_seat_interface, 5);
        m_relPointerMgr = m_wlContext->bind<zwp_relative_pointer_manager_v1>(zwp_relative_pointer_manager_v1_interface, 1);
        if (m_seat)
        {
            wl_seat_add_listener(m_seat, &m_seatListener, this);
        }

        if (!m_seat || !m_relPointerMgr) return false;
        else
            return true;
    }

    void WaylandInput::ptr_lock()
    {
        m_lockedPointer = zwp_pointer_constraints_v1_lock_pointer(
            m_pointerConstraints, m_wlWindow->get_surface(), m_pointer, nullptr,
            ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_PERSISTENT);
    }

    void WaylandInput::ptr_unlock()
    {
        if (m_lockedPointer)
        {
            zwp_locked_pointer_v1_destroy(m_lockedPointer);
            m_lockedPointer = nullptr;
        }
    }

    void WaylandInput::ptr_hide()
    {
    }

    void WaylandInput::ptr_show()
    {
    }

    void WaylandInput::poll_platform()
    {
    }
}