#pragma once

#include <cstddef>
#include <cstdint>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <optional>
#include <vector>
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <array>

struct QueueFamilyIndices{
    std::optional<uint32_t> graphicsFamily = std::nullopt;
    std::optional<uint32_t> presentFamily = std::nullopt;

    bool isComplete() const{
        return graphicsFamily.has_value() && presentFamily.has_value();
    }
};

struct SwapChainSupportDetails{
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats{};
    std::vector<VkPresentModeKHR> presentModes{};
};

struct UnifromBufferObject{
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
};

struct Vertex{
	glm::vec2 aPos;
	glm::vec3 aColor;
    glm::vec2 aTexCoord;

	static VkVertexInputBindingDescription getBindingDescription(){
	    VkVertexInputBindingDescription bindingDescription{};
	    bindingDescription.binding = 0;
	    bindingDescription.stride = sizeof(Vertex);
	    bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	    return bindingDescription;
	}

	static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions(){
	    std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions{};
	    attributeDescriptions[0].binding = 0;
	    attributeDescriptions[0].location = 0;
	    attributeDescriptions[0].format = VK_FORMAT_R32G32_SFLOAT;
	    attributeDescriptions[0].offset = offsetof(Vertex, aPos);

	    attributeDescriptions[1].binding = 0;
	    attributeDescriptions[1].location = 1;
	    attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
	    attributeDescriptions[1].offset = offsetof(Vertex, aColor);

	    attributeDescriptions[2].binding = 0;
	    attributeDescriptions[2].location = 2;
	    attributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;
	    attributeDescriptions[2].offset = offsetof(Vertex, aTexCoord);

	    return attributeDescriptions;
	}
};

struct VulkanContext{
    GLFWwindow* window = nullptr;

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;

    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;

    VkSwapchainKHR swapChain = VK_NULL_HANDLE;
    std::vector<VkImage> swapChainImages{};
    VkFormat swapChainImageFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D swapChainExtent{};
    std::vector<VkImageView> swapChainImageViews{};

    VkShaderModule shaderModule = VK_NULL_HANDLE;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkPipeline graphicsPipeline = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> swapChainFrameBuffers{};

    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;

    VkCommandPool commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffer{};
    std::vector<VkSemaphore> imageAvailableSemaphore{};
    std::vector<VkSemaphore> renderFinishedSemaphore{};
    std::vector<VkFence> inFlightFence{};

    std::vector<Vertex> vertices{};
    std::vector<uint16_t> indices{};
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;
    VkBuffer indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;

    VkImage textureImage = VK_NULL_HANDLE;
    VkDeviceMemory textureImageMemory = VK_NULL_HANDLE;
    VkImageView textureImageView = VK_NULL_HANDLE;
    VkSampler textureSampler = VK_NULL_HANDLE;

    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> descriptorSets{};

    std::vector<VkBuffer> uniformBuffers{};
    std::vector<VkDeviceMemory> uniformBuffersMemory{};
    std::vector<void*> uniformBuffersMapped{};
};

void initWindow(VulkanContext& ctx);
void initVulkan(VulkanContext& ctx);
void drawFrame(VulkanContext& ctx);
void cleanUp(VulkanContext& ctx);
void createBuffer(VulkanContext& ctx, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
void createImage(VulkanContext& ctx, uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, 
                 VkImage& image, VkDeviceMemory& imageMemory);
VkCommandBuffer beginSingleTimeCommands(VulkanContext& ctx);
void endSingleTimeCommands(VulkanContext& ctx, VkCommandBuffer commandBuffer);
void transitionImageLayout(VulkanContext& ctx, VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout);
void copyBufferToImage(VulkanContext& ctx, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
VkImageView createImageView(VkDevice device, VkImage image, VkFormat format);
