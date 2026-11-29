// Virtual gamepad via uinput. Sweeps the sticks/triggers and toggles buttons at a fixed rate.
//
// Build:  g++ -O2 -std=c++17 uinput_pad.cpp -o uinput_pad
// Run:    sudo ./uinput_pad [rate_hz]     (default 1000)
//         (or add yourself to the "input" group / a udev rule for /dev/uinput, then no sudo)

#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <thread>

static volatile std::sig_atomic_t g_running = 1;
static void on_signal(int) { g_running = 0; }

static void emit(int fd, uint16_t type, uint16_t code, int32_t value)
{
    input_event ev{};            // kernel fills in the timestamp
    ev.type = type;
    ev.code = code;
    ev.value = value;
    if (write(fd, &ev, sizeof(ev)) != sizeof(ev)) perror("write");
}

static void sync_report(int fd) { emit(fd, EV_SYN, SYN_REPORT, 0); }

static void setup_axis(int fd, uint16_t code, int min, int max, int fuzz, int flat)
{
    uinput_abs_setup abs{};
    abs.code = code;
    abs.absinfo.minimum = min;
    abs.absinfo.maximum = max;
    abs.absinfo.fuzz = fuzz;
    abs.absinfo.flat = flat;
    if (ioctl(fd, UI_ABS_SETUP, &abs) < 0) perror("UI_ABS_SETUP");
}

int main(int argc, char** argv)
{
    const double rate_hz = argc > 1 ? std::atof(argv[1]) : 1000.0;
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (fd < 0) { perror("open /dev/uinput"); return 1; }

    // 1. Declare which event types and codes the device can produce.
    ioctl(fd, UI_SET_EVBIT, EV_KEY);
    const uint16_t buttons[] = {
        BTN_SOUTH, BTN_EAST, BTN_NORTH, BTN_WEST, BTN_TL, BTN_TR,
        BTN_SELECT, BTN_START, BTN_MODE, BTN_THUMBL, BTN_THUMBR
    };
    for (uint16_t b : buttons) ioctl(fd, UI_SET_KEYBIT, b);

    ioctl(fd, UI_SET_EVBIT, EV_ABS);
    const uint16_t axes[] = { ABS_X, ABS_Y, ABS_RX, ABS_RY, ABS_Z, ABS_RZ, ABS_HAT0X, ABS_HAT0Y };
    for (uint16_t a : axes) ioctl(fd, UI_SET_ABSBIT, a);

    // 2. Identity of the device.
    uinput_setup us{};
    us.id.bustype = BUS_USB;
    us.id.vendor = 0x045e;       // pick whatever your system expects; 0x045e/0x028e is an Xbox 360 pad
    us.id.product = 0x028e;
    us.id.version = 1;
    std::strncpy(us.name, "Not so suspicious virtual gamepad", UINPUT_MAX_NAME_SIZE - 1);
    if (ioctl(fd, UI_DEV_SETUP, &us) < 0) { perror("UI_DEV_SETUP"); return 1; }

    // 3. Axis ranges (must be set before UI_DEV_CREATE).
    setup_axis(fd, ABS_X,  -32768, 32767, 16, 128);
    setup_axis(fd, ABS_Y,  -32768, 32767, 16, 128);
    setup_axis(fd, ABS_RX, -32768, 32767, 16, 128);
    setup_axis(fd, ABS_RY, -32768, 32767, 16, 128);
    setup_axis(fd, ABS_Z,  0, 255, 0, 0);   // left trigger
    setup_axis(fd, ABS_RZ, 0, 255, 0, 0);   // right trigger
    setup_axis(fd, ABS_HAT0X, -1, 1, 0, 0);
    setup_axis(fd, ABS_HAT0Y, -1, 1, 0, 0);

    // 4. Create the device; /dev/input/eventN and jsN appear after this.
    if (ioctl(fd, UI_DEV_CREATE) < 0) { perror("UI_DEV_CREATE"); return 1; }
    std::this_thread::sleep_for(std::chrono::milliseconds(500)); // let udev create the nodes
    std::printf("Virtual pad created, injecting at %.0f Hz. Ctrl+C to stop.\n", rate_hz);

    // 5. Inject events at a fixed rate.
    using clock = std::chrono::steady_clock;
    const auto period = std::chrono::duration_cast<clock::duration>(std::chrono::duration<double>(1.0 / rate_hz));
    auto next = clock::now();
    const auto t0 = next;
    unsigned long frame = 0;

    while (g_running)
    {
        const double t = std::chrono::duration<double>(clock::now() - t0).count();

        // Left stick circles, right stick circles the other way, at different speeds.
        emit(fd, EV_ABS, ABS_X,  static_cast<int>(32767 * std::cos(t * 2.0)));
        emit(fd, EV_ABS, ABS_Y,  static_cast<int>(32767 * std::sin(t * 2.0)));
        emit(fd, EV_ABS, ABS_RX, static_cast<int>(32767 * std::cos(-t * 3.0)));
        emit(fd, EV_ABS, ABS_RY, static_cast<int>(32767 * std::sin(-t * 3.0)));

        // Triggers ramp.
        emit(fd, EV_ABS, ABS_Z,  static_cast<int>(127.5 + 127.5 * std::sin(t)));
        emit(fd, EV_ABS, ABS_RZ, static_cast<int>(127.5 + 127.5 * std::cos(t)));

        // Toggle one button every 100 frames (value 1 = pressed, 0 = released).
        // Cycle through buttons so each gets exercised.
        const size_t which = (frame / 200) % (sizeof(buttons) / sizeof(buttons[0]));
        emit(fd, EV_KEY, buttons[which], (frame / 100) % 2 == 0 ? 1 : 0);

        sync_report(fd);   // everything above becomes one atomic report

        ++frame;
        next += period;
        std::this_thread::sleep_until(next);
    }

    // 6. Clean up: destroy the device so it disappears from the system.
    ioctl(fd, UI_DEV_DESTROY);
    close(fd);
    std::printf("\nDestroyed after %lu frames.\n", frame);
    return 0;
}
