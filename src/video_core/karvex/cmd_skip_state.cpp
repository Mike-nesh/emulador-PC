// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/cmd_skip_state.h"

namespace Karvex {
namespace {
[[maybe_unused]] constexpr std::size_t kLastBytesCapacity = 4096;
static_assert(kLastBytesCapacity >= 16 * 24, "viewport payload must fit");
static_assert(kLastBytesCapacity >= 32 * 32 * 2, "vertex input payload must fit");
} // namespace
} // namespace Karvex
