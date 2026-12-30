// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <catch2/catch_test_macros.hpp>

#include "video_core/karvex/texture_policy.h"

TEST_CASE("mem_astc keeps exact path for unsuitable textures", "[karvex][mem]") {
    Karvex::AstcHostDesc colour{
        .is_astc = true,
        .is_srgb = true,
        .is_2d = true,
        .width = 256,
        .height = 256,
        .depth = 1,
    };
    REQUIRE_FALSE(Karvex::KeepExactAstc(colour));

    auto tiny = colour;
    tiny.width = 8;
    REQUIRE(Karvex::KeepExactAstc(tiny));

    auto volume = colour;
    volume.is_2d = false;
    volume.depth = 4;
    REQUIRE(Karvex::KeepExactAstc(volume));

    auto linear = colour;
    linear.is_srgb = false;
    REQUIRE(Karvex::KeepExactAstc(linear));

    auto not_astc = colour;
    not_astc.is_astc = false;
    REQUIRE_FALSE(Karvex::KeepExactAstc(not_astc));
}

TEST_CASE("mem_eviction retains expensive textures until aggressive", "[karvex][mem]") {
    Karvex::EvictionDesc cheap{
        .costly_load = false,
        .converted = false,
        .must_download = false,
        .aggressive = false,
        .high_priority = false,
        .cost_aware = true,
        .size_bytes = 64 * 1024,
    };
    REQUIRE_FALSE(Karvex::ShouldSkipTextureEviction(cheap));

    auto astc = cheap;
    astc.costly_load = true;
    astc.converted = true;
    REQUIRE(Karvex::ShouldSkipTextureEviction(astc));

    astc.high_priority = true;
    REQUIRE(Karvex::ShouldSkipTextureEviction(astc));

    astc.aggressive = true;
    REQUIRE_FALSE(Karvex::ShouldSkipTextureEviction(astc));

    auto large = cheap;
    large.size_bytes = Karvex::kLargeTextureBytes;
    large.high_priority = true;
    REQUIRE(Karvex::ShouldSkipTextureEviction(large));
    large.aggressive = true;
    REQUIRE_FALSE(Karvex::ShouldSkipTextureEviction(large));
}

TEST_CASE("mem_eviction original costly rule still applies without cost-aware", "[karvex][mem]") {
    Karvex::EvictionDesc desc{
        .costly_load = true,
        .converted = true,
        .must_download = false,
        .aggressive = false,
        .high_priority = true,
        .cost_aware = false,
        .size_bytes = 1024,
    };
    REQUIRE(Karvex::ShouldSkipTextureEviction(desc));
    desc.aggressive = true;
    REQUIRE_FALSE(Karvex::ShouldSkipTextureEviction(desc));
}

TEST_CASE("mem_lod_bias applies only to mipmapped filtered samplers", "[karvex][mem]") {
    REQUIRE(Karvex::ApplySamplerLodBias(0.5f, 0, 2.0f, true, true) == 0.5f);
    REQUIRE(Karvex::ApplySamplerLodBias(0.5f, 25, 2.0f, false, true) == 0.5f);
    REQUIRE(Karvex::ApplySamplerLodBias(0.5f, 25, 2.0f, true, false) == 0.5f);
    REQUIRE(Karvex::ApplySamplerLodBias(0.5f, 25, 2.0f, true, true) == 0.75f);
    REQUIRE(Karvex::ApplySamplerLodBias(1.9f, 50, 2.0f, true, true) == 2.0f);
    REQUIRE(Karvex::ApplySamplerLodBias(-1.9f, -50, 2.0f, true, true) == -2.0f);
}

TEST_CASE("mem_lod_bias zero device limit clamps extra bias to zero", "[karvex][mem]") {
    REQUIRE(Karvex::ApplySamplerLodBias(0.25f, 40, 0.0f, true, true) == 0.0f);
}
