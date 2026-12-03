#pragma once
#include <cstdint>
#include <fwd.h>

namespace flow::gamepad
{
    enum GamepadStickAxis : uint8_t
    {
        GAMEPAD_AXIS_STICK_LEFT_X,
        GAMEPAD_AXIS_STICK_LEFT_Y,
        GAMEPAD_AXIS_STICK_RIGHT_X,
        GAMEPAD_AXIS_STICK_RIGHT_Y,
        GAMEPAD_AXIS_STICK_COUNT
    };

    enum GamepadTrigger : uint8_t
    {
        GAMEPAD_AXIS_TRIGGER_LEFT,
        GAMEPAD_AXIS_TRIGGER_RIGHT,
        GAMEPAD_AXIS_TRIGGER_COUNT
    };

    enum GamepadStick : uint8_t
    {
        GAMEPAD_AXIS_STICK_LEFT,
        GAMEPAD_AXIS_STICK_RIGHT
    };

    enum GamepadButton : uint8_t
    {
        GAMEPAD_BUTTON_NORTH,
        GAMEPAD_BUTTON_EAST,
        GAMEPAD_BUTTON_SOUTH,
        GAMEPAD_BUTTON_WEST,
        GAMEPAD_BUTTON_DPAD_UP,
        GAMEPAD_BUTTON_DPAD_DOWN,
        GAMEPAD_BUTTON_DPAD_LEFT,
        GAMEPAD_BUTTON_DPAD_RIGHT,
        GAMEPAD_BUTTON_START,
        GAMEPAD_BUTTON_SELECT,
        GAMEPAD_BUTTON_MODE,
        GAMEPAD_BUTTON_STICK_LEFT,
        GAMEPAD_BUTTON_STICK_RIGHT,
        GAMEPAD_BUTTON_SHOULDER_LEFT,
        GAMEPAD_BUTTON_SHOULDER_RIGHT,
        GAMEPAD_BUTTON_TRIGGER_LEFT,
        GAMEPAD_BUTTON_TRIGGER_RIGHT,
        GAMEPAD_BUTTON_TOUCHPAD,
        GAMEPAD_BUTTON_COUNT
    };
}