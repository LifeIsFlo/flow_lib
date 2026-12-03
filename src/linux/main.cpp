#include <evdev_gamepad.h>
#include <evdev_util.h>
#include <util.h>
#include <math/vector2.h>
#include <iostream>
#include <malloc.h>
#include <thread>

static volatile std::sig_atomic_t g_running = 1;
static void on_signal(int) { g_running = 0; }

int run()
{
    std::vector<std::unique_ptr<flow::linux::EvdevGamepad>> gamepads{};

    for (const std::string& node : flow::linux::udev_list_joystick_nodes())
    {
        std::cout << node << "\n";
        std::unique_ptr<flow::linux::EvdevGamepad> pad = std::make_unique<flow::linux::EvdevGamepad>(node);
        if (!pad->connect())
        {
            std::cout << "skipping: " + node + "\n";
            continue;
        }
        std::cout << pad->get_info().name << " has connected!\n";
        gamepads.push_back(std::move(pad));
    }

    int padIndex = 0;

    if (gamepads.empty())
    {
        flow::io::Console::WriteLine("no gamepads found!");
        return 1;
    }
    else if (gamepads.size() > 1)
    {
        for (size_t i = 0; i < gamepads.size(); i++)
        {
            auto& pad = gamepads[i];
            std::cout << std::to_string(i) + ": " + pad->get_info().name + "\n";
        }

        flow::io::Console::Write("Which device would you like to use?: ");
        padIndex = std::stoi(flow::io::Console::ReadLine());
    }

    flow::io::Console::turn_optimisations(true);
    auto& pad = gamepads[padIndex];

    uint16_t desWeak = 0;
    uint16_t desStrong = 0;

    uint16_t step = 1;

    flow::util::FrameTimer<std::chrono::nanoseconds> timer{"timer"};
    while (g_running)
    {
        timer.begin_frame();
        bool polled = pad->poll();
        if (!polled || pad->get_button_down(flow::gamepad::GAMEPAD_BUTTON_MODE))
        {
            std::string err = (!polled) ? "poll failed" : "button pressed";
            std::cout << "Stopped by: " + err;
            g_running = false;
            break;
        }

        if (pad->get_button_down(flow::gamepad::GAMEPAD_BUTTON_NORTH))
        {
            pad->set_rumble_effect({desStrong, desWeak, 0});
        }

        if (pad->get_button_down(flow::gamepad::GAMEPAD_BUTTON_SOUTH))
        {
            pad->set_rumble_play_state(1);
        }
        if (pad->get_button_down(flow::gamepad::GAMEPAD_BUTTON_EAST))
        {
            pad->set_rumble_play_state(0);
        }
        if (pad->get_button(flow::gamepad::GAMEPAD_BUTTON_SHOULDER_RIGHT))
        {
            desStrong = static_cast<uint16_t>(std::min<int>(desStrong + step, UINT16_MAX));
        }
        if (pad->get_button(flow::gamepad::GAMEPAD_BUTTON_SHOULDER_LEFT))
        {
            desStrong = static_cast<uint16_t>(std::max<int>(desStrong - step, 0));
        }
        if (pad->get_button(flow::gamepad::GAMEPAD_BUTTON_DPAD_UP))
        {
            desWeak = static_cast<uint16_t>(std::min<int>(desWeak + step, UINT16_MAX));
        }
        if (pad->get_button(flow::gamepad::GAMEPAD_BUTTON_DPAD_DOWN))
        {
            desWeak = static_cast<uint16_t>(std::max<int>(desWeak - step, 0));
        }

        flow::io::Console::Clear();
        flow::io::Console::WriteLine("desWeak: " + std::to_string(desWeak));
        flow::io::Console::WriteLine("desStrong: " + std::to_string(desStrong));
        timer.end_frame();
    }

    auto avg = timer.average();
    std::cout<< "FPS: " + std::to_string(1 / (avg / 1000000000.0));

    std::cout << "stopped!";
    return 0;
}

int main()
{
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);
    int ran = run();

    flow::io::Console::Write("Press any key to continue...");
    flow::io::Console::ReadLine();

    return ran;
}