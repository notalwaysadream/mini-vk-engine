#include "Frustum.hpp"
#include <glm/gtc/matrix_access.hpp>   

namespace mve {

static Plane makePlane(const glm::vec4& v){
    float length = glm::length(glm::vec3(v));
    return Plane{glm::vec3(v) / length, v.w / length};
}

AABB transformAABB(const AABB& box, const glm::mat4& model){
    glm::vec3 center  = (box.min + box.max) * 0.5f;
    glm::vec3 extents = (box.max - box.min) * 0.5f;

    glm::vec3 newCenter = glm::vec3(model * glm::vec4(center, 1.0f));
    
    glm::mat3 absM(glm::abs(glm::vec3(model[0])),
                   glm::abs(glm::vec3(model[1])),
                   glm::abs(glm::vec3(model[2])));
    glm::vec3 newExtents = absM * extents;

    return AABB{newCenter - newExtents, newCenter + newExtents};
}

Frustum extractFrustum(const glm::mat4& viewProj){
    glm::vec4 x = glm::row(viewProj, 0);
    glm::vec4 y = glm::row(viewProj, 1);
    glm::vec4 z = glm::row(viewProj, 2);
    glm::vec4 w = glm::row(viewProj, 3);

    Frustum f;
    f.planes[Frustum::Left] = makePlane(w + x);
    f.planes[Frustum::Right] = makePlane(w - x);
    f.planes[Frustum::Top] = makePlane(w + y);
    f.planes[Frustum::Bottom] = makePlane(w - y);
    f.planes[Frustum::Near] = makePlane(z);
    f.planes[Frustum::Far] = makePlane(w - z);
    return f;
}

bool isVisible(const Frustum& frustum, const AABB& box){
    for (const Plane& plane : frustum.planes) {
        glm::vec3 corner(plane.normal.x >= 0.0f ? box.max.x : box.min.x,
                         plane.normal.y >= 0.0f ? box.max.y : box.min.y,
                         plane.normal.z >= 0.0f ? box.max.z : box.min.z);

        if (glm::dot(plane.normal, corner) + plane.d < 0.0f) return false;
    }
    return true;
}

}
