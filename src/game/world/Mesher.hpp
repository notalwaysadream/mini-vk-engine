#pragma once
#include "Chunk.hpp"
#include "Vertex.hpp"

// A cpu sided place having vertices and indices of chunks to draw
struct MeshData{
    std::vector<Vertex> vertices{};
    std::vector<uint32_t> indices{};
};

// contains info about the surrounding chunks
struct Neighbors{
    const Chunk* chunk[6] = {};  
};

// it will see the neighbors of a chunk to see what to draw really
MeshData buildChunkMesh(const Chunk& chunk, const Neighbors& neighbors);
