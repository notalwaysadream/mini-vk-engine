#include "core/Window.hpp"
#include "gfx/Renderer.hpp"
#include "gfx/Mesh.hpp"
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

    auto start = std::chrono::steady_clock::now();

    while (!windowShouldClose(window)) {
        pollEvents();
        float t = std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();

        VkCommandBuffer cmd = beginFrame(r);
        if(!cmd) continue;

        CameraUBO cam{};
        cam.view = glm::lookAt(glm::vec3(2, 2, 2), glm::vec3(0, 0, 0), glm::vec3(0, 0, 1));
        cam.proj = glm::perspective(glm::radians(45.0f), r.swapchain.extent.width / (float)r.swapchain.extent.height, 0.1f, 100.0f);
        cam.proj[1][1] *= -1;
        setCamera(r, cam);

        bindPipeline(cmd, pipeline);
        bindGlobals(r, cmd, pipeline);
        bindDescriptorSet(cmd, pipeline, 1, material);

        glm::mat4 model = glm::rotate(glm::mat4(1.0f), t * glm::radians(90.0f), glm::vec3(0, 0, 1));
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
