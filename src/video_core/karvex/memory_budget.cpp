// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/memory_budget.h"

#include <algorithm>

namespace Karvex {
namespace {

constexpr std::uint64_t kMinHeadroom = 128ull * 1024ull * 1024ull;
constexpr std::uint64_t kMinHysteresis = 64ull * 1024ull * 1024ull;

} // namespace

std::uint64_t MemoryHeadroom(std::uint64_t budget) noexcept {
    if (budget == 0) {
        return kMinHeadroom;
    }
    return (std::max)(budget / 10, kMinHeadroom);
}

std::uint64_t MemoryHysteresis(std::uint64_t budget) noexcept {
    if (budget == 0) {
        return kMinHysteresis;
    }
    return (std::max)(budget / 20, kMinHysteresis);
}

MemoryThresholds ComputeMemoryThresholds(std::uint64_t budget, std::uint64_t usage,
                                         MemoryPressureState& state) noexcept {
    MemoryThresholds out{};
    if (budget == 0) {
        state = {};
        return out;
    }

    const std::uint64_t headroom = MemoryHeadroom(budget);
    const std::uint64_t hysteresis = MemoryHysteresis(budget);
    const std::uint64_t expected =
        budget > headroom ? budget - headroom : budget / 2;
    const std::uint64_t critical_headroom = headroom / 2;
    const std::uint64_t critical =
        budget > critical_headroom ? budget - critical_headroom : expected;

    if (usage >= expected) {
        state.high = true;
    } else if (state.high && usage + hysteresis < expected) {
        state.high = false;
    }

    if (usage >= critical) {
        state.critical = true;
        state.high = true;
    } else if (state.critical && usage + hysteresis < critical) {
        state.critical = false;
    }

    out.expected = expected;
    out.critical = (std::max)(critical, expected);
    out.minimum = state.high ? (expected > hysteresis ? expected - hysteresis : 0) : expected;
    return out;
}

bool StagingTrimAggressive(const MemoryThresholds& thresholds, std::uint64_t usage) noexcept {
    return thresholds.expected != 0 && usage >= thresholds.expected;
}

std::uint32_t StagingDeletionsPerTick(bool aggressive) noexcept {
    return aggressive ? 64u : 16u;
}

} // namespace Karvex
