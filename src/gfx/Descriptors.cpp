#include "Descriptors.hpp"

namespace mve{

VkDescriptorPool createDescriptorPool(VkDevice device, uint32_t maxSets, const std::vector<VkDescriptorPoolSize>& sizes){
    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.maxSets = maxSets;
    poolInfo.poolSizeCount = (uint32_t)sizes.size();
    poolInfo.pPoolSizes = sizes.data();

    VkDescriptorPool pool = VK_NULL_HANDLE;
    VK_CHECK(vkCreateDescriptorPool(device, &poolInfo, nullptr, &pool));
    return pool;
}

VkDescriptorSet allocateDescriptorSet(VkDevice device, VkDescriptorPool pool, VkDescriptorSetLayout layout){
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &layout;

    VkDescriptorSet set = VK_NULL_HANDLE;
    VK_CHECK(vkAllocateDescriptorSets(device, &allocInfo, &set));
    return set;
}

void writeUniformBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, const Buffer& buffer){
    VkDescriptorBufferInfo bufInfo{buffer.handle, 0, buffer.size};
    VkWriteDescriptorSet w{};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = set;
    w.dstBinding = binding;
    w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    w.descriptorCount = 1;
    w.pBufferInfo = &bufInfo;
    vkUpdateDescriptorSets(device, 1, &w, 0, nullptr);
}

void writeTexture(VkDevice device, VkDescriptorSet set, uint32_t binding, const Texture& tex){
    VkDescriptorImageInfo imgInfo{tex.sampler, tex.image.view,
    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = set;
    w.dstBinding = binding;
    w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    w.descriptorCount = 1;
    w.pImageInfo = &imgInfo;
    vkUpdateDescriptorSets(device, 1, &w, 0, nullptr);
}

void writeStorageBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, const Buffer& buffer) {
    VkDescriptorBufferInfo bufInfo{buffer.handle, 0, buffer.size};
    VkWriteDescriptorSet w{};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = set;
    w.dstBinding = binding;
    w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    w.descriptorCount = 1;
    w.pBufferInfo = &bufInfo;
    vkUpdateDescriptorSets(device, 1, &w, 0, nullptr);
}

void writeStorageImage(VkDevice device, VkDescriptorSet set, uint32_t binding, const Image& image) {
    VkDescriptorImageInfo imgInfo{VK_NULL_HANDLE, image.view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSet w{};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = set;
    w.dstBinding = binding;
    w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    w.descriptorCount = 1;
    w.pImageInfo = &imgInfo;
    vkUpdateDescriptorSets(device, 1, &w, 0, nullptr);
}

}
