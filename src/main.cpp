#include "core/Window.hpp"
#include "gfx/Renderer.hpp"
#include "gfx/Mesh.hpp"
#include "game/Camera.hpp"
#include "Vertex.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <chrono>

int main() {
    Window window;
    initWindow(window, 1024, 768, "MINI-VULKAN-ENGINE");
    Renderer r = createRenderer(window);

    const std::vector<Vertex> vertices = {
        {{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
        {{0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
        {{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},

        {{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
        {{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
        {{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}
    };

    const std::vector<uint16_t> indices = {
        0, 1, 2, 2, 3, 0,
        4, 5, 6, 6, 7, 4
    };

    Mesh quad = createMesh(r.ctx, vertices, indices);
    Texture texture = loadTexture(r.ctx, "textures/texture.jpg");
    VkDescriptorSet material = createMaterialSet(r, texture);

    PipelineDesc pd{};
    pd.vertPath = "shaders/shader.vert.spv";
    pd.fragPath = "shaders/shader.frag.spv";
    pd.renderPass = r.swapchain.renderPass;
    pd.binding = Vertex::binding();
    pd.attributes = Vertex::attributes();
    pd.setLayouts = {r.globalLayout, r.materialLayout};
    pd.cullMode = VK_CULL_MODE_NONE;
    pd.pushConstants = {{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(glm::mat4)}};
    Pipeline pipeline = createPipeline(r.ctx, pd);

    Camera cam;
    initCamera(cam, window.handle);

    auto lastTime = std::chrono::steady_clock::now();
    float angle = 0.0f;

    while (!windowShouldClose(window)) {
        pollEvents();
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        angle += glm::radians(90.0f) * dt;

        updateCamera(cam, window.handle, dt);

        VkCommandBuffer cmd = beginFrame(r);
        if (!cmd) continue;

        CameraUBO camUBO{};
        camUBO.view = viewMatrix(cam);
        camUBO.proj = projMatrix(cam, r.swapchain.extent.width / static_cast<float>(r.swapchain.extent.height));
        setCamera(r, camUBO);

        bindPipeline(cmd, pipeline);
        bindGlobals(r, cmd, pipeline);
        bindDescriptorSet(cmd, pipeline, 1, material);

        glm::mat4 model = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 0, 1));
        pushConstants(cmd, pipeline, VK_SHADER_STAGE_VERTEX_BIT, model);
        drawMesh(cmd, quad);

        endFrame(r);
    }

    vkDeviceWaitIdle(r.ctx.device);
    destroyPipeline(r.ctx, pipeline);
    destroyTexture(r.ctx, texture);
    destroyMesh(r.ctx, quad);
    destroyRenderer(r);
    destroyWindow(window);
    return 0;
}
