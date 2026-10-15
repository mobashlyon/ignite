#include "RenderingInfo.h"

RenderingInfo::RenderingInfo(int32_t nb_color_attachement){
    for(int32_t i = 0; i < nb_color_attachement; ++i){
        color_attachments.push_back({
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR,
            .imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL_KHR,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue.color = {0, 0, 0, 0}
        });
    }

    depth_stencil_attachment = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue.color = {0, 0, 0, 0},
        .clearValue.depthStencil.depth = 1.0f,
        .clearValue.depthStencil.stencil = 0
    };
}