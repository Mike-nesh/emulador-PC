// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/texture_policy.h"

#include <algorithm>

namespace Karvex {

bool KeepExactAstc(const AstcHostDesc& desc) noexcept {
    if (!desc.is_astc) {
        return false;
    }
    if (!desc.is_2d || desc.depth != 1) {
        return true;
    }
    if (desc.width < kTinyAstcExtent || desc.height < kTinyAstcExtent) {
        return true;
    }
    // UNORM ASTC is treated as linear data: the decoder cannot tell colour from
    // normals, masks, or numeric maps using the guest format alone.
    if (!desc.is_srgb) {
        return true;
    }
    return false;
}

bool IsExpensiveTexture(const EvictionDesc& desc) noexcept {
    return desc.costly_load || desc.converted || desc.size_bytes >= kLargeTextureBytes;
}

bool ShouldSkipTextureEviction(const EvictionDesc& desc) noexcept {
    if (!desc.aggressive && desc.costly_load) {
        return true;
    }
    if (!desc.high_priority && desc.must_download) {
        return true;
    }
    if (desc.cost_aware && !desc.aggressive && IsExpensiveTexture(desc) && !desc.high_priority) {
        return true;
    }
    if (desc.cost_aware && !desc.aggressive && IsExpensiveTexture(desc) && desc.high_priority &&
        !desc.must_download) {
        // Keep expensive textures through the first pressure band unless they
        // also need a download; aggressive mode still reclaims them.
        return true;
    }
    return false;
}

bool SamplerGetsLodBias(bool mipmapped, bool filtered) noexcept {
    return mipmapped && filtered;
}

float ApplySamplerLodBias(float guest_bias, int extra_hundredths, float max_bias, bool mipmapped,
                          bool filtered) noexcept {
    if (extra_hundredths == 0 || !SamplerGetsLodBias(mipmapped, filtered)) {
        return guest_bias;
    }
    const float extra = static_cast<float>(extra_hundredths) / 100.0f;
    const float biased = guest_bias + extra;
    const float limit = max_bias > 0.0f ? max_bias : 0.0f;
    return std::clamp(biased, -limit, limit);
}

} // namespace Karvex
