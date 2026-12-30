// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <vector>

namespace InputCommon::Karvex {
enum class FaceLayout { Xbox, Nintendo, PlayStation, Unknown };
struct DeviceInfo {
    std::string name; std::string guid; std::string connection; // "USB", "Bluetooth" or ""
    std::string backend; // e.g. "XInput", "HIDAPI", "SDL"
    FaceLayout layout{FaceLayout::Unknown};
    bool has_rumble{}; bool has_motion{};
};
std::vector<DeviceInfo> ListDevices(); // callable from the UI thread
}
