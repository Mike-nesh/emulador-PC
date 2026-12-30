// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <cstdint>

namespace Karvex {

enum class PresentScaler : std::uint32_t {
    Other,
    Fsr,
    Sgsr,
    ScaleForce,
};

struct GradeInputs {
    int cas_sharpness{};
    int contrast{};
    int saturation{};
    int exposure{};
    PresentScaler scaler{PresentScaler::Other};
};

struct GradeParams {
    float cas_sharpness{};
    float contrast{1.0f};
    float saturation{1.0f};
    float exposure{1.0f};
    bool cas_enabled{};
    bool active{};
};

struct OutputExtent {
    std::uint32_t width{};
    std::uint32_t height{};
};

struct ScreenRect {
    std::uint32_t left{};
    std::uint32_t top{};
    std::uint32_t right{};
    std::uint32_t bottom{};
};

struct PresentLayout {
    OutputExtent window{};
    ScreenRect screen{};
};

struct HysteresisState {
    std::uint32_t height{};
    std::uint32_t slow_frames{};
    std::uint32_t fast_frames{};
    float ema_ms{};
    float baseline_ms{};
};

[[nodiscard]] bool SharpeningFilterActive(PresentScaler scaler);
[[nodiscard]] GradeParams PackGradeParams(const GradeInputs& inputs);
[[nodiscard]] std::uint32_t CapOutputHeight(std::uint32_t window_height, int requested_height);
[[nodiscard]] PresentLayout ScalePresentLayout(const PresentLayout& layout,
                                               std::uint32_t target_height);
[[nodiscard]] std::uint32_t NextLowerOutputHeight(std::uint32_t current_height,
                                                 std::uint32_t max_height);
[[nodiscard]] std::uint32_t NextHigherOutputHeight(std::uint32_t current_height,
                                                  std::uint32_t max_height);
void ResetHysteresis(HysteresisState& state, std::uint32_t height);
[[nodiscard]] std::uint32_t UpdateOutputHysteresis(HysteresisState& state, std::uint32_t max_height,
                                                   float frame_ms);
[[nodiscard]] std::size_t LimitFramesInFlight(std::size_t pool_size, int requested);

} // namespace Karvex
