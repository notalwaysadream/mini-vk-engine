#pragma once
#include "Buffer.hpp"

namespace mve {

struct Image {
    VkImage handle = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkExtent2D extent{};
    uint32_t mipLevels = 1;
};

struct ImageDesc {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t mipLevels = 1;
    VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;
    VkImageUsageFlags usage = 0;
    VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
};

Image createImage(Context& ctx, ImageDesc& desc);
void destroyImage(Context& ctx, Image& image);

void transitionImageLayout(Context& ctx, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout, uint32_t mipLevels = 1);
void copyBufferToImage(Context& ctx, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
void generateMipmaps(Context& ctx, VkImage image, VkFormat format, int32_t texWidth, int32_t texHeight, uint32_t mipLevels);

struct Texture {
    Image image;
    VkSampler sampler = VK_NULL_HANDLE;
};

Texture loadTexture(Context& ctx, const char* path, VkFilter filter = VK_FILTER_LINEAR);
void destroyTexture(Context& ctx, Texture& texture);

void transitionImage(VkCommandBuffer cmd, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout, uint32_t mipLevels = 1);
void blitImage(VkCommandBuffer cmd, VkImage src, VkExtent2D srcSize, VkImage dst, VkExtent2D dstSize, uint32_t srcMip = 0, uint32_t dstMip = 0);

}
