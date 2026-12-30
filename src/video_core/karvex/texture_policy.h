// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

namespace Karvex {

inline constexpr std::uint32_t kTinyAstcExtent = 16;
inline constexpr std::uint64_t kLargeTextureBytes = 4ull * 1024ull * 1024ull;

struct AstcHostDesc {
    bool is_astc = false;
    bool is_srgb = false;
    bool is_2d = false;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t depth = 1;
};

struct EvictionDesc {
    bool costly_load = false;
    bool converted = false;
    bool must_download = false;
    bool aggressive = false;
    bool high_priority = false;
    bool cost_aware = false;
    std::uint64_t size_bytes = 0;
};

[[nodiscard]] bool KeepExactAstc(const AstcHostDesc& desc) noexcept;

[[nodiscard]] bool ShouldSkipTextureEviction(const EvictionDesc& desc) noexcept;

[[nodiscard]] bool IsExpensiveTexture(const EvictionDesc& desc) noexcept;

[[nodiscard]] float ApplySamplerLodBias(float guest_bias, int extra_hundredths, float max_bias,
                                        bool mipmapped, bool filtered) noexcept;

[[nodiscard]] bool SamplerGetsLodBias(bool mipmapped, bool filtered) noexcept;

} // namespace Karvex
