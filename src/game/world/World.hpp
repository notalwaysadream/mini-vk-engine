#pragma once
#include "Chunk.hpp"
#include "Mesher.hpp"
#include <unordered_map>

struct World{
    std::unordered_map<glm::ivec3, Chunk, IVec3Hash> chunks; 
};

inline int floorDiv(int a, int b) { int q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
inline int floorMod(int a, int b) { int r = a % b; return (r != 0 && ((r < 0) != (b < 0))) ? r + b : r; }

Chunk* findChunk(World& w, glm::ivec3 coord);
const Chunk* findChunk(const World& w, glm::ivec3 coord);

Chunk& createChunk(World& w, glm::ivec3 coord);

Block getBlock(const World& w, int wx, int wy, int wz);
void setBlock(World& w, int wx, int wy, int wz, Block b);

Neighbors getNeighbors(const World& w, glm::ivec3 coord);
void generateRegion(World& w, glm::ivec3 minCoord, glm::ivec3 maxCoord);
