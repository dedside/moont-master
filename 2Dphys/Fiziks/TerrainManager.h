#pragma once

#include <glm/glm.hpp>
#include <vector>

struct TerrainPiece {
    std::vector<glm::vec2> vertices;
    glm::vec4 color;

    TerrainPiece() : color(0.3f, 0.5f, 0.3f, 1.0f) {}
};

class TerrainManager {
public:
    TerrainManager() = default;
    ~TerrainManager() = default;

    void createFlatGround(float y, float width) {
        TerrainPiece piece;
        float halfWidth = width * 0.5f;
        piece.vertices = {
            glm::vec2(-halfWidth, y - 1.0f),
            glm::vec2(halfWidth, y - 1.0f),
            glm::vec2(halfWidth, y),
            glm::vec2(-halfWidth, y)
        };
        m_pieces.push_back(piece);
    }

    void createPlatform(const glm::vec2& position, float width, float height) {
        TerrainPiece piece;
        float hw = width * 0.5f;
        float hh = height * 0.5f;
        piece.vertices = {
            glm::vec2(position.x - hw, position.y - hh),
            glm::vec2(position.x + hw, position.y - hh),
            glm::vec2(position.x + hw, position.y + hh),
            glm::vec2(position.x - hw, position.y + hh)
        };
        m_pieces.push_back(piece);
    }

    void createSlope(const glm::vec2& start, const glm::vec2& end, float thickness) {
        TerrainPiece piece;
        glm::vec2 dir = glm::normalize(end - start);
        glm::vec2 perp(-dir.y, dir.x);

        piece.vertices = {
            start - perp * thickness,
            end - perp * thickness,
            end,
            start
        };
        m_pieces.push_back(piece);
    }

    const std::vector<TerrainPiece>& getTerrainPieces() const {
        return m_pieces;
    }

private:
    std::vector<TerrainPiece> m_pieces;
};