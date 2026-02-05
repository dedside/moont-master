#include "App.h"
#include "Renderer.h"
#include "TextRenderer.h"
#include "Input.h"
#include "Camera.h"
#include "UI.h"
#include "EntityManager.h"
#include "PhysicsWorld.h"
#include "RigidBodyRenderer.h"
#include "ImpactTool.h"
#include "GrabTool.h"
#include "DestructionSystem.h"
#include "RigidBodyFactory.h"
#include "TerrainManager.h"
#include "TerrainRenderer.h"
#include <iostream>

// GLFW error callback
static void glfwErrorCallback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

// App static member callback for framebuffer resize
void App::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if (app && app->m_renderer) {
        app->m_renderer->onWindowResize(width, height);
    }
}

App::App(int width, int height, const char* title)
    : m_window(nullptr)
    , m_width(width)
    , m_height(height)
    , m_title(title)
    , m_lastFrameTime(0.0f)
    , m_currentMode(ToolMode::Impact)
{
    init();
}

App::~App() {
    cleanup();
}

void App::init() {
    // Set error callback before initialization
    glfwSetErrorCallback(glfwErrorCallback);

    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return;
    }

    // Configure GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Create window
    m_window = glfwCreateWindow(m_width, m_height, m_title, nullptr, nullptr);
    if (!m_window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return;
    }

    // Set window user pointer to this App instance for callbacks
    glfwSetWindowUserPointer(m_window, this);

    // Set framebuffer resize callback
    glfwSetFramebufferSizeCallback(m_window, App::framebufferSizeCallback);

    // Make OpenGL context current
    glfwMakeContextCurrent(m_window);

    // Initialize GLEW
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW: " << glewGetErrorString(err) << std::endl;
        glfwDestroyWindow(m_window);
        glfwTerminate();
        return;
    }

    // Enable VSync
    glfwSwapInterval(1);

    // Enable blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Print OpenGL version
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;

    // Create core systems
    m_renderer = std::make_unique<Renderer>(m_window, m_width, m_height);
    m_input = std::make_unique<Input>(m_window, m_renderer.get());
    m_camera = std::make_unique<Camera>(m_renderer.get());
    m_ui = std::make_unique<UI>(m_renderer.get());
    m_textRenderer = std::make_unique<TextRenderer>(m_renderer.get());

    // Create physics and entity systems
    m_entityManager = std::make_unique<EntityManager>();
    m_physicsWorld = std::make_unique<PhysicsWorld>();

    // Create destruction system
    m_destructionSystem = std::make_unique<DestructionSystem>(m_renderer.get(), m_physicsWorld.get());

    // Create renderers
    m_rigidBodyRenderer = std::make_unique<RigidBodyRenderer>(m_renderer.get(), m_physicsWorld.get());

    // Create impact tool
    m_impactTool = std::make_unique<ImpactTool>(m_renderer.get(), m_physicsWorld.get(), m_destructionSystem.get());

    // Create grab tool
    m_grabTool = std::make_unique<GrabTool>(m_renderer.get(), m_physicsWorld.get());

    // Create terrain system
    m_terrainManager = std::make_unique<TerrainManager>();
    m_terrainRenderer = std::make_unique<TerrainRenderer>(m_terrainManager.get(), m_renderer.get());

    // Link terrain to physics
    m_physicsWorld->setTerrainManager(m_terrainManager.get());

    // Setup terrain
    setupTerrain();

    // Create UI layout
    m_layout = m_ui->createLayout("PhysicsUI");
    m_layout->activate();

    // Add spawn rectangle button
    m_layout->addButton(
        glm::vec2(10, 10),
        glm::vec2(180, 40),
        glm::vec4(0.3f, 0.6f, 0.9f, 1.0f),
        "Spawn Rectangle",
        [this]() {
            RigidBodyFactory::createRectangle(
                m_entityManager.get(),
                m_physicsWorld.get(),
                glm::vec2(0.0f, 3.0f),
                2.0f,
                1.5f,
                glm::vec4(0.7f, 0.5f, 0.3f, 1.0f)
            );
            std::cout << "Spawned rectangle" << std::endl;
        }
    );

    // Add spawn polygon button
    m_layout->addButton(
        glm::vec2(10, 60),
        glm::vec2(180, 40),
        glm::vec4(0.6f, 0.4f, 0.8f, 1.0f),
        "Spawn Polygon",
        [this]() {
            RigidBodyFactory::createRandomPolygon(
                m_entityManager.get(),
                m_physicsWorld.get(),
                glm::vec2(0.0f, 3.0f),
                1.0f,
                6,
                glm::vec4(0.5f, 0.7f, 0.6f, 1.0f)
            );
            std::cout << "Spawned polygon" << std::endl;
        }
    );

    // Add spawn triangle button
    m_layout->addButton(
        glm::vec2(10, 110),
        glm::vec2(180, 40),
        glm::vec4(0.8f, 0.6f, 0.3f, 1.0f),
        "Spawn Triangle",
        [this]() {
            RigidBodyFactory::createTriangle(
                m_entityManager.get(),
                m_physicsWorld.get(),
                glm::vec2(0.0f, 3.0f),
                1.5f,
                glm::vec4(0.8f, 0.4f, 0.4f, 1.0f)
            );
            std::cout << "Spawned triangle" << std::endl;
        }
    );

    // Add clear button
    m_layout->addButton(
        glm::vec2(10, 160),
        glm::vec2(180, 40),
        glm::vec4(0.8f, 0.3f, 0.3f, 1.0f),
        "Clear All Objects",
        [this]() {
            // Destroy all entities
            for (const auto& [id, entity] : m_entityManager->getEntities()) {
                m_physicsWorld->removeRigidBody(id);
            }
            m_entityManager->clear();
            std::cout << "Cleared all objects" << std::endl;
        }
    );

    // Add mode switching buttons
    m_layout->addButton(
        glm::vec2(10, 210),
        glm::vec2(180, 40),
        glm::vec4(1.0f, 0.3f, 0.0f, 1.0f),
        "Impact Mode",
        [this]() {
            m_currentMode = ToolMode::Impact;
            std::cout << "Switched to Impact Mode" << std::endl;
        }
    );

    m_layout->addButton(
        glm::vec2(10, 260),
        glm::vec2(180, 40),
        glm::vec4(0.0f, 0.8f, 0.3f, 1.0f),
        "Grab Mode",
        [this]() {
            m_currentMode = ToolMode::Grab;
            std::cout << "Switched to Grab Mode" << std::endl;
        }
    );

    // Spawn initial test objects
    spawnTestObjects();

    // Initialize last frame time
    m_lastFrameTime = static_cast<float>(glfwGetTime());

    std::cout << "\n=== Rigid Body Destruction System ===\n";
    std::cout << "Controls:\n";
    std::cout << "  IMPACT MODE:\n";
    std::cout << "    - Hold LEFT MOUSE and drag to draw impact vector\n";
    std::cout << "    - Release to apply impact and chip the object\n";
    std::cout << "  GRAB MODE:\n";
    std::cout << "    - Click LEFT MOUSE to grab nearest object\n";
    std::cout << "    - Hold and drag to move object\n";
    std::cout << "    - Release to drop object\n";
    std::cout << "  CAMERA:\n";
    std::cout << "    - WASD: Move camera\n";
    std::cout << "    - Q/E: Zoom in/out\n";
    std::cout << "  ESC: Exit\n";
    std::cout << "====================================\n\n";
}

void App::run() {
    while (!shouldClose()) {
        // Calculate delta time
        float currentTime = static_cast<float>(glfwGetTime());
        float deltaTime = currentTime - m_lastFrameTime;
        m_lastFrameTime = currentTime;

        // Cap delta time to prevent physics instability
        if (deltaTime > 0.05f) deltaTime = 0.05f;

        // Process window events (triggers GLFW callbacks)
        glfwPollEvents();

        // Process input-driven actions
        processInput(deltaTime);

        // Update input states for this frame
        m_input->update();

        // Update game systems
        update(deltaTime);

        // Render
        render();

        // Swap buffers
        glfwSwapBuffers(m_window);
    }
}

bool App::shouldClose() const {
    return glfwWindowShouldClose(m_window);
}

void App::processInput(float deltaTime) {
    // Handle ESC to close window
    if (Input::isKeyPressed(GLFW_KEY_ESCAPE)) {
        std::cout << "ESC pressed, closing window..." << std::endl;
        glfwSetWindowShouldClose(m_window, GLFW_TRUE);
    }

    // Camera movement (WASD)
    float moveSpeed = 5.0f;
    if (Input::isKeyDown(GLFW_KEY_W)) {
        m_camera->move(glm::vec2(0.0f, moveSpeed * deltaTime));
    }
    if (Input::isKeyDown(GLFW_KEY_S)) {
        m_camera->move(glm::vec2(0.0f, -moveSpeed * deltaTime));
    }
    if (Input::isKeyDown(GLFW_KEY_A)) {
        m_camera->move(glm::vec2(-moveSpeed * deltaTime, 0.0f));
    }
    if (Input::isKeyDown(GLFW_KEY_D)) {
        m_camera->move(glm::vec2(moveSpeed * deltaTime, 0.0f));
    }

    // Camera zoom (Q/E)
    if (Input::isKeyDown(GLFW_KEY_Q)) {
        m_camera->zoom(2.0f * deltaTime);
    }
    if (Input::isKeyDown(GLFW_KEY_E)) {
        m_camera->zoom(-2.0f * deltaTime);
    }

    // Tool input based on current mode
    if (m_currentMode == ToolMode::Impact) {
        m_impactTool->handleInput();
    }
    else if (m_currentMode == ToolMode::Grab) {
        m_grabTool->handleInput();
    }

    // UI input
    m_ui->handleInput();
}

void App::update(float deltaTime) {
    // Update camera
    m_camera->update(deltaTime);

    // Update UI
    m_ui->update(deltaTime);

    // Update entity manager (process deletions)
    m_entityManager->update();

    // Update physics
    m_physicsWorld->update(deltaTime);

    // Update active tool
    if (m_currentMode == ToolMode::Impact) {
        m_impactTool->update();
    }
    else if (m_currentMode == ToolMode::Grab) {
        m_grabTool->update();
    }
}

void App::render() {
    // Clear screen
    m_renderer->clear(0.15f, 0.18f, 0.22f, 1.0f);

    // Render terrain first (background layer)
    m_terrainRenderer->render();

    // Render rigid bodies
    m_rigidBodyRenderer->render();

    // Render destruction system (chip preview - only in impact mode)
    if (m_currentMode == ToolMode::Impact) {
        m_destructionSystem->render();
    }

    // Render active tool
    if (m_currentMode == ToolMode::Impact) {
        m_impactTool->render();
    }
    else if (m_currentMode == ToolMode::Grab) {
        m_grabTool->render();
    }

    // Render UI on top
    m_ui->render();
}

void App::cleanup() {
    // Cleanup is handled by unique_ptr destructors
    if (m_window) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    glfwTerminate();
}

void App::setupTerrain() {
    // Create main ground
    m_terrainManager->createFlatGround(-4.0f, 50.0f);

    // Create some platforms
    m_terrainManager->createPlatform(glm::vec2(-6.0f, -1.0f), 3.0f, 0.5f);
    m_terrainManager->createPlatform(glm::vec2(6.0f, 0.0f), 3.0f, 0.5f);
    m_terrainManager->createPlatform(glm::vec2(0.0f, 2.0f), 4.0f, 0.5f);

    // Create some slopes
    m_terrainManager->createSlope(glm::vec2(-10.0f, -4.0f), glm::vec2(-8.0f, 0.0f), 0.5f);
    m_terrainManager->createSlope(glm::vec2(8.0f, -1.0f), glm::vec2(10.0f, -4.0f), 0.5f);
}

void App::spawnTestObjects() {
    // Spawn a few test objects
    RigidBodyFactory::createRectangle(
        m_entityManager.get(),
        m_physicsWorld.get(),
        glm::vec2(-2.0f, 2.0f),
        2.0f,
        1.5f,
        glm::vec4(0.7f, 0.5f, 0.3f, 1.0f)
    );

    RigidBodyFactory::createRandomPolygon(
        m_entityManager.get(),
        m_physicsWorld.get(),
        glm::vec2(2.0f, 3.0f),
        1.0f,
        6,
        glm::vec4(0.5f, 0.7f, 0.6f, 1.0f)
    );

    RigidBodyFactory::createTriangle(
        m_entityManager.get(),
        m_physicsWorld.get(),
        glm::vec2(0.0f, 1.0f),
        1.5f,
        glm::vec4(0.8f, 0.4f, 0.4f, 1.0f)
    );
}