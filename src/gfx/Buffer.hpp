#pragma once

#include "core/Context.hpp"

namespace mve{

struct Buffer{
    VkBuffer handle = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
    void* mapped = nullptr;  
};

Buffer createBuffer(Context& ctx, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags props);
Buffer createMappedBuffer(Context& ctx, VkDeviceSize size, VkBufferUsageFlags usage);
Buffer createDeviceLocalBuffer(Context& ctx, const void* data, VkDeviceSize size, VkBufferUsageFlags usage);

void copyBuffer(Context& ctx, VkBuffer src, VkBuffer dst, VkDeviceSize size);
void destroyBuffer(Context& ctx, Buffer& buffer);
void bufferBarrier(VkCommandBuffer cmd, VkBuffer buffer,
                          VkPipelineStageFlags srcStage, VkAccessFlags srcAccess,
                          VkPipelineStageFlags dstStage, VkAccessFlags dstAccess,
                          VkDeviceSize offset = 0, VkDeviceSize size = VK_WHOLE_SIZE);
}
