// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "shader_recompiler/frontend/ir/opcodes.h"
#include "shader_recompiler/frontend/ir/program.h"

namespace Shader::Optimization {

/// True when the opcode is a pure, CSE-eligible operation.
[[nodiscard]] bool IsKarvexCseCandidate(IR::Opcode opcode) noexcept;

/// Block-local CSE plus strictly semantics-preserving integer simplifications.
void CommonSubexpressionEliminationPass(IR::Program& program);

} // namespace Shader::Optimization
