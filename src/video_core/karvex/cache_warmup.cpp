// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/cache_warmup.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

#include "common/logging.h"
#include "video_core/karvex/cache_policy.h"
#include "video_core/renderer_vulkan/fixed_pipeline_state.h"
#include "video_core/renderer_vulkan/vk_graphics_pipeline.h"
#include "video_core/renderer_vulkan/vk_pipeline_cache.h"
#include "video_core/shader_environment.h"

import common.fs;
import common.types;

namespace Karvex {
namespace {

constexpr std::array<char, 8> kGuestMagic{'y', 'u', 'z', 'u', 'c', 'a', 'c', 'h'};

struct GraphicsDiskKey {
    std::array<std::uint64_t, 6> unique_hashes;
    Vulkan::FixedPipelineState state;

    [[nodiscard]] std::size_t Size() const noexcept {
        return sizeof(unique_hashes) + state.Size();
    }
};

struct ComputeDiskKey {
    std::uint64_t unique_hash;
    std::uint32_t shared_memory_size;
    std::array<std::uint32_t, 3> workgroup_size;
};

static_assert(sizeof(GraphicsDiskKey) ==
              sizeof(std::array<std::uint64_t, 6>) + sizeof(Vulkan::FixedPipelineState));
static_assert(sizeof(ComputeDiskKey) == sizeof(Vulkan::ComputePipelineCacheKey));
static_assert(sizeof(GraphicsDiskKey) == sizeof(Vulkan::GraphicsPipelineCacheKey));

[[nodiscard]] std::string GraphicsDedupeKey(const GraphicsDiskKey& key) {
    return std::string(reinterpret_cast<const char*>(&key), key.Size());
}

[[nodiscard]] std::string ComputeDedupeKey(const ComputeDiskKey& key) {
    return std::string(reinterpret_cast<const char*>(&key), sizeof(key));
}

} // namespace

bool GuestGraphicsKeyUsable(const Vulkan::FixedPipelineState& state,
                            const GuestWarmupCaps& caps) noexcept {
    if ((state.extended_dynamic_state != 0) != caps.extended_dynamic_state ||
        (state.extended_dynamic_state_2 != 0) != caps.extended_dynamic_state_2 ||
        (state.extended_dynamic_state_2_logic_op != 0) != caps.extended_dynamic_state_2_logic_op ||
        (state.extended_dynamic_state_3_blend != 0) != caps.extended_dynamic_state_3_blend ||
        (state.extended_dynamic_state_3_enables != 0) != caps.extended_dynamic_state_3_enables ||
        (state.color_write_enable_dynamic != 0) != caps.color_write_enable ||
        (state.dynamic_vertex_input != 0) != caps.dynamic_vertex_input) {
        return false;
    }
    const bool requests_provoking_last = state.provoking_vertex_last != 0;
    if (requests_provoking_last && !caps.provoking_vertex_last) {
        return false;
    }
    if (state.xfb_enabled != 0 && requests_provoking_last && !caps.transform_feedback_provoking) {
        return false;
    }
    return true;
}

void RewriteGuestDriverIdentity(Vulkan::FixedPipelineState& state,
                                const GuestWarmupCaps& caps) noexcept {
    state.driver_id = caps.driver_id;
    state.driver_version = caps.driver_version;
}

bool CompactVulkanGuestCache(const std::filesystem::path& filename, std::uint32_t cache_version,
                             const GuestWarmupCaps& caps) try {
    std::ifstream input(filename, std::ios::binary | std::ios::ate);
    if (!input.is_open()) {
        return false;
    }
    input.exceptions(std::ifstream::failbit);
    const auto end = input.tellg();
    input.seekg(0, std::ios::beg);

    std::array<char, 8> magic{};
    std::uint32_t version{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()))
        .read(reinterpret_cast<char*>(&version), sizeof(version));
    if (magic != kGuestMagic || version != cache_version) {
        return false;
    }

    std::vector<std::vector<char>> kept;
    std::unordered_set<std::string> seen;
    bool changed = false;
    while (input.tellg() != end) {
        const auto record_at = input.tellg();
        std::uint32_t num_envs{};
        input.read(reinterpret_cast<char*>(&num_envs), sizeof(num_envs));
        if (!GuestStageCountOk(num_envs)) {
            return false;
        }
        std::vector<VideoCommon::FileEnvironment> envs(num_envs);
        for (VideoCommon::FileEnvironment& env : envs) {
            env.Deserialize(input);
        }
        const bool compute = envs.front().ShaderStage() == Shader::Stage::Compute;
        std::vector<char> key_bytes(compute ? sizeof(ComputeDiskKey) : sizeof(GraphicsDiskKey));
        input.read(key_bytes.data(), static_cast<std::streamsize>(key_bytes.size()));
        const auto record_end = input.tellg();

        bool keep = true;
        std::string dedupe;
        if (compute) {
            ComputeDiskKey key{};
            std::memcpy(static_cast<void*>(&key), key_bytes.data(), sizeof(key));
            dedupe = ComputeDedupeKey(key);
        } else {
            GraphicsDiskKey key{};
            std::memcpy(static_cast<void*>(&key), key_bytes.data(), sizeof(key));
            if (!GuestGraphicsKeyUsable(key.state, caps)) {
                keep = false;
                changed = true;
            } else {
                if (DriverIdentityDiffers(key.state.driver_id, key.state.driver_version,
                                          caps.driver_id, caps.driver_version)) {
                    RewriteGuestDriverIdentity(key.state, caps);
                    std::memcpy(key_bytes.data(), static_cast<const void*>(&key), sizeof(key));
                    changed = true;
                }
                dedupe = GraphicsDedupeKey(key);
            }
        }
        if (keep) {
            if (!seen.insert(dedupe).second) {
                keep = false;
                changed = true;
            }
        }
        if (!keep) {
            continue;
        }
        const auto record_size = static_cast<std::size_t>(record_end - record_at);
        std::vector<char> record(record_size);
        const auto key_offset = record_size - key_bytes.size();
        input.seekg(record_at);
        input.read(record.data(), static_cast<std::streamsize>(record_size));
        std::memcpy(record.data() + key_offset, key_bytes.data(), key_bytes.size());
        kept.push_back(std::move(record));
    }

    if (!changed) {
        return true;
    }

    const auto temporary = TemporarySibling(filename);
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        output.exceptions(std::ofstream::failbit);
        output.write(kGuestMagic.data(), static_cast<std::streamsize>(kGuestMagic.size()))
            .write(reinterpret_cast<const char*>(&cache_version), sizeof(cache_version));
        for (const std::vector<char>& record : kept) {
            output.write(record.data(), static_cast<std::streamsize>(record.size()));
        }
    }
    if (!ReplaceFileWithTemp(temporary, filename)) {
        LOG_ERROR(Common_Filesystem, "Failed to compact guest pipeline cache {}",
                  Common::FS::PathToUTF8String(filename));
        return false;
    }
    LOG_INFO(Render_Vulkan, "Compacted guest pipeline cache to {} entries", kept.size());
    return true;
} catch (const std::exception& e) {
    LOG_ERROR(Common_Filesystem, "Guest pipeline cache compact skipped: {}", e.what());
    return false;
}

} // namespace Karvex
