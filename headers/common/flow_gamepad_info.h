#pragma once
#include <cstdint>
#include <flow_fwd.h>
#include <flow_linux_fwd.h>

namespace flow::gamepad
{
    enum class ControllerType
    {
        Unknown,
        PlayStation3,
        PlayStation4,
        PlayStation5,
        Xbox360,
        XboxOne,
        XboxSeries,
        NintendoSwitch,
        SteamController,
        SteamDeck,
        Stadia,
        Luna,
        Generic8BitDo
    };

    enum class GamepadVendor : uint16_t
    {
        GAMEPAD_VID_SONY = 0x054c,
        GAMEPAD_VID_MICROSOFT = 0x045e,
        GAMEPAD_VID_NINTENDO = 0x057e,
        GAMEPAD_VID_VALVE = 0x28de,
        GAMEPAD_VID_GOOGLE = 0x18d1,
        GAMEPAD_VID_AMAZON = 0x0171,
        GAMEPAD_VID_8BITDO = 0x2dc8,
        GAMEPAD_VID_LOGITECH = 0x046d,
        GAMEPAD_VID_HORI = 0x0f0d,
        GAMEPAD_VID_RAZER = 0x1532,
        GAMEPAD_VID_POWERA = 0x20d6,
        GAMEPAD_VID_PDP = 0x0e6f,
        GAMEPAD_VID_STEELSERIES = 0x1038
    };

    enum class GamepadProduct : uint16_t
    {
        GAMEPAD_PID_SONY_DS3 = 0x0268,            // DualShock 3 / Sixaxis
        GAMEPAD_PID_SONY_DS4_V1 = 0x05c4,         // DualShock 4 (CUH-ZCT1)
        GAMEPAD_PID_SONY_DS4_V2 = 0x09cc,         // DualShock 4 Slim/Pro (CUH-ZCT2)
        GAMEPAD_PID_SONY_DS4_DONGLE = 0x0ba0,     // PS4 USB Wireless Adaptor
        GAMEPAD_PID_SONY_DUALSENSE = 0x0ce6,      // PS5 DualSense
        GAMEPAD_PID_SONY_DUALSENSE_EDGE = 0x0df2, // PS5 DualSense Edge

        // --- Microsoft Xbox (VID: 0x045e) ---
        GAMEPAD_PID_MS_XBOX360_WIRED = 0x028e,       // Xbox 360 Wired (also used by many XInput pads)
        GAMEPAD_PID_MS_XBOX360_WIRELESS = 0x028f,    // Xbox 360 Wireless (Plug & Play)
        GAMEPAD_PID_MS_XBOX360_RECEIVER_1 = 0x0291,  // Xbox 360 Wireless Receiver
        GAMEPAD_PID_MS_XBOX360_RECEIVER_2 = 0x0719,  // Xbox 360 Wireless Receiver (Generic)
        GAMEPAD_PID_MS_XBOXONE_2013 = 0x02d1,        // Xbox One Original (2013)
        GAMEPAD_PID_MS_XBOXONE_2015 = 0x02dd,        // Xbox One (2015 Firmware / 3.5mm jack)
        GAMEPAD_PID_MS_XBOXONE_ELITE_1 = 0x02e3,     // Xbox One Elite Series 1
        GAMEPAD_PID_MS_XBOXONE_S_USB = 0x02ea,       // Xbox One S (USB)
        GAMEPAD_PID_MS_XBOXONE_S_BT_OLD = 0x02e0,    // Xbox One S (Bluetooth, old firmware)
        GAMEPAD_PID_MS_XBOXONE_S_BT = 0x02fd,        // Xbox One S (Bluetooth)
        GAMEPAD_PID_MS_XBOX_ELITE_2_USB = 0x0b00,    // Xbox Elite Series 2 (USB)
        GAMEPAD_PID_MS_XBOX_ELITE_2_BT_OLD = 0x0b05, // Xbox Elite Series 2 (Bluetooth, old firmware)
        GAMEPAD_PID_MS_XBOX_ELITE_2_BT = 0x0b22,     // Xbox Elite Series 2 (Bluetooth)
        GAMEPAD_PID_MS_XBOX_SERIES_USB = 0x0b12,     // Xbox Series X|S (USB)
        GAMEPAD_PID_MS_XBOX_SERIES_BT = 0x0b13,      // Xbox Series X|S (Bluetooth)
        GAMEPAD_PID_MS_XBOX_ADAPTIVE_USB = 0x0b0a,   // Xbox Adaptive Controller (USB)
        GAMEPAD_PID_MS_XBOX_ADAPTIVE_BT = 0x0b0c,    // Xbox Adaptive Controller (Bluetooth)

        // --- Nintendo (VID: 0x057e) ---
        GAMEPAD_PID_NINTENDO_JOYCON_L = 0x2006,    // Switch Joy-Con (Left)
        GAMEPAD_PID_NINTENDO_JOYCON_R = 0x2007,    // Switch Joy-Con (Right)
        GAMEPAD_PID_NINTENDO_PRO = 0x2009,         // Switch Pro Controller
        GAMEPAD_PID_NINTENDO_JOYCON_GRIP = 0x200e, // Switch Joy-Con Charging Grip
        GAMEPAD_PID_NINTENDO_SNES = 0x2017,        // Switch Online SNES Controller
        GAMEPAD_PID_NINTENDO_N64 = 0x2019,         // Switch Online N64 Controller
        GAMEPAD_PID_NINTENDO_GAMECUBE = 0x0337,    // Wii U / Switch GameCube Adapter

        // --- Valve (VID: 0x28de) ---
        GAMEPAD_PID_VALVE_STEAM_WIRED = 0x1102,  // Steam Controller (Wired)
        GAMEPAD_PID_VALVE_STEAM_DONGLE = 0x1142, // Steam Controller (Wireless Dongle)
        GAMEPAD_PID_VALVE_STEAM_BLE = 0x1106,    // Steam Controller (Bluetooth LE)
        GAMEPAD_PID_VALVE_STEAM_DECK = 0x1205,   // Steam Deck Built-in Controller

        // --- Google & Amazon ---
        GAMEPAD_PID_GOOGLE_STADIA = 0x9400, // Google Stadia Controller (VID: 0x18d1)
        GAMEPAD_PID_AMAZON_LUNA = 0x0419,   // Amazon Luna Controller (VID: 0x0171)

        // --- Logitech (VID: 0x046d) ---
        GAMEPAD_PID_LOGITECH_F310_DINPUT = 0xc216, // Logitech F310 (DirectInput mode)
        GAMEPAD_PID_LOGITECH_F510_DINPUT = 0xc218, // Logitech F510 (DirectInput mode)
        GAMEPAD_PID_LOGITECH_F710_DINPUT = 0xc219, // Logitech F710 (DirectInput mode)
        GAMEPAD_PID_LOGITECH_F310_XINPUT = 0xc21d, // Logitech F310 (XInput mode)
        GAMEPAD_PID_LOGITECH_F510_XINPUT = 0xc21e, // Logitech F510 (XInput mode)
        GAMEPAD_PID_LOGITECH_F710_XINPUT = 0xc21f, // Logitech F710 (XInput mode)

        // --- 8BitDo (VID: 0x2dc8 - Native DInput/Android modes) ---
        GAMEPAD_PID_8BITDO_SN30_PRO = 0x6100,
        GAMEPAD_PID_8BITDO_SN30_PRO_PLUS = 0x6002,
        GAMEPAD_PID_8BITDO_PRO_2 = 0x6003,
        GAMEPAD_PID_8BITDO_PRO_2_WIRED = 0x3010,
        GAMEPAD_PID_8BITDO_ULTIMATE_2_4G = 0x3106,
        GAMEPAD_PID_8BITDO_ULTIMATE_BT = 0x3012,
    };

    struct GamepadInfo
    {
        std::string name;
        GamepadProduct product;
        GamepadVendor vendor;
        ControllerType type;
    };
}