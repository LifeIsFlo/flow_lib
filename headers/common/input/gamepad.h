#pragma once
#include <fwd.h>
#include "gamepad_buttons.h"
#include "gamepad_capabilities.h"
#include "gamepad_events.h"
#include "gamepad_info.h"
#include "gamepad_rumble.h"
#include "gamepad_state_change.h"
#include <math/vector2.h>

namespace flow::gamepad
{
    class IGamepad
    {
        float m_sticks[GAMEPAD_AXIS_STICK_COUNT] = {};
        float m_triggers[GAMEPAD_AXIS_TRIGGER_COUNT] = {};
        std::bitset<GAMEPAD_BUTTON_COUNT> m_currButtons;
        std::bitset<GAMEPAD_BUTTON_COUNT> m_pressedButtons;
        std::bitset<GAMEPAD_BUTTON_COUNT> m_releasedButtons;

        uint8_t m_stateChanges = 0;

    protected:
        std::bitset<GAMEPAD_CAP_COUNT> m_caps;
        GamepadInfo info{};

    public:
        bool has_capability(const GamepadCapability c) const { return m_caps[c]; }
        GamepadInfo get_info() { return info; }

        void print_all()
        {
            std::cout << "left stick: " << get_stick(GAMEPAD_AXIS_STICK_LEFT).ToString() << "\n";
            std::cout << "right stick: " << get_stick(GAMEPAD_AXIS_STICK_RIGHT).ToString() << "\n";

            std::cout << "left trigger: " << get_trigger(GAMEPAD_AXIS_TRIGGER_LEFT) << "\n";
            std::cout << "right trigger: " << get_trigger(GAMEPAD_AXIS_TRIGGER_RIGHT) << "\n";

            for (int i = 0; i < GAMEPAD_BUTTON_COUNT; i++)
            {
                std::cout << "btn " << i << ": " << m_currButtons[i] << "\n";
            }
        }

        bool poll()
        {
            prepare_poll();
            if (!poll_platform())
            {
                end_poll();
                return false;
            }
            poll_gamepad();
            end_poll();
            return true;
        }

        bool state_changed() const { return m_stateChanges != 0; }

        Vector2 get_stick(GamepadStick stick) const
        {
            switch (stick)
            {
                case GAMEPAD_AXIS_STICK_LEFT:
                    return {m_sticks[GAMEPAD_AXIS_STICK_LEFT_X], m_sticks[GAMEPAD_AXIS_STICK_LEFT_Y]};
                case GAMEPAD_AXIS_STICK_RIGHT:
                    return {m_sticks[GAMEPAD_AXIS_STICK_RIGHT_X], m_sticks[GAMEPAD_AXIS_STICK_RIGHT_Y]};
                default:
                    return Vector2::ZERO;
            }
        }

        float get_trigger(const GamepadTrigger& trigger) const { return m_triggers[trigger]; }

        bool get_button(const GamepadButton& button) const { return m_currButtons[button]; }
        bool get_button_down(const GamepadButton& button) const { return m_pressedButtons[button]; }
        bool get_button_up(const GamepadButton& button) const { return m_releasedButtons[button]; }

        virtual bool set_rumble_effect(const GamepadRumbleEffect& r) = 0;
        virtual bool set_rumble_play_state(uint32_t playState) = 0; // n <= 0 stops the effect, n > 0 plays for n amount of times
        virtual bool set_rumble_gain(uint16_t gain) = 0;

    private:
        void prepare_poll()
        {
            m_stateChanges = 0;
            m_pressedButtons.reset();
            m_releasedButtons.reset();
        }
        void poll_gamepad()
        {
            for (const auto& e : m_pendingSticks)
            {
                m_sticks[e.stick] = e.value;
            }

            for (const auto& e : m_pendingTriggers)
            {
                m_triggers[e.trigger] = e.value;
            }

            for (const auto& e : m_pendingButtons)
            {
                const gamepad::GamepadButton button = e.button;

                if (e.down)
                {
                    if (!m_currButtons[button])
                        m_pressedButtons[button] = true;
                }
                else
                {
                    if (m_currButtons[button])
                        m_releasedButtons[button] = true;
                }
                m_currButtons[button] = e.down;
            }
        }
        void end_poll()
        {
            m_stateChanges |= GAMEPAD_STATE_CHANGE_STICK * !m_pendingSticks.empty();
            m_stateChanges |= GAMEPAD_STATE_CHANGE_BUTTON * !m_pendingButtons.empty();
            m_stateChanges |= GAMEPAD_STATE_CHANGE_TRIGGER * !m_pendingTriggers.empty();
            m_pendingSticks.clear();
            m_pendingButtons.clear();
            m_pendingTriggers.clear();
        }

    public:
        virtual ~IGamepad() = default;
        virtual bool connect() = 0;

    protected:
        IGamepad() = default;
        virtual bool poll_platform() = 0;

    private:
        std::vector<GamepadStickEvent> m_pendingSticks;
        std::vector<GamepadButtonEvent> m_pendingButtons;
        std::vector<GamepadTriggerEvent> m_pendingTriggers;

    public:
        template <typename T, typename... Args>
            requires std::constructible_from<T, Args...>
        void emplace_event(Args&&... args)
        {
            send_event(T{std::forward<Args>(args)...});
        }

    private:
        void send_event(const GamepadStickEvent& e) { m_pendingSticks.push_back(e); }
        void send_event(const GamepadButtonEvent& e) { m_pendingButtons.push_back(e); }
        void send_event(const GamepadTriggerEvent& e) { m_pendingTriggers.push_back(e); }
    };
}