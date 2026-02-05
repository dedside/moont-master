#pragma once

#include <memory>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

class Renderer;
class Input;
class Camera;
class UI;
class Layout;
class TextRenderer;
class EntityManager;
class PhysicsWorld;
class RigidBodyRenderer;
class ImpactTool;
class GrabTool;
class DestructionSystem;
class TerrainManager;
class TerrainRenderer;

enum class ToolMode {
    Impact,
    Grab
};

class App {
public:
    App(int width, int height, const char* title);
    ~App();

    void run();
    bool shouldClose() const;

private:
    void init();
    void processInput(float deltaTime);
    void update(float deltaTime);
    void render();
    void cleanup();

    // Static callback for GLFW
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);

    GLFWwindow* m_window;
    int m_width;
    int m_height;
    const char* m_title;

    // Core systems
    std::unique_ptr<Renderer> m_renderer;
    std::unique_ptr<Input> m_input;
    std::unique_ptr<Camera> m_camera;
    std::unique_ptr<UI> m_ui;
    std::unique_ptr<TextRenderer> m_textRenderer;
    Layout* m_layout;

    // Physics systems
    std::unique_ptr<EntityManager> m_entityManager;
    std::unique_ptr<PhysicsWorld> m_physicsWorld;
    std::unique_ptr<RigidBodyRenderer> m_rigidBodyRenderer;
    std::unique_ptr<ImpactTool> m_impactTool;
    std::unique_ptr<GrabTool> m_grabTool;
    std::unique_ptr<DestructionSystem> m_destructionSystem;

    // Tool mode
    ToolMode m_currentMode;

    // Terrain system
    std::unique_ptr<TerrainManager> m_terrainManager;
    std::unique_ptr<TerrainRenderer> m_terrainRenderer;

    float m_lastFrameTime;

    // Helper to spawn test objects
    void spawnTestObjects();
    void setupTerrain();
};