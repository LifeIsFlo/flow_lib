#pragma once
#include <flow_fwd.h>

namespace flow::gamepad
{
    enum GamepadStateChange : uint8_t
    {
        GAMEPAD_STATE_CHANGE_BUTTON = 1,
        GAMEPAD_STATE_CHANGE_STICK  = 1 << 1,
        GAMEPAD_STATE_CHANGE_TRIGGER = 1 << 2
    };
}