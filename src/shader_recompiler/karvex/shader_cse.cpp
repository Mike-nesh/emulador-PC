// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "shader_recompiler/karvex/shader_cse.h"

#include <array>
#include <bit>
#include <cstdint>
#include <unordered_map>
#include <utility>

#include "shader_recompiler/frontend/ir/basic_block.h"
#include "shader_recompiler/frontend/ir/value.h"

import common.types;

namespace Shader::Optimization {
namespace {

constexpr size_t kMaxBlockInsts = 4096;
constexpr size_t kMaxTableEntries = 2048;
constexpr u32 kMaxArgs = 5;

struct CseKey {
    IR::Opcode opcode{};
    u32 flags{};
    u32 num_args{};
    std::array<IR::Value, kMaxArgs> args{};

    [[nodiscard]] bool operator==(const CseKey& other) const {
        if (opcode != other.opcode || flags != other.flags || num_args != other.num_args) {
            return false;
        }
        for (u32 i = 0; i < num_args; ++i) {
            if (args[i] != other.args[i]) {
                return false;
            }
        }
        return true;
    }
};

[[nodiscard]] u64 ImmediateBits(const IR::Value& value) {
    switch (value.Type()) {
    case IR::Type::U1:
        return value.U1() ? 1U : 0U;
    case IR::Type::U8:
        return value.U8();
    case IR::Type::U16:
        return value.U16();
    case IR::Type::U32:
        return value.U32();
    case IR::Type::F32:
        return std::bit_cast<u32>(value.F32());
    case IR::Type::U64:
        return value.U64();
    case IR::Type::F64:
        return std::bit_cast<u64>(value.F64());
    case IR::Type::F16:
        // F16 immediates share the u16 payload; equality still uses Value::operator==.
        return 0;
    default:
        return 0;
    }
}

[[nodiscard]] u64 ValueBits(const IR::Value& value) {
    if (!value.IsImmediate()) {
        if (IR::Inst* const inst{value.TryInstRecursive()}) {
            return static_cast<u64>(reinterpret_cast<uintptr_t>(inst));
        }
        return 0;
    }
    return ImmediateBits(value);
}

struct CseKeyHash {
    [[nodiscard]] size_t operator()(const CseKey& key) const noexcept {
        size_t hash{static_cast<size_t>(key.opcode)};
        hash ^= static_cast<size_t>(key.flags) + 0x9e3779b9U + (hash << 6) + (hash >> 2);
        hash ^= static_cast<size_t>(key.num_args) + 0x9e3779b9U + (hash << 6) + (hash >> 2);
        for (u32 i = 0; i < key.num_args; ++i) {
            const IR::Value& arg{key.args[i]};
            const size_t type_bits{arg.IsImmediate() ? static_cast<size_t>(arg.Type())
                                                     : static_cast<size_t>(IR::Type::Opaque)};
            hash ^= type_bits + 0x9e3779b9U + (hash << 6) + (hash >> 2);
            const u64 bits{ValueBits(arg)};
            hash ^= static_cast<size_t>(bits) + 0x9e3779b9U + (hash << 6) + (hash >> 2);
            hash ^= static_cast<size_t>(bits >> 32) + 0x9e3779b9U + (hash << 6) + (hash >> 2);
        }
        return hash;
    }
};

[[nodiscard]] bool InOpcodeRange(IR::Opcode opcode, IR::Opcode first, IR::Opcode last) noexcept {
    return opcode >= first && opcode <= last;
}

[[nodiscard]] IR::Value CanonicalArg(const IR::Value& value) {
    return value.Resolve();
}

[[nodiscard]] bool SameValue(const IR::Value& lhs, const IR::Value& rhs) {
    return CanonicalArg(lhs) == CanonicalArg(rhs);
}

[[nodiscard]] bool ValueLess(const IR::Value& lhs, const IR::Value& rhs) {
    const bool lhs_imm{lhs.IsImmediate()};
    const bool rhs_imm{rhs.IsImmediate()};
    if (lhs_imm != rhs_imm) {
        return lhs_imm;
    }
    if (lhs_imm && lhs.Type() != rhs.Type()) {
        return lhs.Type() < rhs.Type();
    }
    return ValueBits(lhs) < ValueBits(rhs);
}

[[nodiscard]] bool IsCommutativeInteger(IR::Opcode opcode) noexcept {
    switch (opcode) {
    case IR::Opcode::IAdd32:
    case IR::Opcode::IAdd64:
    case IR::Opcode::IMul32:
    case IR::Opcode::BitwiseAnd32:
    case IR::Opcode::BitwiseOr32:
    case IR::Opcode::BitwiseXor32:
    case IR::Opcode::SMin32:
    case IR::Opcode::UMin32:
    case IR::Opcode::SMax32:
    case IR::Opcode::UMax32:
    case IR::Opcode::IEqual:
    case IR::Opcode::INotEqual:
    case IR::Opcode::LogicalOr:
    case IR::Opcode::LogicalAnd:
    case IR::Opcode::LogicalXor:
        return true;
    default:
        return false;
    }
}

[[nodiscard]] CseKey MakeKey(const IR::Inst& inst) {
    CseKey key{};
    key.opcode = inst.GetOpcode();
    key.flags = inst.Flags<u32>();
    key.num_args = static_cast<u32>(inst.NumArgs());
    for (u32 i = 0; i < key.num_args; ++i) {
        key.args[i] = CanonicalArg(inst.Arg(i));
    }
    if (key.num_args == 2 && IsCommutativeInteger(key.opcode) &&
        ValueLess(key.args[1], key.args[0])) {
        std::swap(key.args[0], key.args[1]);
    }
    return key;
}

[[nodiscard]] bool ImmU32(const IR::Value& value, u32 expected) {
    const IR::Value resolved{CanonicalArg(value)};
    return resolved.IsImmediate() && resolved.Type() == IR::Type::U32 &&
           resolved.U32() == expected;
}

[[nodiscard]] bool ImmU64(const IR::Value& value, u64 expected) {
    const IR::Value resolved{CanonicalArg(value)};
    return resolved.IsImmediate() && resolved.Type() == IR::Type::U64 &&
           resolved.U64() == expected;
}

[[nodiscard]] bool ImmU1(const IR::Value& value, bool expected) {
    const IR::Value resolved{CanonicalArg(value)};
    return resolved.IsImmediate() && resolved.Type() == IR::Type::U1 && resolved.U1() == expected;
}

[[nodiscard]] bool ImmZero(IR::Opcode opcode, const IR::Value& value) {
    if (opcode == IR::Opcode::IAdd64 || opcode == IR::Opcode::ISub64) {
        return ImmU64(value, 0);
    }
    return ImmU32(value, 0);
}

bool TrySimplify(IR::Inst& inst) {
    if (inst.HasAssociatedPseudoOperation()) {
        return false;
    }
    const IR::Opcode opcode{inst.GetOpcode()};
    switch (opcode) {
    case IR::Opcode::IAdd32:
    case IR::Opcode::IAdd64: {
        if (ImmZero(opcode, inst.Arg(1))) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        if (ImmZero(opcode, inst.Arg(0))) {
            inst.ReplaceUsesWith(inst.Arg(1));
            return true;
        }
        return false;
    }
    case IR::Opcode::ISub32:
    case IR::Opcode::ISub64: {
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            if (opcode == IR::Opcode::ISub32) {
                inst.ReplaceUsesWith(IR::Value{u32{0}});
            } else {
                inst.ReplaceUsesWith(IR::Value{u64{0}});
            }
            return true;
        }
        if (ImmZero(opcode, inst.Arg(1))) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        return false;
    }
    case IR::Opcode::IMul32: {
        if (ImmU32(inst.Arg(0), 0) || ImmU32(inst.Arg(1), 0)) {
            inst.ReplaceUsesWith(IR::Value{u32{0}});
            return true;
        }
        if (ImmU32(inst.Arg(1), 1)) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        if (ImmU32(inst.Arg(0), 1)) {
            inst.ReplaceUsesWith(inst.Arg(1));
            return true;
        }
        return false;
    }
    case IR::Opcode::BitwiseAnd32: {
        if (ImmU32(inst.Arg(0), 0) || ImmU32(inst.Arg(1), 0)) {
            inst.ReplaceUsesWith(IR::Value{u32{0}});
            return true;
        }
        if (ImmU32(inst.Arg(1), 0xffffffffU) || ImmU32(inst.Arg(0), 0xffffffffU)) {
            inst.ReplaceUsesWith(ImmU32(inst.Arg(1), 0xffffffffU) ? inst.Arg(0) : inst.Arg(1));
            return true;
        }
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        return false;
    }
    case IR::Opcode::BitwiseOr32: {
        if (ImmU32(inst.Arg(1), 0)) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        if (ImmU32(inst.Arg(0), 0)) {
            inst.ReplaceUsesWith(inst.Arg(1));
            return true;
        }
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        return false;
    }
    case IR::Opcode::BitwiseXor32: {
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            inst.ReplaceUsesWith(IR::Value{u32{0}});
            return true;
        }
        if (ImmU32(inst.Arg(1), 0)) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        if (ImmU32(inst.Arg(0), 0)) {
            inst.ReplaceUsesWith(inst.Arg(1));
            return true;
        }
        return false;
    }
    case IR::Opcode::BitwiseNot32: {
        const IR::Value arg{CanonicalArg(inst.Arg(0))};
        if (!arg.IsImmediate() && arg.InstRecursive()->GetOpcode() == IR::Opcode::BitwiseNot32) {
            inst.ReplaceUsesWith(arg.InstRecursive()->Arg(0));
            return true;
        }
        return false;
    }
    case IR::Opcode::ShiftLeftLogical32:
    case IR::Opcode::ShiftRightLogical32:
    case IR::Opcode::ShiftRightArithmetic32:
    case IR::Opcode::ShiftLeftLogical64:
    case IR::Opcode::ShiftRightLogical64:
    case IR::Opcode::ShiftRightArithmetic64: {
        if (ImmU32(inst.Arg(1), 0)) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        return false;
    }
    case IR::Opcode::IEqual: {
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            inst.ReplaceUsesWith(IR::Value{true});
            return true;
        }
        return false;
    }
    case IR::Opcode::INotEqual: {
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            inst.ReplaceUsesWith(IR::Value{false});
            return true;
        }
        return false;
    }
    case IR::Opcode::LogicalAnd: {
        if (ImmU1(inst.Arg(0), false) || ImmU1(inst.Arg(1), false)) {
            inst.ReplaceUsesWith(IR::Value{false});
            return true;
        }
        if (ImmU1(inst.Arg(1), true)) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        if (ImmU1(inst.Arg(0), true)) {
            inst.ReplaceUsesWith(inst.Arg(1));
            return true;
        }
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        return false;
    }
    case IR::Opcode::LogicalOr: {
        if (ImmU1(inst.Arg(0), true) || ImmU1(inst.Arg(1), true)) {
            inst.ReplaceUsesWith(IR::Value{true});
            return true;
        }
        if (ImmU1(inst.Arg(1), false)) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        if (ImmU1(inst.Arg(0), false)) {
            inst.ReplaceUsesWith(inst.Arg(1));
            return true;
        }
        if (SameValue(inst.Arg(0), inst.Arg(1))) {
            inst.ReplaceUsesWith(inst.Arg(0));
            return true;
        }
        return false;
    }
    case IR::Opcode::SelectU1:
    case IR::Opcode::SelectU8:
    case IR::Opcode::SelectU16:
    case IR::Opcode::SelectU32:
    case IR::Opcode::SelectU64:
    case IR::Opcode::SelectF16:
    case IR::Opcode::SelectF32:
    case IR::Opcode::SelectF64: {
        if (SameValue(inst.Arg(1), inst.Arg(2))) {
            inst.ReplaceUsesWith(inst.Arg(1));
            return true;
        }
        return false;
    }
    case IR::Opcode::ConvertU32U64: {
        const IR::Value arg{CanonicalArg(inst.Arg(0))};
        if (!arg.IsImmediate() && arg.InstRecursive()->GetOpcode() == IR::Opcode::ConvertU64U32) {
            inst.ReplaceUsesWith(arg.InstRecursive()->Arg(0));
            return true;
        }
        return false;
    }
    default:
        return false;
    }
}

void OptimizeBlock(IR::Block& block) {
    if (block.size() > kMaxBlockInsts) {
        return;
    }
    std::unordered_map<CseKey, IR::Inst*, CseKeyHash> table;
    table.reserve(block.size());

    for (IR::Inst& inst : block.Instructions()) {
        TrySimplify(inst);
        if (inst.GetOpcode() == IR::Opcode::Identity || inst.GetOpcode() == IR::Opcode::Void) {
            continue;
        }
        if (!IsKarvexCseCandidate(inst.GetOpcode()) || inst.HasAssociatedPseudoOperation()) {
            continue;
        }
        const CseKey key{MakeKey(inst)};
        const auto found{table.find(key)};
        if (found != table.end()) {
            inst.ReplaceUsesWith(IR::Value{found->second});
            continue;
        }
        if (table.size() < kMaxTableEntries) {
            table.emplace(key, &inst);
        }
    }

    for (IR::Inst& inst : block.Instructions()) {
        if (inst.GetOpcode() != IR::Opcode::Identity && inst.GetOpcode() != IR::Opcode::Void) {
            TrySimplify(inst);
        }
    }
}

} // Anonymous namespace

bool IsKarvexCseCandidate(IR::Opcode opcode) noexcept {
    return InOpcodeRange(opcode, IR::Opcode::GetCbufU8, IR::Opcode::GetCbufU32x2) ||
           InOpcodeRange(opcode, IR::Opcode::CompositeConstructU32x2,
                         IR::Opcode::CompositeInsertF64x4) ||
           InOpcodeRange(opcode, IR::Opcode::SelectU1, IR::Opcode::SelectF64) ||
           InOpcodeRange(opcode, IR::Opcode::BitCastU16F16, IR::Opcode::UnpackDouble2x32) ||
           InOpcodeRange(opcode, IR::Opcode::FPAbs16, IR::Opcode::FPIsNan64) ||
           InOpcodeRange(opcode, IR::Opcode::IAdd32, IR::Opcode::UGreaterThanEqual) ||
           InOpcodeRange(opcode, IR::Opcode::LogicalOr, IR::Opcode::LogicalNot) ||
           InOpcodeRange(opcode, IR::Opcode::ConvertS16F16, IR::Opcode::ConvertS32S16);
}

void CommonSubexpressionEliminationPass(IR::Program& program) {
    for (IR::Block* const block : program.blocks) {
        OptimizeBlock(*block);
    }
}

} // namespace Shader::Optimization
