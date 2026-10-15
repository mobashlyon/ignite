#pragma once

#include "vulkan/vulkan.h"

struct RenderingInfo {
    std::vector<VkRenderingAttachmentInfoKHR> color_attachments{};
    VkRenderingAttachmentInfoKHR depth_stencil_attachment{};

    RenderingInfo(int32_t nb_color_attachement);
};