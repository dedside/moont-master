#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <GL/glew.h>

class Renderer;
class Shader;
class PhysicsWorld;
class DestructionSystem;

class ImpactTool {
public:
    ImpactTool(Renderer* renderer, PhysicsWorld* physicsWorld, DestructionSystem* destructionSystem);
    ~ImpactTool();

    void handleInput();
    void update();
    void render();

private:
    void createShader();
    void setupBuffers();

    Renderer* m_renderer;
    PhysicsWorld* m_physicsWorld;
    DestructionSystem* m_destructionSystem;

    // Impact vector state
    bool m_isDrawing;
    glm::vec2 m_startPoint;
    glm::vec2 m_endPoint;
    glm::vec2 m_lastMousePos;  // Track mouse position for update optimization

    // Rendering
    std::unique_ptr<Shader> m_shader;
    GLuint m_vao;
    GLuint m_vbo;
};