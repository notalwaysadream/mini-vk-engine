#include "core/Window.hpp"
#include "gfx/Renderer.hpp"
#include "gfx/Mesh.hpp"

#include "Vertex.hpp"

#include "game/Camera.hpp"
#include "game/world/World.hpp"
#include "game/world/WorldRenderer.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <chrono>
#include <cmath>

int main() {
    mve::Window window;
    mve::initWindow(window, 1024, 768, "MINI-VULKAN-ENGINE");
    mve::Renderer r = mve::createRenderer(window);

    mve::Texture texture = mve::loadTexture(r.ctx, "textures/texture.jpg");
    VkDescriptorSet material = mve::createMaterialSet(r, texture);

    mve::PipelineDesc pd{};
    pd.vertPath = "shaders/shader.vert.spv";
    pd.fragPath = "shaders/shader.frag.spv";
    pd.renderPass = r.swapchain.renderPass;
    pd.binding = Vertex::binding();
    pd.attributes = Vertex::attributes();
    pd.setLayouts = {r.globalLayout, r.materialLayout};
    pd.cullMode = VK_CULL_MODE_NONE;
    pd.pushConstants = {{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(glm::mat4)}};
    mve::Pipeline pipeline = mve::createPipeline(r.ctx, pd);

    World world;
    generateRegion(world, {0, 0, -2}, {5, 5, 1});
    WorldRenderer worldRenderer;
    buildAllMeshes(r.ctx, world, worldRenderer);

    Camera cam;
    cam.position = {32.0f, -20.0f, 30.0f};
    cam.yaw = 1.57f;
    cam.pitch = -0.5f;
    cam.moveSpeed = 20.0f;
    initCamera(cam, window.handle);

    auto lastTime = std::chrono::steady_clock::now();
    while (!mve::windowShouldClose(window)) {
        mve::pollEvents();
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;

        updateCamera(cam, window.handle, dt);

        static bool wasDown = false;
        bool down = glfwGetKey(window.handle, GLFW_KEY_F) == GLFW_PRESS;
        if (down && !wasDown){
            glm::vec3 target = cam.position + cameraForward(cam) * 3.0f;
            setBlockAndRemesh(r.ctx, world, worldRenderer, (int)std::floor(target.x), (int)std::floor(target.y), (int)std::floor(target.z), Block::Stone);
        }
        wasDown = down;

        VkCommandBuffer cmd = mve::beginFrame(r);
        if (!cmd) continue;

        mve::CameraUBO camUBO{};
        camUBO.view = viewMatrix(cam);
        camUBO.proj = projMatrix(cam, r.swapchain.extent.width / static_cast<float>(r.swapchain.extent.height));
        mve::setCamera(r, camUBO);

        mve::bindPipeline(cmd, pipeline);
        mve::bindGlobals(r, cmd, pipeline);
        mve::bindDescriptorSet(cmd, pipeline, 1, material);

        drawWorld(cmd, pipeline, worldRenderer);

        mve::endFrame(r);
    }

    vkDeviceWaitIdle(r.ctx.device);
    destroyWorldRenderer(r.ctx, worldRenderer);
    mve::destroyPipeline(r.ctx, pipeline);
    mve::destroyTexture(r.ctx, texture);
    mve::destroyRenderer(r);
    mve::destroyWindow(window);
    return 0;
}
