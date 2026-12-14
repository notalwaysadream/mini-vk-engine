#include <InitVE.hpp>
#include <cstdint>
#include <utility>
#include <vector>

int main(){
    VulkanContext ctx;

    const std::vector<Vertex> vertices = {
        {{0.5f, -0.5f}, {0.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},    // top-right
        {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},     // bottom-right
        {{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},    // bottom-left
        {{-0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}}    // top-left
    };

    const std::vector<uint16_t> indices = {
        0, 3, 2,
        0, 2, 1
    };

    initWindow(ctx);
    ctx.vertices = std::move(vertices);
    ctx.indices = std::move(indices);
    initVulkan(ctx);

    while (!glfwWindowShouldClose(ctx.window)) {
        glfwPollEvents();
        drawFrame(ctx);
    }

    vkDeviceWaitIdle(ctx.device);
    cleanUp(ctx);

    return 0;
}
