// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <string>

#include <catch2/catch_test_macros.hpp>

import common.settings;

TEST_CASE("KARVEX flags are registered and persisted", "[karvex]") {
    const auto& flags = Settings::values.linkage.by_category[Settings::Category::Karvex];
    REQUIRE(!flags.empty());
    for (const auto* flag : flags) {
        CHECK(flag->GetLabel().starts_with("karvex_"));
        CHECK(flag->Save());
        CHECK(Settings::values.linkage.by_key.contains(flag->GetLabel()));
    }
}

TEST_CASE("KARVEX experimental flags default to off", "[karvex]") {
    for (const auto* flag : Settings::values.linkage.by_category[Settings::Category::Karvex]) {
        const std::string& label = flag->GetLabel();
        if (label == "karvex_safe_cache" || label == "karvex_library") {
            continue;
        }
        INFO(label);
        const std::string value = flag->DefaultToString();
        CHECK((value == "false" || value == "0"));
    }
}

TEST_CASE("KARVEX reference mode overrides every flag", "[karvex]") {
    auto& values = Settings::values;
    values.karvex_memory_budget.SetValue(true);
    values.karvex_contrast.SetValue(10);
    CHECK(Settings::KarvexValue(values.karvex_memory_budget));
    CHECK(Settings::KarvexValue(values.karvex_contrast) == 10);

    values.karvex_reference_mode.SetValue(true);
    CHECK_FALSE(Settings::KarvexValue(values.karvex_memory_budget));
    CHECK_FALSE(Settings::KarvexValue(values.karvex_safe_cache));
    CHECK(Settings::KarvexValue(values.karvex_contrast) == 0);

    values.karvex_reference_mode.SetValue(false);
    values.karvex_memory_budget.SetValue(false);
    values.karvex_contrast.SetValue(500);
    CHECK(values.karvex_contrast.GetValue() <= 20);
    values.karvex_contrast.SetValue(0);
}
