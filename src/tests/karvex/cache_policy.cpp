// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "video_core/karvex/cache_policy.h"
#include "video_core/karvex/cache_warmup.h"

namespace {

void WriteLittleU32(char* dest, std::uint32_t value) {
    dest[0] = static_cast<char>(value & 0xffu);
    dest[1] = static_cast<char>((value >> 8) & 0xffu);
    dest[2] = static_cast<char>((value >> 16) & 0xffu);
    dest[3] = static_cast<char>((value >> 24) & 0xffu);
}

std::array<char, 32> MakeHeader(std::uint32_t header_size, std::uint32_t version,
                                std::uint32_t vendor, std::uint32_t device,
                                const std::array<std::uint8_t, 16>& uuid) {
    std::array<char, 32> header{};
    WriteLittleU32(header.data(), header_size);
    WriteLittleU32(header.data() + 4, version);
    WriteLittleU32(header.data() + 8, vendor);
    WriteLittleU32(header.data() + 12, device);
    std::memcpy(header.data() + 16, uuid.data(), uuid.size());
    return header;
}

} // namespace

TEST_CASE("cache guest size cap", "[karvex][cache]") {
    REQUIRE_FALSE(Karvex::GuestCacheOverLimit(0));
    REQUIRE_FALSE(Karvex::GuestCacheOverLimit(Karvex::kGuestPipelineCacheLimit - 1));
    REQUIRE(Karvex::GuestCacheOverLimit(Karvex::kGuestPipelineCacheLimit));
    REQUIRE(Karvex::GuestCacheOverLimit(Karvex::kGuestPipelineCacheLimit + 1));
}

TEST_CASE("cache driver blob size", "[karvex][cache]") {
    REQUIRE_FALSE(Karvex::DriverCacheBlobSizeOk(0));
    REQUIRE(Karvex::DriverCacheBlobSizeOk(32));
    REQUIRE(Karvex::DriverCacheBlobSizeOk(Karvex::kDriverPipelineCacheLimit));
    REQUIRE_FALSE(Karvex::DriverCacheBlobSizeOk(Karvex::kDriverPipelineCacheLimit + 1));
}

TEST_CASE("cache guest stage and length caps", "[karvex][cache]") {
    REQUIRE_FALSE(Karvex::GuestStageCountOk(0));
    REQUIRE(Karvex::GuestStageCountOk(1));
    REQUIRE(Karvex::GuestStageCountOk(6));
    REQUIRE_FALSE(Karvex::GuestStageCountOk(7));
    REQUIRE_FALSE(Karvex::GuestStageCountOk(0xffffffffu));

    REQUIRE(Karvex::GuestEnvLengthsOk(0, 0, 0, 0, 0));
    REQUIRE(Karvex::GuestEnvLengthsOk(Karvex::kMaxGuestShaderBytes, 1, 1, 1, 1));
    REQUIRE_FALSE(Karvex::GuestEnvLengthsOk(Karvex::kMaxGuestShaderBytes + 1, 0, 0, 0, 0));
    REQUIRE_FALSE(Karvex::GuestEnvLengthsOk(8, Karvex::kMaxGuestEnvEntries + 1, 0, 0, 0));
    REQUIRE_FALSE(Karvex::GuestEnvLengthsOk(8, 0, Karvex::kMaxGuestEnvEntries + 1, 0, 0));
    REQUIRE_FALSE(Karvex::GuestEnvLengthsOk(8, 0, 0, Karvex::kMaxGuestEnvEntries + 1, 0));
    REQUIRE_FALSE(Karvex::GuestEnvLengthsOk(8, 0, 0, 0, Karvex::kMaxGuestEnvEntries + 1));
    REQUIRE_FALSE(Karvex::GuestEnvLengthsOk(~std::uint64_t{0}, 0, 0, 0, 0));
}

TEST_CASE("cache driver header match", "[karvex][cache]") {
    const std::array<std::uint8_t, 16> uuid{1, 2,  3,  4,  5,  6,  7,  8,
                                            9, 10, 11, 12, 13, 14, 15, 16};
    const auto header = MakeHeader(32, 1, 0x1002, 0x15d8, uuid);
    const auto blob = std::span<const char>(header.data(), header.size());
    const auto uuid_span = std::span<const std::uint8_t>(uuid.data(), uuid.size());

    REQUIRE(Karvex::MatchDriverCacheHeader(blob, 0x1002, 0x15d8, uuid_span) ==
            Karvex::DriverCacheMatch::Compatible);
    REQUIRE(Karvex::MatchDriverCacheHeader(blob, 0x10de, 0x15d8, uuid_span) ==
            Karvex::DriverCacheMatch::Incompatible);
    REQUIRE(Karvex::MatchDriverCacheHeader(blob, 0x1002, 0x0001, uuid_span) ==
            Karvex::DriverCacheMatch::Incompatible);

    auto other_uuid = uuid;
    other_uuid[0] ^= 0xff;
    REQUIRE(Karvex::MatchDriverCacheHeader(
                blob, 0x1002, 0x15d8,
                std::span<const std::uint8_t>(other_uuid.data(), other_uuid.size())) ==
            Karvex::DriverCacheMatch::Incompatible);

    const auto bad_version = MakeHeader(32, 2, 0x1002, 0x15d8, uuid);
    REQUIRE(Karvex::MatchDriverCacheHeader(std::span<const char>(bad_version.data(), 32), 0x1002,
                                           0x15d8, uuid_span) ==
            Karvex::DriverCacheMatch::Unrecognized);

    const auto bad_size = MakeHeader(64, 1, 0x1002, 0x15d8, uuid);
    REQUIRE(Karvex::MatchDriverCacheHeader(std::span<const char>(bad_size.data(), 32), 0x1002, 0x15d8,
                                           uuid_span) == Karvex::DriverCacheMatch::Unrecognized);

    REQUIRE(Karvex::MatchDriverCacheHeader(std::span<const char>(header.data(), 16), 0x1002, 0x15d8,
                                           uuid_span) == Karvex::DriverCacheMatch::Unrecognized);
}

TEST_CASE("cache temporary sibling keeps unicode path", "[karvex][cache]") {
    const auto filename = std::filesystem::path{u8"shader"} / std::filesystem::path{u8"タイトル"} /
                          std::filesystem::path{u8"vulkan_pipelines.bin"};
    const auto temporary = Karvex::TemporarySibling(filename);
    REQUIRE(temporary.filename() == std::filesystem::path{u8"vulkan_pipelines.bin.tmp"});
    REQUIRE(temporary.parent_path() == filename.parent_path());
}

TEST_CASE("cache atomic replace", "[karvex][cache]") {
    const auto dir = std::filesystem::temp_directory_path() / "karvex_cache_replace";
    std::filesystem::create_directories(dir);
    const auto dest = dir / "vulkan_pipelines.bin";
    const auto tmp = Karvex::TemporarySibling(dest);
    {
        std::ofstream out(dest, std::ios::binary | std::ios::trunc);
        out << "old";
    }
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << "new";
    }
    REQUIRE(Karvex::ReplaceFileWithTemp(tmp, dest));
    std::string body;
    {
        std::ifstream in(dest, std::ios::binary);
        in >> body;
    }
    REQUIRE(body == "new");
    REQUIRE_FALSE(std::filesystem::exists(tmp));
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
}

TEST_CASE("cache worker cap", "[karvex][cache]") {
    REQUIRE(Karvex::CapPipelineWorkers(7, 0) == 7);
    REQUIRE(Karvex::CapPipelineWorkers(7, 3) == 3);
    REQUIRE(Karvex::CapPipelineWorkers(2, 8) == 2);
    REQUIRE(Karvex::CapPipelineWorkers(0, 0) == 1);
    REQUIRE(Karvex::CapPipelineWorkers(4, -1) == 4);
}

TEST_CASE("cache warmup driver rewrite and usability", "[karvex][cache]") {
    REQUIRE(Karvex::DriverIdentityDiffers(1, 10, 1, 11));
    REQUIRE_FALSE(Karvex::DriverIdentityDiffers(3, 9, 3, 9));

    Vulkan::FixedPipelineState state{};
    state.extended_dynamic_state.Assign(1);
    state.driver_id = 7;
    state.driver_version = 11;

    Karvex::GuestWarmupCaps caps{
        .extended_dynamic_state = true,
        .driver_id = 4,
        .driver_version = 22,
    };
    REQUIRE(Karvex::GuestGraphicsKeyUsable(state, caps));
    Karvex::RewriteGuestDriverIdentity(state, caps);
    REQUIRE(state.driver_id == 4);
    REQUIRE(state.driver_version == 22);

    caps.extended_dynamic_state = false;
    REQUIRE_FALSE(Karvex::GuestGraphicsKeyUsable(state, caps));

    state.extended_dynamic_state.Assign(0);
    state.provoking_vertex_last.Assign(1);
    caps.provoking_vertex_last = false;
    REQUIRE_FALSE(Karvex::GuestGraphicsKeyUsable(state, caps));
    caps.provoking_vertex_last = true;
    REQUIRE(Karvex::GuestGraphicsKeyUsable(state, caps));
    state.xfb_enabled.Assign(1);
    caps.transform_feedback_provoking = false;
    REQUIRE_FALSE(Karvex::GuestGraphicsKeyUsable(state, caps));
}
