// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <filesystem>


#include "video_core/renderer_vulkan/fixed_pipeline_state.h"

namespace Karvex {

struct GuestWarmupCaps {
    bool extended_dynamic_state{};
    bool extended_dynamic_state_2{};
    bool extended_dynamic_state_2_logic_op{};
    bool extended_dynamic_state_3_blend{};
    bool extended_dynamic_state_3_enables{};
    bool color_write_enable{};
    bool dynamic_vertex_input{};
    bool provoking_vertex_last{};
    bool transform_feedback_provoking{};
    std::uint32_t driver_id{};
    std::uint32_t driver_version{};
};

[[nodiscard]] bool GuestGraphicsKeyUsable(const Vulkan::FixedPipelineState& state,
                                          const GuestWarmupCaps& caps) noexcept;

void RewriteGuestDriverIdentity(Vulkan::FixedPipelineState& state,
                                const GuestWarmupCaps& caps) noexcept;

[[nodiscard]] bool CompactVulkanGuestCache(const std::filesystem::path& filename,
                                           std::uint32_t cache_version,
                                           const GuestWarmupCaps& caps);

} // namespace Karvex
