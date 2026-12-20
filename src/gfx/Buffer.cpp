#include "Buffer.hpp"
#include <cstring>

namespace mve{

Buffer createBuffer(Context& ctx, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags props){
    Buffer b{};
    b.size = size;

    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VK_CHECK(vkCreateBuffer(ctx.device, &info, nullptr, &b.handle));

    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(ctx.device, b.handle, &req);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = req.size;
    allocInfo.memoryTypeIndex = findMemoryType(ctx, req.memoryTypeBits, props);

    VK_CHECK(vkAllocateMemory(ctx.device, &allocInfo, nullptr, &b.memory));
    VK_CHECK(vkBindBufferMemory(ctx.device, b.handle, b.memory, 0));

    return b;
}

Buffer createMappedBuffer(Context& ctx, VkDeviceSize size, VkBufferUsageFlags usage){
    Buffer b = mve::createBuffer(ctx, size, usage, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VK_CHECK(vkMapMemory(ctx.device, b.memory, 0, size, 0, &b.mapped));
    return b;
}

void copyBuffer(Context& ctx, VkBuffer src, VkBuffer dst, VkDeviceSize size){
    VkCommandBuffer cmd = beginSingleTimeCommands(ctx);
    VkBufferCopy region{};
    region.size = size;
    vkCmdCopyBuffer(cmd, src, dst, 1, &region);
    endSingleTimeCommands(ctx, cmd);
}

Buffer createDeviceLocalBuffer(Context& ctx, const void* data, VkDeviceSize size, VkBufferUsageFlags usage){
    Buffer staging = mve::createMappedBuffer(ctx, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    std::memcpy(staging.mapped, data, (size_t)size);

    Buffer gpu = mve::createBuffer(ctx, size, usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    mve::copyBuffer(ctx, staging.handle, gpu.handle, size);

    destroyBuffer(ctx, staging);
    return gpu;
}

void destroyBuffer(Context& ctx, Buffer& b) {
    if (b.mapped) vkUnmapMemory(ctx.device, b.memory);
    vkDestroyBuffer(ctx.device, b.handle, nullptr);
    vkFreeMemory(ctx.device, b.memory, nullptr);
    b = {};
}

void bufferBarrier(VkCommandBuffer cmd, VkBuffer buffer,
                          VkPipelineStageFlags srcStage, VkAccessFlags srcAccess,
                          VkPipelineStageFlags dstStage, VkAccessFlags dstAccess,
                          VkDeviceSize offset, VkDeviceSize size){
    VkBufferMemoryBarrier b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.buffer = buffer;
    b.offset = offset;
    b.size = size;
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 1, &b, 0, nullptr);
}

}
