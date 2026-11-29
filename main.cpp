// gamepad_demo.cpp
//
// Finds a gamepad via udev, identifies its type from the USB vendor/product ID,
// then reads evdev events from it in a loop until Ctrl+C or unplug.
//
// Build:
//   g++ -std=c++17 -O2 gamepad_demo.cpp -o gamepad_demo $(pkg-config --cflags --libs libevdev libudev)
//
// Run:
//   ./gamepad_demo                      # uses the first gamepad found
//   ./gamepad_demo /dev/input/event7    # or a specific device node
//
// Arch packages: libevdev, systemd-libs (libudev). You need read access to
// /dev/input/event* (the "input" group, or udev's uaccess tag).

#include <libevdev/libevdev.h>
#include <libudev.h>

#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Controller identification (mirrors the enums in flow_input_gamepad_info.h;
// swap these for flow::input::GamepadVID / GamepadPID / ControllerType).
// ---------------------------------------------------------------------------
enum class ControllerType
{
    Unknown,
    PlayStation3,
    PlayStation4,
    PlayStation5,
    Xbox360,
    XboxOne,
    XboxSeries,
    NintendoSwitch,
    SteamController,
    SteamDeck,
    Stadia,
    Luna,
    Generic8BitDo
};

static const char* type_name(ControllerType t)
{
    switch (t)
    {
        case ControllerType::PlayStation3:
            return "PlayStation 3";
        case ControllerType::PlayStation4:
            return "PlayStation 4";
        case ControllerType::PlayStation5:
            return "PlayStation 5";
        case ControllerType::Xbox360:
            return "Xbox 360";
        case ControllerType::XboxOne:
            return "Xbox One";
        case ControllerType::XboxSeries:
            return "Xbox Series";
        case ControllerType::NintendoSwitch:
            return "Nintendo Switch";
        case ControllerType::SteamController:
            return "Steam Controller";
        case ControllerType::SteamDeck:
            return "Steam Deck";
        case ControllerType::Stadia:
            return "Stadia";
        case ControllerType::Luna:
            return "Luna";
        case ControllerType::Generic8BitDo:
            return "8BitDo";
        default:
            return "Unknown";
    }
}

static ControllerType identify(uint16_t vid, uint16_t pid)
{
    switch (vid)
    {
        case 0x054c: // Sony
            switch (pid)
            {
                case 0x0268:
                    return ControllerType::PlayStation3;
                case 0x05c4:
                case 0x09cc:
                case 0x0ba0:
                    return ControllerType::PlayStation4;
                case 0x0ce6:
                case 0x0df2:
                    return ControllerType::PlayStation5;
            }
            break;

        case 0x045e: // Microsoft
            switch (pid)
            {
                case 0x028e:
                case 0x028f:
                case 0x0291:
                case 0x0719:
                    return ControllerType::Xbox360;
                case 0x02d1:
                case 0x02dd:
                case 0x02e3:
                case 0x02ea:
                case 0x02e0:
                case 0x02fd:
                    return ControllerType::XboxOne;
                case 0x0b00:
                case 0x0b05:
                case 0x0b22:
                case 0x0b12:
                case 0x0b13:
                case 0x0b0a:
                case 0x0b0c:
                    return ControllerType::XboxSeries;
            }
            break;

        case 0x057e: // Nintendo
            return ControllerType::NintendoSwitch;

        case 0x28de: // Valve
            if (pid == 0x1205) return ControllerType::SteamDeck;
            return ControllerType::SteamController;

        case 0x18d1: // Google
            if (pid == 0x9400) return ControllerType::Stadia;
            break;

        case 0x0171: // Amazon
            if (pid == 0x0419) return ControllerType::Luna;
            break;

        case 0x2dc8: // 8BitDo
            return ControllerType::Generic8BitDo;
    }
    return ControllerType::Unknown;
}

// Returns device node paths udev has tagged as joysticks (event nodes only).
static std::vector<std::string> list_joystick_nodes()
{
    std::vector<std::string> nodes;

    udev* ctx = udev_new();
    if (!ctx) return nodes;

    udev_enumerate* en = udev_enumerate_new(ctx);
    udev_enumerate_add_match_subsystem(en, "input");
    udev_enumerate_add_match_property(en, "ID_INPUT_JOYSTICK", "1");
    udev_enumerate_scan_devices(en);

    udev_list_entry* entry;
    udev_list_entry_foreach(entry, udev_enumerate_get_list_entry(en))
    {
        udev_device* d = udev_device_new_from_syspath(ctx, udev_list_entry_get_name(entry));
        if (!d) continue;

        const char* node = udev_device_get_devnode(d);
        if (node && std::strncmp(node, "/dev/input/event", 16) == 0)
        {
            nodes.emplace_back(node);
        }
        udev_device_unref(d);
    }

    udev_enumerate_unref(en);
    udev_unref(ctx);
    return nodes;
}

// ---------------------------------------------------------------------------
// Device discovery
// ---------------------------------------------------------------------------
struct Pad
{
    std::string path;
    std::string name;
    uint16_t vendor = 0;
    uint16_t product = 0;
    ControllerType type = ControllerType::Unknown;
    int fd = -1;
    libevdev* dev = nullptr;
};

static bool looks_like_gamepad(libevdev* d)
{
    return libevdev_has_event_type(d, EV_KEY) &&
           libevdev_has_event_type(d, EV_ABS) &&
           libevdev_has_event_code(d, EV_ABS, ABS_X) &&
           libevdev_has_event_code(d, EV_ABS, ABS_Y) &&
           (libevdev_has_event_code(d, EV_KEY, BTN_SOUTH) ||
            libevdev_has_event_code(d, EV_KEY, BTN_GAMEPAD));
}

// Opens `path`; on success fills `out` (which then owns fd + dev).
static bool open_pad(const std::string& path, Pad& out)
{
    int fd = open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
    {
        return false;
    }

    libevdev* dev = nullptr;
    if (libevdev_new_from_fd(fd, &dev) < 0)
    {
        close(fd);
        return false;
    }

    if (!looks_like_gamepad(dev))
    {
        libevdev_free(dev);
        close(fd);
        return false;
    }

    out.path = path;
    out.name = libevdev_get_name(dev) ? libevdev_get_name(dev) : "";
    out.vendor = static_cast<uint16_t>(libevdev_get_id_vendor(dev));
    out.product = static_cast<uint16_t>(libevdev_get_id_product(dev));
    out.type = identify(out.vendor, out.product);
    out.fd = fd;
    out.dev = dev;
    return true;
}

// ---------------------------------------------------------------------------
// Event printing
// ---------------------------------------------------------------------------
static const char* button_name(int code)
{
    switch (code)
    {
        case BTN_SOUTH:
            return "South (A / Cross)";
        case BTN_EAST:
            return "East (B / Circle)";
        case BTN_NORTH:
            return "North (X / Triangle)"; // kernel naming, see note in README
        case BTN_WEST:
            return "West (Y / Square)";
        case BTN_TL:
            return "L1 / LB";
        case BTN_TR:
            return "R1 / RB";
        case BTN_TL2:
            return "L2 (button)";
        case BTN_TR2:
            return "R2 (button)";
        case BTN_SELECT:
            return "Select / Share / Back";
        case BTN_START:
            return "Start / Options / Menu";
        case BTN_MODE:
            return "Mode (Guide / PS)";
        case BTN_THUMBL:
            return "Left stick click";
        case BTN_THUMBR:
            return "Right stick click";
        case BTN_DPAD_UP:
            return "Dpad up";
        case BTN_DPAD_DOWN:
            return "Dpad down";
        case BTN_DPAD_LEFT:
            return "Dpad left";
        case BTN_DPAD_RIGHT:
            return "Dpad right";
        default:
            return nullptr;
    }
}

static const char* axis_name(int code)
{
    switch (code)
    {
        case ABS_X:
            return "Left stick X";
        case ABS_Y:
            return "Left stick Y";
        case ABS_RX:
            return "Right stick X";
        case ABS_RY:
            return "Right stick Y";
        case ABS_Z:
            return "Left trigger (Z)";
        case ABS_RZ:
            return "Right trigger (RZ)";
        case ABS_BRAKE:
            return "Brake";
        case ABS_GAS:
            return "Gas";
        case ABS_HAT0X:
            return "Dpad X";
        case ABS_HAT0Y:
            return "Dpad Y";
        default:
            return nullptr;
    }
}

static bool is_trigger_axis(int code)
{
    return code == ABS_Z || code == ABS_RZ || code == ABS_BRAKE || code == ABS_GAS;
}

static void handle_event(const Pad& pad, const input_event& ev)
{
    if (ev.type == EV_KEY)
    {
        if (ev.value == 2) return; // auto-repeat, not meaningful for pads

        const char* n = button_name(ev.code);
        const char* state = ev.value ? "pressed " : "released";
        if (n)
        {
            std::printf("[button] %s  %s\n", state, n);
        }
        else
        {
            std::printf("[button] %s  code %d (%s)\n", state, ev.code,
                        libevdev_event_code_get_name(EV_KEY, ev.code)
                            ? libevdev_event_code_get_name(EV_KEY, ev.code)
                            : "?");
        }
    }
    else if (ev.type == EV_ABS)
    {
        const char* n = axis_name(ev.code);
        const char* fallback = libevdev_event_code_get_name(EV_ABS, ev.code);

        // Hats are already -1 / 0 / 1.
        if (ev.code == ABS_HAT0X || ev.code == ABS_HAT0Y)
        {
            std::printf("[axis]   %-18s %d\n", n, ev.value);
            return;
        }

        // Everything else: normalize using the range the device reports.
        const int mn = libevdev_get_abs_minimum(pad.dev, ev.code);
        const int mx = libevdev_get_abs_maximum(pad.dev, ev.code);
        const float range = static_cast<float>(mx - mn);
        float norm = 0.0f;
        if (range > 0.0f)
        {
            norm = static_cast<float>(ev.value - mn) / range; // 0..1
            if (!is_trigger_axis(ev.code))
            {
                norm = norm * 2.0f - 1.0f; // -1..1 for sticks
            }
        }

        std::printf("[axis]   %-18s raw %6d  norm %+.3f\n",
                    n ? n : (fallback ? fallback : "?"), ev.value, norm);
    }
}

// ---------------------------------------------------------------------------
// Main loop
// ---------------------------------------------------------------------------
static volatile std::sig_atomic_t g_running = 1;
static void on_signal(int) { g_running = 0; }

// Drains all pending events. Returns false if the device is gone.
static bool drain_events(Pad& pad)
{
    unsigned flags = LIBEVDEV_READ_FLAG_NORMAL;
    input_event ev;

    while (true)
    {
        int rc = libevdev_next_event(pad.dev, flags, &ev);

        if (rc == -EAGAIN)
        {
            return true; // nothing left (also ends a resync)
        }
        if (rc < 0)
        {
            return rc != -ENODEV && rc != -EIO; // unplugged => false
        }
        if (rc == LIBEVDEV_READ_STATUS_SYNC)
        {
            // Kernel buffer overflowed (SYN_DROPPED). libevdev now replays the
            // difference between its cached state and the real state.
            if (flags == LIBEVDEV_READ_FLAG_NORMAL)
            {
                std::puts("(SYN_DROPPED: resyncing)");
            }
            flags = LIBEVDEV_READ_FLAG_SYNC;
        }
        else
        {
            flags = LIBEVDEV_READ_FLAG_NORMAL;
        }

        handle_event(pad, ev);
    }
}

int main(int argc, char** argv)
{
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    Pad pad;
    bool found = false;

    if (argc > 1)
    {
        found = open_pad(argv[1], pad);
        if (!found)
        {
            std::fprintf(stderr, "%s: not a readable gamepad (permissions?)\n", argv[1]);
            return 1;
        }
    }
    else
    {
        for (const std::string& node : list_joystick_nodes())
        {
            if (open_pad(node, pad))
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            std::fprintf(stderr, "No gamepad found. Is one connected, and are you in the 'input' group?\n");
            return 1;
        }
    }

    std::printf("Device : %s\n", pad.path.c_str());
    std::printf("Name   : %s\n", pad.name.c_str());
    std::printf("IDs    : %04x:%04x\n", pad.vendor, pad.product);
    std::printf("Type   : %s\n", type_name(pad.type));
    std::printf("Rumble : %s\n", libevdev_has_event_code(pad.dev, EV_FF, FF_RUMBLE) ? "yes" : "no");
    std::puts("\nReading events, Ctrl+C to quit...\n");

    pollfd pfd{pad.fd, POLLIN, 0};
    while (g_running)
    {
        int pr = poll(&pfd, 1, 250); // timeout so we notice Ctrl+C promptly
        if (pr < 0)
        {
            if (errno == EINTR) continue;
            std::perror("poll");
            break;
        }
        if (pr == 0) continue;

        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))
        {
            std::puts("Gamepad disconnected.");
            break;
        }
        if (pfd.revents & POLLIN)
        {
            if (!drain_events(pad))
            {
                std::puts("Gamepad disconnected.");
                break;
            }
        }
    }

    libevdev_free(pad.dev);
    close(pad.fd);
    return 0;
}