#include "flow_win32_input.h"
#include "flow_keys.h"
#include <flow_input_protocol.h>
#include <vector>
#include <windows.h>

#include "flow_io.h"

namespace flow::win32
{
    std::array<input::Keys, 256> Win32Input::g_vkToKey = make_vk_to_key();
    Win32Input* Win32Input::m_instance = nullptr;

    bool Win32Input::connect()
    {
        if (!m_instance)
        {
            g_vkToKey = make_vk_to_key();
            m_instance = this;

            RAWINPUTDEVICE rid[2]{};

            rid[0].usUsagePage = 0x01; // generic desktop
            rid[0].usUsage = 0x06;     // keyboard
            rid[0].hwndTarget = m_win32Window->get_handle();

            rid[1].usUsagePage = 0x01;
            rid[1].usUsage = 0x02; // mouse
            rid[1].hwndTarget = m_win32Window->get_handle();

            if (!RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE)))
            {
                std::cout << "RegisterRawInputDevices failed: " << GetLastError() << "\n";
                return false;
            }

            return true;
        }
        else
        {
            std::cout << "Win32Input already initialized!\n";
            return false;
        }
    }

    void Win32Input::on_raw_input(HRAWINPUT h)
    {
        RAWINPUT raw;
        UINT size = sizeof(raw);
        if (GetRawInputData(h, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) == (UINT)-1)
            return;

        using namespace flow::input;

        if (raw.header.dwType == RIM_TYPEKEYBOARD)
        {
            const RAWKEYBOARD& kb = raw.data.keyboard;
            UINT vk = kb.VKey;
            if (vk == 255)
                return;

            const bool e0 = (kb.Flags & RI_KEY_E0) != 0;
            const bool down = (kb.Flags & RI_KEY_BREAK) == 0;

            switch (vk)
            {
                case VK_SHIFT:
                    vk = (kb.MakeCode == 0x36) ? VK_RSHIFT : VK_LSHIFT;
                    break;
                case VK_CONTROL:
                    vk = e0 ? VK_RCONTROL : VK_LCONTROL;
                    break;
                case VK_MENU:
                    vk = e0 ? VK_RMENU : VK_LMENU;
                    break;
            }

            auto key = g_vkToKey[vk];

            if (vk == VK_RETURN)
            {
                key = e0 ? input::Keys::ENTER : input::Keys::RETURN;
            }

            if (down != get_key(key))
            {
                send_event<KeyEvent>(key, down);
            }
        }
        else if (raw.header.dwType == RIM_TYPEMOUSE)
        {
            const RAWMOUSE& m = raw.data.mouse;

            // Relative movement (the normal case for a mouse)
            if ((m.usFlags & MOUSE_MOVE_ABSOLUTE) == 0 && (m.lLastX != 0 || m.lLastY != 0))
            {
                send_event<MouseDeltaEvent>(Vector2(m.lLastX, -m.lLastY));
                m_cursorDirty = true;
            }
            // else: absolute device (remote desktop, pen/touch emulation); lLastX/Y
            // are 0..65535 normalized coordinates, not deltas.

            for (const auto& b : kButtons)
            {
                if (m.usButtonFlags & b.down)
                {
                    send_event<MouseButtonEvent>(b.bit, true);
                }
                if (m.usButtonFlags & b.up)
                {
                    send_event<MouseButtonEvent>(b.bit, false);
                }
            }

            if (m.usButtonFlags & RI_MOUSE_WHEEL)
                send_event<MouseScrollEvent>(static_cast<SHORT>(m.usButtonData) / (float)WHEEL_DELTA);
        }
    }

    void Win32Input::poll_platform()
    {
        POINT p;
        if (m_cursorDirty && GetCursorPos(&p))
        {
            m_cursorDirty = false;
            auto absPos = Vector2((float)p.x, (float)p.y);
            Vector2 relPos;
            if (ScreenToClient(m_win32Window->get_handle(), &p))
            {
                relPos = Vector2((float)p.x, (float)p.y);
            }
            send_event<flow::input::MousePosEvent>(relPos, absPos);
        }
    }
}