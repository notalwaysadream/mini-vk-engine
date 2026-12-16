#include "Mesher.hpp"

struct Face{
    glm::ivec3 u, v, origin;
};

static const Face FACES[6] = {
    {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}},
    {{0, 0, 1}, {0, 1, 0}, {0, 0, 0}},
    {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}},
    {{1, 0, 0}, {0, 0, 1}, {0, 0, 0}},
    {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}},
    {{0, 1, 0}, {1, 0, 0}, {0, 0, 0}},   
};

// baked in fake lighting
static const float SHADE[6] = {0.80f, 0.80f, 0.65f, 0.65f, 1.00f, 0.50f};

static glm::vec3 blockColor(Block b, int face){
    switch (b){
        case Block::Grass:
            return face == 4 ? glm::vec3(0.32f, 0.68f, 0.26f)
            : face == 5 ? glm::vec3(0.55f, 0.38f, 0.22f)
            : glm::vec3(0.42f, 0.55f, 0.24f);
		case Block::Dirt:
		    return glm::vec3(0.55f, 0.38f, 0.22f);
		case Block::Stone:
		    return glm::vec3(0.50f, 0.50f, 0.53f);
		default:
		    return glm::vec3(1.0f, 0.0f, 1.0f);
	}
}

static bool isSolid(const Chunk& c, const Neighbors& nb, glm::ivec3 p, int face){
    if (Chunk::inBounds(p.x, p.y, p.z)) return c.get(p.x, p.y, p.z) != Block::Air;

    const Chunk* n = nb.chunk[face];
    if (!n) return false;
    glm::ivec3 q = (p + CHUNK_SIZE) % CHUNK_SIZE;
    return n->get(q.x, q.y, q.z) != Block::Air;
}

static void addFace(MeshData& m, glm::ivec3 block, int face, Block type){
    const Face& f = FACES[face];
    glm::vec3 color = blockColor(type, face) * SHADE[face];
    glm::vec3 o(block + f.origin), u(f.u), v(f.v);

    uint32_t first = (uint32_t)m.vertices.size();
    m.vertices.push_back({o, color, {0.0f, 1.0f}});
    m.vertices.push_back({o + u, color, {1.0f, 1.0f}});
    m.vertices.push_back({o + u + v, color, {1.0f, 0.0f}});
    m.vertices.push_back({o + v, color, {0.0f, 0.0f}});

    const uint32_t quad[6] = {0, 1, 2, 0, 2, 3};
    for (uint32_t i : quad) m.indices.push_back(first + i);
}

MeshData buildChunkMesh(const Chunk& chunk, const Neighbors& nb){
    MeshData m;
    for (int z = 0; z < CHUNK_SIZE; z++)
        for (int y = 0; y < CHUNK_SIZE; y++)
            for (int x = 0; x < CHUNK_SIZE; x++) {
                Block b = chunk.get(x, y, z);
                if(b == Block::Air) continue;

                for (int face = 0; face < 6; face++){
                    glm::ivec3 neighbour = glm::ivec3(x, y, z) + DIRS[face];
                    if (isSolid(chunk, nb, neighbour, face)) continue;
                    addFace(m, glm::ivec3(x, y, z), face, b);
                }
            }
    return m;
}
