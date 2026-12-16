#pragma once
#include "core/Common.hpp"
#include <cassert>

constexpr int CHUNK_SIZE = 16;
constexpr int CHUNK_VOLUME = CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE;

enum class Block : uint8_t {Air = 0, Grass, Dirt, Stone};

inline const glm::ivec3 DIRS[6] = {
    {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
};

struct Chunk{
    glm::ivec3 coord{0};  // position in CHUNK units
    std::array<Block, CHUNK_VOLUME> blocks{};

    static constexpr int index(int x, int y, int z) {return x + CHUNK_SIZE * (y + CHUNK_SIZE * z);}
    static constexpr bool inBounds(int x, int y, int z) {
        return x >= 0 && y >= 0 && z >= 0 && x < CHUNK_SIZE && y < CHUNK_SIZE && z < CHUNK_SIZE;
    }

    // Local coordinates for user friendliness but finally it is flattened coordinates returned
    Block get(int x, int y, int z) const {
        assert(inBounds(x, y, z));
        return blocks[index(x, y, z)];
    }

    // set a block type in a chunk's local coordinates
    void set(int x, int y, int z, Block b){
        assert(inBounds(x, y, z));
        blocks[index(x, y, z)] = b;
    }

    bool isEmpty() const {
        for(Block b : blocks) if(b != Block::Air) return false;
        return true;
    }
};

struct IVec3Hash{
    size_t operator() (const glm::ivec3& v) const noexcept{
        return (size_t)((uint32_t)v.x * 73856093u) ^ (size_t)((uint32_t)v.y * 19349663u) ^ (size_t)((uint32_t)v.z * 83492791u);
    }
};
