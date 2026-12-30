// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <span>

import common.types;

namespace Karvex {

enum class MacroScanIssue : u32 {
    None = 0,
    Empty = 1,
    UnknownOperation = 2,
    UnknownAlu = 3,
    BranchOutOfRange = 4,
    BranchInDelaySlot = 5,
    MissingExit = 6,
};

struct MacroScanResult {
    MacroScanIssue issue{MacroScanIssue::None};
    u32 index{};
};

[[nodiscard]] MacroScanResult ScanMacroProgram(std::span<const u32> code) noexcept;
[[nodiscard]] bool MacroProgramNeedsInterpreter(std::span<const u32> code) noexcept;

[[nodiscard]] u32 EncodeMacroAlu(u32 dst, u32 src_a, u32 src_b, u32 alu, u32 result_op,
                                 bool exit) noexcept;
[[nodiscard]] u32 EncodeMacroAddImmediate(u32 dst, u32 src_a, s32 immediate, u32 result_op,
                                          bool exit) noexcept;
[[nodiscard]] u32 EncodeMacroBitfield(u32 operation, u32 dst, u32 src_a, u32 src_b, u32 src_bit,
                                      u32 size, u32 dst_bit, u32 result_op, bool exit) noexcept;
[[nodiscard]] u32 EncodeMacroRead(u32 dst, u32 src_a, s32 immediate, u32 result_op,
                                  bool exit) noexcept;
[[nodiscard]] u32 EncodeMacroBranch(u32 src_a, s32 offset, bool zero, bool annul,
                                    bool exit) noexcept;

} // namespace Karvex
