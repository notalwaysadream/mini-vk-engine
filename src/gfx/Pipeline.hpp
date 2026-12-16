#pragma once
#include "Shader.hpp"

namespace mve{

struct Pipeline{
    VkPipeline handle = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;  
};

struct PipelineDesc{
    const char* vertPath = nullptr;  
    const char* fragPath = nullptr;  
    VkRenderPass renderPass = VK_NULL_HANDLE;

    VkVertexInputBindingDescription binding{};
    std::vector<VkVertexInputAttributeDescription> attributes{};

    std::vector<VkDescriptorSetLayout> setLayouts{};
    std::vector<VkPushConstantRange> pushConstants{};

    VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;
    VkCullModeFlags cullMode = VK_CULL_MODE_BACK_BIT;
    VkFrontFace frontFace = VK_FRONT_FACE_CLOCKWISE;
    bool depthTest = true;
    bool depthWrite = true;
    bool blend = false; 
};

struct ComputePipelineDesc{
    const char* compPath = nullptr;
    std::vector<VkDescriptorSetLayout> setLayouts{};
    std::vector<VkPushConstantRange> pushConstants{};
};

Pipeline createPipeline(Context& ctx, PipelineDesc& desc);
inline void bindComputePipeline(VkCommandBuffer cmd, const Pipeline& p) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, p.handle);
}

inline void dispatchCompute(VkCommandBuffer cmd, uint32_t width, uint32_t height, uint32_t localX = 8, uint32_t localY = 8) {
    uint32_t groupsX = (width + localX - 1) / localX;
    uint32_t groupsY = (height + localY - 1) / localY;
    vkCmdDispatch(cmd, groupsX, groupsY, 1);
}

inline void bindComputeDescriptorSet(VkCommandBuffer cmd, const Pipeline& p, uint32_t setIndex, VkDescriptorSet set) {
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, p.layout, setIndex, 1, &set, 0, nullptr);
}

Pipeline createComputePipeline(Context& ctx, ComputePipelineDesc& desc);
void destroyPipeline(Context& ctx, Pipeline& p);

inline void bindPipeline(VkCommandBuffer cmd, const Pipeline& p) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p.handle);
}

inline void bindDescriptorSet(VkCommandBuffer cmd, const Pipeline& p, uint32_t setIndex, VkDescriptorSet set) {
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p.layout, setIndex, 1, &set, 0, nullptr);
}

template <class T>
inline void pushConstants(VkCommandBuffer cmd, const Pipeline& p, VkShaderStageFlags stages, const T& data) {
    vkCmdPushConstants(cmd, p.layout, stages, 0, (uint32_t)sizeof(T), &data);
}
}
