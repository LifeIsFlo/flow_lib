#pragma once
#include <flow_fwd.h>
#include <flow_gamepad.h>
#include <flow_linux_fwd.h>
#include <flow_gamepad_axis_scale.h>

namespace flow::linux
{
    class EvdevGamepad : public gamepad::IGamepad
    {
        std::string m_eventPath;
        libevdev* m_device;
        int m_fd;

        int m_prevHatX = false;
        int m_prevHatY = false;

        std::array<gamepad::AxisScale, ABS_CNT> m_axisScale{};

    public:
        static std::array<gamepad::GamepadButton, KEY_CNT> g_evdevToGPButton;
        static std::array<gamepad::GamepadButton, KEY_CNT> make_evdev_to_gp_button()
        {
            using GPB = gamepad::GamepadButton;

            std::array<GPB, KEY_CNT> t;
            t.fill(GPB::GAMEPAD_BUTTON_COUNT); // "unmapped"

            // face buttons (kernel names by position)
            t[BTN_SOUTH] = GPB::GAMEPAD_BUTTON_SOUTH;
            t[BTN_EAST] = GPB::GAMEPAD_BUTTON_EAST;
            t[BTN_NORTH] = GPB::GAMEPAD_BUTTON_NORTH;
            t[BTN_WEST] = GPB::GAMEPAD_BUTTON_WEST;

            // dpad (only for pads that report it as buttons; hat pads are handled separately)
            t[BTN_DPAD_UP] = GPB::GAMEPAD_BUTTON_DPAD_UP;
            t[BTN_DPAD_DOWN] = GPB::GAMEPAD_BUTTON_DPAD_DOWN;
            t[BTN_DPAD_LEFT] = GPB::GAMEPAD_BUTTON_DPAD_LEFT;
            t[BTN_DPAD_RIGHT] = GPB::GAMEPAD_BUTTON_DPAD_RIGHT;

            // center cluster
            t[BTN_START] = GPB::GAMEPAD_BUTTON_START;
            t[BTN_SELECT] = GPB::GAMEPAD_BUTTON_SELECT;
            t[BTN_MODE] = GPB::GAMEPAD_BUTTON_MODE;

            // stick clicks
            t[BTN_THUMBL] = GPB::GAMEPAD_BUTTON_STICK_LEFT;
            t[BTN_THUMBR] = GPB::GAMEPAD_BUTTON_STICK_RIGHT;

            // shoulders (L1/R1) and digital trigger buttons (L2/R2)
            t[BTN_TL] = GPB::GAMEPAD_BUTTON_SHOULDER_LEFT;
            t[BTN_TR] = GPB::GAMEPAD_BUTTON_SHOULDER_RIGHT;
            t[BTN_TL2] = GPB::GAMEPAD_BUTTON_TRIGGER_LEFT;
            t[BTN_TR2] = GPB::GAMEPAD_BUTTON_TRIGGER_RIGHT;

            return t;
        }

    public:
        explicit EvdevGamepad(std::string eventPath) : m_eventPath(eventPath) {}
        ~EvdevGamepad();

        EvdevGamepad(const EvdevGamepad&) = delete;
        EvdevGamepad& operator=(const EvdevGamepad&) = delete;
        EvdevGamepad(EvdevGamepad&&) = delete;
        EvdevGamepad& operator=(EvdevGamepad&&) = delete;

        bool connect() override;
        void cache_axis_ranges();

    protected:
        bool poll_platform() override;
        void handle_hat(int& prev, int value, gamepad::GamepadButton neg, gamepad::GamepadButton pos);
        void handle_event(const input_event& ev);
    };
}