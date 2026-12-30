# SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# Opt-in x86-64-v3 / Zen 3 tuned build. Default OFF keeps the baseline ISA.
# LTO remains ENABLE_LTO (OFF) from externals/cmake-modules/UseLTO.cmake.
# This tree has no ENABLE_PGO option. RemovePGO only strips -fprofile-use.

option(KARVEX_X86_64_V3 "Tune the build for x86-64-v3 / Zen 3 (AVX2). Default OFF." OFF)

function(karvex_apply_cpu_tuning)
    if (NOT KARVEX_X86_64_V3)
        return()
    endif()
    if (NOT ARCHITECTURE_x86_64)
        message(WARNING "KARVEX_X86_64_V3 is ignored: target is not x86-64")
        return()
    endif()

    add_compile_definitions(KARVEX_X86_64_V3=1)

    if (MSVC AND NOT CXX_CLANG)
        add_compile_options(/arch:AVX2)
        message(STATUS "KARVEX: MSVC /arch:AVX2 (x86-64-v3 ISA). Runtime CPU check is enabled.")
    else()
        add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-march=x86-64-v3>
                            $<$<COMPILE_LANGUAGE:C,CXX>:-mtune=znver3>)
        message(STATUS "KARVEX: -march=x86-64-v3 -mtune=znver3. Runtime CPU check is enabled.")
    endif()
endfunction()
