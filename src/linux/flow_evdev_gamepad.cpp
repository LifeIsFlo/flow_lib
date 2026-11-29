#include <flow_evdev_gamepad.h>
#include <flow_gamepad.h>
#include <flow_linux_fwd.h>

namespace flow::linux
{
    std::array<gamepad::GamepadButton, KEY_CNT> EvdevGamepad::g_evdevToGPButton = make_evdev_to_gp_button();

    static bool looks_like_gamepad(libevdev* d)
    {
        return libevdev_has_event_type(d, EV_KEY) &&
               libevdev_has_event_type(d, EV_ABS) &&
               libevdev_has_event_code(d, EV_ABS, ABS_X) &&
               libevdev_has_event_code(d, EV_ABS, ABS_Y) &&
               (libevdev_has_event_code(d, EV_KEY, BTN_SOUTH) ||
                libevdev_has_event_code(d, EV_KEY, BTN_GAMEPAD));
    }

    EvdevGamepad::~EvdevGamepad()
    {
        libevdev_free(m_device);
        ::close(m_fd);
    }

    bool EvdevGamepad::connect()
    {
        m_fd = open(m_eventPath.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (m_fd < 0)
        {
            return false;
        }

        if (libevdev_new_from_fd(m_fd, &m_device) < 0)
        {
            ::close(m_fd);
            return false;
        }

        if (!looks_like_gamepad(m_device))
        {
            libevdev_free(m_device);
            ::close(m_fd);
            return false;
        }
        info.name = libevdev_get_name(m_device) ? libevdev_get_name(m_device) : "";
        info.vendor = static_cast<gamepad::GamepadVendor>(libevdev_get_id_vendor(m_device));
        info.product = static_cast<gamepad::GamepadProduct>(libevdev_get_id_product(m_device));
        cache_axis_ranges();
        return true;
    }

    void EvdevGamepad::cache_axis_ranges() // call at the end of connect()
    {
        auto setup = [&](unsigned code, bool trigger) {
            if (!libevdev_has_event_code(m_device, EV_ABS, code)) return;
            const float mn = static_cast<float>(libevdev_get_abs_minimum(m_device, code));
            const float mx = static_cast<float>(libevdev_get_abs_maximum(m_device, code));
            const float range = mx - mn;
            if (range <= 0.0f) return;
            const float s = (trigger ? 1.0f : 2.0f) / range;
            m_axisScale[code] = {s, -mn * s - (trigger ? 0.0f : 1.0f)};
        };
        for (unsigned c : {ABS_X, ABS_Y, ABS_RX, ABS_RY})
            setup(c, false);
        for (unsigned c : {ABS_Z, ABS_RZ})
            setup(c, true);
    }

    bool EvdevGamepad::poll_platform()
    {
        unsigned flags = LIBEVDEV_READ_FLAG_NORMAL;
        input_event ev;

        while (true)
        {
            int rc = libevdev_next_event(m_device, flags, &ev);

            switch (rc)
            {
                case -EAGAIN:
                    return true;
                case LIBEVDEV_READ_STATUS_SUCCESS:
                    flags = LIBEVDEV_READ_FLAG_NORMAL;
                    break;
                case LIBEVDEV_READ_STATUS_SYNC:
                    flags = LIBEVDEV_READ_FLAG_SYNC;
                    break;
                default:
                    return rc != -ENODEV && rc != -EIO;
            }

            handle_event(ev);
        }
    }

    void EvdevGamepad::handle_hat(int& prev, int value, gamepad::GamepadButton neg, gamepad::GamepadButton pos)
    {
        if (value == prev) return;
        if (prev < 0) send_event<gamepad::GamepadButtonEvent>(neg, false);
        if (prev > 0) send_event<gamepad::GamepadButtonEvent>(pos, false);
        if (value < 0) send_event<gamepad::GamepadButtonEvent>(neg, true);
        if (value > 0) send_event<gamepad::GamepadButtonEvent>(pos, true);
        prev = value;
    }

    void EvdevGamepad::handle_event(const input_event& ev)
    {
        if (ev.type == EV_KEY)
        {
            if (ev.value == 2) return; // auto-repeat, not meaningful for pads
            if (ev.code < KEY_CNT)
            {
                auto button = g_evdevToGPButton[ev.code];
                if (button != gamepad::GAMEPAD_BUTTON_COUNT) send_event<gamepad::GamepadButtonEvent>(button, static_cast<bool>(ev.value));
            }
        }
        else if (ev.type == EV_ABS)
        {
            // Hats are already -1 / 0 / 1.
            if (ev.code == ABS_HAT0X)
            {
                handle_hat(m_prevHatX, ev.value, gamepad::GAMEPAD_BUTTON_DPAD_LEFT, gamepad::GAMEPAD_BUTTON_DPAD_RIGHT);
                return;
            }
            if (ev.code == ABS_HAT0Y)
            {
                handle_hat(m_prevHatY, ev.value, gamepad::GAMEPAD_BUTTON_DPAD_UP, gamepad::GAMEPAD_BUTTON_DPAD_DOWN);
                return;
            }

            if (ev.code >= ABS_CNT) return;
            const gamepad::AxisScale& a = m_axisScale[ev.code];
            if (a.scale == 0.0f) return; // axis we don't handle
            const float norm = static_cast<float>(ev.value) * a.scale + a.bias;

            switch (ev.code)
            {
                case ABS_X:
                    send_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_LEFT_X, norm);
                    break;
                case ABS_Y:
                    send_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_LEFT_Y, norm);
                    break;
                case ABS_RX:
                    send_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_RIGHT_X, norm);
                    break;
                case ABS_RY:
                    send_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_RIGHT_Y, norm);
                    break;
                case ABS_Z:
                    send_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_LEFT, norm);
                    break;
                case ABS_RZ:
                    send_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_RIGHT, norm);
                    break;
                case ABS_BRAKE:
                    send_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_LEFT, norm);
                    break;
                case ABS_GAS:
                    send_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_RIGHT, norm);
                    break;
            }
        }
    }
}