#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <GL/glew.h>

class Renderer;
class Shader;
class PhysicsWorld;

class RigidBodyRenderer {
public:
    RigidBodyRenderer(Renderer* renderer, PhysicsWorld* physicsWorld);
    ~RigidBodyRenderer();

    void render();

private:
    void createShader();
    void setupBuffers();

    Renderer* m_renderer;
    PhysicsWorld* m_physicsWorld;

    std::unique_ptr<Shader> m_shader;
    GLuint m_vao;
    GLuint m_vbo;
};