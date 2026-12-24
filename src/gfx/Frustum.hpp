#pragma once
#include "core/Common.hpp"   
#include <glm/glm.hpp>
#include <limits>

namespace mve {

struct AABB{
    glm::vec3 min{ std::numeric_limits<float>::max()};
    glm::vec3 max{-std::numeric_limits<float>::max()};
};

struct Plane{
    glm::vec3 normal{0.0f};
    float d = 0.0f;
};

struct Frustum{
    enum Side { Left, Right, Bottom, Top, Near, Far, Count };
    Plane planes[Count];
};

inline void expandAABB(AABB& box, const glm::vec3& p){
    box.min = glm::min(box.min, p);
    box.max = glm::max(box.max, p);
}

template <class Vertices>
AABB computeAABB(const Vertices& vertices){
    AABB box;
    for (const auto& v : vertices) expandAABB(box, v.pos);
    return box;
}

AABB transformAABB(const AABB& box, const glm::mat4& model);
Frustum extractFrustum(const glm::mat4& viewProj);
bool isVisible(const Frustum& frustum, const AABB& box);

}
