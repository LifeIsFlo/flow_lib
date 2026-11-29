#include <flow_evdev_gamepad.h>
#include <flow_evdev_util.h>
#include <flow_util.h>
#include <flow_vector2.h>
#include <iostream>
#include <thread>

static volatile std::sig_atomic_t g_running = 1;
static void on_signal(int) { g_running = 0; }

volatile float stick_l = 0;
volatile int btn = 0;

int main()
{
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    std::vector<std::unique_ptr<flow::linux::EvdevGamepad>> gamepads{};

    for (const std::string& node : flow::linux::list_joystick_nodes())
    {
        std::cout << node << "\n";
        std::unique_ptr<flow::linux::EvdevGamepad> pad = std::make_unique<flow::linux::EvdevGamepad>(node);
        if (pad->connect())
        {
            std::cout << pad->get_info().name << " has connected!\n";
            gamepads.push_back(std::move(pad));
        }
        else
        {
            std::cout << "couldn't connect!";
            return 1;
        }
    }

    if (gamepads.empty())
    {
        flow::io::Console::WriteLine("no gamepads found!");
        return 1;
    }

    flow::io::Console::turn_optimisations(true);
    while (g_running)
    {
        for (auto& pad : gamepads)
        {
            if (!pad->poll())
            {
                g_running = false;
                break;
            }

            flow::io::Console::Clear();
            pad->print_all();
        }
    }

    std::cout << "stopped!";

    return 0;
}