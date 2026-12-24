#include "Model.hpp"
#include "Renderer.hpp"
#include "tiny/tiny_obj_loader.h"
#include <filesystem>
#include <iostream>
#include <unordered_map>

namespace mve {

MeshData loadModel(const char* modelPath){
    MeshData md{};

    std::filesystem::path objPath(modelPath);
    std::string baseDir = objPath.parent_path().string();

    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes{};
    std::vector<tinyobj::material_t> materials{};
    std::string err;

    if (!baseDir.empty() && baseDir.back() != '/' && baseDir.back() != '\\') {
        baseDir += '/';
    }
    const char* mtlBaseDir = baseDir.empty() ? nullptr : baseDir.c_str();
    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &err, modelPath, mtlBaseDir)) {
        std::cout << err << std::endl;
        fatal("failed to load model");
    }

    if (!materials.empty() && !materials[0].diffuse_texname.empty()) {
        std::filesystem::path texPath = objPath.parent_path() / materials[0].diffuse_texname;
        md.diffuseTexturePath = texPath.string();
    }

    std::unordered_map<Vertex, uint32_t> uniqueVertices{};

    for (const auto& shape : shapes) {
        for (const auto& index : shape.mesh.indices) {
            Vertex vertex{};

            vertex.pos = {
                attrib.vertices[3 * index.vertex_index + 0],
                attrib.vertices[3 * index.vertex_index + 1],
                attrib.vertices[3 * index.vertex_index + 2]
            };

            if (index.texcoord_index >= 0) {
                vertex.uv = {
                    attrib.texcoords[2 * index.texcoord_index + 0],
                    1.0f - attrib.texcoords[2 * index.texcoord_index + 1]
                };
            }

            vertex.color = {1.0f, 1.0f, 1.0f};

            if (uniqueVertices.count(vertex) == 0) {
                uniqueVertices[vertex] = static_cast<uint32_t>(md.vertices.size());
                md.vertices.push_back(vertex);
            }

            md.indices.push_back(uniqueVertices[vertex]);
        }
    }

    return md;
}

Model loadModelwithMT(Context& ctx,
                      VkDescriptorPool descriptorPool,
                      VkDescriptorSetLayout materialLayout,
                      const char* modelPath,
                      const char* texturePath){
    MeshData md = loadModel(modelPath);

    Model m{};
    m.modelMesh = createMesh(ctx, md.vertices, md.indices);
    m.bounds = computeAABB(md.vertices);

    const char* finalTexPath = nullptr;
    if (texturePath != nullptr) {
        finalTexPath = texturePath;
    } else if (!md.diffuseTexturePath.empty()) {
        finalTexPath = md.diffuseTexturePath.c_str();
    }

    if (finalTexPath != nullptr) {
        m.modelTexture = loadTexture(ctx, finalTexPath);
        m.material = createMaterialSet(ctx.device, descriptorPool, materialLayout, m.modelTexture);
    }

    return m;
}

void destroyModelMT(Context& ctx, Model& model){
    if (model.modelTexture.image.handle != VK_NULL_HANDLE) {
        mve::destroyTexture(ctx, model.modelTexture);
    }
    mve::destroyMesh(ctx, model.modelMesh);
    model = {};
}

}
