#pragma once

#include <glm/glm.hpp>
#include <vector>

// Single segment of a crack
struct CrackSegment {
    glm::vec2 start;
    glm::vec2 end;
    int parentCrackID;      // Which crack this belongs to
    int segmentIndex;       // Position in the crack's segment list
    bool canGrow;           // Can this endpoint be extended?

    CrackSegment()
        : start(0.0f), end(0.0f), parentCrackID(-1), segmentIndex(0), canGrow(false) {}

    CrackSegment(const glm::vec2& s, const glm::vec2& e, int crackID, int idx, bool grow = true)
        : start(s), end(e), parentCrackID(crackID), segmentIndex(idx), canGrow(grow) {}
};

// A crack is a series of connected segments
struct Crack {
    int id;
    std::vector<CrackSegment> segments;
    float totalLength;
    glm::vec2 growthDirection;  // Direction of the last segment (for extension)

    Crack() : id(-1), totalLength(0.0f), growthDirection(0.0f) {}

    Crack(int crackID) : id(crackID), totalLength(0.0f), growthDirection(0.0f) {}

    glm::vec2 getStartPoint() const {
        return segments.empty() ? glm::vec2(0.0f) : segments.front().start;
    }

    glm::vec2 getEndPoint() const {
        return segments.empty() ? glm::vec2(0.0f) : segments.back().end;
    }

    bool isEmpty() const {
        return segments.empty();
    }

    void addSegment(const CrackSegment& segment) {
        segments.push_back(segment);
        totalLength += glm::length(segment.end - segment.start);

        // Update growth direction
        if (!segments.empty()) {
            glm::vec2 dir = segment.end - segment.start;
            if (glm::length(dir) > 0.001f) {
                growthDirection = glm::normalize(dir);
            }
        }
    }
};