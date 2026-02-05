#include "DestructionSystem.h"
#include "Renderer.h"
#include "Shader.h"
#include "PhysicsWorld.h"
#include "RigidBody.h"
#include "GeometryUtils.h"
#include "SplitDetector.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>

DestructionSystem::DestructionSystem(Renderer* renderer, PhysicsWorld* physicsWorld)
    : m_renderer(renderer)
    , m_physicsWorld(physicsWorld)
    , m_vao(0)
    , m_vbo(0)
{
    createShader();
    setupBuffers();

    std::srand(static_cast<unsigned>(std::time(nullptr)));
    std::cout << "DestructionSystem initialized" << std::endl;
}

DestructionSystem::~DestructionSystem() {
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
}

void DestructionSystem::createShader() {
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

void DestructionSystem::setupBuffers() {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 2 * 1000, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);

    glBindVertexArray(0);
}

DestructionSystem::ImpactTarget DestructionSystem::findNearestTarget(
    const glm::vec2& worldPoint,
    float maxDistance
) {
    ImpactTarget target;
    target.distance = maxDistance;

    const auto& bodies = m_physicsWorld->getRigidBodies();

    for (const auto& [entityID, body] : bodies) {
        if (body->isStatic) continue;
        if (body->vertices.size() < 3) continue;

        std::vector<glm::vec2> worldVertices = body->getWorldVertices();
        auto edgeResult = GeometryUtils::findClosestEdge(worldPoint, worldVertices);

        if (edgeResult.distance < target.distance) {
            target.found = true;
            target.entityID = entityID;
            target.edgeIndex = edgeResult.edgeIndex;
            target.impactPoint = edgeResult.closestPoint;
            target.distance = edgeResult.distance;
        }
    }

    return target;
}

// Generate a thin triangular crack polygon
std::vector<glm::vec2> generateCrackPolygon(
    const glm::vec2& startPoint,
    const glm::vec2& direction,
    float length,
    float width = 0.02f
) {
    std::vector<glm::vec2> crack;

    glm::vec2 perpDir(-direction.y, direction.x);

    // Create triangular crack: two at start, one at end
    crack.push_back(startPoint + perpDir * width * 0.5f);
    crack.push_back(startPoint - perpDir * width * 0.5f);
    crack.push_back(startPoint + direction * length);

    return crack;
}

void DestructionSystem::updateImpactPreview(
    const glm::vec2& worldPoint,
    const glm::vec2& direction,
    float strength
) {
    if (glm::length(worldPoint - m_preview.lastMousePos) < 0.001f) {
        return;
    }

    m_preview.lastMousePos = worldPoint;

    ImpactTarget target = findNearestTarget(worldPoint);

    if (!target.found) {
        clearImpactPreview();
        return;
    }

    RigidBody* body = m_physicsWorld->getRigidBody(target.entityID);
    if (!body) {
        clearImpactPreview();
        return;
    }

    m_preview.active = false;
    m_preview.cracks.clear();
    m_preview.splitLine.clear();
    m_preview.willSplit = false;

    // 1. Generate chip preview
    int chipVertexCount = 5 + (std::rand() % 3);
    m_preview.chipVertices = GeometryUtils::generateChipPolygon(
        target.impactPoint,
        direction,
        strength,
        chipVertexCount
    );

    // 2. Simulate complete destruction (chip + cracks as geometry)
    std::vector<glm::vec2> simulatedPolygon = simulateFullDestruction(
        body->vertices, body->position, body->rotation,
        target.impactPoint, direction, strength,
        m_preview.chipVertices
    );

    if (simulatedPolygon.size() < 3) {
        return;
    }

    // 3. Preview shows the crack cuts as triangles
    for (const auto& crack : m_preview.cracks) {
        // Cracks are already in world space from simulation
    }

    m_preview.active = true;
    m_preview.targetEntity = target.entityID;
    m_preview.impactPoint = target.impactPoint;
}

std::vector<glm::vec2> DestructionSystem::simulateFullDestruction(
    const std::vector<glm::vec2>& bodyVertices,
    const glm::vec2& bodyPosition,
    float bodyRotation,
    const glm::vec2& impactPoint,
    const glm::vec2& direction,
    float strength,
    const std::vector<glm::vec2>& chipVerticesWorld
) {
    // Convert chip to local space
    std::vector<glm::vec2> chipLocal;
    for (const auto& worldVert : chipVerticesWorld) {
        chipLocal.push_back(GeometryUtils::toLocalSpace(
            worldVert, bodyPosition, bodyRotation
        ));
    }

    // Apply chip
    std::vector<glm::vec2> result = GeometryUtils::subtractChip(bodyVertices, chipLocal);

    if (result.size() < 3) {
        return bodyVertices;
    }

    GeometryUtils::ensureCCW(result);

    // Generate cracks from chip boundary vertices
    glm::vec2 impactLocal = GeometryUtils::toLocalSpace(impactPoint, bodyPosition, bodyRotation);
    glm::vec2 centroid = GeometryUtils::calculateCentroid(result);

    // Pick 2-4 chip vertices to shoot cracks from
    int numCracks = 2 + (std::rand() % 3);
    numCracks = std::min(numCracks, (int)chipLocal.size());

    for (int i = 0; i < numCracks; i++) {
        int vertexIdx = (i * chipLocal.size()) / numCracks;
        glm::vec2 crackStart = chipLocal[vertexIdx];

        // Direction toward centroid with some randomness
        glm::vec2 crackDir = glm::normalize(centroid - crackStart);
        float deviation = (rand() / (float)RAND_MAX - 0.5f) * 0.6f;
        float angle = std::atan2(crackDir.y, crackDir.x) + deviation;
        crackDir = glm::vec2(std::cos(angle), std::sin(angle));

        float crackLength = strength * (0.3f + (rand() % 40) / 100.0f);

        // Generate thin triangular crack polygon
        std::vector<glm::vec2> crackPolygon = generateCrackPolygon(
            crackStart, crackDir, crackLength, 0.015f
        );

        // Subtract crack from result
        result = GeometryUtils::subtractChip(result, crackPolygon);

        if (result.size() < 3) {
            break;
        }

        GeometryUtils::ensureCCW(result);

        // Store for preview visualization
        CrackPreview crackPrev;
        auto worldCrack = GeometryUtils::toWorldSpace(crackPolygon, bodyPosition, bodyRotation);
        for (const auto& pt : worldCrack) {
            crackPrev.segments.push_back(pt);
        }
        m_preview.cracks.push_back(crackPrev);
    }

    return result;
}

void DestructionSystem::clearImpactPreview() {
    m_preview.active = false;
    m_preview.chipVertices.clear();
    m_preview.cracks.clear();
    m_preview.splitLine.clear();
    m_preview.willSplit = false;
}

void DestructionSystem::applyImpact(
    const glm::vec2& worldPoint,
    const glm::vec2& direction,
    float strength
) {
    ImpactTarget target = findNearestTarget(worldPoint);

    if (!target.found) {
        std::cout << "No target found for impact" << std::endl;
        return;
    }

    std::cout << "Applying destruction to entity " << target.entityID << std::endl;

    applyChipToBody(target.entityID, target.impactPoint, direction, strength);
    clearImpactPreview();
}

void DestructionSystem::applyChipToBody(
    EntityID entityID,
    const glm::vec2& impactPoint,
    const glm::vec2& direction,
    float strength
) {
    RigidBody* body = m_physicsWorld->getRigidBody(entityID);
    if (!body) {
        std::cout << "ERROR: Could not get rigid body for entity " << entityID << std::endl;
        return;
    }

    std::cout << "\n=== APPLYING CHIP AND CRACKS TO BODY ===" << std::endl;

    // Generate chip polygon
    int chipVertexCount = 5 + (std::rand() % 3);
    std::vector<glm::vec2> chipWorld = GeometryUtils::generateChipPolygon(
        impactPoint, direction, strength, chipVertexCount
    );

    // Convert to local space
    std::vector<glm::vec2> chipLocal;
    for (const auto& worldVert : chipWorld) {
        chipLocal.push_back(GeometryUtils::toLocalSpace(worldVert, body->position, body->rotation));
    }

    std::vector<glm::vec2> originalVertices = body->vertices;

    // Apply chip
    body->vertices = GeometryUtils::subtractChip(body->vertices, chipLocal);

    if (body->vertices.size() < 3) {
        std::cout << "ERROR: Chip would destroy polygon, reverting" << std::endl;
        body->vertices = originalVertices;
        return;
    }

    GeometryUtils::ensureCCW(body->vertices);

    // Generate and apply crack cuts from chip boundary
    glm::vec2 impactLocal = GeometryUtils::toLocalSpace(impactPoint, body->position, body->rotation);
    glm::vec2 centroid = GeometryUtils::calculateCentroid(body->vertices);

    int numCracks = 2 + (std::rand() % 3);
    numCracks = std::min(numCracks, (int)chipLocal.size());

    std::cout << "Generating " << numCracks << " crack cuts" << std::endl;

    for (int i = 0; i < numCracks; i++) {
        int vertexIdx = (i * chipLocal.size()) / numCracks;
        glm::vec2 crackStart = chipLocal[vertexIdx];

        glm::vec2 crackDir = glm::normalize(centroid - crackStart);
        float deviation = (rand() / (float)RAND_MAX - 0.5f) * 0.6f;
        float angle = std::atan2(crackDir.y, crackDir.x) + deviation;
        crackDir = glm::vec2(std::cos(angle), std::sin(angle));

        float crackLength = strength * (0.3f + (rand() % 40) / 100.0f);

        // Generate thin triangular crack
        std::vector<glm::vec2> crackPolygon = generateCrackPolygon(
            crackStart, crackDir, crackLength, 0.015f
        );

        // Subtract crack from geometry
        body->vertices = GeometryUtils::subtractChip(body->vertices, crackPolygon);

        if (body->vertices.size() < 3) {
            std::cout << "Crack would destroy polygon, stopping" << std::endl;
            break;
        }

        GeometryUtils::ensureCCW(body->vertices);
    }

    // Recalculate physical properties
    glm::vec2 oldCentroid = GeometryUtils::calculateCentroid(originalVertices);
    glm::vec2 newCentroid = GeometryUtils::calculateCentroid(body->vertices);

    glm::vec2 centroidShift = newCentroid - oldCentroid;
    float cosR = std::cos(body->rotation);
    float sinR = std::sin(body->rotation);
    glm::vec2 worldShift;
    worldShift.x = centroidShift.x * cosR - centroidShift.y * sinR;
    worldShift.y = centroidShift.x * sinR + centroidShift.y * cosR;
    body->position += worldShift;

    for (auto& v : body->vertices) {
        v -= centroidShift;
    }

    float newArea = GeometryUtils::calculateArea(body->vertices);
    float oldArea = GeometryUtils::calculateArea(originalVertices);
    if (oldArea > 0.0f) {
        body->mass *= (newArea / oldArea);
        if (body->mass < 0.1f) body->mass = 0.1f;
    }

    body->momentOfInertia = body->calculateMomentOfInertia(body);

    std::cout << "Destruction applied successfully. Vertices: "
        << originalVertices.size() << " -> " << body->vertices.size() << std::endl;
}

// Rendering
void DestructionSystem::render() {
    if (!m_preview.active) return;

    m_shader->bind();
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    // Render chip preview (yellow)
    if (!m_preview.chipVertices.empty()) {
        renderChipPreview();
    }

    // Render crack previews (as triangular shapes, orange)
    for (const auto& crack : m_preview.cracks) {
        if (crack.segments.size() >= 3) {
            std::vector<float> vertices;
            for (const auto& pt : crack.segments) {
                vertices.push_back(pt.x);
                vertices.push_back(pt.y);
            }

            glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(float), vertices.data());

            // Semi-transparent orange fill
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            m_shader->setVec4("uColor", glm::vec4(1.0f, 0.5f, 0.0f, 0.3f));
            glDrawArrays(GL_TRIANGLES, 0, 3);

            // Orange outline
            m_shader->setVec4("uColor", glm::vec4(1.0f, 0.5f, 0.0f, 0.8f));
            glLineWidth(2.0f);
            glDrawArrays(GL_LINE_LOOP, 0, 3);
            glLineWidth(1.0f);
        }
    }

    glBindVertexArray(0);
    m_shader->unbind();
}

void DestructionSystem::renderChipPreview() {
    std::vector<float> vertices;
    for (const auto& v : m_preview.chipVertices) {
        vertices.push_back(v.x);
        vertices.push_back(v.y);
    }

    glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(float), vertices.data());

    // Outline
    m_shader->setVec4("uColor", glm::vec4(1.0f, 1.0f, 0.0f, 0.8f));
    glLineWidth(2.0f);
    glDrawArrays(GL_LINE_LOOP, 0, m_preview.chipVertices.size());

    // Fill
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    m_shader->setVec4("uColor", glm::vec4(1.0f, 1.0f, 0.0f, 0.2f));
    glDrawArrays(GL_TRIANGLE_FAN, 0, m_preview.chipVertices.size());

    glLineWidth(1.0f);
}

void DestructionSystem::renderCrackPreview(const CrackPreview& crack) {
    // Now handled in main render loop
}

void DestructionSystem::renderSplitLinePreview() {
    // Not used in geometry-based approach
}

// Stub implementations for compatibility
std::vector<glm::vec2> DestructionSystem::simulateChipSubtraction(
    const std::vector<glm::vec2>& bodyVertices,
    const glm::vec2& bodyPosition,
    float bodyRotation,
    const glm::vec2& impactPoint,
    const glm::vec2& direction,
    float strength)
{
    return bodyVertices;
}

void DestructionSystem::simulateCrackGeneration(
    const std::vector<glm::vec2>& polygon,
    const glm::vec2& bodyPosition,
    float bodyRotation,
    const glm::vec2& impactPoint,
    const glm::vec2& impactDir,
    float strength,
    std::vector<Crack>& outCracks)
{
}

Crack DestructionSystem::simulateSingleCrack(
    const std::vector<glm::vec2>& polygon,
    const glm::vec2& startPoint,
    const glm::vec2& initialDir,
    float strength,
    int crackID,
    const std::vector<Crack>& existingCracks)
{
    return Crack();
}

glm::vec2 DestructionSystem::constrainToPolygon(const glm::vec2& point, const std::vector<glm::vec2>& polygon) {
    return point;
}

bool DestructionSystem::checkCrackIntersection(const glm::vec2& start, const glm::vec2& end,
    const std::vector<Crack>& cracks, int currentCrackID,
    glm::vec2* outIntersection)
{
    return false;
}

float DestructionSystem::calculateCrackProbability(const glm::vec2& worldStart, const glm::vec2& impactPoint,
    const glm::vec2& impactDir)
{
    return 0.7f;
}