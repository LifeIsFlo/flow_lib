#pragma once
#include "flow_color.h"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace flow
{
    namespace io
    {
        enum ConsoleStyle : uint8_t
        {
            CONSOLE_STYLE_NONE,
            CONSOLE_STYLE_BOLD,
            CONSOLE_STYLE_DIMMED,
            CONSOLE_STYLE_ITALIC,
            CONSOLE_STYLE_UNDERLINE,
            CONSOLE_STYLE_BLINK,
            CONSOLE_STYLE_RAPIDBLINK,
            CONSOLE_STYLE_INVERSE,
            CONSOLE_STYLE_HIDE,
            CONSOLE_STYLE_STRIKETHROUGH
        };

        struct ConsoleEffect
        {
            flow::Color foreColor;
            flow::Color backColor;
            std::vector<ConsoleStyle> styles;

            ConsoleEffect(
                const uint8_t fore_r = 255U,
                const uint8_t fore_g = 255U,
                const uint8_t fore_b = 255U,
                const uint8_t back_r = 0U,
                const uint8_t back_g = 0U,
                const uint8_t back_b = 0U,
                const std::vector<ConsoleStyle>& stylesIn = {CONSOLE_STYLE_NONE}) : foreColor(Color(fore_r, fore_b, fore_g)), backColor(Color(back_r, back_g, back_b)), styles(stylesIn)
            {
            }

            ConsoleEffect(
                const Color foregroundColor = Color(),
                const Color backgroundColor = Color(0, 0, 0),
                const std::vector<ConsoleStyle> stylesIn = {CONSOLE_STYLE_NONE}) 
                : foreColor(foregroundColor), backColor(backgroundColor), styles(stylesIn)
            {}

            std::string ToString() const
            {
                std::string ret = "\033[";

                for (auto style : styles)
                {
                    ret += std::to_string(style) + ";";
                }

                ret += "38;2;" + std::to_string(foreColor.r) + ";" + std::to_string(foreColor.g) + ";" + std::to_string(foreColor.b) + ";";
                ret += "48;2;" + std::to_string(backColor.r) + ";" + std::to_string(backColor.g) + ";" + std::to_string(backColor.b) + ";";

                ret += "m";

                return ret;
            }

            std::string ToString(const std::string_view applyTo) const
            {
                return ToString() + std::string(applyTo) + GetReset();
            }

            static std::string GetReset()
            {
                return "\033[0m";
            }
        };

        class Console
        {
            Console() = delete;
            Console(const Console&) = delete;
            Console(Console&&) = delete;
            Console& operator=(const Console&) = delete;
            Console& operator=(Console&&) = delete;

        public:
            static void turn_optimisations(bool enable)
            {
                std::ios::sync_with_stdio(!enable);
            }

            static void WriteLine(const std::string_view msg)
            {
                std::cout << msg << "\n";
            }

            static void WriteLine(const std::string_view msg, const ConsoleEffect& color)
            {
                std::cout << color.ToString(msg) << "\n";
            }

            static void Write(const std::string_view msg)
            {
                std::cout << msg;
            }

            static void Write(const std::string_view msg, const ConsoleEffect& color)
            {
                std::cout << color.ToString(msg);
            }

            static void Clear()
            {
                std::cout << "\033[H\033[2J";
            }

            static std::string ReadLine()
            {
                std::string input;
                std::getline(std::cin, input);
                return input;
            }
        };

        class Debug
        {
            Debug() = delete;
            Debug(const Debug&) = delete;
            Debug(Debug&&) = delete;
            Debug& operator=(const Debug&) = delete;
            Debug& operator=(Debug&&) = delete;
        };
    }
}