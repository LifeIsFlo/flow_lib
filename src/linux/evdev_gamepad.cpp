#include <evdev_gamepad.h>
#include <input/gamepad.h>
#include <linux_fwd.h>

namespace flow::linux
{
    std::array<gamepad::GamepadButton, KEY_CNT> EvdevGamepad::g_evdevToGPButton = make_evdev_to_gp_button();

    bool EvdevGamepad::get_capabilities()
    {
        auto key = [&](unsigned c) { return libevdev_has_event_code(m_device, EV_KEY, c) != 0; };
        auto abs = [&](unsigned c) { return libevdev_has_event_code(m_device, EV_ABS, c) != 0; };
        auto ff = [&](unsigned c) { return libevdev_has_event_code(m_device, EV_FF, c) != 0; };

        // Required: otherwise this isn't a gamepad
        const bool isGamepad = libevdev_has_event_type(m_device, EV_KEY) &&
                               libevdev_has_event_type(m_device, EV_ABS) &&
                               abs(ABS_X) && abs(ABS_Y) &&
                               (key(BTN_SOUTH) || key(BTN_GAMEPAD));
        if (!isGamepad) return false;

        // Optional features
        m_caps.reset();
        m_caps[gamepad::GAMEPAD_CAP_RUMBLE] = ff(FF_RUMBLE);
        m_caps[gamepad::GAMEPAD_CAP_FF_GAIN] = ff(FF_GAIN);
        m_caps[gamepad::GAMEPAD_CAP_RIGHT_STICK] = abs(ABS_RX) && abs(ABS_RY);
        m_caps[gamepad::GAMEPAD_CAP_ANALOG_TRIGGERS] = (abs(ABS_Z) && abs(ABS_RZ)) ||
                                                       (abs(ABS_BRAKE) && abs(ABS_GAS));
        m_caps[gamepad::GAMEPAD_CAP_DPAD_HAT] = abs(ABS_HAT0X) && abs(ABS_HAT0Y);
        return true;
    }

    void EvdevGamepad::release()
    {
        if (m_device)
        {
            libevdev_free(m_device);
            m_device = nullptr;
        }
        if (m_fd >= 0)
        {
            ::close(m_fd);
            m_fd = -1;
            if (m_rumbleId >= 0) ioctl(m_fd, EVIOCRMFF, m_rumbleId);
            m_rumbleId = -1;
        }
    }

    EvdevGamepad::~EvdevGamepad() { release(); }

    bool EvdevGamepad::connect()
    {
        m_fd = open(m_eventPath, O_RDWR | O_NONBLOCK | O_CLOEXEC);
        if (m_fd < 0) return false;

        if (libevdev_new_from_fd(m_fd, &m_device) < 0)
        {
            m_device = nullptr;
            release();
            return false;
        }

        if (!get_capabilities())
        {
            release();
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

    bool EvdevGamepad::set_rumble_effect(const gamepad::GamepadRumbleEffect& r)
    {
        if (!has_capability(gamepad::GAMEPAD_CAP_RUMBLE)) return false;

        ff_effect fx{};

        fx.type = FF_RUMBLE;
        fx.id = m_rumbleId;
        fx.replay.length = r.durationMs;
        fx.replay.delay = 0;
        fx.u.rumble.strong_magnitude = r.strongMagnitude;
        fx.u.rumble.weak_magnitude = r.weakMagnitude;

        if (ioctl(m_fd, EVIOCSFF, &fx) < 0) return false;

        m_rumbleId = fx.id;

        return true;
    }

    bool EvdevGamepad::set_rumble_play_state(uint32_t playState)
    {
        if(!has_capability(gamepad::GAMEPAD_CAP_RUMBLE) || m_rumbleId < 0) return false;
        input_event ev{};
        ev.type = EV_FF;
        ev.code = static_cast<uint16_t>(m_rumbleId);
        ev.value = static_cast<int32_t>(std::min<uint32_t>(playState, INT32_MAX));
        return write(m_fd, &ev, sizeof(ev)) == sizeof(ev);
    }

    bool EvdevGamepad::set_rumble_gain(uint16_t gain)
    {
        if(!has_capability(gamepad::GAMEPAD_CAP_FF_GAIN)) return false;
        input_event ev{};
        ev.type = EV_FF;
        ev.code = FF_GAIN;
        ev.value = gain;
        return write(m_fd, &ev, sizeof(ev)) == sizeof(ev);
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
                case -ENODEV:
                    std::cerr << "No such device found!\n";
                    return false;
                case -EIO:
                    std::cerr << "I/O error!\n";
                    return false;
            }

            handle_evdev_event(ev);
        }
    }

    void EvdevGamepad::handle_evdev_event(const input_event& ev)
    {
        if (ev.type == EV_KEY)
        {
            if (ev.value == 2) return; // auto-repeat, not meaningful for pads
            if (ev.code < KEY_CNT)
            {
                auto button = g_evdevToGPButton[ev.code];
                if (button != gamepad::GAMEPAD_BUTTON_COUNT) emplace_event<gamepad::GamepadButtonEvent>(button, static_cast<bool>(ev.value));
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
                    emplace_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_LEFT_X, norm);
                    break;
                case ABS_Y:
                    emplace_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_LEFT_Y, norm);
                    break;
                case ABS_RX:
                    emplace_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_RIGHT_X, norm);
                    break;
                case ABS_RY:
                    emplace_event<gamepad::GamepadStickEvent>(gamepad::GAMEPAD_AXIS_STICK_RIGHT_Y, norm);
                    break;
                case ABS_Z:
                    emplace_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_LEFT, norm);
                    break;
                case ABS_RZ:
                    emplace_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_RIGHT, norm);
                    break;
                case ABS_BRAKE:
                    emplace_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_LEFT, norm);
                    break;
                case ABS_GAS:
                    emplace_event<gamepad::GamepadTriggerEvent>(gamepad::GAMEPAD_AXIS_TRIGGER_RIGHT, norm);
                    break;
            }
        }
    }

    void EvdevGamepad::handle_hat(int& prev, int value, gamepad::GamepadButton neg, gamepad::GamepadButton pos)
    {
        if (value == prev) return;
        if (prev < 0) emplace_event<gamepad::GamepadButtonEvent>(neg, false);
        if (prev > 0) emplace_event<gamepad::GamepadButtonEvent>(pos, false);
        if (value < 0) emplace_event<gamepad::GamepadButtonEvent>(neg, true);
        if (value > 0) emplace_event<gamepad::GamepadButtonEvent>(pos, true);
        prev = value;
    }
}
