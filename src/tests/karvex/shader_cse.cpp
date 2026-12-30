// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "shader_recompiler/frontend/ir/basic_block.h"
#include "shader_recompiler/frontend/ir/ir_emitter.h"
#include "shader_recompiler/frontend/ir/program.h"
#include "shader_recompiler/ir_opt/passes.h"
#include "shader_recompiler/karvex/shader_cse.h"
#include "shader_recompiler/object_pool.h"

import common.types;

namespace {

using Shader::IR::IREmitter;
using Shader::IR::Opcode;
using Shader::Optimization::CommonSubexpressionEliminationPass;
using Shader::Optimization::DeadCodeEliminationPass;
using Shader::Optimization::IsKarvexCseCandidate;

struct ProgramFixture {
    Shader::ObjectPool<Shader::IR::Inst> inst_pool;
    Shader::ObjectPool<Shader::IR::Block> block_pool;
    Shader::IR::Block* block{block_pool.Create(inst_pool)};
    Shader::IR::Program program;

    ProgramFixture() {
        program.blocks.push_back(block);
        program.post_order_blocks.push_back(block);
        program.stage = Shader::Stage::Compute;
        program.workgroup_size = {1, 1, 1};
        auto& node{program.syntax_list.emplace_back()};
        node.type = Shader::IR::AbstractSyntaxNode::Type::Block;
        node.data.block = block;
        program.syntax_list.emplace_back().type = Shader::IR::AbstractSyntaxNode::Type::Return;
    }
};

[[nodiscard]] size_t CountOpcode(const Shader::IR::Block& block, Opcode opcode) {
    size_t count{};
    for (const Shader::IR::Inst& inst : block) {
        if (inst.GetOpcode() == opcode) {
            ++count;
        }
    }
    return count;
}

void PinLiveValues(ProgramFixture& fixture) {
    // SetRegister reports no side effects, so DCE would erase the stores and then the values.
    // Reference is a side effect and keeps those values observable.
    std::vector<Shader::IR::Value> live;
    for (const Shader::IR::Inst& inst : *fixture.block) {
        if (inst.GetOpcode() == Opcode::SetRegister) {
            live.push_back(inst.Arg(1));
        } else if (inst.GetOpcode() == Opcode::UndefU32) {
            live.emplace_back(const_cast<Shader::IR::Inst*>(&inst));
        }
    }
    for (const Shader::IR::Value& value : live) {
        fixture.block->AppendNewInst(Opcode::Reference, {value.Resolve()});
    }
}

void RunCse(ProgramFixture& fixture) {
    CommonSubexpressionEliminationPass(fixture.program);
    PinLiveValues(fixture);
    DeadCodeEliminationPass(fixture.program);
}

} // Anonymous namespace

TEST_CASE("shader_cse whitelist excludes side-effect opcodes", "[shader]") {
    REQUIRE(IsKarvexCseCandidate(Opcode::IAdd32));
    REQUIRE(IsKarvexCseCandidate(Opcode::BitwiseAnd32));
    REQUIRE(IsKarvexCseCandidate(Opcode::BitCastU32F32));
    REQUIRE(IsKarvexCseCandidate(Opcode::ConvertU32U64));
    REQUIRE(IsKarvexCseCandidate(Opcode::GetCbufU32));
    REQUIRE(IsKarvexCseCandidate(Opcode::FPAdd32));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::LoadGlobal32));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::LoadSharedU32));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::WriteGlobal32));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::GlobalAtomicIAdd32));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::Barrier));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::DPdxFine));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::ShuffleIndex));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::ImageFetch));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::Phi));
    REQUIRE_FALSE(IsKarvexCseCandidate(Opcode::UndefU32));
}

TEST_CASE("shader_cse deduplicates identical integer expressions", "[shader]") {
    ProgramFixture fixture;
    IREmitter ir{*fixture.block};
    const auto a{ir.GetReg(Shader::IR::Reg::R0)};
    const auto b{ir.GetReg(Shader::IR::Reg::R1)};
    const auto sum0{ir.IAdd(a, b)};
    const auto sum1{ir.IAdd(a, b)};
    const auto sum2{ir.IAdd(b, a)};
    ir.SetReg(Shader::IR::Reg::R2, sum0);
    ir.SetReg(Shader::IR::Reg::R3, sum1);
    ir.SetReg(Shader::IR::Reg::R4, sum2);

    REQUIRE(CountOpcode(*fixture.block, Opcode::IAdd32) == 3);
    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::IAdd32) == 1);
}

TEST_CASE("shader_cse does not merge memory loads or atomics", "[shader]") {
    ProgramFixture fixture;
    IREmitter ir{*fixture.block};
    const auto addr{ir.PackUint2x32(ir.CompositeConstruct(ir.Imm32(0x100U), ir.Imm32(0U)))};
    const auto load0{ir.LoadGlobal32(addr)};
    const auto load1{ir.LoadGlobal32(addr)};
    ir.SetReg(Shader::IR::Reg::R2, load0);
    ir.SetReg(Shader::IR::Reg::R3, load1);
    const auto shared0{ir.LoadShared(32, false, ir.Imm32(16))};
    const auto shared1{ir.LoadShared(32, false, ir.Imm32(16))};
    ir.SetReg(Shader::IR::Reg::R4, Shader::IR::U32{shared0});
    ir.SetReg(Shader::IR::Reg::R5, Shader::IR::U32{shared1});

    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::LoadGlobal32) == 2);
    REQUIRE(CountOpcode(*fixture.block, Opcode::LoadSharedU32) == 2);
}

TEST_CASE("shader_cse keeps float operations with different flags", "[shader]") {
    ProgramFixture fixture;
    IREmitter ir{*fixture.block};
    const auto x{ir.BitCast<Shader::IR::F32>(ir.GetReg(Shader::IR::Reg::R0))};
    const auto y{ir.BitCast<Shader::IR::F32>(ir.GetReg(Shader::IR::Reg::R1))};
    Shader::IR::FpControl ftz{};
    ftz.fmz_mode = Shader::IR::FmzMode::FTZ;
    Shader::IR::FpControl none{};
    none.fmz_mode = Shader::IR::FmzMode::None;
    const auto add0{ir.FPAdd(x, y, ftz)};
    const auto add1{ir.FPAdd(x, y, none)};
    const auto add2{ir.FPAdd(y, x, ftz)};
    ir.SetReg(Shader::IR::Reg::R2, ir.BitCast<Shader::IR::U32>(Shader::IR::F32{add0}));
    ir.SetReg(Shader::IR::Reg::R3, ir.BitCast<Shader::IR::U32>(Shader::IR::F32{add1}));
    ir.SetReg(Shader::IR::Reg::R4, ir.BitCast<Shader::IR::U32>(Shader::IR::F32{add2}));

    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::FPAdd32) == 3);
}

TEST_CASE("shader_cse merges identical float operations", "[shader]") {
    ProgramFixture fixture;
    IREmitter ir{*fixture.block};
    const auto x{ir.BitCast<Shader::IR::F32>(ir.GetReg(Shader::IR::Reg::R0))};
    const auto y{ir.BitCast<Shader::IR::F32>(ir.GetReg(Shader::IR::Reg::R1))};
    Shader::IR::FpControl control{};
    control.fmz_mode = Shader::IR::FmzMode::FTZ;
    const auto add0{ir.FPAdd(x, y, control)};
    const auto add1{ir.FPAdd(x, y, control)};
    ir.SetReg(Shader::IR::Reg::R2, ir.BitCast<Shader::IR::U32>(Shader::IR::F32{add0}));
    ir.SetReg(Shader::IR::Reg::R3, ir.BitCast<Shader::IR::U32>(Shader::IR::F32{add1}));

    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::FPAdd32) == 1);
}

TEST_CASE("shader_cse merges identical constant buffer reads", "[shader]") {
    ProgramFixture fixture;
    IREmitter ir{*fixture.block};
    const auto c0{ir.GetCbuf(ir.Imm32(2), ir.Imm32(0x40))};
    const auto c1{ir.GetCbuf(ir.Imm32(2), ir.Imm32(0x40))};
    const auto c2{ir.GetCbuf(ir.Imm32(2), ir.Imm32(0x44))};
    ir.SetReg(Shader::IR::Reg::R2, c0);
    ir.SetReg(Shader::IR::Reg::R3, c1);
    ir.SetReg(Shader::IR::Reg::R4, c2);

    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::GetCbufU32) == 2);
}

TEST_CASE("shader_cse simplifies integer identities and edge values", "[shader]") {
    ProgramFixture fixture;
    IREmitter ir{*fixture.block};
    const auto x{ir.GetReg(Shader::IR::Reg::R0)};
    ir.SetReg(Shader::IR::Reg::R1, ir.ISub(x, ir.Imm32(0)));
    ir.SetReg(Shader::IR::Reg::R2, ir.ISub(x, x));
    ir.SetReg(Shader::IR::Reg::R3, ir.BitwiseAnd(x, ir.Imm32(0xffffffffU)));
    ir.SetReg(Shader::IR::Reg::R4, ir.BitwiseXor(x, x));
    ir.SetReg(Shader::IR::Reg::R5, ir.IMul(x, ir.Imm32(1)));
    ir.SetReg(Shader::IR::Reg::R6, ir.IAdd(x, ir.Imm32(0xffffffffU)));
    const auto wide{ir.UConvert(64, x)};
    ir.SetReg(Shader::IR::Reg::R7, Shader::IR::U32{ir.UConvert(32, wide)});

    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::ISub32) == 0);
    REQUIRE(CountOpcode(*fixture.block, Opcode::BitwiseAnd32) == 0);
    REQUIRE(CountOpcode(*fixture.block, Opcode::BitwiseXor32) == 0);
    REQUIRE(CountOpcode(*fixture.block, Opcode::IMul32) == 0);
    REQUIRE(CountOpcode(*fixture.block, Opcode::ConvertU64U32) == 0);
    REQUIRE(CountOpcode(*fixture.block, Opcode::ConvertU32U64) == 0);
    REQUIRE(CountOpcode(*fixture.block, Opcode::IAdd32) == 1);
}

TEST_CASE("shader_cse leaves undefined values unmerged", "[shader]") {
    ProgramFixture fixture;
    fixture.block->AppendNewInst(Opcode::UndefU32, {});
    fixture.block->AppendNewInst(Opcode::UndefU32, {});
    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::UndefU32) == 2);
}

TEST_CASE("shader_cse keeps one add in a synthetic program", "[shader]") {
    ProgramFixture fixture;
    IREmitter ir{*fixture.block};
    ir.Prologue();
    const auto a{ir.GetReg(Shader::IR::Reg::R0)};
    const auto b{ir.GetReg(Shader::IR::Reg::R1)};
    ir.SetReg(Shader::IR::Reg::R2, ir.IAdd(a, b));
    ir.SetReg(Shader::IR::Reg::R3, ir.IAdd(a, b));
    ir.Epilogue();

    RunCse(fixture);
    REQUIRE(CountOpcode(*fixture.block, Opcode::IAdd32) == 1);
}
