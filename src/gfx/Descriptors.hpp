#pragma once
#include "Image.hpp"

namespace mve{

struct DescriptorLayoutBuilder{
    std::vector<VkDescriptorSetLayoutBinding> bindings{};  

    DescriptorLayoutBuilder& add(uint32_t binding, VkDescriptorType type, VkShaderStageFlags stages){
        VkDescriptorSetLayoutBinding b{};
        b.binding = binding;
        b.descriptorType = type;
        b.descriptorCount = 1;
        b.stageFlags = stages;
        bindings.push_back(b);
        return *this; 
    }

    VkDescriptorSetLayout build(VkDevice device) const {
        VkDescriptorSetLayoutCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        info.bindingCount = (uint32_t)bindings.size();
        info.pBindings = bindings.data();
        VkDescriptorSetLayout layout = VK_NULL_HANDLE;
        VK_CHECK(vkCreateDescriptorSetLayout(device, &info, nullptr, &layout));
        return layout;
    }
};

VkDescriptorPool createDescriptorPool(VkDevice device, uint32_t maxSets, const std::vector<VkDescriptorPoolSize>& sizes);
VkDescriptorSet allocateDescriptorSet(VkDevice device, VkDescriptorPool pool, VkDescriptorSetLayout layout);

void writeUniformBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, const Buffer& buffer);
void writeTexture(VkDevice device, VkDescriptorSet set, uint32_t binding, const Texture& texture);

void writeStorageBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, const Buffer& buffer);
void writeStorageImage(VkDevice device, VkDescriptorSet set, uint32_t binding, const Image& image);

}
