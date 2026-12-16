#include "Shader.hpp"
#include <fstream>

namespace mve{

std::vector<char> readFile(const char* path){
    std::ifstream file(path, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        fatal("failed to open file");
    }
    size_t size = static_cast<size_t>(file.tellg());
    std::vector<char> data(size);

    file.seekg(0);
    file.read(data.data(), static_cast<std::streamsize>(size));
    std::cout << path << " size : " << size << std::endl;
    file.close();

    return data;
}

VkShaderModule createShaderModule(VkDevice device, const std::vector<char>& code){
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule module = VK_NULL_HANDLE;
    VK_CHECK(vkCreateShaderModule(device, &info, nullptr, &module));
    return module;
    
}
}
