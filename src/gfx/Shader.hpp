#pragma once
#include "core/Context.hpp"

std::vector<char> readFile(const char* path);
VkShaderModule createShaderModule(VkDevice device, const std::vector<char>& code);
