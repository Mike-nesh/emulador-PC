// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "core/karvex/cpu_tuning.h"
#include "core/karvex/io_readahead.h"

namespace {

std::vector<unsigned char> MakeFile(std::size_t size) {
    std::vector<unsigned char> file(size);
    for (std::size_t i = 0; i < size; ++i) {
        file[i] = static_cast<unsigned char>(i & 0xFF);
    }
    return file;
}

} // namespace

TEST_CASE("cpu sequential detector requires consecutive reads", "[karvex]") {
    Core::Karvex::SequentialDetector detector;
    REQUIRE_FALSE(detector.Observe(0, 16));
    REQUIRE(detector.Observe(16, 16));
    REQUIRE(detector.SequentialReads() == 2);
    REQUIRE_FALSE(detector.Observe(128, 16));
    REQUIRE(detector.SequentialReads() == 1);
}

TEST_CASE("cpu readahead serves sequential hits and respects eof", "[karvex]") {
    const auto file = MakeFile(300);
    std::size_t disk_reads = 0;
    const auto disk_read = [&](unsigned char* dest, std::size_t length, std::size_t offset) {
        ++disk_reads;
        if (offset >= file.size()) {
            return std::size_t{0};
        }
        const std::size_t available = file.size() - offset;
        const std::size_t got = length < available ? length : available;
        std::memcpy(dest, file.data() + offset, got);
        return got;
    };

    Core::Karvex::IoReadahead cache;
    std::array<unsigned char, 32> buffer{};

    REQUIRE(cache.Read(buffer.data(), 32, 0, file.size(), disk_read) == 32);
    REQUIRE(std::memcmp(buffer.data(), file.data(), 32) == 0);
    REQUIRE(cache.Read(buffer.data(), 32, 32, file.size(), disk_read) == 32);
    const std::size_t reads_after_detect = disk_reads;
    REQUIRE(cache.Read(buffer.data(), 32, 64, file.size(), disk_read) == 32);
    REQUIRE(std::memcmp(buffer.data(), file.data() + 64, 32) == 0);
    REQUIRE(disk_reads >= reads_after_detect);

    REQUIRE(cache.Read(buffer.data(), 32, 290, file.size(), disk_read) == 10);
    REQUIRE(std::memcmp(buffer.data(), file.data() + 290, 10) == 0);
    REQUIRE(cache.Read(buffer.data(), 32, 300, file.size(), disk_read) == 0);
    REQUIRE(cache.Read(buffer.data(), 32, 400, file.size(), disk_read) == 0);
}

TEST_CASE("cpu readahead does not prefetch random offsets", "[karvex]") {
    const auto file = MakeFile(1024);
    std::size_t disk_reads = 0;
    const auto disk_read = [&](unsigned char* dest, std::size_t length, std::size_t offset) {
        ++disk_reads;
        std::memcpy(dest, file.data() + offset, length);
        return length;
    };

    Core::Karvex::IoReadahead cache;
    std::array<unsigned char, 16> buffer{};
    REQUIRE(cache.Read(buffer.data(), 16, 0, file.size(), disk_read) == 16);
    REQUIRE(cache.Read(buffer.data(), 16, 200, file.size(), disk_read) == 16);
    REQUIRE(cache.Read(buffer.data(), 16, 800, file.size(), disk_read) == 16);
    REQUIRE(disk_reads == 3);
}

TEST_CASE("cpu code page cache drops only on overlap", "[karvex]") {
    // MemoryReadCode stores last_code_addr as vaddr & ~YUZU_PAGEMASK.
    // Core::Memory::YUZU_PAGEBITS is 12, and Dynarmic::CodePage is 4096 bytes.
    REQUIRE(Core::Karvex::kGuestPageSize == 0x1000);
    REQUIRE(Core::Karvex::ShouldDropCodePageCache(0x1000, 0x1000, 64));
    REQUIRE(Core::Karvex::ShouldDropCodePageCache(0x1000, 0x1FC0, 64));
    REQUIRE_FALSE(Core::Karvex::ShouldDropCodePageCache(0x1000, 0x2000, 64));
    REQUIRE_FALSE(Core::Karvex::ShouldDropCodePageCache(0x1000, 0x0FC0, 64));
    REQUIRE_FALSE(Core::Karvex::ShouldDropCodePageCache(~std::uint64_t{0}, 0x1000, 64));
    REQUIRE_FALSE(Core::Karvex::RangesOverlap(0, 0, 0, 16));
}
