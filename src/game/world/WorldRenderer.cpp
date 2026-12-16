#include "WorldRenderer.hpp"
#include <glm/gtc/matrix_transform.hpp>

void rebuildChunkMesh(mve::Context& ctx, const World& world, WorldRenderer& wr, glm::ivec3 coord) {
    auto old = wr.meshes.find(coord);
    if (old != wr.meshes.end()) {
        vkDeviceWaitIdle(ctx.device);
        destroyMesh(ctx, old->second);
        wr.meshes.erase(old);
    }

    const Chunk* chunk = findChunk(world, coord);
    if (!chunk || chunk->isEmpty()) return;
    MeshData md = buildChunkMesh(*chunk, getNeighbors(world, coord));
    if (md.indices.empty()) return;

    wr.meshes.emplace(coord, createMesh(ctx, md.vertices, md.indices));
}

void setBlockAndRemesh(mve::Context& ctx, World& world, WorldRenderer& wr, int wx, int wy, int wz, Block b){
    setBlock(world, wx, wy, wz, b);

    glm::ivec3 chunk(floorDiv(wx, CHUNK_SIZE), floorDiv(wy, CHUNK_SIZE), floorDiv(wz, CHUNK_SIZE));
    glm::ivec3 local(floorMod(wx, CHUNK_SIZE), floorMod(wy, CHUNK_SIZE), floorMod(wz, CHUNK_SIZE));
    rebuildChunkMesh(ctx, world, wr, chunk);

    for (int axis = 0; axis < 3; axis++) {
    glm::ivec3 n = chunk;
    if (local[axis] == 0) { n[axis] = chunk[axis] - 1; rebuildChunkMesh(ctx, world, wr, n); }
    if (local[axis] == CHUNK_SIZE - 1) { n[axis] = chunk[axis] + 1; rebuildChunkMesh(ctx, world, wr, n); }
    }
}

void buildAllMeshes(mve::Context& ctx, const World& world, WorldRenderer& wr) {
    for (const auto& entry : world.chunks) rebuildChunkMesh(ctx, world, wr, entry.first);
}

void drawWorld(VkCommandBuffer cmd, const mve::Pipeline& pipeline, const WorldRenderer& wr) {
    for (const auto& entry : wr.meshes) {
        const glm::ivec3& coord = entry.first;
        const mve::Mesh& mesh = entry.second;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(coord * CHUNK_SIZE));
        pushConstants(cmd, pipeline, VK_SHADER_STAGE_VERTEX_BIT, model);
        drawMesh(cmd, mesh);
    }
}

void destroyWorldRenderer(mve::Context& ctx, WorldRenderer& wr) {
    for (auto& entry : wr.meshes) destroyMesh(ctx, entry.second);
    wr.meshes.clear();
}
