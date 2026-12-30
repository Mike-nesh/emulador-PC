// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "input_common/karvex/device_info.h"

#include <cctype>
#include <string>
#include <string_view>

#ifdef HAVE_SDL3
#include <SDL3/SDL.h>
#endif

namespace InputCommon::Karvex {
namespace {

#ifdef HAVE_SDL3
constexpr unsigned kGameSirVendor = 0x3537;

[[nodiscard]] bool ContainsInsensitive(std::string_view haystack, std::string_view needle) {
    if (needle.empty() || haystack.size() < needle.size()) {
        return false;
    }
    const auto lower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
    for (std::size_t i = 0; i + needle.size() <= haystack.size(); ++i) {
        bool match = true;
        for (std::size_t j = 0; j < needle.size(); ++j) {
            if (lower(static_cast<unsigned char>(haystack[i + j])) !=
                lower(static_cast<unsigned char>(needle[j]))) {
                match = false;
                break;
            }
        }
        if (match) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool IsGenericName(std::string_view name) {
    if (name.empty()) {
        return true;
    }
    return ContainsInsensitive(name, "xbox") || ContainsInsensitive(name, "controller") ||
           ContainsInsensitive(name, "gamepad") || ContainsInsensitive(name, "unknown") ||
           ContainsInsensitive(name, "hid");
}

[[nodiscard]] std::string ResolveName(std::string_view reported, unsigned vendor) {
    std::string name{reported};
    if (vendor == kGameSirVendor && (IsGenericName(name) || !ContainsInsensitive(name, "gamesir"))) {
        if (name.empty() || IsGenericName(name)) {
            return "GameSir Controller";
        }
        return std::string{"GameSir "} + name;
    }
    if (name.empty()) {
        return "Unknown";
    }
    return name;
}

[[nodiscard]] FaceLayout LayoutFromType(SDL_GamepadType type, unsigned vendor) {
    switch (type) {
    case SDL_GAMEPAD_TYPE_XBOX360:
    case SDL_GAMEPAD_TYPE_XBOXONE:
        return FaceLayout::Xbox;
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return FaceLayout::PlayStation;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return FaceLayout::Nintendo;
    default:
        break;
    }
    if (vendor == 0x045E || vendor == kGameSirVendor) {
        return FaceLayout::Xbox;
    }
    if (vendor == 0x054C) {
        return FaceLayout::PlayStation;
    }
    if (vendor == 0x057E) {
        return FaceLayout::Nintendo;
    }
    return FaceLayout::Unknown;
}

[[nodiscard]] std::string ConnectionFromState(SDL_JoystickConnectionState state) {
    if (state == SDL_JOYSTICK_CONNECTION_WIRED) {
        return "USB";
    }
    if (state == SDL_JOYSTICK_CONNECTION_WIRELESS) {
        return "Bluetooth";
    }
    return {};
}

[[nodiscard]] std::string DetectBackend(SDL_JoystickID id, SDL_Joystick* joystick) {
    const char* path = SDL_GetJoystickPathForID(id);
    if (path != nullptr) {
        const std::string_view view{path};
        if (ContainsInsensitive(view, "xinput") || ContainsInsensitive(view, "ig_")) {
            return "XInput";
        }
        if (ContainsInsensitive(view, "hid")) {
            return "HIDAPI";
        }
    }
    if (joystick != nullptr) {
        const SDL_GUID guid = SDL_GetJoystickGUID(joystick);
        Uint16 vendor = 0;
        SDL_GetJoystickGUIDInfo(guid, &vendor, nullptr, nullptr, nullptr);
        if (vendor == 0x045E) {
            return "XInput";
        }
    }
    return "SDL";
}

void EnsureSdlJoystick() {
    if (SDL_WasInit(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD) == 0) {
        SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD);
    }
}
#endif

} // namespace

std::vector<DeviceInfo> ListDevices() {
    std::vector<DeviceInfo> devices;
#ifdef HAVE_SDL3
    EnsureSdlJoystick();
    int count = 0;
    SDL_JoystickID* ids = SDL_GetJoysticks(&count);
    if (ids == nullptr) {
        return devices;
    }
    devices.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const SDL_JoystickID id = ids[i];
        DeviceInfo info{};
        const SDL_GUID guid = SDL_GetJoystickGUIDForID(id);
        char guid_text[33]{};
        SDL_GUIDToString(guid, guid_text, static_cast<int>(sizeof(guid_text)));
        info.guid = guid_text;

        Uint16 vendor = 0;
        SDL_GetJoystickGUIDInfo(guid, &vendor, nullptr, nullptr, nullptr);
        if (vendor == 0) {
            vendor = SDL_GetJoystickVendorForID(id);
        }

        const char* reported = nullptr;
        if (SDL_IsGamepad(id)) {
            reported = SDL_GetGamepadNameForID(id);
        }
        if (reported == nullptr) {
            reported = SDL_GetJoystickNameForID(id);
        }
        info.name = ResolveName(reported != nullptr ? reported : "", vendor);
        info.layout = LayoutFromType(SDL_IsGamepad(id) ? SDL_GetGamepadTypeForID(id)
                                                       : SDL_GAMEPAD_TYPE_UNKNOWN,
                                     vendor);

        SDL_Joystick* joystick = SDL_OpenJoystick(id);
        SDL_Gamepad* gamepad = SDL_IsGamepad(id) ? SDL_OpenGamepad(id) : nullptr;
        info.backend = DetectBackend(id, joystick);
        if (joystick != nullptr) {
            info.connection = ConnectionFromState(SDL_GetJoystickConnectionState(joystick));
            const SDL_PropertiesID props = SDL_GetJoystickProperties(joystick);
            info.has_rumble =
                SDL_GetBooleanProperty(props, SDL_PROP_JOYSTICK_CAP_RUMBLE_BOOLEAN, false) ||
                SDL_GetBooleanProperty(props, SDL_PROP_JOYSTICK_CAP_TRIGGER_RUMBLE_BOOLEAN, false);
        }
        if (gamepad != nullptr) {
            info.has_motion = SDL_GamepadHasSensor(gamepad, SDL_SENSOR_GYRO) ||
                              SDL_GamepadHasSensor(gamepad, SDL_SENSOR_ACCEL);
            if (!info.has_rumble) {
                const SDL_PropertiesID props = SDL_GetGamepadProperties(gamepad);
                info.has_rumble =
                    SDL_GetBooleanProperty(props, SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false);
            }
            SDL_CloseGamepad(gamepad);
        }
        if (joystick != nullptr) {
            SDL_CloseJoystick(joystick);
        }
        devices.push_back(std::move(info));
    }
    SDL_free(ids);
#endif
    return devices;
}

} // namespace InputCommon::Karvex
