#pragma once
#include "core/Swapchain.hpp"
#include "gfx/Pipeline.hpp"
#include "gfx/Descriptors.hpp"
#include <array>

namespace mve{

constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

struct CameraUBO{
    glm::mat4 view;
    glm::mat4 proj;
    glm::mat4 invView;
    glm::mat4 invProj;
};

// Call inside mve::beginFramw
inline CameraUBO makeCameraUBO(const glm::mat4& view, const glm::mat4& proj) {
    return CameraUBO{view, proj, glm::inverse(view), glm::inverse(proj)};
}

enum class FrameMode { ComputeBlit, Graphics };

struct FrameData{
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkSemaphore imageAvailable = VK_NULL_HANDLE;
    VkFence inFlight = VK_NULL_HANDLE;
    Buffer cameraBuffer{};
    VkDescriptorSet globalSet = VK_NULL_HANDLE;
};

struct Renderer{
    Window* window = nullptr;
    Context ctx{};
    Swapchain swapchain{};  
    Image drawImage{};

    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSetLayout globalLayout = VK_NULL_HANDLE;
    VkDescriptorSetLayout materialLayout = VK_NULL_HANDLE;
    VkDescriptorSetLayout drawImageLayout = VK_NULL_HANDLE;
    VkDescriptorSet drawImageSet = VK_NULL_HANDLE;

    std::array<FrameData, MAX_FRAMES_IN_FLIGHT> frames{};
    uint32_t frameIndex = 0;
    uint32_t imageIndex = 0;
    FrameMode mode = FrameMode::ComputeBlit;
};

Renderer createRenderer(Window& window);
void destroyRenderer(Renderer& r);

VkCommandBuffer beginFrame(Renderer& r);
void endFrame(Renderer& r);

// Call inside mve::beginFrame after mve::makeCameraUBO
void setCamera(Renderer& r, CameraUBO& camera);
void bindGlobals(Renderer& r, VkCommandBuffer cmd, Pipeline& p);
void bindDrawImage(Renderer& r, VkCommandBuffer cmd, Pipeline& p);
inline void dispatchScreen(Renderer& r, VkCommandBuffer cmd, uint32_t localX = 8, uint32_t localY = 8) {
    dispatchCompute(cmd, r.drawImage.extent.width, r.drawImage.extent.height, localX, localY);
}
VkDescriptorSet createMaterialSet(VkDevice& device, VkDescriptorPool descPool, VkDescriptorSetLayout materialLayout , Texture& texture) ;

inline void bindGlobalsCompute(Renderer& r, VkCommandBuffer cmd, Pipeline& p, uint32_t setIndex) {
    bindComputeDescriptorSet(cmd, p, setIndex, r.frames[r.frameIndex].globalSet);
}

void beginRenderPass(Renderer& r, VkCommandBuffer cmd, glm::vec4 clearColor = {0.05f, 0.05f, 0.08f, 1.0f});
void endRenderPass(VkCommandBuffer cmd);
void setViewportScissor(Renderer& r, VkCommandBuffer cmd);
}
