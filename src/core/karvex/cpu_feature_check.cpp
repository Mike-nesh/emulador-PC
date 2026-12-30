// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/karvex/cpu_feature_check.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#ifdef ARCHITECTURE_x86_64
import common;
#endif

namespace Core::Karvex {

void CheckHostCpu() {
#if defined(KARVEX_X86_64_V3) && defined(ARCHITECTURE_x86_64)
    const auto& caps = Common::g_cpu_caps;
    std::string missing;
    const auto note = [&missing](bool present, const char* name) {
        if (!present) {
            if (!missing.empty()) {
                missing += ", ";
            }
            missing += name;
        }
    };
    note(caps.avx2, "AVX2");
    note(caps.bmi1, "BMI1");
    note(caps.bmi2, "BMI2");
    note(caps.fma, "FMA");
    note(caps.lzcnt, "LZCNT");
    note(caps.movbe, "MOVBE");
    if (missing.empty()) {
        return;
    }
    std::fprintf(stderr,
                 "KARVEX: this build requires an x86-64-v3 CPU (AVX2, BMI1, BMI2, FMA, LZCNT, "
                 "MOVBE). Missing: %s. Rebuild with KARVEX_X86_64_V3=OFF for a compatible "
                 "x86-64 binary.\n",
                 missing.c_str());
    std::fflush(stderr);
    std::abort();
#endif
}

} // namespace Core::Karvex
