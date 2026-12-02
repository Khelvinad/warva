#pragma once

#include "Shader.h"
#include "World.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace warva {

// Draws the playable scene with a perspective camera, a depth buffer and a
// single directional/point lighting pass. Geometry is rebuilt each frame for
// the moving actors and kept static for the environment.
class Scene3D {
public:
    Scene3D() = default;
    ~Scene3D();

    Scene3D(const Scene3D&) = delete;
    Scene3D& operator=(const Scene3D&) = delete;

    bool init(std::string& error);
    void shutdown();

    void render(const World& world, float aspect);

    struct Vertex {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f, 1.0f, 0.0f};
        glm::vec3 color{1.0f};
        float alpha = 1.0f;
        float emissive = 0.0f;
        glm::vec2 npcUV{-1.0f, -1.0f}; // negative: existing untextured world
    };

    struct Mesh {
        std::vector<Vertex> vertices;
        void clear() { vertices.clear(); }
    };

private:

    void buildEnvironment(const World& world);
    int environmentRevision_ = -1;
    void buildDynamic(const World& world);
    void buildDecals(const World& world);
    void buildRain(const World& world);

    bool createBuffers(std::string& error);
    void upload(GLuint vao, GLuint vbo, const Mesh& mesh, GLenum usage);
    void drawMesh(GLuint vao, std::size_t vertexCount);

    Shader litShader_;
    Shader skyShader_;
    GLint viewProjLocation_ = -1;
    GLint eyeLocation_ = -1;
    GLint npcAtlasLocation_ = -1;
    GLuint npcAtlas_ = 0, playerAtlas_ = 0;

    GLuint litVao_ = 0;
    GLuint litVbo_ = 0;
    GLuint staticVao_ = 0;
    GLuint staticVbo_ = 0;
    GLuint decalVao_ = 0;
    GLuint decalVbo_ = 0;

    Mesh staticMesh_;
    Mesh dynamicMesh_;
    Mesh decalMesh_;
    Mesh rainMesh_;
};

} // namespace warva
