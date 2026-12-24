#pragma once

#include "Common.hpp"
#include "Mesh.hpp"
#include "Image.hpp"
#include "Vertex.hpp"
#include "Frustum.hpp"

namespace mve {

struct Model{
    Mesh modelMesh{};
    AABB bounds{};
    Texture modelTexture{};      
    VkDescriptorSet material = VK_NULL_HANDLE;
};

struct MeshData{
    std::vector<Vertex> vertices{};
    std::vector<uint32_t> indices{};
    std::string diffuseTexturePath{};
};

MeshData loadModel(const char* modelPath);
Model loadModelwithMT(Context& ctx, VkDescriptorPool descriptorPool, VkDescriptorSetLayout materialLayout, const char* modelPath, const char* texturePath = nullptr);
void destroyModelMT(Context& ctx, Model& model);

}


