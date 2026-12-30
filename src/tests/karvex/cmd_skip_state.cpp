// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <array>
#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "video_core/karvex/cmd_skip_state.h"

using u8 = std::uint8_t;
using u32 = std::uint32_t;

TEST_CASE("cmd skip emits the first payload and identical repeats", "[karvex][cmd]") {
    Karvex::LastBytes slot;
    const std::array<u32, 2> first{1, 2};
    const std::array<u32, 2> second{1, 3};

    REQUIRE_FALSE(slot.ShouldSkip(true, first.data(), sizeof(first)));
    REQUIRE(slot.ShouldSkip(true, first.data(), sizeof(first)));
    REQUIRE_FALSE(slot.ShouldSkip(true, second.data(), sizeof(second)));
    REQUIRE(slot.ShouldSkip(true, second.data(), sizeof(second)));
}

TEST_CASE("cmd skip stays off when the flag is false", "[karvex][cmd]") {
    Karvex::LastBytes slot;
    const u32 value = 7;
    REQUIRE_FALSE(slot.ShouldSkip(false, &value, sizeof(value)));
    REQUIRE_FALSE(slot.ShouldSkip(false, &value, sizeof(value)));
}

TEST_CASE("cmd skip invalidation forces a re-emit", "[karvex][cmd]") {
    Karvex::LastBytes slot;
    const u32 value = 9;
    REQUIRE_FALSE(slot.ShouldSkip(true, &value, sizeof(value)));
    REQUIRE(slot.ShouldSkip(true, &value, sizeof(value)));
    slot.Invalidate();
    REQUIRE_FALSE(slot.ShouldSkip(true, &value, sizeof(value)));
}

TEST_CASE("cmd skip rejects empty and oversized payloads", "[karvex][cmd]") {
    Karvex::LastBytes slot;
    const u32 value = 1;
    REQUIRE_FALSE(slot.ShouldSkip(true, nullptr, sizeof(value)));
    REQUIRE_FALSE(slot.ShouldSkip(true, &value, 0));
    std::array<u8, 4097> big{};
    REQUIRE_FALSE(slot.ShouldSkip(true, big.data(), big.size()));
}

TEST_CASE("cmd emitted state invalidation clears every slot", "[karvex][cmd]") {
    Karvex::EmittedDynamicState state;
    const u32 value = 4;
    REQUIRE_FALSE(state.viewports.ShouldSkip(true, &value, sizeof(value)));
    REQUIRE(state.viewports.ShouldSkip(true, &value, sizeof(value)));
    REQUIRE_FALSE(state.vertex_input.ShouldSkip(true, &value, sizeof(value)));
    state.Invalidate();
    REQUIRE_FALSE(state.viewports.ShouldSkip(true, &value, sizeof(value)));
    REQUIRE_FALSE(state.vertex_input.ShouldSkip(true, &value, sizeof(value)));
}
