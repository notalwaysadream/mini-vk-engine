#include "core/Window.hpp"
#include "gfx/Renderer.hpp"
#include "game/camera/Camera.hpp"

#include <chrono>

int main() {
    mve::Window window;
    mve::initWindow(window, 1024, 768, "MINI-VULKAN-ENGINE");
    mve::Renderer r = mve::createRenderer(window);
    r.mode = mve::FrameMode::ComputeBlit;

    struct TimePush{float time;};

    mve::ComputePipelineDesc desc{};
    desc.compPath = "shaders/gradient_time.comp.spv";
    desc.setLayouts = {r.drawImageLayout};
    desc.pushConstants = {{VK_SHADER_STAGE_COMPUTE_BIT, 0 ,sizeof(TimePush)}};
    mve::Pipeline pipeline = mve::createComputePipeline(r.ctx, desc);

    Camera cam;
    initCamera(cam, window.handle);

    float t = 0.0f;
    auto lastTime = std::chrono::steady_clock::now();
    while (!mve::windowShouldClose(window)) {
        mve::pollEvents();
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        t += dt;

        updateCamera(cam, window.handle, dt);

        VkCommandBuffer cmd = mve::beginFrame(r);
        if (!cmd) continue;

        TimePush pc{t};
        mve::bindComputePipeline(cmd, pipeline);
        mve::bindDrawImage(r, cmd, pipeline);
        mve::pushConstants(cmd, pipeline, VK_SHADER_STAGE_COMPUTE_BIT, pc);
        mve::dispatchScreen(r, cmd);

        mve::endFrame(r);
    }

    vkDeviceWaitIdle(r.ctx.device);
    mve::destroyPipeline(r.ctx, pipeline);
    mve::destroyRenderer(r);
    mve::destroyWindow(window);
    return 0;
}
