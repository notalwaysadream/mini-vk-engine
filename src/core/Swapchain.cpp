#include "Swapchain.hpp"
#include <iostream>

namespace mve {

static VkExtent2D chooseSwapExtent(GLFWwindow* window, const VkSurfaceCapabilitiesKHR& capabilities) {
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
        return capabilities.currentExtent;
    }

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);

    VkExtent2D actualExtent = {
        static_cast<uint32_t>(width),
        static_cast<uint32_t>(height)
    };

    actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

    return actualExtent;
}

static VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes) {
    for (const auto& availablePresentMode : availablePresentModes) {
        if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
            std::cout << "Mode : MAILBOX" << std::endl;
            return VK_PRESENT_MODE_MAILBOX_KHR;
        }
    }
    std::cout << "Mode : V-SYNC" << std::endl;
    return VK_PRESENT_MODE_FIFO_KHR;
}

static VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) {
    for (const auto& availableFormat : availableFormats) {
        if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
            availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return availableFormat;
        }
    }
    return availableFormats[0];
}

static VkFormat findDepthFormat(Context& ctx) {
    const VkFormat candidates[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
    for (VkFormat f : candidates) {
        VkFormatProperties p{};
        vkGetPhysicalDeviceFormatProperties(ctx.physicalDevice, f, &p);
        if (p.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) return f;
    }

    fatal("no supported depth format");
}

static VkRenderPass createRenderPass(Context& ctx, VkFormat colorFormat, VkFormat depthFormat) {
    VkAttachmentDescription color{};
    color.format = colorFormat;
    color.samples = ctx.msaaSamples;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentDescription depth{};
    depth.format = depthFormat;
    depth.samples = ctx.msaaSamples;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depth.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentDescription colorResolve{};
    colorResolve.format = colorFormat;
    colorResolve.samples = VK_SAMPLE_COUNT_1_BIT;
    colorResolve.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorResolve.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorResolve.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorResolve.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorResolve.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorResolve.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference colorRef{};
    colorRef.attachment = 0;
    colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthRef{};
    depthRef.attachment = 1;
    depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference resolveRef{};
    resolveRef.attachment = 2;
    resolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    dep.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = &depthRef;
    subpass.pResolveAttachments = &resolveRef;

    VkAttachmentDescription attachments[] = {color, depth, colorResolve};
    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = 3;
    info.pAttachments = attachments;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = 1;
    info.pDependencies = &dep;

    VkRenderPass pass = VK_NULL_HANDLE;
    VK_CHECK(vkCreateRenderPass(ctx.device, &info, nullptr, &pass));

    return pass;
}

static void buildSwapchain(Context& ctx, Window& window, Swapchain& sc) {
    SwapChainSupportDetails support = querySwapChainSupport(ctx.physicalDevice, ctx.surface);

    VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(support.formats);
    VkPresentModeKHR presentMode = chooseSwapPresentMode(support.presentModes);
    sc.extent = chooseSwapExtent(window.handle, support.capabilities);
    sc.format = surfaceFormat.format;

    uint32_t imageCount = support.capabilities.minImageCount + 1;
    if (support.capabilities.maxImageCount > 0 && imageCount > support.capabilities.maxImageCount) {
        imageCount = support.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = ctx.surface;
    info.minImageCount = imageCount;
    info.imageFormat = surfaceFormat.format;
    info.imageColorSpace = surfaceFormat.colorSpace;
    info.imageExtent = sc.extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

    uint32_t families[] = {ctx.graphicsFamily, ctx.presentFamily};

    if (ctx.graphicsFamily != ctx.presentFamily) {
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices = families;
    } else {
        info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        info.queueFamilyIndexCount = 0;
        info.pQueueFamilyIndices = nullptr;
    }
    info.preTransform = support.capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = presentMode;
    info.clipped = VK_TRUE;
    info.oldSwapchain = VK_NULL_HANDLE;
    VK_CHECK(vkCreateSwapchainKHR(ctx.device, &info, nullptr, &sc.handle));

    uint32_t n = 0;
    vkGetSwapchainImagesKHR(ctx.device, sc.handle, &n, nullptr);
    sc.images.resize(n);
    vkGetSwapchainImagesKHR(ctx.device, sc.handle, &n, sc.images.data());

    sc.views.resize(n);
    for (uint32_t i = 0; i < n; i++) {
        VkImageViewCreateInfo v{};
        v.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        v.image = sc.images[i];
        v.viewType = VK_IMAGE_VIEW_TYPE_2D;
        v.format = sc.format;
        v.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VK_CHECK(vkCreateImageView(ctx.device, &v, nullptr, &sc.views[i]));
    }

    ImageDesc c{};
    c.width = sc.extent.width;
    c.height = sc.extent.height;
    c.format = sc.format;
    c.samples = ctx.msaaSamples;
    c.usage = VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    c.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    sc.color = createImage(ctx, c);

    ImageDesc d{};
    d.width = sc.extent.width;
    d.height = sc.extent.height;
    d.format = sc.depthFormat;
    d.samples = ctx.msaaSamples;
    d.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    d.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
    sc.depth = createImage(ctx, d);
}

void buildFramebuffers(Context& ctx, Swapchain& sc) {
    size_t n = sc.views.size();
    sc.framebuffers.resize(n);
    sc.renderFinished.resize(n);

    for (size_t i = 0; i < n; i++) {
        VkImageView attachments[] = {sc.color.view, sc.depth.view, sc.views[i]};
        VkFramebufferCreateInfo f{};
        f.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        f.renderPass = sc.renderPass;
        f.attachmentCount = 3;
        f.pAttachments = attachments;
        f.width = sc.extent.width;
        f.height = sc.extent.height;
        f.layers = 1;
        VK_CHECK(vkCreateFramebuffer(ctx.device, &f, nullptr, &sc.framebuffers[i]));

        VkSemaphoreCreateInfo s{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VK_CHECK(vkCreateSemaphore(ctx.device, &s, nullptr, &sc.renderFinished[i]));
    }
}

static void destroySizeDependent(Context& ctx, Swapchain& sc) {
    for (auto s : sc.renderFinished) vkDestroySemaphore(ctx.device, s, nullptr);
    for (auto f : sc.framebuffers) vkDestroyFramebuffer(ctx.device, f, nullptr);
    destroyImage(ctx, sc.color);
    destroyImage(ctx, sc.depth);
    for (auto v : sc.views) vkDestroyImageView(ctx.device, v, nullptr);
    vkDestroySwapchainKHR(ctx.device, sc.handle, nullptr);
    sc.renderFinished.clear(); sc.framebuffers.clear(); sc.views.clear(); sc.images.clear();
    sc.handle = VK_NULL_HANDLE;
}

Swapchain createSwapchain(Context& ctx, Window& window) {
    Swapchain sc{};
    sc.depthFormat = findDepthFormat(ctx);
    buildSwapchain(ctx, window, sc);
    sc.renderPass = createRenderPass(ctx, sc.format, sc.depthFormat);
    buildFramebuffers(ctx, sc);
    return sc;
}

void recreateSwapchain(Context& ctx, Window& window, Swapchain& sc) {
    int w = 0, h = 0;
    glfwGetFramebufferSize(window.handle, &w, &h);
    while (w == 0 || h == 0) {
        glfwGetFramebufferSize(window.handle, &w, &h);
        glfwWaitEvents();
    }
    vkDeviceWaitIdle(ctx.device);
    destroySizeDependent(ctx, sc);
    buildSwapchain(ctx, window, sc);
    buildFramebuffers(ctx, sc);
}

void destroySwapchain(Context& ctx, Swapchain& sc) {
    destroySizeDependent(ctx, sc);
    vkDestroyRenderPass(ctx.device, sc.renderPass, nullptr);
    sc = {};
}

}
