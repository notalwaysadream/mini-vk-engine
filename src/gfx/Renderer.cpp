#include "Renderer.hpp"
#include <cstring>

namespace mve{

static Image createDrawImage(Context& ctx, VkExtent2D extent) {
    ImageDesc desc{};
    desc.width = extent.width;
    desc.height = extent.height;
    desc.format = VK_FORMAT_R8G8B8A8_UNORM;
    desc.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    return createImage(ctx, desc);
}

static void memoryBarrier(VkCommandBuffer cmd, VkPipelineStageFlags srcStage, VkAccessFlags srcAccess,
                          VkPipelineStageFlags dstStage, VkAccessFlags dstAccess) {
    VkMemoryBarrier b{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 1, &b, 0, nullptr, 0, nullptr);
}

static void writeScreenSet(Renderer& r) {
    VkDescriptorImageInfo info{r.screenSampler, r.drawImage.view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = r.screenSet;
    w.dstBinding = 0;
    w.descriptorCount = 1;
    w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    w.pImageInfo = &info;
    vkUpdateDescriptorSets(r.ctx.device, 1, &w, 0, nullptr);
}

static void createHybridResources(Renderer& r) {
    VkSamplerCreateInfo s{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    s.addressModeU = s.addressModeV = s.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VK_CHECK(vkCreateSampler(r.ctx.device, &s, nullptr, &r.screenSampler));

    r.screenLayout = DescriptorLayoutBuilder()
        .add(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).build(r.ctx.device);
    r.screenSet = allocateDescriptorSet(r.ctx.device, r.descriptorPool, r.screenLayout);
    writeScreenSet(r);

    PipelineDesc d{};
    d.vertPath = "shaders/fullscreen.vert.spv";
    d.fragPath = "shaders/fullscreen.frag.spv";
    d.renderPass = r.swapchain.renderPass;
    d.setLayouts = {r.screenLayout};
    d.cullMode = VK_CULL_MODE_NONE;
    d.depthTest = false;
    d.depthWrite = false;
    r.screenPipeline = createPipeline(r.ctx, d);
}

static void resizeDrawImage(Renderer& r) {
    destroyImage(r.ctx, r.drawImage);
    r.drawImage = createDrawImage(r.ctx, r.swapchain.extent);
    writeStorageImage(r.ctx.device, r.drawImageSet, 0, r.drawImage);
    if (r.screenSet) writeScreenSet(r);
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
    if (r.screenSampler) {
        destroyPipeline(r.ctx, r.screenPipeline);
        vkDestroyDescriptorSetLayout(r.ctx.device, r.screenLayout, nullptr);
        vkDestroySampler(r.ctx.device, r.screenSampler, nullptr);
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

    r.screenWritten = false;
    r.passDone = false;
    if (r.mode == FrameMode::Hybrid) {
        if (!r.screenSampler) createHybridResources(r);
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        b.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = r.drawImage.handle;
        b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdPipelineBarrier(f.cmd, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                             0, 0, nullptr, 0, nullptr, 1, &b);
    }
    return f.cmd;
}

void endFrame(Renderer& r) {
    FrameData& f = r.frames[r.frameIndex];
    VkImage swapImg = r.swapchain.images[r.imageIndex];

    if (r.mode == FrameMode::Hybrid && !r.passDone) {
        beginRenderPass(r, f.cmd);
        endRenderPass(f.cmd);
    }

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

VkDescriptorSet createMaterialSet(VkDevice& device, VkDescriptorPool descriptorPool, VkDescriptorSetLayout materialLayout, Texture& texture) {
    VkDescriptorSet set = allocateDescriptorSet(device, descriptorPool, materialLayout);
    writeTexture(device, set, 1, texture);
    return set;
}

void bindDrawImage(Renderer& r, VkCommandBuffer cmd, Pipeline& p) {
    bindComputeDescriptorSet(cmd, p, 0, r.drawImageSet);
}


void beginRenderPass(Renderer& r, VkCommandBuffer cmd, glm::vec4 c) {
    const bool background = r.mode == FrameMode::Hybrid && r.screenWritten;
    if (background) {
        memoryBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
    }
    r.passDone = true;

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

    if (r.mode == FrameMode::Hybrid) setViewportScissor(r, cmd);
    if (background) {
        bindPipeline(cmd, r.screenPipeline);
        bindDescriptorSet(cmd, r.screenPipeline, 0, r.screenSet);
        vkCmdDraw(cmd, 3, 1, 0, 0);
    }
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


ComputeTask createComputeTask(Renderer& r, const char* spvPath,
                              std::vector<VkDescriptorSetLayout> setLayouts, uint32_t pushSize) {
    ComputePipelineDesc d{};
    d.compPath = spvPath;
    d.setLayouts = std::move(setLayouts);
    if (pushSize) d.pushConstants = {{VK_SHADER_STAGE_COMPUTE_BIT, 0, pushSize}};

    ComputeTask t{};
    t.pipeline = createComputePipeline(r.ctx, d);
    t.pushSize = pushSize;
    return t;
}

ComputeTask createScreenTask(Renderer& r, const char* spvPath,
                             std::vector<VkDescriptorSetLayout> setLayouts, uint32_t pushSize) {
    setLayouts.insert(setLayouts.begin(), r.drawImageLayout);
    return createComputeTask(r, spvPath, std::move(setLayouts), pushSize);
}

void destroyComputeTask(Renderer& r, ComputeTask& task) {
    destroyPipeline(r.ctx, task.pipeline);
    task = {};
}

static void recordTask(VkCommandBuffer cmd, const ComputeTask& t, uint32_t firstSet,
                       glm::uvec3 groups, const void* push) {
    const VkPipelineStageFlags readers =
        VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_VERTEX_INPUT_BIT |
        VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT |
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;

    memoryBarrier(cmd, readers, VK_ACCESS_SHADER_WRITE_BIT,
                  VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);

    bindComputePipeline(cmd, t.pipeline);
    for (uint32_t i = 0; i < t.sets.size(); i++) {
        bindComputeDescriptorSet(cmd, t.pipeline, firstSet + i, t.sets[i]);
    }
    if (t.pushSize && push) {
        vkCmdPushConstants(cmd, t.pipeline.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, t.pushSize, push);
    }
    vkCmdDispatch(cmd, groups.x, groups.y, groups.z);

    memoryBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT, readers,
                  VK_ACCESS_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT |
                  VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);
}

void runCompute(VkCommandBuffer cmd, const ComputeTask& task, const void* push) {
    recordTask(cmd, task, 0, task.groups, push);
}

void drawBackground(Renderer& r, VkCommandBuffer cmd, const ComputeTask& task, const void* push) {
    bindComputeDescriptorSet(cmd, task.pipeline, 0, r.drawImageSet);
    glm::uvec3 groups{(r.drawImage.extent.width + 7) / 8, (r.drawImage.extent.height + 7) / 8, 1};
    recordTask(cmd, task, 1, groups, push);
    r.screenWritten = true;
}

Buffer createStorageBuffer(Renderer& r, VkDeviceSize size) {
    return createBuffer(r.ctx, size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
}

StorageSet createStorageSet(Renderer& r, const std::vector<const Buffer*>& buffers) {
    DescriptorLayoutBuilder builder;
    for (uint32_t i = 0; i < buffers.size(); i++) {
        builder.add(i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT);
    }
    StorageSet s{};
    s.layout = builder.build(r.ctx.device);
    s.set = allocateDescriptorSet(r.ctx.device, r.descriptorPool, s.layout);
    for (uint32_t i = 0; i < buffers.size(); i++) writeStorageBuffer(r.ctx.device, s.set, i, *buffers[i]);
    return s;
}

void destroyStorageSet(Renderer& r, StorageSet& s) {
    vkDestroyDescriptorSetLayout(r.ctx.device, s.layout, nullptr);
    s = {};
}

}
