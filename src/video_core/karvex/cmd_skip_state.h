// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <cstring>

namespace Karvex {

class LastBytes {
public:
    void Invalidate() noexcept {
        valid_ = false;
        size_ = 0;
    }

    [[nodiscard]] bool ShouldSkip(bool enabled, const void* data, std::size_t size) noexcept {
        if (!enabled || data == nullptr || size == 0 || size > sizeof(storage_)) {
            return false;
        }
        if (valid_ && size_ == size && std::memcmp(storage_, data, size) == 0) {
            return true;
        }
        std::memcpy(storage_, data, size);
        size_ = size;
        valid_ = true;
        return false;
    }

private:
    alignas(16) unsigned char storage_[4096]{};
    std::size_t size_{};
    bool valid_{};
};

class EmittedDynamicState {
public:
    void Invalidate() noexcept {
        viewports.Invalidate();
        scissors.Invalidate();
        depth_bias.Invalidate();
        blend_constants.Invalidate();
        depth_bounds.Invalidate();
        stencil_reference.Invalidate();
        stencil_write_mask.Invalidate();
        stencil_compare_mask.Invalidate();
        line_width.Invalidate();
        cull_mode.Invalidate();
        topology.Invalidate();
        depth_compare.Invalidate();
        front_face.Invalidate();
        stencil_op.Invalidate();
        logic_op.Invalidate();
        blend_masks.Invalidate();
        blend_enables.Invalidate();
        blend_equations.Invalidate();
        color_write.Invalidate();
        vertex_input.Invalidate();
        line_raster.Invalidate();
        conservative.Invalidate();
        depth_bounds_enable.Invalidate();
        depth_test_enable.Invalidate();
        depth_write_enable.Invalidate();
        primitive_restart.Invalidate();
        rasterizer_discard.Invalidate();
        depth_bias_enable.Invalidate();
        logic_op_enable.Invalidate();
        depth_clamp.Invalidate();
        alpha_to_coverage.Invalidate();
        alpha_to_one.Invalidate();
        stencil_test_enable.Invalidate();
        line_stipple_enable.Invalidate();
    }

    LastBytes viewports;
    LastBytes scissors;
    LastBytes depth_bias;
    LastBytes blend_constants;
    LastBytes depth_bounds;
    LastBytes stencil_reference;
    LastBytes stencil_write_mask;
    LastBytes stencil_compare_mask;
    LastBytes line_width;
    LastBytes cull_mode;
    LastBytes topology;
    LastBytes depth_compare;
    LastBytes front_face;
    LastBytes stencil_op;
    LastBytes logic_op;
    LastBytes blend_masks;
    LastBytes blend_enables;
    LastBytes blend_equations;
    LastBytes color_write;
    LastBytes vertex_input;
    LastBytes line_raster;
    LastBytes conservative;
    LastBytes depth_bounds_enable;
    LastBytes depth_test_enable;
    LastBytes depth_write_enable;
    LastBytes primitive_restart;
    LastBytes rasterizer_discard;
    LastBytes depth_bias_enable;
    LastBytes logic_op_enable;
    LastBytes depth_clamp;
    LastBytes alpha_to_coverage;
    LastBytes alpha_to_one;
    LastBytes stencil_test_enable;
    LastBytes line_stipple_enable;
};

} // namespace Karvex
