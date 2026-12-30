// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_core/karvex/grade_pass.h"

#include <algorithm>
#include <array>
#include <tuple>

#include "video_core/host_shaders/vulkan_fidelityfx_fsr_vert_spv.h"
#include "video_core/host_shaders/vulkan_karvex_grade_frag_spv.h"
#include "video_core/renderer_vulkan/present/util.h"
#include "video_core/renderer_vulkan/vk_scheduler.h"
#include "video_core/renderer_vulkan/vk_shader_util.h"
#include "video_core/vulkan_common/vulkan_device.h"

import common.types;

namespace Vulkan {
namespace {

struct GradePushConstants {
    f32 texel_size[2];
    f32 cas_sharpness;
    f32 contrast;
    f32 saturation;
    f32 exposure;
    f32 cas_enabled;
};

static_assert(sizeof(GradePushConstants) == 28);

} // namespace

KarvexGradePass::KarvexGradePass(const Device& device, MemoryAllocator& allocator, size_t image_count,
                                 VkExtent2D extent)
    : m_allocator{allocator}
    , m_image_count{image_count}
    , m_extent{extent} {
    CreateImages(device);
    CreateRenderPass(device);
    CreateSampler(device);
    CreateShaders(device);
    CreateDescriptors(device);
    CreatePipeline(device);
}

KarvexGradePass::~KarvexGradePass() = default;

void KarvexGradePass::CreateImages(const Device& device) {
    m_images.resize(m_image_count);
    for (Image& image : m_images) {
        image.image = CreateWrappedImage(m_allocator, m_extent, VK_FORMAT_R16G16B16A16_SFLOAT);
        image.image_view =
            CreateWrappedImageView(device, image.image, VK_FORMAT_R16G16B16A16_SFLOAT);
    }
}

void KarvexGradePass::CreateRenderPass(const Device& device) {
    m_renderpass = CreateWrappedRenderPass(device, VK_FORMAT_R16G16B16A16_SFLOAT);
    for (Image& image : m_images) {
        image.framebuffer =
            CreateWrappedFramebuffer(device, m_renderpass, image.image_view, m_extent);
    }
}

void KarvexGradePass::CreateSampler(const Device& device) {
    m_sampler = CreateWrappedSampler(device, VK_FILTER_NEAREST);
}

void KarvexGradePass::CreateShaders(const Device& device) {
    m_vert_shader = BuildShader(device, VULKAN_FIDELITYFX_FSR_VERT_SPV);
    m_frag_shader = BuildShader(device, VULKAN_KARVEX_GRADE_FRAG_SPV);
}

void KarvexGradePass::CreateDescriptors(const Device& device) {
    m_descriptor_pool = CreateWrappedDescriptorPool(device, m_image_count, m_image_count);
    m_descriptor_set_layout =
        CreateWrappedDescriptorSetLayout(device, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER});
    const VkDescriptorSetLayout layout = *m_descriptor_set_layout;
    for (Image& image : m_images) {
        image.descriptor_sets = CreateWrappedDescriptorSets(m_descriptor_pool, {layout});
    }
}

void KarvexGradePass::CreatePipeline(const Device& device) {
    const VkPushConstantRange range{
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset = 0,
        .size = sizeof(GradePushConstants),
    };
    m_pipeline_layout = device.GetLogical().CreatePipelineLayout(VkPipelineLayoutCreateInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .setLayoutCount = 1,
        .pSetLayouts = m_descriptor_set_layout.address(),
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &range,
    });
    m_pipeline = CreateWrappedPipeline(device, m_renderpass, m_pipeline_layout,
                                       std::tie(m_vert_shader, m_frag_shader));
}

void KarvexGradePass::UpdateDescriptorSet(const Device& device, VkImageView image_view,
                                          size_t image_index) {
    Image& image = m_images[image_index];
    std::vector<VkDescriptorImageInfo> image_infos;
    image_infos.reserve(1);
    const VkWriteDescriptorSet update = CreateWriteDescriptorSet(
        image_infos, *m_sampler, image_view, image.descriptor_sets[0], 0);
    device.GetLogical().UpdateDescriptorSets(std::array{update}, {});
}

void KarvexGradePass::UploadImages(Scheduler& scheduler) {
    if (m_images_ready) {
        return;
    }
    scheduler.Record([this](vk::CommandBuffer cmdbuf) {
        for (Image& image : m_images) {
            ClearColorImage(cmdbuf, *image.image);
        }
    });
    scheduler.Finish();
    m_images_ready = true;
}

void KarvexGradePass::Draw(const Device& device, Scheduler& scheduler, size_t image_index,
                           VkImage* inout_image, VkImageView* inout_image_view,
                           const Karvex::GradeParams& params) {
    if (!params.active || image_index >= m_images.size()) {
        return;
    }

    Image& image = m_images[image_index];
    const VkImage input_image = *inout_image;
    const VkImage output_image = *image.image;
    const VkDescriptorSet descriptor_set = image.descriptor_sets[0];
    const VkFramebuffer framebuffer = *image.framebuffer;
    const VkRenderPass renderpass = *m_renderpass;
    const VkPipeline pipeline = *m_pipeline;
    const VkPipelineLayout layout = *m_pipeline_layout;
    const VkExtent2D extent = m_extent;

    GradePushConstants push{};
    push.texel_size[0] = 1.0f / static_cast<f32>(std::max(extent.width, 1u));
    push.texel_size[1] = 1.0f / static_cast<f32>(std::max(extent.height, 1u));
    push.cas_sharpness = params.cas_sharpness;
    push.contrast = params.contrast;
    push.saturation = params.saturation;
    push.exposure = params.exposure;
    push.cas_enabled = params.cas_enabled ? 1.0f : 0.0f;

    UploadImages(scheduler);
    UpdateDescriptorSet(device, *inout_image_view, image_index);

    scheduler.RequestOutsideRenderPassOperationContext();
    scheduler.Record([=](vk::CommandBuffer cmdbuf) {
        TransitionImageLayout(cmdbuf, input_image, VK_IMAGE_LAYOUT_GENERAL);
        TransitionImageLayout(cmdbuf, output_image, VK_IMAGE_LAYOUT_GENERAL);
        BeginRenderPass(cmdbuf, renderpass, framebuffer, extent);
        cmdbuf.BindPipeline(VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        cmdbuf.BindDescriptorSets(VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, descriptor_set, {});
        cmdbuf.PushConstants(layout, VK_SHADER_STAGE_FRAGMENT_BIT, push);
        cmdbuf.Draw(3, 1, 0, 0);
        cmdbuf.EndRenderPass();
        TransitionImageLayout(cmdbuf, output_image, VK_IMAGE_LAYOUT_GENERAL);
    });

    *inout_image = *image.image;
    *inout_image_view = *image.image_view;
}

} // namespace Vulkan
