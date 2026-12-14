#include <InitVE.hpp>
#include <cstdint>
#include <utility>
#include <vector>

int main() {
    VulkanContext ctx;

    const std::vector<Vertex> vertices = {
        {{0.5f, -0.5f}, {0.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},
        {{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
        {{-0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}}
    };

    const std::vector<uint16_t> indices = {
        0, 3, 2,
        0, 2, 1
    };

    ctx.vertices = std::move(vertices);
    ctx.indices = std::move(indices);
    initVulkan(ctx);

    while (!windowShouldClose(ctx.window)) {
        pollEvents();
        drawFrame(ctx);
    }

    vkDeviceWaitIdle(ctx.core.device);
    cleanUp(ctx);

    return 0;
}
