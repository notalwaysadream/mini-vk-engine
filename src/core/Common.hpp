#pragma once

#include <cstdlib>
#define GLFW_INCLUDE_VULKAN
#include "vulkan/vulkan_core.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <array>
#include <iostream>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

// It prints what failed and then aborts. Use this around every call that returns a VkResult
#define VK_CHECK(call)                                                                                                             \
    do {                                                                                                                           \
        VkResult vkCheckResult_ = (call);                                                                                          \
        if(vkCheckResult_ != VK_SUCCESS){                                                                                          \
            std::fprintf(stderr, "Vulkan error %d\n at %s:%d\n in: %s\n", (int)vkCheckResult_, __FILE__, __LINE__, #call);         \
            std::abort();                                                                                                          \
        }                                                                                                                          \
    } while (0)

[[noreturn]] inline void fatal(const char* message){
    std::fprintf(stderr, "FATAL: %s\n", message);
    std::abort();
}

