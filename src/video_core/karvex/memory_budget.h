// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

namespace Karvex {

struct MemoryBudgetSample {
    std::uint64_t budget = 0;
    std::uint64_t usage = 0;
    bool from_heap_budget_ext = false;
};

struct MemoryPressureState {
    bool high = false;
    bool critical = false;
};

struct MemoryThresholds {
    std::uint64_t minimum = 0;
    std::uint64_t expected = 0;
    std::uint64_t critical = 0;
};

[[nodiscard]] std::uint64_t MemoryHeadroom(std::uint64_t budget) noexcept;

[[nodiscard]] std::uint64_t MemoryHysteresis(std::uint64_t budget) noexcept;

[[nodiscard]] MemoryThresholds ComputeMemoryThresholds(std::uint64_t budget, std::uint64_t usage,
                                                       MemoryPressureState& state) noexcept;

[[nodiscard]] bool StagingTrimAggressive(const MemoryThresholds& thresholds,
                                         std::uint64_t usage) noexcept;

[[nodiscard]] std::uint32_t StagingDeletionsPerTick(bool aggressive) noexcept;

} // namespace Karvex
