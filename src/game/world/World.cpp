#include "World.hpp"
#include "Terrain.hpp"

Chunk* findChunk(World& w, glm::ivec3 coord){
    auto it = w.chunks.find(coord);
    return it == w.chunks.end() ? nullptr : &it->second;
}

const Chunk* findChunk(const World& w, glm::ivec3 coord){
    auto it = w.chunks.find(coord);
    return it == w.chunks.end() ? nullptr : &it->second;
}

Chunk& createChunk(World& w, glm::ivec3 coord){
    Chunk& c = w.chunks[coord];
    c.coord = coord;
    return c;
}

Block getBlock(const World& w, int wx, int wy, int wz) {
    glm::ivec3 coord(floorDiv(wx, CHUNK_SIZE), floorDiv(wy, CHUNK_SIZE), floorDiv(wz, CHUNK_SIZE));
    const Chunk* c = findChunk(w, coord);
    if (!c) return Block::Air;
    return c->get(floorMod(wx, CHUNK_SIZE), floorMod(wy, CHUNK_SIZE), floorMod(wz, CHUNK_SIZE));
}

void setBlock(World& w, int wx, int wy, int wz, Block b) {
    glm::ivec3 coord(floorDiv(wx, CHUNK_SIZE), floorDiv(wy, CHUNK_SIZE), floorDiv(wz, CHUNK_SIZE));
    Chunk* c = findChunk(w, coord);
    if (!c) return;
    c->set(floorMod(wx, CHUNK_SIZE), floorMod(wy, CHUNK_SIZE), floorMod(wz, CHUNK_SIZE), b);
}

Neighbors getNeighbors(const World& w, glm::ivec3 coord) {
    Neighbors n;
    for (int face = 0; face < 6; face++) n.chunk[face] = findChunk(w, coord + DIRS[face]);
    return n;
}

void generateRegion(World& w, glm::ivec3 lo, glm::ivec3 hi) {
    for (int z = lo.z; z <= hi.z; z++)
    for (int y = lo.y; y <= hi.y; y++)
    for (int x = lo.x; x <= hi.x; x++) {
        Chunk& c = createChunk(w, {x, y, z});
        generateChunk(c);
    }
}
