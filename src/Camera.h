#pragma once

#include "Iso.h"
#include "UiLayout.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace warva {

// Fixed 3/4 camera used by the 3D scene. It is plain math so gameplay can
// unproject the mouse without touching OpenGL.
struct Camera {
    glm::vec3 eye{12.5f, 11.0f, 14.5f};
    glm::vec3 target{0.0f, 0.0f, 0.6f};
    float fovY = 0.66f;      // ~38 degrees
    float nearPlane = 0.5f;
    float farPlane = 90.0f;

    ui_layout::Rect viewport=ui_layout::full;
    float viewportAspect()const{return viewport.width()/viewport.height();}

    glm::mat4 view() const {
        return glm::lookAt(eye, target, glm::vec3{0.0f, 1.0f, 0.0f});
    }

    glm::mat4 projection(float aspect) const {
        return glm::perspective(fovY, aspect > 0.0f ? aspect : 1.0f,
                                nearPlane, farPlane);
    }

    // Converts a virtual-screen point (1280x720, y down) into a point on the
    // ground plane (y = 0) in world units. Returns false when the ray misses.
    bool groundPoint(const ScreenPoint& screen, float aspect,
                     glm::vec2& outXZ) const {
        if (!viewport.contains(screen.x,screen.y)) {
            return false;
        }
        const glm::mat4 viewMatrix = view();
        const glm::mat4 projectionMatrix = projection(aspect);
        const glm::vec4 localViewport{0.f,0.f,viewport.width(),viewport.height()};
        const float winX=screen.x-viewport.x;
        const float winY=viewport.bottom-screen.y;
        const glm::vec3 nearPoint = glm::unProject(
            glm::vec3{winX, winY, 0.0f}, viewMatrix, projectionMatrix, localViewport);
        const glm::vec3 farPoint = glm::unProject(
            glm::vec3{winX, winY, 1.0f}, viewMatrix, projectionMatrix, localViewport);
        const glm::vec3 direction = farPoint - nearPoint;
        if (std::fabs(direction.y) < 1e-5f) return false;
        const float distance = -nearPoint.y / direction.y;
        if (distance <= 0.0f) return false;
        const glm::vec3 hit = nearPoint + direction * distance;
        outXZ = {hit.x, hit.z};
        return true;
    }

    // Projects a world-space point back into virtual-screen pixels.
    glm::vec2 project(const glm::vec3& world, float aspect) const {
        const glm::vec3 win = glm::project(
            world, view(), projection(aspect),
            glm::vec4{0.f,0.f,viewport.width(),viewport.height()});
        return {viewport.x+win.x,viewport.bottom-win.y};
    }
};

} // namespace warva
