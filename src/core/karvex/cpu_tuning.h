// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace Core::Karvex {

// MemoryReadCode aligns last_code_addr with Core::Memory::YUZU_PAGEMASK.
// YUZU_PAGEBITS is 12 and Dynarmic::CodePage is 4096 bytes.
inline constexpr std::uint64_t kGuestPageSize = 0x1000;

[[nodiscard]] inline bool RangesOverlap(std::uint64_t a_begin, std::uint64_t a_size,
                                        std::uint64_t b_begin, std::uint64_t b_size) {
    if (a_size == 0 || b_size == 0) {
        return false;
    }
    const auto max = std::numeric_limits<std::uint64_t>::max();
    const std::uint64_t a_end = a_begin > max - a_size ? max : a_begin + a_size;
    const std::uint64_t b_end = b_begin > max - b_size ? max : b_begin + b_size;
    return a_begin < b_end && b_begin < a_end;
}

[[nodiscard]] inline bool ShouldDropCodePageCache(std::uint64_t cached_page_addr,
                                                  std::uint64_t invalidate_addr,
                                                  std::size_t invalidate_size) {
    if (cached_page_addr == std::numeric_limits<std::uint64_t>::max()) {
        return false;
    }
    return RangesOverlap(cached_page_addr, kGuestPageSize, invalidate_addr,
                         static_cast<std::uint64_t>(invalidate_size));
}

} // namespace Core::Karvex
