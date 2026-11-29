#pragma once
#include <flow_fwd.h>

namespace flow::input
{
    enum InputStateChange : uint8_t
    {
        NONE = 0,
        INPUT_STATE_CHANGE_KEYBOARD_KEY = 1,
        INPUT_STATE_CHANGE_MOUSE_SCROLL = 1 << 1,
        INPUT_STATE_CHANGE_MOUSE_BUTTON = 1 << 2,
        INPUT_STATE_CHANGE_MOUSE_DELTA = 1 << 3,
        INPUT_STATE_CHANGE_MOUSE_POS = 1 << 4
    };
}