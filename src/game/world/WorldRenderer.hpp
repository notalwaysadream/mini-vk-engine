#pragma once
#include "World.hpp"
#include "gfx/Mesh.hpp"
#include "gfx/Pipeline.hpp"
#include <unordered_map>

struct WorldRenderer {
    std::unordered_map<glm::ivec3, mve::Mesh, IVec3Hash> meshes;
};

void buildAllMeshes(mve::Context& ctx, const World& world, WorldRenderer& wr);
void rebuildChunkMesh(mve::Context& ctx, const World& world, WorldRenderer& wr, glm::ivec3 coord);
void setBlockAndRemesh(mve::Context& ctx, World& world, WorldRenderer& wr, int wx, int wy, int wz, Block b);

void drawWorld(VkCommandBuffer cmd, const mve::Pipeline& pipeline, const WorldRenderer& wr);
void destroyWorldRenderer(mve::Context& ctx, WorldRenderer& wr);
