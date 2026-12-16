#include "Terrain.hpp"
#include <cmath>

int terrainHeight(int wx, int wy){
    float h = 10.0f + 4.0f * std::sin(wx * 0.15f) + 3.0f * std::cos(wy * 0.11f);
    return (int)h;
}

void generateChunk(Chunk& chunk){
    for (int y = 0; y < CHUNK_SIZE; y++)
    for (int x = 0; x < CHUNK_SIZE; x++){
        int wx = chunk.coord.x * CHUNK_SIZE + x;
        int wy = chunk.coord.y * CHUNK_SIZE + y;
        int height = terrainHeight(wx, wy);

        for (int z = 0; z < CHUNK_SIZE; z++){
            int wz = chunk.coord.z * CHUNK_SIZE + z;
            Block b = Block::Air;
            if (wz >= height) b = Block::Air;
            else if (wz == height - 1) b = Block::Grass;
            else if (wz >= height - 4) b = Block::Dirt;
            else b = Block::Stone;
            chunk.set(x, y, z, b);
        }
    }
}
