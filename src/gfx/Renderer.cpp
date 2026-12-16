#include "Renderer.hpp"
#include <cstring>

namespace mve{

Renderer createRenderer(Window& window){
    Renderer r{};
    r.window = &window;
    r.ctx = createContext(window.handle);
    r.swapchain = createSwapchain(r.ctx, window); 
    r.descriptorPool = createDescriptorPool(r.ctx.device, 1000, {
                                                {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 100},
                                                {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 900}
                                            });
    r.globalLayout = DescriptorLayoutBuilder()
        .add(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT).build(r.ctx.device);
    r.materialLayout = DescriptorLayoutBuilder()
        .add(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).build(r.ctx.device);

    VkCommandBufferAllocateInfo cb{};
    cb.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cb.commandPool = r.ctx.commandPool;
    cb.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cb.commandBufferCount = 1;

    VkSemaphoreCreateInfo sem{};
    sem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fence{};
    fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for(FrameData& f : r.frames){
        VK_CHECK(vkAllocateCommandBuffers(r.ctx.device, &cb, &f.cmd));
        VK_CHECK(vkCreateSemaphore(r.ctx.device, &sem, nullptr, &f.imageAvailable));
        VK_CHECK(vkCreateFence(r.ctx.device, &fence, nullptr, &f.inFlight));
        f.cameraBuffer = createMappedBuffer(r.ctx, sizeof(CameraUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        f.globalSet = allocateDescriptorSet(r.ctx.device, r.descriptorPool, r.globalLayout);
        writeUniformBuffer(r.ctx.device, f.globalSet, 0, f.cameraBuffer);
    }

    return r;
}

void destroyRenderer(Renderer& r){
    vkDeviceWaitIdle(r.ctx.device);
    for (FrameData& f : r.frames){
        vkDestroyFence(r.ctx.device, f.inFlight, nullptr);
        vkDestroySemaphore(r.ctx.device, f.imageAvailable, nullptr);
        destroyBuffer(r.ctx, f.cameraBuffer);
    }
    vkDestroyDescriptorSetLayout(r.ctx.device, r.materialLayout, nullptr);
    vkDestroyDescriptorSetLayout(r.ctx.device, r.globalLayout, nullptr);
    vkDestroyDescriptorPool(r.ctx.device, r.descriptorPool, nullptr);
    destroySwapchain(r.ctx, r.swapchain);
    destroyContext(r.ctx);
    r = {};
}


VkCommandBuffer beginFrame(Renderer& r){
    FrameData& f = r.frames[r.frameIndex];
    VkDevice device = r.ctx.device;

    VK_CHECK(vkWaitForFences(device, 1, &f.inFlight, VK_TRUE, UINT64_MAX));

    VkResult res = vkAcquireNextImageKHR(device, r.swapchain.handle, UINT64_MAX, f.imageAvailable, VK_NULL_HANDLE, &r.imageIndex);
    if (res == VK_ERROR_OUT_OF_DATE_KHR){
        recreateSwapchain(r.ctx, *r.window, r.swapchain);
        return VK_NULL_HANDLE;
    }
    if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) fatal("failed to acquire swapchain image");

    VK_CHECK(vkResetFences(device, 1, &f.inFlight));
    VK_CHECK(vkResetCommandBuffer(f.cmd, 0));

    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    VK_CHECK(vkBeginCommandBuffer(f.cmd, &begin));

    VkClearValue clears[2]{};
    clears[0].color = {{0.529f, 0.808f, 0.922f, 1.0f}};
    clears[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass.renderPass = r.swapchain.renderPass;
    pass.framebuffer = r.swapchain.framebuffers[r.imageIndex];
    pass.renderArea.extent = r.swapchain.extent;
    pass.clearValueCount = 2;
    pass.pClearValues = clears;
    vkCmdBeginRenderPass(f.cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport vp{0.0f, 0.0f, (float)r.swapchain.extent.width, (float)r.swapchain.extent.height, 0.0f, 1.0f};
    VkRect2D sc{{0, 0}, r.swapchain.extent};
    vkCmdSetViewport(f.cmd, 0, 1, &vp);
    vkCmdSetScissor(f.cmd, 0, 1, &sc);
    return f.cmd;
}

void endFrame(Renderer& r) {
    FrameData& f = r.frames[r.frameIndex];
    vkCmdEndRenderPass(f.cmd);
    VK_CHECK(vkEndCommandBuffer(f.cmd));

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSemaphore renderDone = r.swapchain.renderFinished[r.imageIndex];

    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &f.imageAvailable;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &f.cmd;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &renderDone;
    VK_CHECK(vkQueueSubmit(r.ctx.graphicsQueue, 1, &submit, f.inFlight));

    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &renderDone;
    present.swapchainCount = 1;
    present.pSwapchains = &r.swapchain.handle;
    present.pImageIndices = &r.imageIndex;
    VkResult res = vkQueuePresentKHR(r.ctx.presentQueue, &present);

    if (res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR || r.window->resized) {
    r.window->resized = false;
    recreateSwapchain(r.ctx, *r.window, r.swapchain);
    } else if (res != VK_SUCCESS) {
    fatal("failed to present");
    }
    r.frameIndex = (r.frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}

void setCamera(Renderer& r, CameraUBO& camera) {
    std::memcpy(r.frames[r.frameIndex].cameraBuffer.mapped, &camera, sizeof(camera));
}

void bindGlobals(Renderer& r, VkCommandBuffer cmd, Pipeline& p) {
    bindDescriptorSet(cmd, p, 0, r.frames[r.frameIndex].globalSet);
}

VkDescriptorSet createMaterialSet(Renderer& r, Texture& texture) {
    VkDescriptorSet set = allocateDescriptorSet(r.ctx.device, r.descriptorPool, r.materialLayout);
    writeTexture(r.ctx.device, set, 1, texture);
    return set;
}
}
