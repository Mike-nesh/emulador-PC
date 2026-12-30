// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>

namespace Karvex {

inline constexpr std::uintmax_t kGuestPipelineCacheLimit = std::uintmax_t{512} * 1024 * 1024;
inline constexpr std::size_t kDriverPipelineCacheLimit = std::size_t{512} * 1024 * 1024;
inline constexpr std::uint64_t kMaxGuestShaderBytes = 0x100000;
inline constexpr std::uint64_t kMaxGuestEnvEntries = 65536;
inline constexpr std::uint32_t kMaxGuestPipelineStages = 6;
inline constexpr std::size_t kPipelineCacheHeaderBytes = 32;

enum class DriverCacheMatch {
    Compatible,
    Incompatible,
    Unrecognized,
};

[[nodiscard]] bool GuestCacheOverLimit(std::uintmax_t bytes) noexcept;

[[nodiscard]] bool DriverCacheBlobSizeOk(std::size_t bytes) noexcept;

[[nodiscard]] bool GuestStageCountOk(std::uint32_t num_envs) noexcept;

[[nodiscard]] bool GuestEnvLengthsOk(std::uint64_t code_size, std::uint64_t num_texture_types,
                                     std::uint64_t num_texture_pixel_formats,
                                     std::uint64_t num_cbuf_values,
                                     std::uint64_t num_cbuf_replacements) noexcept;

[[nodiscard]] DriverCacheMatch MatchDriverCacheHeader(std::span<const char> blob,
                                                      std::uint32_t vendor_id,
                                                      std::uint32_t device_id,
                                                      std::span<const std::uint8_t> uuid) noexcept;

[[nodiscard]] std::filesystem::path TemporarySibling(const std::filesystem::path& filename);

[[nodiscard]] bool ReplaceFileWithTemp(const std::filesystem::path& temporary,
                                       const std::filesystem::path& filename);

[[nodiscard]] std::size_t CapPipelineWorkers(std::size_t original, int requested) noexcept;

[[nodiscard]] bool DriverIdentityDiffers(std::uint32_t stored_id, std::uint32_t stored_version,
                                         std::uint32_t current_id,
                                         std::uint32_t current_version) noexcept;

} // namespace Karvex
