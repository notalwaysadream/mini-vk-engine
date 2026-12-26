#pragma once
#include "core/Swapchain.hpp"
#include "gfx/Pipeline.hpp"
#include "gfx/Descriptors.hpp"
#include <array>

namespace mve {

constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

struct CameraUBO{
    glm::mat4 view;
    glm::mat4 proj;
    glm::mat4 invView;
    glm::mat4 invProj;
};

inline CameraUBO makeCameraUBO(const glm::mat4& view, const glm::mat4& proj) {
    return CameraUBO{view, proj, glm::inverse(view), glm::inverse(proj)};
}

enum class FrameMode { ComputeBlit, Graphics, Hybrid };

struct FrameData {
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkSemaphore imageAvailable = VK_NULL_HANDLE;
    VkFence inFlight = VK_NULL_HANDLE;
    Buffer cameraBuffer{};
    VkDescriptorSet globalSet = VK_NULL_HANDLE;
};

struct Renderer {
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

    Pipeline screenPipeline{};
    VkDescriptorSetLayout screenLayout = VK_NULL_HANDLE;
    VkDescriptorSet screenSet = VK_NULL_HANDLE;
    VkSampler screenSampler = VK_NULL_HANDLE;
    bool screenWritten = false;
    bool passDone = false;
};

struct ComputeTask {
    Pipeline pipeline{};
    std::vector<VkDescriptorSet> sets{};
    glm::uvec3 groups{1, 1, 1};
    uint32_t pushSize = 0;
};

struct StorageSet {
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
};

Renderer createRenderer(Window& window);
void destroyRenderer(Renderer& r);

VkCommandBuffer beginFrame(Renderer& r);
void endFrame(Renderer& r);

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

ComputeTask createComputeTask(Renderer& r, const char* spvPath,
                              std::vector<VkDescriptorSetLayout> setLayouts, uint32_t pushSize = 0);
ComputeTask createScreenTask(Renderer& r, const char* spvPath,
                             std::vector<VkDescriptorSetLayout> setLayouts = {}, uint32_t pushSize = 0);
void destroyComputeTask(Renderer& r, ComputeTask& task);

void runCompute(VkCommandBuffer cmd, const ComputeTask& task, const void* push = nullptr);
void drawBackground(Renderer& r, VkCommandBuffer cmd, const ComputeTask& task, const void* push = nullptr);

Buffer createStorageBuffer(Renderer& r, VkDeviceSize size);
StorageSet createStorageSet(Renderer& r, const std::vector<const Buffer*>& buffers);
void destroyStorageSet(Renderer& r, StorageSet& s);

inline VkDescriptorSet cameraSet(const Renderer& r) { return r.frames[r.frameIndex].globalSet; }

void beginRenderPass(Renderer& r, VkCommandBuffer cmd, glm::vec4 clearColor = {0.05f, 0.05f, 0.08f, 1.0f});
void endRenderPass(VkCommandBuffer cmd);
void setViewportScissor(Renderer& r, VkCommandBuffer cmd);
}
