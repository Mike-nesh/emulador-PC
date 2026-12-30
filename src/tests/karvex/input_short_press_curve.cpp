// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cmath>

#include <catch2/catch_test_macros.hpp>

#include "hid_core/karvex/short_press.h"
#include "hid_core/karvex/stick_curve.h"

TEST_CASE("input short press is observed once and keeps order", "[karvex]") {
    Core::HID::Karvex::MaskQueue queue;
    queue.Reset(0);

    queue.Observe(1);
    queue.Observe(0);
    REQUIRE(queue.Sample() == 1);
    REQUIRE(queue.Sample() == 0);
    REQUIRE(queue.Sample() == 0);
}

TEST_CASE("input short press preserves release then press", "[karvex]") {
    Core::HID::Karvex::MaskQueue queue;
    queue.Reset(1);
    REQUIRE(queue.Sample() == 1);

    queue.Observe(0);
    queue.Observe(1);
    REQUIRE(queue.Sample() == 0);
    REQUIRE(queue.Sample() == 1);
}

TEST_CASE("input held button stays held across samples", "[karvex]") {
    Core::HID::Karvex::MaskQueue queue;
    queue.Reset(0);
    queue.Observe(1);
    REQUIRE(queue.Sample() == 1);
    REQUIRE(queue.Sample() == 1);
    queue.Observe(0);
    REQUIRE(queue.Sample() == 0);
}

TEST_CASE("input stick curve is linear at zero and keeps endpoints", "[karvex]") {
    REQUIRE(Core::HID::Karvex::ApplyStickCurveMagnitude(0.0f, 0) == 0.0f);
    REQUIRE(Core::HID::Karvex::ApplyStickCurveMagnitude(1.0f, 0) == 1.0f);
    REQUIRE(Core::HID::Karvex::ApplyStickCurveMagnitude(0.0f, 1) == 0.0f);
    REQUIRE(Core::HID::Karvex::ApplyStickCurveMagnitude(1.0f, 1) == 1.0f);
    REQUIRE(Core::HID::Karvex::ApplyStickCurveMagnitude(0.0f, 2) == 0.0f);
    REQUIRE(Core::HID::Karvex::ApplyStickCurveMagnitude(1.0f, 2) == 1.0f);

    float x = 0.0f;
    float y = 0.0f;
    Core::HID::Karvex::ApplyStickCurve(x, y, 1);
    REQUIRE(x == 0.0f);
    REQUIRE(y == 0.0f);

    x = 1.0f;
    y = 0.0f;
    Core::HID::Karvex::ApplyStickCurve(x, y, 2);
    REQUIRE(std::abs(x - 1.0f) < 0.0001f);
    REQUIRE(y == 0.0f);
}

TEST_CASE("input stick curves are monotonic and ordered", "[karvex]") {
    float previous_precise = -1.0f;
    float previous_linear = -1.0f;
    float previous_responsive = -1.0f;
    for (int i = 0; i <= 20; ++i) {
        const float mag = static_cast<float>(i) / 20.0f;
        const float precise = Core::HID::Karvex::ApplyStickCurveMagnitude(mag, 1);
        const float linear = Core::HID::Karvex::ApplyStickCurveMagnitude(mag, 0);
        const float responsive = Core::HID::Karvex::ApplyStickCurveMagnitude(mag, 2);
        REQUIRE(precise >= previous_precise);
        REQUIRE(linear >= previous_linear);
        REQUIRE(responsive >= previous_responsive);
        REQUIRE(precise <= linear);
        REQUIRE(linear <= responsive);
        previous_precise = precise;
        previous_linear = linear;
        previous_responsive = responsive;
    }
}

TEST_CASE("input stick curve keeps direction", "[karvex]") {
    float x = 0.3f;
    float y = -0.4f;
    Core::HID::Karvex::ApplyStickCurve(x, y, 1);
    REQUIRE(x > 0.0f);
    REQUIRE(y < 0.0f);
    REQUIRE(std::abs((x / y) - (0.3f / -0.4f)) < 0.0001f);
}
