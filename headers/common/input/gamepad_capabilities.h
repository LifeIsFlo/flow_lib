#pragma once
#include <fwd.h>

namespace flow::gamepad
{
    enum GamepadCapability : uint8_t
    {
        GAMEPAD_CAP_RUMBLE,
        GAMEPAD_CAP_FF_GAIN,
        GAMEPAD_CAP_RIGHT_STICK,
        GAMEPAD_CAP_ANALOG_TRIGGERS,
        GAMEPAD_CAP_DPAD_HAT,
        GAMEPAD_CAP_COUNT
    };
}