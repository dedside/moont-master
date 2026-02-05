#include "ImpactTool.h"
#include "Renderer.h"
#include "Shader.h"
#include "Input.h"
#include "PhysicsWorld.h"
#include "DestructionSystem.h"
#include <GLFW/glfw3.h>
#include <iostream>

ImpactTool::ImpactTool(Renderer* renderer, PhysicsWorld* physicsWorld, DestructionSystem* destructionSystem)
    : m_renderer(renderer)
    , m_physicsWorld(physicsWorld)
    , m_destructionSystem(destructionSystem)
    , m_isDrawing(false)
    , m_startPoint(0.0f)
    , m_endPoint(0.0f)
    , m_lastMousePos(0.0f)
    , m_vao(0)
    , m_vbo(0)
{
    createShader();
    setupBuffers();

    std::cout << "ImpactTool initialized" << std::endl;
}

ImpactTool::~ImpactTool() {
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
}

void ImpactTool::createShader() {
    std::string vertexShader = R"(
        #version 330 core
        layout(location = 0) in vec2 aPos;
        
        uniform CameraMatrices {
            mat4 projection;
            mat4 view;
        };
        
        void main() {
            gl_Position = projection * view * vec4(aPos, 0.0, 1.0);
        }
    )";

    std::string fragmentShader = R"(
        #version 330 core
        out vec4 FragColor;
        
        uniform vec4 uColor;
        
        void main() {
            FragColor = uColor;
        }
    )";

    m_shader = std::make_unique<Shader>(vertexShader, fragmentShader);
    m_renderer->bindShaderUBOs(m_shader.get());
}

void ImpactTool::setupBuffers() {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    // Allocate space for a line (2 vertices)
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 4, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);

    glBindVertexArray(0);
}

void ImpactTool::handleInput() {
    const glm::vec2* mouseWorld = Input::getMousePositionWorld();
    if (!mouseWorld) return;

    // Start drawing on left mouse button press
    if (Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT)) {
        m_isDrawing = true;
        m_startPoint = *mouseWorld;
        m_endPoint = *mouseWorld;
        m_lastMousePos = *mouseWorld;
        std::cout << "Started drawing impact vector at " << m_startPoint.x << ", " << m_startPoint.y << std::endl;
    }

    // Update end point while drawing
    if (m_isDrawing && Input::isMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT)) {
        m_endPoint = *mouseWorld;
    }

    // Apply impact on release
    if (m_isDrawing && Input::isMouseButtonReleased(GLFW_MOUSE_BUTTON_LEFT)) {
        m_isDrawing = false;

        glm::vec2 impactVector = m_endPoint - m_startPoint;
        float impactStrength = glm::length(impactVector);

        if (impactStrength > 0.01f) {
            glm::vec2 impactDir = glm::normalize(impactVector);

            std::cout << "Applying impact: strength=" << impactStrength
                << " dir=(" << impactDir.x << ", " << impactDir.y << ")" << std::endl;

            // Apply impact through destruction system
            m_destructionSystem->applyImpact(m_endPoint, impactDir, impactStrength);
        }
    }
}

void ImpactTool::update() {
    // Clear preview when not drawing
    if (!m_isDrawing) {
        m_destructionSystem->clearImpactPreview();
        return;
    }

    const glm::vec2* mouseWorld = Input::getMousePositionWorld();
    if (!mouseWorld) return;

    // Only update if mouse actually moved
    if (glm::length(*mouseWorld - m_lastMousePos) < 0.001f) {
        return;  // No update needed - saves CPU
    }

    m_lastMousePos = *mouseWorld;
    m_endPoint = *mouseWorld;

    // Update chip preview in destruction system
    glm::vec2 impactVector = m_endPoint - m_startPoint;
    float impactStrength = glm::length(impactVector);

    if (impactStrength > 0.01f) {
        glm::vec2 impactDir = glm::normalize(impactVector);
        m_destructionSystem->updateImpactPreview(m_endPoint, impactDir, impactStrength);
    }
}

void ImpactTool::render() {
    if (!m_isDrawing) return;

    // Render impact vector line
    m_shader->bind();
    glBindVertexArray(m_vao);

    // Upload line vertices
    float vertices[] = {
        m_startPoint.x, m_startPoint.y,
        m_endPoint.x, m_endPoint.y
    };

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

    // Draw line
    m_shader->setVec4("uColor", glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    glLineWidth(3.0f);
    glDrawArrays(GL_LINES, 0, 2);
    glLineWidth(1.0f);

    // Draw arrow head
    glm::vec2 direction = glm::normalize(m_endPoint - m_startPoint);
    glm::vec2 perpendicular(-direction.y, direction.x);

    float arrowSize = 0.1f;
    glm::vec2 arrowTip = m_endPoint;
    glm::vec2 arrowBase = arrowTip - direction * arrowSize;
    glm::vec2 arrowLeft = arrowBase + perpendicular * arrowSize * 0.5f;
    glm::vec2 arrowRight = arrowBase - perpendicular * arrowSize * 0.5f;

    float arrowVertices[] = {
        arrowTip.x, arrowTip.y,
        arrowLeft.x, arrowLeft.y,
        arrowTip.x, arrowTip.y,
        arrowRight.x, arrowRight.y
    };

    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(arrowVertices), arrowVertices);
    glDrawArrays(GL_LINES, 0, 4);

    glBindVertexArray(0);
    m_shader->unbind();
}