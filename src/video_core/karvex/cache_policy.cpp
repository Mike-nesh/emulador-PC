// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/cache_policy.h"

#include <cstring>
#include <system_error>

namespace Karvex {
namespace {

[[nodiscard]] std::uint32_t ReadLittleU32(const char* bytes) noexcept {
    const auto* const raw = reinterpret_cast<const unsigned char*>(bytes);
    return static_cast<std::uint32_t>(raw[0]) | (static_cast<std::uint32_t>(raw[1]) << 8) |
           (static_cast<std::uint32_t>(raw[2]) << 16) | (static_cast<std::uint32_t>(raw[3]) << 24);
}

} // namespace

bool GuestCacheOverLimit(std::uintmax_t bytes) noexcept {
    return bytes >= kGuestPipelineCacheLimit;
}

bool DriverCacheBlobSizeOk(std::size_t bytes) noexcept {
    return bytes > 0 && bytes <= kDriverPipelineCacheLimit;
}

bool GuestStageCountOk(std::uint32_t num_envs) noexcept {
    return num_envs >= 1 && num_envs <= kMaxGuestPipelineStages;
}

bool GuestEnvLengthsOk(std::uint64_t code_size, std::uint64_t num_texture_types,
                       std::uint64_t num_texture_pixel_formats, std::uint64_t num_cbuf_values,
                       std::uint64_t num_cbuf_replacements) noexcept {
    return code_size <= kMaxGuestShaderBytes && num_texture_types <= kMaxGuestEnvEntries &&
           num_texture_pixel_formats <= kMaxGuestEnvEntries &&
           num_cbuf_values <= kMaxGuestEnvEntries && num_cbuf_replacements <= kMaxGuestEnvEntries;
}

DriverCacheMatch MatchDriverCacheHeader(std::span<const char> blob, std::uint32_t vendor_id,
                                        std::uint32_t device_id,
                                        std::span<const std::uint8_t> uuid) noexcept {
    if (blob.size() < kPipelineCacheHeaderBytes || uuid.size() < 16) {
        return DriverCacheMatch::Unrecognized;
    }
    const std::uint32_t header_size = ReadLittleU32(blob.data());
    const std::uint32_t header_version = ReadLittleU32(blob.data() + 4);
    const std::uint32_t blob_vendor = ReadLittleU32(blob.data() + 8);
    const std::uint32_t blob_device = ReadLittleU32(blob.data() + 12);
    if (header_version != 1 || header_size != kPipelineCacheHeaderBytes ||
        header_size > blob.size()) {
        return DriverCacheMatch::Unrecognized;
    }
    if (blob_vendor != vendor_id || blob_device != device_id) {
        return DriverCacheMatch::Incompatible;
    }
    if (std::memcmp(blob.data() + 16, uuid.data(), 16) != 0) {
        return DriverCacheMatch::Incompatible;
    }
    return DriverCacheMatch::Compatible;
}

std::filesystem::path TemporarySibling(const std::filesystem::path& filename) {
    std::filesystem::path temporary = filename;
    temporary += ".tmp";
    return temporary;
}

bool ReplaceFileWithTemp(const std::filesystem::path& temporary,
                         const std::filesystem::path& filename) {
    std::error_code ec;
    std::filesystem::rename(temporary, filename, ec);
    if (!ec) {
        return true;
    }
    std::filesystem::remove(filename, ec);
    ec.clear();
    std::filesystem::rename(temporary, filename, ec);
    if (!ec) {
        return true;
    }
    std::filesystem::remove(temporary, ec);
    return false;
}

std::size_t CapPipelineWorkers(std::size_t original, int requested) noexcept {
    if (requested <= 0) {
        return original == 0 ? std::size_t{1} : original;
    }
    const auto capped = static_cast<std::size_t>(requested);
    const std::size_t chosen = original < capped ? original : capped;
    return chosen == 0 ? std::size_t{1} : chosen;
}

bool DriverIdentityDiffers(std::uint32_t stored_id, std::uint32_t stored_version,
                           std::uint32_t current_id, std::uint32_t current_version) noexcept {
    return stored_id != current_id || stored_version != current_version;
}

} // namespace Karvex
