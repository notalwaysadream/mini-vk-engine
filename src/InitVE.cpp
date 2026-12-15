#include <InitVE.hpp>
#include "Common.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <vector>

#include <glm/fwd.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vulkan/vulkan_core.h>

const uint32_t WIDTH = 1024;
const uint32_t HEIGHT = 768;

const int MAX_FRAMES_IN_FLIGHT = 2;
uint32_t currentFrame = 0;

void createGraphicsPipeline(VulkanContext& ctx) {
    auto binding = Vertex::getBindingDescription();
    auto attrArray = Vertex::getAttributeDescriptions();    

    PipelineDesc desc{};
    desc.vertPath = "shaders/shader.vert.spv";
    desc.fragPath = "shaders/shader.frag.spv";
    desc.renderPass = ctx.swapChain.renderPass;
    desc.binding = binding;
    desc.attributes.assign(attrArray.begin(), attrArray.end());
    desc.setLayouts = {ctx.descriptorSetLayout};
    desc.depthTest = true;
    desc.depthWrite = true;

    ctx.graphicsPipeline = createPipeline(ctx.core, desc);
}

void createQuadMesh(VulkanContext& ctx) {
    if (ctx.vertices.empty()) {
        fatal("vertices vector is empty");
    }
    if (ctx.indices.empty()) {
        fatal("indices vector is empty");
    }
    ctx.quadMesh = createMesh(ctx.core, ctx.vertices, ctx.indices);
}

void createUniformBuffers(VulkanContext& ctx) {
    VkDeviceSize bufferSize = sizeof(UniformBufferObject);
    ctx.uniformBuffers.resize(MAX_FRAMES_IN_FLIGHT);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        ctx.uniformBuffers[i] = createMappedBuffer(ctx.core, bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
    }
}

void createCommandBuffers(VulkanContext& ctx) {
    ctx.commandBuffer.resize(MAX_FRAMES_IN_FLIGHT);
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = ctx.core.commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = static_cast<uint32_t>(ctx.commandBuffer.size());

    VK_CHECK(vkAllocateCommandBuffers(ctx.core.device, &allocInfo, ctx.commandBuffer.data()));
}

void recordCommandBuffer(VulkanContext& ctx, VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = 0;
    beginInfo.pInheritanceInfo = nullptr;

    VK_CHECK(vkBeginCommandBuffer(commandBuffer, &beginInfo));

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = ctx.swapChain.renderPass;
    renderPassInfo.framebuffer = ctx.swapChain.framebuffers[imageIndex];
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = ctx.swapChain.extent;

    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
    clearValues[1].depthStencil = {1.0f, 0};
    renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(ctx.swapChain.extent.width);
    viewport.height = static_cast<float>(ctx.swapChain.extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = ctx.swapChain.extent;
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
    bindPipeline(commandBuffer, ctx.graphicsPipeline);
    bindDescriptorSet(commandBuffer, ctx.graphicsPipeline, 0, ctx.descriptorSets[currentFrame]);

    drawMesh(commandBuffer, ctx.quadMesh);

    vkCmdEndRenderPass(commandBuffer);
    VK_CHECK(vkEndCommandBuffer(commandBuffer));
}

void createSyncObjects(VulkanContext& ctx) {
    ctx.imageAvailableSemaphore.resize(MAX_FRAMES_IN_FLIGHT);
    ctx.inFlightFence.resize(MAX_FRAMES_IN_FLIGHT);

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        VK_CHECK(vkCreateSemaphore(ctx.core.device, &semaphoreInfo, nullptr, &ctx.imageAvailableSemaphore[i]));
        VK_CHECK(vkCreateFence(ctx.core.device, &fenceInfo, nullptr, &ctx.inFlightFence[i]));
    }
}

void updateUniformBuffer(VulkanContext& ctx, int32_t currentImage) {
    static auto startTime = std::chrono::high_resolution_clock::now();

    auto currentTime = std::chrono::high_resolution_clock::now();
    float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

    UniformBufferObject ubo{};
    ubo.model = glm::rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    ubo.proj = glm::perspective(glm::radians(45.0f),
                              ctx.swapChain.extent.width / static_cast<float>(ctx.swapChain.extent.height),
                              0.1f, 10.0f);
    ubo.proj[1][1] *= -1;

    std::memcpy(ctx.uniformBuffers[currentImage].mapped, &ubo, sizeof(ubo));
}

void initVulkan(VulkanContext& ctx) {
    initWindow(ctx.window, WIDTH, HEIGHT, "Vulkan Quad");
    ctx.core = createContext(ctx.window.handle);
    ctx.swapChain = createSwapchain(ctx.core, ctx.window);

    ctx.descriptorSetLayout = DescriptorLayoutBuilder{}
        .add(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
        .add(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
        .build(ctx.core.device);

    createGraphicsPipeline(ctx);

    ctx.texture = loadTexture(ctx.core, "textures/texture.jpg", VK_FILTER_LINEAR);

    createQuadMesh(ctx);
    createUniformBuffers(ctx);

    const auto frameCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);
    std::vector<VkDescriptorPoolSize> poolSizes = {
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, frameCount},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, frameCount},
    };
    ctx.descriptorPool = createDescriptorPool(ctx.core.device, frameCount, poolSizes);

    ctx.descriptorSets.resize(MAX_FRAMES_IN_FLIGHT);
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        ctx.descriptorSets[i] = allocateDescriptorSet(ctx.core.device, ctx.descriptorPool, ctx.descriptorSetLayout);
        writeUniformBuffer(ctx.core.device, ctx.descriptorSets[i], 0, ctx.uniformBuffers[i]);
        writeTexture(ctx.core.device, ctx.descriptorSets[i], 1, ctx.texture);
    }

    createCommandBuffers(ctx);
    createSyncObjects(ctx);
}

void drawFrame(VulkanContext& ctx) {
    vkWaitForFences(ctx.core.device, 1, &ctx.inFlightFence[currentFrame], VK_TRUE, UINT64_MAX);

    uint32_t imageIndex = 0;
    VkResult result = vkAcquireNextImageKHR(ctx.core.device, ctx.swapChain.handle, UINT64_MAX,
                                            ctx.imageAvailableSemaphore[currentFrame], VK_NULL_HANDLE, &imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchain(ctx.core, ctx.window, ctx.swapChain);
        return;
    } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        fatal("failed to acquire swap chain image");
    }

    updateUniformBuffer(ctx, static_cast<int32_t>(currentFrame));

    vkResetFences(ctx.core.device, 1, &ctx.inFlightFence[currentFrame]);

    vkResetCommandBuffer(ctx.commandBuffer[currentFrame], 0);
    recordCommandBuffer(ctx, ctx.commandBuffer[currentFrame], imageIndex);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore waitSemaphores[] = {ctx.imageAvailableSemaphore[currentFrame]};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &ctx.commandBuffer[currentFrame];

    VkSemaphore signalSemaphores[] = {ctx.swapChain.renderFinished[imageIndex]};
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    VK_CHECK(vkQueueSubmit(ctx.core.graphicsQueue, 1, &submitInfo, ctx.inFlightFence[currentFrame]));

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;

    VkSwapchainKHR swapChains[] = {ctx.swapChain.handle};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;
    presentInfo.pImageIndices = &imageIndex;
    presentInfo.pResults = nullptr;

    result = vkQueuePresentKHR(ctx.core.presentQueue, &presentInfo);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || ctx.window.resized) {
        ctx.window.resized = false;
        recreateSwapchain(ctx.core, ctx.window, ctx.swapChain);
    } else if (result != VK_SUCCESS) {
        VK_CHECK(result);
    }

    currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void cleanUp(VulkanContext& ctx) {
    vkDeviceWaitIdle(ctx.core.device);
    destroySwapchain(ctx.core, ctx.swapChain);

    destroyTexture(ctx.core, ctx.texture);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        destroyBuffer(ctx.core, ctx.uniformBuffers[i]);
    }

    if (ctx.descriptorPool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(ctx.core.device, ctx.descriptorPool, nullptr);
        ctx.descriptorPool = VK_NULL_HANDLE;
    }
    ctx.descriptorSets.clear();

    if (ctx.descriptorSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(ctx.core.device, ctx.descriptorSetLayout, nullptr);
        ctx.descriptorSetLayout = VK_NULL_HANDLE;
    }

    destroyMesh(ctx.core, ctx.quadMesh);
    destroyPipeline(ctx.core, ctx.graphicsPipeline);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroySemaphore(ctx.core.device, ctx.imageAvailableSemaphore[i], nullptr);
        vkDestroyFence(ctx.core.device, ctx.inFlightFence[i], nullptr);
    }

    destroyContext(ctx.core);
    destroyWindow(ctx.window);
}
