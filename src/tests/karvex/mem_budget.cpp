// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <catch2/catch_test_macros.hpp>

#include "video_core/karvex/memory_budget.h"

namespace {

constexpr std::uint64_t MiB = 1024ull * 1024ull;

} // namespace

TEST_CASE("mem_budget headroom and hysteresis have floors", "[karvex][mem]") {
    REQUIRE(Karvex::MemoryHeadroom(0) == 128 * MiB);
    REQUIRE(Karvex::MemoryHysteresis(0) == 64 * MiB);
    REQUIRE(Karvex::MemoryHeadroom(512 * MiB) == 128 * MiB);
    const std::uint64_t large = 4ull * 1024 * MiB;
    REQUIRE(Karvex::MemoryHeadroom(large) == large / 10);
}

TEST_CASE("mem_budget enters pressure and holds with hysteresis", "[karvex][mem]") {
    Karvex::MemoryPressureState state{};
    const std::uint64_t budget = 2ull * 1024 * MiB;
    const auto idle = Karvex::ComputeMemoryThresholds(budget, 256 * MiB, state);
    REQUIRE_FALSE(state.high);
    REQUIRE(idle.expected == budget - Karvex::MemoryHeadroom(budget));

    const auto hot = Karvex::ComputeMemoryThresholds(budget, idle.expected, state);
    REQUIRE(state.high);
    REQUIRE(hot.minimum < hot.expected);

    const std::uint64_t still_high = idle.expected - Karvex::MemoryHysteresis(budget) / 2;
    static_cast<void>(Karvex::ComputeMemoryThresholds(budget, still_high, state));
    REQUIRE(state.high);

    static_cast<void>(Karvex::ComputeMemoryThresholds(
        budget, idle.expected - Karvex::MemoryHysteresis(budget) - 1, state));
    REQUIRE_FALSE(state.high);
}

TEST_CASE("mem_budget critical band is above expected and releases later", "[karvex][mem]") {
    Karvex::MemoryPressureState state{};
    const std::uint64_t budget = 1024 * MiB;
    auto thresholds = Karvex::ComputeMemoryThresholds(budget, budget, state);
    REQUIRE(state.critical);
    REQUIRE(thresholds.critical >= thresholds.expected);

    static_cast<void>(Karvex::ComputeMemoryThresholds(budget, thresholds.critical - 1, state));
    REQUIRE(state.critical);

    static_cast<void>(Karvex::ComputeMemoryThresholds(
        budget, thresholds.critical - Karvex::MemoryHysteresis(budget) - 1, state));
    REQUIRE_FALSE(state.critical);
}

TEST_CASE("mem_budget zero budget clears state", "[karvex][mem]") {
    Karvex::MemoryPressureState state{.high = true, .critical = true};
    const auto thresholds = Karvex::ComputeMemoryThresholds(0, 100, state);
    REQUIRE(thresholds.expected == 0);
    REQUIRE_FALSE(state.high);
    REQUIRE_FALSE(state.critical);
}

TEST_CASE("mem_staging trim rate rises only under pressure", "[karvex][mem]") {
    REQUIRE(Karvex::StagingDeletionsPerTick(false) == 16);
    REQUIRE(Karvex::StagingDeletionsPerTick(true) == 64);

    Karvex::MemoryPressureState state{};
    const auto thresholds = Karvex::ComputeMemoryThresholds(1024 * MiB, 10 * MiB, state);
    REQUIRE_FALSE(Karvex::StagingTrimAggressive(thresholds, 10 * MiB));
    REQUIRE(Karvex::StagingTrimAggressive(thresholds, thresholds.expected));
}
