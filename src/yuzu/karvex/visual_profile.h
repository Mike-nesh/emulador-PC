// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "yuzu/karvex/library_policy.h"

namespace Karvex {

void ApplyVisualProfile(VisualProfile profile);
VisualProfile CurrentVisualProfile();
void ResetVisualOptions();

} // namespace Karvex
