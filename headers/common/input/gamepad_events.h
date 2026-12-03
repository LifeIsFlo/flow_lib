#pragma once
#include <fwd.h>
#include "gamepad_buttons.h"
#include <math/vector2.h>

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