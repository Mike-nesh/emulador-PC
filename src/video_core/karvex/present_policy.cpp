// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/present_policy.h"

#include <algorithm>
#include <cmath>

namespace Karvex {
namespace {

constexpr std::uint32_t kMinDynamicHeight = 720;
constexpr std::uint32_t kSlowNeed = 45;
constexpr std::uint32_t kFastNeed = 90;
constexpr float kSlowRatio = 1.20f;
constexpr float kFastRatio = 1.05f;
constexpr float kEmaAlpha = 0.08f;

[[nodiscard]] int ClampInt(int value, int lo, int hi) {
    return std::clamp(value, lo, hi);
}

[[nodiscard]] std::uint32_t ScaleU32(std::uint32_t value, std::uint32_t num, std::uint32_t den) {
    if (den == 0) {
        return value;
    }
    const std::uint64_t scaled =
        (static_cast<std::uint64_t>(value) * static_cast<std::uint64_t>(num) + den / 2u) / den;
    return static_cast<std::uint32_t>(std::max<std::uint64_t>(scaled, 1));
}

} // namespace

bool SharpeningFilterActive(PresentScaler scaler) {
    return scaler == PresentScaler::Fsr || scaler == PresentScaler::Sgsr ||
           scaler == PresentScaler::ScaleForce;
}

GradeParams PackGradeParams(const GradeInputs& inputs) {
    GradeParams out{};
    const int cas = ClampInt(inputs.cas_sharpness, 0, 100);
    const int contrast = ClampInt(inputs.contrast, -20, 20);
    const int saturation = ClampInt(inputs.saturation, -20, 20);
    const int exposure = ClampInt(inputs.exposure, -50, 50);

    out.cas_enabled = cas > 0 && !SharpeningFilterActive(inputs.scaler);
    out.cas_sharpness = out.cas_enabled ? static_cast<float>(cas) / 100.0f : 0.0f;
    out.contrast = 1.0f + static_cast<float>(contrast) / 100.0f;
    out.saturation = 1.0f + static_cast<float>(saturation) / 100.0f;
    out.exposure = std::exp2(static_cast<float>(exposure) / 100.0f);
    out.active = out.cas_enabled || contrast != 0 || saturation != 0 || exposure != 0;
    return out;
}

std::uint32_t CapOutputHeight(std::uint32_t window_height, int requested_height) {
    if (window_height == 0 || requested_height <= 0) {
        return window_height;
    }
    return std::min(window_height, static_cast<std::uint32_t>(requested_height));
}

PresentLayout ScalePresentLayout(const PresentLayout& layout, std::uint32_t target_height) {
    PresentLayout out = layout;
    if (layout.window.height == 0 || target_height == 0 || target_height >= layout.window.height) {
        return out;
    }

    out.window.height = target_height;
    out.window.width = ScaleU32(layout.window.width, target_height, layout.window.height);
    out.screen.left = ScaleU32(layout.screen.left, target_height, layout.window.height);
    out.screen.top = ScaleU32(layout.screen.top, target_height, layout.window.height);
    out.screen.right = ScaleU32(layout.screen.right, target_height, layout.window.height);
    out.screen.bottom = ScaleU32(layout.screen.bottom, target_height, layout.window.height);
    if (out.screen.right <= out.screen.left) {
        out.screen.right = out.screen.left + 1;
    }
    if (out.screen.bottom <= out.screen.top) {
        out.screen.bottom = out.screen.top + 1;
    }
    if (out.screen.right > out.window.width) {
        out.screen.right = out.window.width;
    }
    if (out.screen.bottom > out.window.height) {
        out.screen.bottom = out.window.height;
    }
    return out;
}

std::uint32_t NextLowerOutputHeight(std::uint32_t current_height, std::uint32_t max_height) {
    const std::uint32_t floor = std::min(max_height, kMinDynamicHeight);
    if (current_height <= floor) {
        return current_height;
    }
    constexpr std::uint32_t kSteps[] = {1440, 1080, 720};
    for (const std::uint32_t step : kSteps) {
        if (step < current_height && step >= floor && step <= max_height) {
            return step;
        }
    }
    return floor;
}

std::uint32_t NextHigherOutputHeight(std::uint32_t current_height, std::uint32_t max_height) {
    if (current_height >= max_height) {
        return max_height;
    }
    constexpr std::uint32_t kSteps[] = {720, 1080, 1440};
    for (const std::uint32_t step : kSteps) {
        if (step > current_height && step <= max_height) {
            return step;
        }
    }
    return max_height;
}

void ResetHysteresis(HysteresisState& state, std::uint32_t height) {
    state.height = height;
    state.slow_frames = 0;
    state.fast_frames = 0;
    state.ema_ms = 0.0f;
    state.baseline_ms = 0.0f;
}

std::uint32_t UpdateOutputHysteresis(HysteresisState& state, std::uint32_t max_height,
                                     float frame_ms) {
    if (max_height == 0) {
        return 0;
    }
    if (state.height == 0 || state.height > max_height) {
        ResetHysteresis(state, max_height);
    }
    if (!(frame_ms > 0.0f) || !std::isfinite(frame_ms)) {
        return state.height;
    }

    if (state.ema_ms <= 0.0f) {
        state.ema_ms = frame_ms;
        state.baseline_ms = frame_ms;
        return state.height;
    }

    state.ema_ms = state.ema_ms + kEmaAlpha * (frame_ms - state.ema_ms);
    if (state.baseline_ms <= 0.0f) {
        state.baseline_ms = state.ema_ms;
    }

    if (state.ema_ms > state.baseline_ms * kSlowRatio) {
        ++state.slow_frames;
        state.fast_frames = 0;
    } else if (state.ema_ms < state.baseline_ms * kFastRatio) {
        ++state.fast_frames;
        state.slow_frames = 0;
    } else {
        state.slow_frames = 0;
        state.fast_frames = 0;
        state.baseline_ms = state.baseline_ms + kEmaAlpha * (state.ema_ms - state.baseline_ms);
    }

    if (state.slow_frames >= kSlowNeed) {
        const std::uint32_t next = NextLowerOutputHeight(state.height, max_height);
        state.slow_frames = 0;
        if (next < state.height) {
            state.height = next;
            state.baseline_ms = state.ema_ms;
        }
    } else if (state.fast_frames >= kFastNeed) {
        const std::uint32_t next = NextHigherOutputHeight(state.height, max_height);
        state.fast_frames = 0;
        if (next > state.height) {
            state.height = next;
            state.baseline_ms = state.ema_ms;
        }
    }
    return state.height;
}

std::size_t LimitFramesInFlight(std::size_t pool_size, int requested) {
    if (pool_size == 0) {
        return 0;
    }
    if (requested <= 0) {
        return pool_size;
    }
    const std::size_t wanted = static_cast<std::size_t>(requested);
    return std::clamp(wanted, std::size_t{1}, pool_size);
}

} // namespace Karvex
