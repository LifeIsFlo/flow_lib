#pragma once
#include <concepts>
#include <flow_input_events.h>
#include <flow_input_state_change.h>
#include <flow_keys.h>
#include <flow_mouse_buttons.h>
#include <flow_vector2.h>
#include <type_traits>

namespace flow::input
{
    class IInputProtocol
    {
        std::bitset<256> m_currKeys{};
        std::bitset<256> m_releasedKeys{};
        std::bitset<256> m_pressedKeys{};

        Vector2 m_absMousePos{0, 0};
        Vector2 m_relMousePos{0, 0};
        Vector2 m_deltaMousePos{0, 0};

        float m_mouseScroll = 0;

        uint8_t m_mouseDown = 0;
        uint8_t m_mousePressed = 0;
        uint8_t m_mouseReleased = 0;

        uint8_t m_stateChanges = 0;

    public:
        void poll()
        {
            prepare_poll();
            poll_platform();
            poll_keyboard();
            poll_mouse();
            end_poll();
        }

        // for debugging shit
        void print_all()
        {
            if (state_changed())
            {
                for (unsigned char i = 0; i < 255; i++)
                {
                    if (m_currKeys[i] || m_releasedKeys[i] || m_pressedKeys[i])
                    {
                        auto stri = std::string{static_cast<char>(i)};
                        std::cout << "Key pressed: " + stri + " = " + std::to_string(m_pressedKeys[i]) + "\n";
                        std::cout << "Key released: " + stri + " = " + std::to_string(m_releasedKeys[i]) + "\n";
                        std::cout << "Key down: " + stri + " = " + std::to_string(m_currKeys[i]) + "\n";
                    }
                }
                std::cout << "Mouse: " + std::to_string(m_mouseDown) + "\n";
                std::cout << "Mouseposabs: " + m_absMousePos.ToString() + "\n";
                std::cout << "Mouseposrel: " + m_relMousePos.ToString() + "\n";
                std::cout << "Mouseposdelta: " + m_deltaMousePos.ToString() + "\n";
                std::cout << "Mousescroll: " + std::to_string(m_mouseScroll) + "\n";
            }
            else
            {
                std::cout << "State wasn't changed\n";
            }
        }

        bool state_changed() { return m_stateChanges != 0; }

        bool get_key(const Keys& k) const { return m_currKeys[static_cast<unsigned char>(k)]; }
        bool get_key_down(const Keys& k) const { return m_pressedKeys[static_cast<unsigned char>(k)]; }
        bool get_key_up(const Keys& k) const { return m_releasedKeys[static_cast<unsigned char>(k)]; }
        uint8_t get_mouse_down(const MouseButton& mouseButton) const { return m_mousePressed & mouseButton; }
        uint8_t get_mouse(const MouseButton& mouseButton) const { return m_mouseDown & mouseButton; }
        uint8_t get_mouse_up(const MouseButton& mouseButton) const { return m_mouseReleased & mouseButton; }
        float get_mouse_scroll() const { return m_mouseScroll; }
        Vector2 get_mouse_delta() const { return m_deltaMousePos; }
        Vector2 get_mouse_pos_client() const { return m_relMousePos; }
        Vector2 get_mouse_pos_absolute() const { return m_absMousePos; }

    private:
        void prepare_poll()
        {
            m_deltaMousePos = {0, 0};
            m_mousePressed = 0;
            m_mouseReleased = 0;
            m_mouseScroll = 0;
            m_stateChanges = 0;
            m_pressedKeys.reset();
            m_releasedKeys.reset();
        }

        void end_poll()
        {
            m_stateChanges |= INPUT_STATE_CHANGE_MOUSE_POS * !m_pendingMousePoss.empty();
            m_stateChanges |= INPUT_STATE_CHANGE_MOUSE_DELTA * !m_pendingMouseDeltas.empty();
            m_stateChanges |= INPUT_STATE_CHANGE_MOUSE_SCROLL * !m_pendingMouseScrolls.empty();
            m_stateChanges |= INPUT_STATE_CHANGE_MOUSE_BUTTON * !m_pendingMouseButtons.empty();
            m_stateChanges |= INPUT_STATE_CHANGE_KEYBOARD_KEY * !m_pendingKeys.empty();

            m_pendingKeys.clear();
            m_pendingMouseButtons.clear();
            m_pendingMouseDeltas.clear();
            m_pendingMousePoss.clear();
            m_pendingMouseScrolls.clear();
        }

        void poll_keyboard()
        {
            for (const KeyEvent& e : m_pendingKeys)
            {
                const input::Keys key = e.key;
                if (key == input::Keys::NONE)
                    continue;

                const auto k = static_cast<unsigned char>(e.key);

                if (e.down)
                {
                    if (!m_currKeys[k])
                        m_pressedKeys[k] = true;
                }
                else
                {
                    m_releasedKeys[k] = true;
                }
                m_currKeys[k] = e.down;
            }
        }

        void poll_mouse()
        {
            for (auto& e : m_pendingMouseButtons)
            {
                if (e.down)
                {
                    m_mousePressed |= e.button;
                }
                else
                {
                    m_mouseReleased |= e.button;
                }
            }

            m_mouseDown |= m_mousePressed;
            m_mouseDown &= ~m_mouseReleased;

            for (auto& e : m_pendingMouseDeltas)
            {
                m_deltaMousePos += e.deltaPos;
            }
            for (auto& e : m_pendingMouseScrolls)
            {
                m_mouseScroll += e.scroll;
            }

            if (!m_pendingMousePoss.empty())
            {
                m_absMousePos = m_pendingMousePoss[m_pendingMousePoss.size() - 1].absolutePos;
                m_relMousePos = m_pendingMousePoss[m_pendingMousePoss.size() - 1].clientPos;
            }
        }

    public:
        virtual ~IInputProtocol() = default;
        virtual bool connect() = 0;
        virtual void ptr_lock() = 0;
        virtual void ptr_unlock() = 0;
        virtual void ptr_hide() = 0;
        virtual void ptr_show() = 0;

    protected:
        virtual void poll_platform() = 0;
        IInputProtocol() = default;

    private:
        std::vector<KeyEvent> m_pendingKeys{};
        std::vector<MouseButtonEvent> m_pendingMouseButtons{};
        std::vector<MousePosEvent> m_pendingMousePoss{};
        std::vector<MouseDeltaEvent> m_pendingMouseDeltas{};
        std::vector<MouseScrollEvent> m_pendingMouseScrolls{};

    public:
        template <typename T, typename... Args>
            requires std::constructible_from<T, Args...>
        void send_event(Args&&... args)
        {
            send_event(T{std::forward<Args>(args)...});
        }

    private:
        void send_event(const KeyEvent& e) { m_pendingKeys.push_back(e); }
        void send_event(const MouseButtonEvent& e) { m_pendingMouseButtons.push_back(e); }
        void send_event(const MousePosEvent& e) { m_pendingMousePoss.push_back(e); }
        void send_event(const MouseDeltaEvent& e) { m_pendingMouseDeltas.push_back(e); }
        void send_event(const MouseScrollEvent& e) { m_pendingMouseScrolls.push_back(e); }
    };
}