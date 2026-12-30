// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/cmd_macro_verify.h"
#include "video_core/macro.h"

namespace Karvex {
namespace {

using Tegra::Macro::ALUOperation;
using Tegra::Macro::Opcode;
using Tegra::Macro::Operation;

[[nodiscard]] bool IsKnownAlu(ALUOperation operation) noexcept {
    switch (operation) {
    case ALUOperation::Add:
    case ALUOperation::AddWithCarry:
    case ALUOperation::Subtract:
    case ALUOperation::SubtractWithBorrow:
    case ALUOperation::Xor:
    case ALUOperation::Or:
    case ALUOperation::And:
    case ALUOperation::AndNot:
    case ALUOperation::Nand:
        return true;
    default:
        return false;
    }
}

[[nodiscard]] u32 PackCommon(u32 operation, u32 result_op, u32 dst, u32 src_a, bool exit) noexcept {
    return (operation & 7U) | ((result_op & 7U) << 4) | ((exit ? 1U : 0U) << 7) |
           ((dst & 7U) << 8) | ((src_a & 7U) << 11);
}

} // namespace

MacroScanResult ScanMacroProgram(std::span<const u32> code) noexcept {
    if (code.empty()) {
        return {MacroScanIssue::Empty, 0};
    }
    bool saw_exit = false;
    bool delay_slot = false;
    for (u32 index = 0; index < static_cast<u32>(code.size()); ++index) {
        const Opcode opcode{code[index]};
        const Operation operation = opcode.operation;
        if (operation == Operation::Unused || static_cast<u32>(operation) > 7U) {
            return {MacroScanIssue::UnknownOperation, index};
        }
        if (operation == Operation::ALU && !IsKnownAlu(opcode.alu_operation)) {
            return {MacroScanIssue::UnknownAlu, index};
        }
        if (delay_slot && operation == Operation::Branch) {
            return {MacroScanIssue::BranchInDelaySlot, index};
        }
        if (operation == Operation::Branch) {
            const s32 target =
                static_cast<s32>(index) + static_cast<s32>(opcode.immediate);
            if (target < 0 || target >= static_cast<s32>(code.size())) {
                return {MacroScanIssue::BranchOutOfRange, index};
            }
        }
        if (opcode.is_exit && !delay_slot) {
            saw_exit = true;
        }
        delay_slot = operation == Operation::Branch && opcode.branch_annul == 0;
        if (saw_exit && !delay_slot) {
            break;
        }
    }
    if (!saw_exit) {
        return {MacroScanIssue::MissingExit, static_cast<u32>(code.size() - 1)};
    }
    return {};
}

bool MacroProgramNeedsInterpreter(std::span<const u32> code) noexcept {
    return ScanMacroProgram(code).issue != MacroScanIssue::None;
}

u32 EncodeMacroAlu(u32 dst, u32 src_a, u32 src_b, u32 alu, u32 result_op, bool exit) noexcept {
    return PackCommon(0, result_op, dst, src_a, exit) | ((src_b & 7U) << 14) | ((alu & 31U) << 17);
}

u32 EncodeMacroAddImmediate(u32 dst, u32 src_a, s32 immediate, u32 result_op, bool exit) noexcept {
    return PackCommon(1, result_op, dst, src_a, exit) |
           ((static_cast<u32>(immediate) & 0x3FFFFU) << 14);
}

u32 EncodeMacroBitfield(u32 operation, u32 dst, u32 src_a, u32 src_b, u32 src_bit, u32 size,
                        u32 dst_bit, u32 result_op, bool exit) noexcept {
    return PackCommon(operation, result_op, dst, src_a, exit) | ((src_b & 7U) << 14) |
           ((src_bit & 31U) << 17) | ((size & 31U) << 22) | ((dst_bit & 31U) << 27);
}

u32 EncodeMacroRead(u32 dst, u32 src_a, s32 immediate, u32 result_op, bool exit) noexcept {
    return PackCommon(5, result_op, dst, src_a, exit) |
           ((static_cast<u32>(immediate) & 0x3FFFFU) << 14);
}

u32 EncodeMacroBranch(u32 src_a, s32 offset, bool zero, bool annul, bool exit) noexcept {
    return PackCommon(7, zero ? 0U : 1U, 0, src_a, exit) | ((annul ? 1U : 0U) << 5) |
           ((static_cast<u32>(offset) & 0x3FFFFU) << 14);
}

} // namespace Karvex
