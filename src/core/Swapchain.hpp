#pragma once
#include "Context.hpp"
#include "Window.hpp"
#include "gfx/Image.hpp"
#include <algorithm>

namespace mve{

struct Swapchain{
    // created only once and survies resizes
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkFormat depthFormat = VK_FORMAT_UNDEFINED;

    // rebuilt on every resize
    VkSwapchainKHR handle = VK_NULL_HANDLE;
    VkExtent2D extent{};
    // owned by swapchain
    std::vector<VkImage> images{};
    std::vector<VkImageView> views{};
    Image color{};
    Image depth{};
    std::vector<VkFramebuffer> framebuffers{};
    // once per swapchain image
    std::vector<VkSemaphore> renderFinished{};
};

Swapchain createSwapchain(Context& ctx, Window& window);
void recreateSwapchain(Context& ctx, Window& window, Swapchain& sc);
void destroySwapchain(Context& ctx, Swapchain& sc);
}
