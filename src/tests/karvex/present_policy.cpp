// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "video_core/karvex/present_policy.h"

namespace {

using Catch::Approx;
using Karvex::CapOutputHeight;
using Karvex::GradeInputs;
using Karvex::HysteresisState;
using Karvex::LimitFramesInFlight;
using Karvex::NextHigherOutputHeight;
using Karvex::NextLowerOutputHeight;
using Karvex::PackGradeParams;
using Karvex::PresentLayout;
using Karvex::PresentScaler;
using Karvex::ResetHysteresis;
using Karvex::ScalePresentLayout;
using Karvex::SharpeningFilterActive;
using Karvex::UpdateOutputHysteresis;

} // namespace

TEST_CASE("present_ PackGradeParams is identity when all controls are zero", "[karvex][present]") {
    const auto packed = PackGradeParams({});
    REQUIRE_FALSE(packed.active);
    REQUIRE_FALSE(packed.cas_enabled);
    REQUIRE(packed.contrast == Approx(1.0f));
    REQUIRE(packed.saturation == Approx(1.0f));
    REQUIRE(packed.exposure == Approx(1.0f));
}

TEST_CASE("present_ CAS is skipped when a sharpening scaler is active", "[karvex][present]") {
    REQUIRE(SharpeningFilterActive(PresentScaler::Fsr));
    REQUIRE(SharpeningFilterActive(PresentScaler::Sgsr));
    REQUIRE(SharpeningFilterActive(PresentScaler::ScaleForce));
    REQUIRE_FALSE(SharpeningFilterActive(PresentScaler::Other));

    GradeInputs inputs{.cas_sharpness = 80, .scaler = PresentScaler::Fsr};
    auto packed = PackGradeParams(inputs);
    REQUIRE_FALSE(packed.cas_enabled);
    REQUIRE_FALSE(packed.active);

    inputs.contrast = 10;
    packed = PackGradeParams(inputs);
    REQUIRE_FALSE(packed.cas_enabled);
    REQUIRE(packed.active);
    REQUIRE(packed.contrast == Approx(1.10f));
}

TEST_CASE("present_ PackGradeParams maps contrast saturation and exposure", "[karvex][present]") {
    const auto packed = PackGradeParams({
        .cas_sharpness = 50,
        .contrast = -20,
        .saturation = 20,
        .exposure = 50,
        .scaler = PresentScaler::Other,
    });
    REQUIRE(packed.active);
    REQUIRE(packed.cas_enabled);
    REQUIRE(packed.cas_sharpness == Approx(0.5f));
    REQUIRE(packed.contrast == Approx(0.80f));
    REQUIRE(packed.saturation == Approx(1.20f));
    REQUIRE(packed.exposure == Approx(std::exp2(0.5f)));
}

TEST_CASE("present_ PackGradeParams clamps out of range inputs", "[karvex][present]") {
    const auto packed = PackGradeParams({
        .cas_sharpness = 250,
        .contrast = 90,
        .saturation = -90,
        .exposure = 400,
        .scaler = PresentScaler::Other,
    });
    REQUIRE(packed.cas_sharpness == Approx(1.0f));
    REQUIRE(packed.contrast == Approx(1.20f));
    REQUIRE(packed.saturation == Approx(0.80f));
    REQUIRE(packed.exposure == Approx(std::exp2(0.5f)));
}

TEST_CASE("present_ CapOutputHeight never raises the window", "[karvex][present]") {
    REQUIRE(CapOutputHeight(1080, 0) == 1080);
    REQUIRE(CapOutputHeight(1080, -4) == 1080);
    REQUIRE(CapOutputHeight(2160, 1080) == 1080);
    REQUIRE(CapOutputHeight(720, 1080) == 720);
    REQUIRE(CapOutputHeight(0, 1080) == 0);
}

TEST_CASE("present_ ScalePresentLayout keeps aspect and screen", "[karvex][present]") {
    const PresentLayout layout{
        .window = {1920, 1080},
        .screen = {0, 0, 1920, 1080},
    };
    const auto same = ScalePresentLayout(layout, 1080);
    REQUIRE(same.window.width == 1920);
    REQUIRE(same.window.height == 1080);

    const auto capped = ScalePresentLayout(layout, 720);
    REQUIRE(capped.window.height == 720);
    REQUIRE(capped.window.width == 1280);
    REQUIRE(capped.screen.right == 1280);
    REQUIRE(capped.screen.bottom == 720);

    const PresentLayout letterbox{
        .window = {1920, 1080},
        .screen = {240, 0, 1680, 1080},
    };
    const auto scaled = ScalePresentLayout(letterbox, 720);
    REQUIRE(scaled.screen.left == 160);
    REQUIRE(scaled.screen.right == 1120);
}

TEST_CASE("present_ output height steps stay on the discrete ladder", "[karvex][present]") {
    REQUIRE(NextLowerOutputHeight(2160, 2160) == 1440);
    REQUIRE(NextLowerOutputHeight(1440, 2160) == 1080);
    REQUIRE(NextLowerOutputHeight(1080, 2160) == 720);
    REQUIRE(NextLowerOutputHeight(720, 2160) == 720);
    REQUIRE(NextLowerOutputHeight(600, 600) == 600);
    REQUIRE(NextHigherOutputHeight(720, 2160) == 1080);
    REQUIRE(NextHigherOutputHeight(1080, 1440) == 1440);
    REQUIRE(NextHigherOutputHeight(1440, 1440) == 1440);
}

TEST_CASE("present_ hysteresis ignores a single slow frame", "[karvex][present]") {
    HysteresisState state{};
    ResetHysteresis(state, 1080);
    REQUIRE(UpdateOutputHysteresis(state, 1080, 16.0f) == 1080);
    REQUIRE(UpdateOutputHysteresis(state, 1080, 40.0f) == 1080);
    REQUIRE(state.height == 1080);
}

TEST_CASE("present_ hysteresis steps down only after sustained slow frames", "[karvex][present]") {
    HysteresisState state{};
    ResetHysteresis(state, 1080);
    REQUIRE(UpdateOutputHysteresis(state, 1080, 16.0f) == 1080);
    std::uint32_t height = 1080;
    for (int i = 0; i < 80; ++i) {
        height = UpdateOutputHysteresis(state, 1080, 40.0f);
    }
    REQUIRE(height == 720);
}

TEST_CASE("present_ hysteresis can climb back after sustained fast frames", "[karvex][present]") {
    HysteresisState state{};
    ResetHysteresis(state, 720);
    REQUIRE(UpdateOutputHysteresis(state, 1080, 20.0f) == 720);
    std::uint32_t height = 720;
    for (int i = 0; i < 120; ++i) {
        height = UpdateOutputHysteresis(state, 1080, 8.0f);
    }
    REQUIRE(height == 1080);
}

TEST_CASE("present_ hysteresis rejects non finite samples", "[karvex][present]") {
    HysteresisState state{};
    ResetHysteresis(state, 1080);
    REQUIRE(UpdateOutputHysteresis(state, 1080, 16.0f) == 1080);
    REQUIRE(UpdateOutputHysteresis(state, 1080, -1.0f) == 1080);
    REQUIRE(UpdateOutputHysteresis(state, 0, 16.0f) == 0);
}

TEST_CASE("present_ LimitFramesInFlight treats zero as the original pool", "[karvex][present]") {
    REQUIRE(LimitFramesInFlight(3, 0) == 3);
    REQUIRE(LimitFramesInFlight(3, -2) == 3);
    REQUIRE(LimitFramesInFlight(3, 1) == 1);
    REQUIRE(LimitFramesInFlight(3, 2) == 2);
    REQUIRE(LimitFramesInFlight(3, 3) == 3);
    REQUIRE(LimitFramesInFlight(2, 3) == 2);
    REQUIRE(LimitFramesInFlight(0, 2) == 0);
}
