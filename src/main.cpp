#include "core/Window.hpp"
#include "gfx/Renderer.hpp"
#include "game/camera/Camera.hpp"

#include <chrono>

int main() {
    mve::Window window;
    mve::initWindow(window, 1024, 768, "MINI-VULKAN-ENGINE");
    mve::Renderer r = mve::createRenderer(window);

    VkDescriptorSetLayout computeLayout = mve::DescriptorLayoutBuilder()
        .add(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
        .build(r.ctx.device);

    VkDescriptorSet computeSet = mve::allocateDescriptorSet(r.ctx.device, r.descriptorPool, computeLayout);
    mve::writeStorageImage(r.ctx.device, computeSet, 0, r.drawImage);

    mve::ComputePipelineDesc desc{};
    desc.compPath = "shaders/gradient.comp.spv";
    desc.setLayouts = {r.drawImageLayout};
    mve::Pipeline pipeline = mve::createComputePipeline(r.ctx, desc);

    Camera cam;
    initCamera(cam, window.handle);

    VkImageView lastDrawView = r.drawImage.view;

    auto lastTime = std::chrono::steady_clock::now();
    while (!mve::windowShouldClose(window)) {
        mve::pollEvents();
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;

        updateCamera(cam, window.handle, dt);

        VkCommandBuffer cmd = mve::beginFrame(r);
        if (!cmd) continue;

        if(r.drawImage.view != lastDrawView){
            mve::writeStorageImage(r.ctx.device, computeSet, 0, r.drawImage);
            lastDrawView = r.drawImage.view;
        }

        mve::bindComputePipeline(cmd, pipeline);
        mve::bindDrawImage(r, cmd, pipeline);
        mve::dispatchScreen(r, cmd);

        mve::endFrame(r);
    }

    vkDeviceWaitIdle(r.ctx.device);
    mve::destroyPipeline(r.ctx, pipeline);
    vkDestroyDescriptorSetLayout(r.ctx.device, computeLayout, nullptr);
    mve::destroyRenderer(r);
    mve::destroyWindow(window);
    return 0;
}
