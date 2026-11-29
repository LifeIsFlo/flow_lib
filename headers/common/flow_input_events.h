#pragma once
#include <flow_mouse_buttons.h>
#include <flow_keys.h>
#include <flow_vector2.h>

namespace flow::input
{
    struct KeyEvent
    {
        Keys key = Keys::NONE;
        bool down = false;
    };

    struct MouseButtonEvent
    {
        uint8_t button = MOUSE_BUTTON_NONE;
        bool down = false;
    };

    struct MouseDeltaEvent
    {
        Vector2 deltaPos = Vector2::ZERO;
    };

    struct MousePosEvent
    {
        Vector2 clientPos = Vector2::ZERO;
        Vector2 absolutePos = Vector2::ZERO;
    };

    struct MouseScrollEvent
    {
        float scroll = 0;
    };
}