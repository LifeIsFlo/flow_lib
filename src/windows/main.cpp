#include <flow_io.h>
#include <flow_util.h>
#include <flow_win32_input.h>
#include <flow_win32_window.h>
#include <windows.h>

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{

    switch (uMsg)
    {
        case WM_INPUT:
            flow::win32::Win32Input::get_instance()->on_raw_input((HRAWINPUT)lParam);
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        default:
            break;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int run()
{
    HINSTANCE hInstance = GetModuleHandle(nullptr);

    flow::win32::Win32Window window{hInstance, WindowProc};
    window.show();

    flow::win32::Win32Input win32Input{&window};
    //flow::io::Console::turn_optimisations(true);

    flow::util::StageTimer<1000.0f, std::chrono::microseconds> mainTimer{"mainTimer"};
    if (win32Input.connect())
    {
        while (true)
        {
            if (!window.tick() || win32Input.get_key_down(flow::input::Keys::ESCAPE)) break;

            mainTimer.start();
            win32Input.poll();
            for (int i = 0; i < 10000; i++)
            {
                win32Input.get_key_down(flow::input::Keys::A);
            }
            mainTimer.stop();
        }
    }

    return 0;
}

int main()
{
    int ran = run();

    flow::io::Console::ReadLine();

    return ran;
}