#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include <GL/glew.h>
#include "Entity.h"
#include "CrackData.h"

class Renderer;
class Shader;
class PhysicsWorld;

struct CrackPreview {
    std::vector<glm::vec2> segments;  // World space points forming the crack path
    bool willCauseSplit;

    CrackPreview() : willCauseSplit(false) {}
};

struct ImpactPreview {
    bool active;
    EntityID targetEntity;
    glm::vec2 impactPoint;
    glm::vec2 lastMousePos;  // Track mouse position to detect changes

    // Visual elements
    std::vector<glm::vec2> chipVertices;      // World space
    std::vector<CrackPreview> cracks;         // All cracks that will form
    std::vector<glm::vec2> splitLine;         // Split dividing line (if splits)
    bool willSplit;                           // Will the object split?

    ImpactPreview() : active(false), targetEntity(0), willSplit(false), lastMousePos(0.0f) {}
};

class DestructionSystem {
public:
    DestructionSystem(Renderer* renderer, PhysicsWorld* physicsWorld);
    ~DestructionSystem();

    // Apply an impact to the nearest rigid body
    void applyImpact(const glm::vec2& worldPoint, const glm::vec2& direction, float strength);

    // Update preview of what the chip will look like
    void updateImpactPreview(const glm::vec2& worldPoint, const glm::vec2& direction, float strength);

    // Clear the impact preview
    void clearImpactPreview();

    // Render chip preview
    void render();

private:
    void createShader();
    void setupBuffers();

    // Find the nearest rigid body and edge to a point
    struct ImpactTarget {
        EntityID entityID;
        int edgeIndex;
        glm::vec2 impactPoint;  // World space
        float distance;
        bool found;

        ImpactTarget() : entityID(0), edgeIndex(-1), distance(0.0f), found(false) {}
    };

    ImpactTarget findNearestTarget(const glm::vec2& worldPoint, float maxDistance = 2.0f);

    // Generate and apply chip to a rigid body
    void applyChipToBody(EntityID entityID, const glm::vec2& impactPoint,
        const glm::vec2& direction, float strength);

    // Simulation methods (don't modify actual bodies)
    std::vector<glm::vec2> simulateFullDestruction(
        const std::vector<glm::vec2>& bodyVertices,
        const glm::vec2& bodyPosition,
        float bodyRotation,
        const glm::vec2& impactPoint,
        const glm::vec2& direction,
        float strength,
        const std::vector<glm::vec2>& chipVerticesWorld);

    std::vector<glm::vec2> simulateChipSubtraction(
        const std::vector<glm::vec2>& bodyVertices,
        const glm::vec2& bodyPosition,
        float bodyRotation,
        const glm::vec2& impactPoint,
        const glm::vec2& direction,
        float strength);

    void simulateCrackGeneration(
        const std::vector<glm::vec2>& polygon,
        const glm::vec2& bodyPosition,
        float bodyRotation,
        const glm::vec2& impactPoint,
        const glm::vec2& impactDir,
        float strength,
        std::vector<Crack>& outCracks);

    Crack simulateSingleCrack(
        const std::vector<glm::vec2>& polygon,
        const glm::vec2& startPoint,
        const glm::vec2& initialDir,
        float strength,
        int crackID,
        const std::vector<Crack>& existingCracks);

    glm::vec2 constrainToPolygon(const glm::vec2& point, const std::vector<glm::vec2>& polygon);
    bool checkCrackIntersection(const glm::vec2& start, const glm::vec2& end,
        const std::vector<Crack>& cracks, int currentCrackID,
        glm::vec2* outIntersection);
    float calculateCrackProbability(const glm::vec2& worldStart, const glm::vec2& impactPoint,
        const glm::vec2& impactDir);

    // Rendering helpers
    void renderChipPreview();
    void renderCrackPreview(const CrackPreview& crack);
    void renderSplitLinePreview();

    Renderer* m_renderer;
    PhysicsWorld* m_physicsWorld;

    ImpactPreview m_preview;

    // Rendering
    std::unique_ptr<Shader> m_shader;
    GLuint m_vao;
    GLuint m_vbo;
};