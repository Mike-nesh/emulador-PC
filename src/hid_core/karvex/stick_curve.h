// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <cmath>

namespace Core::HID::Karvex {

[[nodiscard]] inline float ApplyStickCurveMagnitude(float magnitude, int curve) {
    const float mag = std::clamp(magnitude, 0.0f, 1.0f);
    if (curve == 1) {
        return mag * mag;
    }
    if (curve == 2) {
        return std::sqrt(mag);
    }
    return mag;
}

inline void ApplyStickCurve(float& x, float& y, int curve) {
    if (curve <= 0) {
        return;
    }
    const float radius = std::sqrt(x * x + y * y);
    if (radius <= 0.0f) {
        return;
    }
    const float mapped = ApplyStickCurveMagnitude(radius > 1.0f ? 1.0f : radius, curve);
    const float scale = mapped / radius;
    x *= scale;
    y *= scale;
}

} // namespace Core::HID::Karvex
