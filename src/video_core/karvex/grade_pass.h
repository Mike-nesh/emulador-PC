// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

#include "video_core/karvex/present_policy.h"
#include "video_core/vulkan_common/vulkan_memory_allocator.h"
#include "video_core/vulkan_common/vulkan_wrapper.h"

namespace Vulkan {

class Device;
class Scheduler;

class KarvexGradePass {
public:
    explicit KarvexGradePass(const Device& device, MemoryAllocator& allocator, size_t image_count,
                             VkExtent2D extent);
    ~KarvexGradePass();

    void Draw(const Device& device, Scheduler& scheduler, size_t image_index, VkImage* inout_image,
              VkImageView* inout_image_view, const Karvex::GradeParams& params);

    [[nodiscard]] VkExtent2D Extent() const {
        return m_extent;
    }

private:
    void CreateImages(const Device& device);
    void CreateRenderPass(const Device& device);
    void CreateSampler(const Device& device);
    void CreateShaders(const Device& device);
    void CreateDescriptors(const Device& device);
    void CreatePipeline(const Device& device);
    void UpdateDescriptorSet(const Device& device, VkImageView image_view, size_t image_index);
    void UploadImages(Scheduler& scheduler);

    MemoryAllocator& m_allocator;
    const size_t m_image_count;
    const VkExtent2D m_extent;

    vk::DescriptorPool m_descriptor_pool{};
    vk::DescriptorSetLayout m_descriptor_set_layout{};
    vk::PipelineLayout m_pipeline_layout{};
    vk::ShaderModule m_vert_shader{};
    vk::ShaderModule m_frag_shader{};
    vk::Pipeline m_pipeline{};
    vk::RenderPass m_renderpass{};
    vk::Sampler m_sampler{};

    struct Image {
        vk::DescriptorSets descriptor_sets{};
        vk::Image image{};
        vk::ImageView image_view{};
        vk::Framebuffer framebuffer{};
    };
    std::vector<Image> m_images{};
    bool m_images_ready{};
};

} // namespace Vulkan
