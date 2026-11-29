#pragma once
#include <flow_fwd.h>
#include <windows.h>

namespace flow::win32
{
    struct Win32Window
    {
        HWND m_hwnd;
        HINSTANCE m_hInstance;
        WNDPROC m_wndProc;

    public:
        Win32Window(HINSTANCE hInstance, WNDPROC wndProc) : m_hInstance(hInstance), m_wndProc(wndProc) {}
        ~Win32Window();
        int m_height = 600;
        int m_width = 800;
        LPCSTR m_wndTitle = "FlowWindow";
        LPCSTR m_className = "FlowWindowClass";
        UINT m_wndClassStyle = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        UINT m_wndStyle = WS_POPUP | WS_VISIBLE;
        HRESULT show();
        void close();
        bool tick();
        HWND get_handle() const
        {
            return m_hwnd;
        }
        HWND* get_handle_address()
        {
            return &m_hwnd;
        }
    };
}