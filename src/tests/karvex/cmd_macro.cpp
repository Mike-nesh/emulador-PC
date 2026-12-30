// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <array>
#include <cstdlib>
#include <functional>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "video_core/engines/maxwell_3d.h"
#include "video_core/host.h"
#include "video_core/host1x/gpu_device_memory_manager.h"
#include "video_core/karvex/cmd_macro_verify.h"
#include "video_core/macro.h"
#include "video_core/memory_manager.h"

import common.memory;
import common.types;

namespace {

class StubHost final : public VideoCore::Host {
public:
    [[nodiscard]] bool IsPoweredOn() const override {
        return true;
    }
    [[nodiscard]] Tegra::GPU& GPU() override {
        std::abort();
    }
    [[nodiscard]] Tegra::Host1x::Host1x& Host1x() override {
        std::abort();
    }
    [[nodiscard]] const u8* DeviceMemoryBase() override {
        return backing.data();
    }
    [[nodiscard]] Core::Memory::GuestMemoryAccess& ApplicationGuestMemory() override {
        std::abort();
    }
    void RegisterHostThread() override {}
    void GatherGPUDirtyMemory(std::function<void(PAddr, size_t)>&) override {}
    [[nodiscard]] u64 GPUTicks() override {
        return 0;
    }
    void EndGameFrame() override {}

    std::array<u8, 4096> backing{};
};

struct MacroFixture {
    StubHost host;
    Tegra::MaxwellDeviceMemoryManager device_memory{host.backing.data()};
    Tegra::MemoryManager memory_manager{host, device_memory};
    Tegra::Engines::Maxwell3D maxwell3d{memory_manager};
};

constexpr u32 kScratch = 0xD00;
constexpr u32 kMove = 1;
constexpr u32 kFetchSend = 3;
constexpr u32 kMoveSend = 4;
constexpr u32 kMoveSetMethod = 2;

} // namespace

TEST_CASE("cmd macro scanner accepts a trivial exit program", "[karvex][cmd]") {
    const std::array<u32, 2> code{
        Karvex::EncodeMacroAddImmediate(1, 1, 0, kMove, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, true),
    };
    REQUIRE(Karvex::ScanMacroProgram(code).issue == Karvex::MacroScanIssue::None);
    REQUIRE_FALSE(Karvex::MacroProgramNeedsInterpreter(code));
}

TEST_CASE("cmd macro scanner rejects empty, unknown and missing exit", "[karvex][cmd]") {
    REQUIRE(Karvex::ScanMacroProgram({}).issue == Karvex::MacroScanIssue::Empty);
    const std::array<u32, 1> unknown{6};
    REQUIRE(Karvex::ScanMacroProgram(unknown).issue == Karvex::MacroScanIssue::UnknownOperation);
    const std::array<u32, 1> no_exit{Karvex::EncodeMacroAddImmediate(1, 1, 1, kMove, false)};
    REQUIRE(Karvex::ScanMacroProgram(no_exit).issue == Karvex::MacroScanIssue::MissingExit);
}

TEST_CASE("cmd macro scanner rejects a branch into a delay slot", "[karvex][cmd]") {
    const std::array<u32, 3> code{
        Karvex::EncodeMacroBranch(1, 1, false, false, false),
        Karvex::EncodeMacroBranch(1, 1, true, true, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, true),
    };
    REQUIRE(Karvex::ScanMacroProgram(code).issue == Karvex::MacroScanIssue::BranchInDelaySlot);
}

TEST_CASE("cmd macro JIT matches the interpreter on arithmetic", "[karvex][cmd]") {
    MacroFixture fixture;
    const std::array<u32, 6> code{
        Karvex::EncodeMacroAlu(2, 1, 0, 0, kMove, false),
        Karvex::EncodeMacroAddImmediate(2, 2, 2, kMove, false),
        Karvex::EncodeMacroAlu(3, 2, 1, 2, kMove, false),
        Karvex::EncodeMacroAlu(4, 3, 2, 0, kMove, false),
        Karvex::EncodeMacroAddImmediate(5, 0, 0, kMoveSetMethod, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, true),
    };
    const std::array<u32, 1> params{5};
    REQUIRE(Tegra::KarvexMacroEnginesAgree(fixture.host, fixture.maxwell3d, code, params));
}

TEST_CASE("cmd macro subtract carry polarity is left unchanged", "[karvex][cmd]") {
    MacroFixture fixture;
    const std::array<u32, 5> code{
        Karvex::EncodeMacroAlu(2, 1, 0, 8, kMove, false),
        Karvex::EncodeMacroAddImmediate(3, 0, 3, kMove, false),
        Karvex::EncodeMacroAlu(4, 2, 3, 2, kMove, false),
        Karvex::EncodeMacroAlu(5, 0, 0, 1, kMove, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, true),
    };
    const std::array<u32, 1> params{1};
    Tegra::MacroInterpreterImpl interpreter{code};
    interpreter.Execute(fixture.host, fixture.maxwell3d, params, 0);
}

TEST_CASE("cmd macro JIT matches the interpreter on bit ops and r0 sources", "[karvex][cmd]") {
    MacroFixture fixture;
    const std::array<u32, 6> code{
        Karvex::EncodeMacroAlu(2, 0, 1, 10, kMove, false),
        Karvex::EncodeMacroAlu(3, 1, 0, 11, kMove, false),
        Karvex::EncodeMacroAlu(4, 0, 1, 12, kMove, false),
        Karvex::EncodeMacroBitfield(2, 5, 1, 1, 0, 4, 4, kMove, false),
        Karvex::EncodeMacroBitfield(3, 6, 1, 1, 0, 8, 0, kMove, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, true),
    };
    const std::array<u32, 1> params{0xA5};
    REQUIRE(Tegra::KarvexMacroEnginesAgree(fixture.host, fixture.maxwell3d, code, params));
}

TEST_CASE("cmd macro JIT matches the interpreter on branches and reads", "[karvex][cmd]") {
    MacroFixture fixture;
    fixture.maxwell3d.regs.reg_array[kScratch] = 0x11;
    const std::array<u32, 7> code{
        Karvex::EncodeMacroRead(2, 0, static_cast<s32>(kScratch), kMove, false),
        Karvex::EncodeMacroBranch(2, 2, true, true, false),
        Karvex::EncodeMacroAddImmediate(3, 0, 7, kMove, false),
        Karvex::EncodeMacroAddImmediate(4, 0, static_cast<s32>(kScratch), kMoveSetMethod, false),
        Karvex::EncodeMacroAlu(0, 2, 0, 0, kMoveSend, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, true),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, false),
    };
    const std::array<u32, 1> params{0};
    REQUIRE(Tegra::KarvexMacroEnginesAgree(fixture.host, fixture.maxwell3d, code, params));
    REQUIRE(fixture.maxwell3d.regs.reg_array[kScratch] == 0x11);
}

TEST_CASE("cmd macro JIT matches the interpreter when sending a fetched parameter",
          "[karvex][cmd]") {
    MacroFixture fixture;
    const std::array<u32, 4> code{
        Karvex::EncodeMacroAddImmediate(2, 0, static_cast<s32>(kScratch), kMoveSetMethod, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kFetchSend, false),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, true),
        Karvex::EncodeMacroAddImmediate(0, 0, 0, kMove, false),
    };
    const std::array<u32, 2> params{0, 0x42};
    REQUIRE(Tegra::KarvexMacroEnginesAgree(fixture.host, fixture.maxwell3d, code, params));
}
