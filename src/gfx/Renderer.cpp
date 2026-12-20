#include "Renderer.hpp"
#include <cstring>

namespace mve{

static Image createDrawImage(Context& ctx, VkExtent2D extent) {
    ImageDesc desc{};
    desc.width = extent.width;
    desc.height = extent.height;
    desc.format = VK_FORMAT_R8G8B8A8_UNORM;
    desc.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    return createImage(ctx, desc);
}

static void resizeDrawImage(Renderer& r) {
    destroyImage(r.ctx, r.drawImage);
    r.drawImage = createDrawImage(r.ctx, r.swapchain.extent);
    writeStorageImage(r.ctx.device, r.drawImageSet, 0, r.drawImage);
}

Renderer createRenderer(Window& window){
    Renderer r{};
    r.window = &window;
    r.ctx = createContext(window.handle);
    r.swapchain = createSwapchain(r.ctx, window); 
    r.drawImage = createDrawImage(r.ctx, r.swapchain.extent);
    r.descriptorPool = createDescriptorPool(r.ctx.device, 1000, {
                                                {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 100},
                                                {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 790},
                                                {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 10},
                                                {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 100}
                                            });
    r.globalLayout = DescriptorLayoutBuilder()
        .add(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT).build(r.ctx.device);
    r.materialLayout = DescriptorLayoutBuilder()
        .add(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).build(r.ctx.device);
    r.drawImageLayout = DescriptorLayoutBuilder()
        .add(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT).build(r.ctx.device);
    r.drawImageSet = allocateDescriptorSet(r.ctx.device, r.descriptorPool, r.drawImageLayout);
    writeStorageImage(r.ctx.device, r.drawImageSet, 0, r.drawImage);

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
    vkDestroyDescriptorSetLayout(r.ctx.device, r.drawImageLayout, nullptr);
    vkDestroyDescriptorSetLayout(r.ctx.device, r.materialLayout, nullptr);
    vkDestroyDescriptorSetLayout(r.ctx.device, r.globalLayout, nullptr);
    vkDestroyDescriptorPool(r.ctx.device, r.descriptorPool, nullptr);
    destroyImage(r.ctx, r.drawImage);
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
        resizeDrawImage(r);
        return VK_NULL_HANDLE;
    }
    if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) fatal("failed to acquire swapchain image");

    VK_CHECK(vkResetFences(device, 1, &f.inFlight));
    VK_CHECK(vkResetCommandBuffer(f.cmd, 0));

    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    VK_CHECK(vkBeginCommandBuffer(f.cmd, &begin));

    if (r.mode == FrameMode::ComputeBlit) {
        mve::transitionImage(f.cmd, r.drawImage.handle, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    }
    return f.cmd;
}

void endFrame(Renderer& r) {
    FrameData& f = r.frames[r.frameIndex];
    VkImage swapImg = r.swapchain.images[r.imageIndex];

    if (r.mode == FrameMode::ComputeBlit) {
        transitionImage(f.cmd, r.drawImage.handle, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        transitionImage(f.cmd, swapImg, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        blitImage(f.cmd, r.drawImage.handle, r.drawImage.extent, swapImg, r.swapchain.extent);
        transitionImage(f.cmd, swapImg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    }
    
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
    resizeDrawImage(r);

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

VkDescriptorSet createMaterialSet(VkDevice& device, VkDescriptorPool descriptorPool, VkDescriptorSetLayout materialLayout , Texture& texture) {
    VkDescriptorSet set = allocateDescriptorSet(device, descriptorPool, materialLayout);
    writeTexture(device, set, 1, texture);
    return set;
}

void bindDrawImage(Renderer& r, VkCommandBuffer cmd, Pipeline& p) {
    bindComputeDescriptorSet(cmd, p, 0, r.drawImageSet);
}


void beginRenderPass(Renderer& r, VkCommandBuffer cmd, glm::vec4 c) {
    VkClearValue clears[2]{};
    clears[0].color = {{c.r, c.g, c.b, c.a}};
    clears[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    info.renderPass = r.swapchain.renderPass;
    info.framebuffer = r.swapchain.framebuffers[r.imageIndex];
    info.renderArea = {{0, 0}, r.swapchain.extent};
    info.clearValueCount = 2;
    info.pClearValues = clears;
    vkCmdBeginRenderPass(cmd, &info, VK_SUBPASS_CONTENTS_INLINE);
}

void endRenderPass(VkCommandBuffer cmd) {
    vkCmdEndRenderPass(cmd);
}

void setViewportScissor(Renderer& r, VkCommandBuffer cmd) {
    VkViewport vp{0.0f, 0.0f, (float)r.swapchain.extent.width, (float)r.swapchain.extent.height, 0.0f, 1.0f};
    VkRect2D sc{{0, 0}, r.swapchain.extent};
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);
}

}
