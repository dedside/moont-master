#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "CrackData.h"

struct RigidBody {
    // Physical properties
    glm::vec2 position;
    glm::vec2 velocity;
    float angularVelocity;
    float rotation; // In radians
    float mass;
    float restitution; // Bounciness (0-1)
    float friction;
    float momentOfInertia;

    // Geometry (polygon vertices in local space)
    std::vector<glm::vec2> vertices;

    // Visual properties
    glm::vec4 color;

    // Physics state
    bool isStatic;
    bool affectedByGravity;

    // Fracture data
    std::vector<Crack> cracks;
    int nextCrackID;


    // Get world-space vertices
    std::vector<glm::vec2> getWorldVertices() const {
        std::vector<glm::vec2> worldVerts;
        worldVerts.reserve(vertices.size());

        float cosR = std::cos(rotation);
        float sinR = std::sin(rotation);

        for (const auto& v : vertices) {
            glm::vec2 rotated;
            rotated.x = v.x * cosR - v.y * sinR;
            rotated.y = v.x * sinR + v.y * cosR;
            worldVerts.push_back(rotated + position);
        }

        return worldVerts;
    }

    // Calculate centroid of polygon
    glm::vec2 calculateCentroid() const {
        if (vertices.empty()) return glm::vec2(0.0f);

        glm::vec2 centroid(0.0f);
        for (const auto& v : vertices) {
            centroid += v;
        }
        return centroid / static_cast<float>(vertices.size());
    }

    // Calculate area (for mass calculation)
    float calculateArea() const {
        if (vertices.size() < 3) return 0.0f;

        float area = 0.0f;
        for (size_t i = 0; i < vertices.size(); i++) {
            size_t j = (i + 1) % vertices.size();
            area += vertices[i].x * vertices[j].y;
            area -= vertices[j].x * vertices[i].y;
        }
        return std::abs(area) * 0.5f;
    }

    inline float calculateMomentOfInertia(const RigidBody* body) {
        if (!body || body->vertices.empty()) {
            return 1.0f; // Default fallback
        }

        // For a static body, moment of inertia doesn't matter
        if (body->isStatic) {
            return 1.0f; // Arbitrary value, won't be used since invI = 0 for static
        }

        const std::vector<glm::vec2>& verts = body->vertices;
        size_t n = verts.size();

        // Special cases for simple shapes
        if (n == 4) {
            // Check if it's a rectangle (common case)
            // Calculate width and height
            float minX = verts[0].x, maxX = verts[0].x;
            float minY = verts[0].y, maxY = verts[0].y;

            for (const auto& v : verts) {
                minX = std::min(minX, v.x);
                maxX = std::max(maxX, v.x);
                minY = std::min(minY, v.y);
                maxY = std::max(maxY, v.y);
            }

            float width = maxX - minX;
            float height = maxY - minY;

            // Check if it's approximately a rectangle (all vertices at corners)
            bool isRect = true;
            for (const auto& v : verts) {
                bool atCorner = (std::abs(v.x - minX) < 0.001f || std::abs(v.x - maxX) < 0.001f) &&
                    (std::abs(v.y - minY) < 0.001f || std::abs(v.y - maxY) < 0.001f);
                if (!atCorner) {
                    isRect = false;
                    break;
                }
            }

            if (isRect) {
                // Rectangle: I = (1/12) * m * (w^2 + h^2)
                return (body->mass / 12.0f) * (width * width + height * height);
            }
        }

        // General polygon moment of inertia calculation
        // Using the formula: I = (density/6) * sum over edges of cross product terms

        float numerator = 0.0f;
        float denominator = 0.0f;

        for (size_t i = 0; i < n; ++i) {
            size_t j = (i + 1) % n;

            const glm::vec2& v1 = verts[i];
            const glm::vec2& v2 = verts[j];

            // Cross product in 2D (returns scalar z-component)
            float cross = v1.x * v2.y - v1.y * v2.x;

            // |v1|^2
            float v1LengthSq = glm::dot(v1, v1);

            // v1 dot v2
            float v1DotV2 = glm::dot(v1, v2);

            // |v2|^2
            float v2LengthSq = glm::dot(v2, v2);

            numerator += cross * (v1LengthSq + v1DotV2 + v2LengthSq);
            denominator += cross; // For area calculation
        }

        // Area = |sum of cross products| / 2
        float area = std::abs(denominator) / 2.0f;

        if (area < 0.0001f) {
            // Degenerate polygon
            return body->mass * 0.1f; // Small arbitrary value
        }

        // Density = mass / area
        float density = body->mass / area;

        // Moment of inertia
        float I = (density / 6.0f) * std::abs(numerator);

        // Sanity check - make sure it's not too small
        if (I < 0.0001f) {
            I = body->mass * 0.1f; // Minimum reasonable value
        }

        return I;
    }

    RigidBody()
        : position(0.0f)
        , velocity(0.0f)
        , angularVelocity(0.0f)
        , rotation(0.0f)
        , mass(1.0f)
        , restitution(0.3f)
        , friction(0.5f)
        , momentOfInertia(calculateMomentOfInertia(this))
        , color(1.0f)
        , isStatic(false)
        , affectedByGravity(true)
        , nextCrackID(0)
    {}

    // Recenter vertices around centroid
    void recenterVertices() {
        glm::vec2 centroid = calculateCentroid();
        for (auto& v : vertices) {
            v -= centroid;
        }
        position += centroid;
    }
};