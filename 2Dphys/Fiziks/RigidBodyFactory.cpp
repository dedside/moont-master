#include "RigidBodyFactory.h"
#include "EntityManager.h"
#include "PhysicsWorld.h"
#include "RigidBody.h"
#include "GeometryUtils.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace RigidBodyFactory {

    void createRectangle(
        EntityManager* entityManager,
        PhysicsWorld* physicsWorld,
        const glm::vec2& position,
        float width,
        float height,
        const glm::vec4& color,
        bool isStatic
    ) {
        Entity* entity = entityManager->createEntity("Rectangle");

        RigidBody body;
        body.position = position;
        body.velocity = glm::vec2(0.0f);
        body.angularVelocity = 0.0f;
        body.rotation = 0.0f;
        body.mass = width * height * 1.0f;  // Density = 1.0
        body.restitution = 0.3f;
        body.friction = 0.5f;
        body.color = color;
        body.isStatic = isStatic;
        body.affectedByGravity = !isStatic;

        // Create rectangle vertices (centered)
        float hw = width * 0.5f;
        float hh = height * 0.5f;
        body.vertices = {
            glm::vec2(-hw, -hh),
            glm::vec2(hw, -hh),
            glm::vec2(hw, hh),
            glm::vec2(-hw, hh)
        };

        // Calculate moment of inertia
        body.momentOfInertia = body.calculateMomentOfInertia(&body);

        physicsWorld->addRigidBody(entity->getID(), body);

        std::cout << "Created rectangle at (" << position.x << ", " << position.y
            << ") size " << width << "x" << height << std::endl;
    }

    void createRandomPolygon(
        EntityManager* entityManager,
        PhysicsWorld* physicsWorld,
        const glm::vec2& position,
        float radius,
        int vertexCount,
        const glm::vec4& color
    ) {
        Entity* entity = entityManager->createEntity("Polygon");

        RigidBody body;
        body.position = position;
        body.velocity = glm::vec2(0.0f);
        body.angularVelocity = 0.0f;
        body.rotation = 0.0f;
        body.restitution = 0.3f;
        body.friction = 0.5f;
        body.color = color;
        body.isStatic = false;
        body.affectedByGravity = true;

        // Create random polygon vertices
        vertexCount = glm::clamp(vertexCount, 3, 12);
        float angleStep = 2.0f * M_PI / vertexCount;

        for (int i = 0; i < vertexCount; i++) {
            float angle = i * angleStep;
            float r = radius * (0.7f + (std::rand() % 60) / 100.0f);  // Randomize radius

            glm::vec2 vertex;
            vertex.x = std::cos(angle) * r;
            vertex.y = std::sin(angle) * r;
            body.vertices.push_back(vertex);
        }

        // Ensure CCW order
        GeometryUtils::ensureCCW(body.vertices);

        // Calculate mass based on area
        float area = GeometryUtils::calculateArea(body.vertices);
        body.mass = area * 1.0f;  // Density = 1.0
        if (body.mass < 0.1f) body.mass = 0.1f;

        // Calculate moment of inertia
        body.momentOfInertia = body.calculateMomentOfInertia(&body);

        physicsWorld->addRigidBody(entity->getID(), body);

        std::cout << "Created random polygon at (" << position.x << ", " << position.y
            << ") with " << vertexCount << " vertices" << std::endl;
    }

    void createTriangle(
        EntityManager* entityManager,
        PhysicsWorld* physicsWorld,
        const glm::vec2& position,
        float size,
        const glm::vec4& color
    ) {
        Entity* entity = entityManager->createEntity("Triangle");

        RigidBody body;
        body.position = position;
        body.velocity = glm::vec2(0.0f);
        body.angularVelocity = 0.0f;
        body.rotation = 0.0f;
        body.restitution = 0.3f;
        body.friction = 0.5f;
        body.color = color;
        body.isStatic = false;
        body.affectedByGravity = true;

        // Create equilateral triangle
        float h = size * 0.866f;  // Height of equilateral triangle
        body.vertices = {
            glm::vec2(0.0f, h * 0.666f),       // Top
            glm::vec2(-size * 0.5f, -h * 0.333f),  // Bottom left
            glm::vec2(size * 0.5f, -h * 0.333f)    // Bottom right
        };

        // Calculate mass based on area
        float area = GeometryUtils::calculateArea(body.vertices);
        body.mass = area * 1.0f;
        if (body.mass < 0.1f) body.mass = 0.1f;

        // Calculate moment of inertia
        body.momentOfInertia = body.calculateMomentOfInertia(&body);

        physicsWorld->addRigidBody(entity->getID(), body);

        std::cout << "Created triangle at (" << position.x << ", " << position.y
            << ") size " << size << std::endl;
    }

}  // namespace RigidBodyFactory