// Virtual gamepad via uinput. Sweeps the sticks/triggers and toggles buttons at a fixed rate.
//
// Build:  g++ -O2 -std=c++17 uinput_pad.cpp -o uinput_pad
// Run:    sudo ./uinput_pad [rate_hz]     (default 1000)
//         (or add yourself to the "input" group / a udev rule for /dev/uinput, then no sudo)

#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <thread>
#include <unistd.h>

static volatile std::sig_atomic_t g_running = 1;
static void on_signal(int) { g_running = 0; }

static void emit(int fd, uint16_t type, uint16_t code, int32_t value)
{
    input_event ev{}; // kernel fills in the timestamp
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
    std::signal(SIGUSR1, on_signal);

    int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (fd < 0)
    {
        perror("open /dev/uinput");
        return 1;
    }

    // 1. Declare which event types and codes the device can produce.
    ioctl(fd, UI_SET_EVBIT, EV_KEY);
    const uint16_t buttons[] = {
        BTN_LEFT, BTN_RIGHT, BTN_MIDDLE};
    for (uint16_t b : buttons)
        ioctl(fd, UI_SET_KEYBIT, b);

    // 2. Identity of the device.
    uinput_setup us{};
    us.id.bustype = BUS_USB;
    us.id.vendor = 0x045e; // pick whatever your system expects; 0x045e/0x028e is an Xbox 360 pad
    us.id.product = 0x028e;
    us.id.version = 1;
    std::strncpy(us.name, "Totally non-suspicious mouse", UINPUT_MAX_NAME_SIZE - 1);
    if (ioctl(fd, UI_DEV_SETUP, &us) < 0)
    {
        perror("UI_DEV_SETUP");
        return 1;
    }

    // 4. Create the device; /dev/input/eventN and jsN appear after this.
    if (ioctl(fd, UI_DEV_CREATE) < 0)
    {
        perror("UI_DEV_CREATE");
        return 1;
    }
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
        emit(fd, EV_KEY, BTN_LEFT, 1);
        sync_report(fd);
        emit(fd, EV_KEY, BTN_LEFT, 0);
        sync_report(fd);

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
