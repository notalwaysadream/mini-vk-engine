#pragma once
#include "Buffer.hpp"

namespace mve{

struct Mesh{
    Buffer vertex;
    Buffer index;
    uint32_t indexCount = 0;
    VkIndexType indexType = VK_INDEX_TYPE_UINT32;  
};

template <class V, class I>
Mesh createMesh(Context& ctx, const std::vector<V>& vertices, const std::vector<I>& indices){
    static_assert(sizeof(I) == 2 || sizeof(I) == 4, "index type must be uint16_t or uint32_t");
    Mesh m{};
    m.vertex = createDeviceLocalBuffer(ctx, vertices.data(), sizeof(V) * vertices.size(), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    m.index = createDeviceLocalBuffer(ctx, indices.data(), sizeof(I) * indices.size(), VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
    m.indexCount = (uint32_t)indices.size();
    m.indexType = sizeof(I) == 2 ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32;
    return m;
}

inline void destroyMesh(Context& ctx, Mesh& m) {
    destroyBuffer(ctx, m.vertex);
    destroyBuffer(ctx, m.index);
    m = {};
}

inline void drawMesh(VkCommandBuffer cmd, const Mesh& m) {
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &m.vertex.handle, &offset);
    vkCmdBindIndexBuffer(cmd, m.index.handle, 0, m.indexType);
    vkCmdDrawIndexed(cmd, m.indexCount, 1, 0, 0, 0);
}
}
