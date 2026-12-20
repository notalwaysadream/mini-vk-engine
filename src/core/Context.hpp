#pragma once

#include "Common.hpp"
#include <optional>
#include <cstring>

namespace mve{

struct Context{
    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE; 
    uint32_t graphicsFamily = 0;
    uint32_t presentFamily = 0;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    VkPhysicalDeviceProperties properties{};
    VkSampleCountFlagBits msaaSamples = VK_SAMPLE_COUNT_1_BIT;
};

struct SwapChainSupportDetails{
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats{};
    std::vector<VkPresentModeKHR> presentModes{};
};

Context createContext(GLFWwindow* window);
void destroyContext(Context& ctx);

SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface);
uint32_t findMemoryType(Context& ctx, uint32_t typeBits, VkMemoryPropertyFlags props);
VkCommandBuffer beginSingleTimeCommands(Context& ctx);
void endSingleTimeCommands(Context& ctx, VkCommandBuffer cmd);
}
