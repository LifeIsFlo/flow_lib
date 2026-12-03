#pragma once
#include <fwd.h>

namespace flow::gamepad
{
    struct GamepadRumbleEffect
    {
        uint16_t strongMagnitude = 0;
        uint16_t weakMagnitude = 0; 
        uint16_t durationMs = 0; // plays for n millisecond, 0 means until stop() (on some drivers, at least)
    };
}