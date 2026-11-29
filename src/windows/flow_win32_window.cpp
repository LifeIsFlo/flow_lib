#include "flow_win32_window.h"

namespace flow::win32
{
    Win32Window::~Win32Window()
    {
        close();
    }

    HRESULT Win32Window::show()
    {
        WNDCLASSEX wc{};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.lpfnWndProc = m_wndProc;
        wc.hInstance = m_hInstance;
        wc.lpszClassName = m_className;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.style = m_wndClassStyle;

        RegisterClassEx(&wc);

        RECT rect = {0, 0, m_width, m_height};
        AdjustWindowRect(&rect, m_wndStyle, FALSE);

        m_hwnd = CreateWindowEx(0, m_className, m_wndTitle, m_wndStyle, 0, 0, rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, m_hInstance, nullptr);

        if (!m_hwnd)
            return E_FAIL;

        ShowWindow(m_hwnd, SW_SHOW);

        return S_OK;
    }

    void Win32Window::close()
    {
        if (m_hwnd)
        {
            DestroyWindow(m_hwnd);
            
            MSG msg;
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
    }

    bool Win32Window::tick()
    {
        MSG msg{};
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                return false;

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        return true;
    }
}