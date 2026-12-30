// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "yuzu/karvex/visual_profile.h"

import common.settings;

namespace Karvex {

void ApplyVisualProfile(VisualProfile profile) {
    if (profile == VisualProfile::Custom) {
        return;
    }
    const ProfileValues values = ValuesForProfile(profile);
    Settings::values.resolution_setup.SetValue(
        static_cast<Settings::ResolutionSetup>(values.resolution));
    Settings::values.anti_aliasing.SetValue(static_cast<Settings::AntiAliasing>(values.anti_aliasing));
    Settings::values.scaling_filter.SetValue(
        static_cast<Settings::ScalingFilter>(values.scaling_filter));
    Settings::values.fsr_sharpening_slider.SetValue(values.fsr_slider);
    Settings::values.frame_gen.SetValue(values.frame_gen);
}

VisualProfile CurrentVisualProfile() {
    return DetectProfile(static_cast<int>(Settings::values.resolution_setup.GetValue()),
                         static_cast<int>(Settings::values.anti_aliasing.GetValue()),
                         static_cast<int>(Settings::values.scaling_filter.GetValue()),
                         Settings::values.fsr_sharpening_slider.GetValue(),
                         Settings::values.frame_gen.GetValue());
}

void ResetVisualOptions() {
    ApplyVisualProfile(VisualProfile::Original);
    Settings::values.karvex_cas_sharpness.SetValue(0);
    Settings::values.karvex_contrast.SetValue(0);
    Settings::values.karvex_saturation.SetValue(0);
    Settings::values.karvex_exposure.SetValue(0);
    Settings::values.karvex_output_height.SetValue(0);
    Settings::values.karvex_dynamic_output.SetValue(false);
}

} // namespace Karvex
