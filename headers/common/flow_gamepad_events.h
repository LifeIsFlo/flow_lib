#pragma once
#include <flow_fwd.h>
#include <flow_gamepad_buttons.h>
#include <flow_vector2.h>

namespace flow::gamepad
{
    struct GamepadStickEvent
    {
        GamepadStickAxis stick;
        float value = 0;
    };

    struct GamepadTriggerEvent
    {
        GamepadTrigger trigger;
        float value = 0;
    };

    struct GamepadButtonEvent
    {
        GamepadButton button;
        bool down = 0;
    };
}