#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <queue>
#include <unordered_set>
#include <unordered_map>
#include "CrackData.h"
#include "ClipperWrapper.h"
#include "GeometryUtils.h"

struct SplitResult {
    bool isDivided;
    std::vector<std::vector<glm::vec2>> fragments;
    std::vector<glm::vec2> dividingLine;  // For debugging/visualization

    SplitResult() : isDivided(false) {}
};

class SplitDetector {
public:
    // Main entry point - uses hybrid approach
    static SplitResult checkAndSplit(const std::vector<glm::vec2>& polygon,
        const std::vector<Crack>& cracks,
        float edgeThreshold = 0.02f) {
        if (cracks.empty()) {
            return SplitResult();
        }

        SplitResult result;
        std::vector<glm::vec2> dividingPath;

        // FAST PATH: Single edge-to-edge crack
        if (hasEdgeToEdgeCrack(polygon, cracks, edgeThreshold, dividingPath)) {
            result.isDivided = true;
            result.dividingLine = dividingPath;
            result.fragments = splitPolygonByPolyline(polygon, dividingPath);
            return result;
        }

        // MEDIUM PATH: Multiple connected cracks forming path
        if (cracks.size() > 1 && hasConnectedPath(polygon, cracks, edgeThreshold, dividingPath)) {
            result.isDivided = true;
            result.dividingLine = dividingPath;
            result.fragments = splitPolygonByPolyline(polygon, dividingPath);
            return result;
        }

        // SLOW PATH: Complex crack network (use Clipper2)
        if (cracks.size() > 5) {
            return clipperBasedSplit(polygon, cracks);
        }

        return result;  // Not divided
    }

private:
    // Check if any single crack goes from edge to edge
    static bool hasEdgeToEdgeCrack(const std::vector<glm::vec2>& polygon,
        const std::vector<Crack>& cracks,
        float threshold,
        std::vector<glm::vec2>& outPath) {
        for (const auto& crack : cracks) {
            if (crack.segments.empty()) continue;

            glm::vec2 start = crack.getStartPoint();
            glm::vec2 end = crack.getEndPoint();

            bool startOnEdge = isOnPolygonEdge(start, polygon, threshold);
            bool endOnEdge = isOnPolygonEdge(end, polygon, threshold);

            if (startOnEdge && endOnEdge) {
                // Build continuous path from crack segments
                outPath.clear();
                for (const auto& seg : crack.segments) {
                    outPath.push_back(seg.start);
                }
                outPath.push_back(crack.segments.back().end);
                return true;
            }
        }
        return false;
    }

    // Check if multiple cracks connect to form edge-to-edge path
    static bool hasConnectedPath(const std::vector<glm::vec2>& polygon,
        const std::vector<Crack>& cracks,
        float threshold,
        std::vector<glm::vec2>& outPath) {
        // Build graph of crack endpoints
        std::vector<glm::vec2> nodes;
        std::vector<std::vector<int>> adjacency;

        // Add all crack endpoints as nodes
        for (const auto& crack : cracks) {
            if (crack.segments.empty()) continue;

            for (const auto& seg : crack.segments) {
                addUniqueNode(nodes, seg.start, threshold * 0.5f);
                addUniqueNode(nodes, seg.end, threshold * 0.5f);
            }
        }

        // Build adjacency list
        adjacency.resize(nodes.size());

        for (const auto& crack : cracks) {
            for (const auto& seg : crack.segments) {
                int startIdx = findNode(nodes, seg.start, threshold * 0.5f);
                int endIdx = findNode(nodes, seg.end, threshold * 0.5f);

                if (startIdx != -1 && endIdx != -1) {
                    adjacency[startIdx].push_back(endIdx);
                    adjacency[endIdx].push_back(startIdx);
                }
            }
        }

        // Find edge nodes
        std::vector<int> edgeNodes;
        for (size_t i = 0; i < nodes.size(); i++) {
            if (isOnPolygonEdge(nodes[i], polygon, threshold)) {
                edgeNodes.push_back(i);
            }
        }

        // Try to find path between any two edge nodes
        for (size_t i = 0; i < edgeNodes.size(); i++) {
            for (size_t j = i + 1; j < edgeNodes.size(); j++) {
                std::vector<int> pathIndices = findPath(adjacency, edgeNodes[i], edgeNodes[j]);

                if (!pathIndices.empty()) {
                    // Convert to positions
                    outPath.clear();
                    for (int idx : pathIndices) {
                        outPath.push_back(nodes[idx]);
                    }
                    return true;
                }
            }
        }

        return false;
    }

    // Clipper2-based split for complex cases
    static SplitResult clipperBasedSplit(const std::vector<glm::vec2>& polygon,
        const std::vector<Crack>& cracks) {
        SplitResult result;

        // Convert cracks to thin rectangles
        Clipper2Lib::PathsD crackPaths;
        for (const auto& crack : cracks) {
            for (const auto& segment : crack.segments) {
                crackPaths.push_back(createThinRect(segment.start, segment.end, 0.005f));
            }
        }

        // Subtract from polygon
        Clipper2Lib::PathsD subject;
        subject.push_back(ClipperWrapper::toClipperPath(polygon));

        Clipper2Lib::PathsD solution = Clipper2Lib::Difference(
            subject, crackPaths, Clipper2Lib::FillRule::NonZero
        );

        if (solution.size() > 1) {
            result.isDivided = true;
            for (const auto& path : solution) {
                result.fragments.push_back(ClipperWrapper::fromClipperPath(path));
            }
        }

        return result;
    }

    // Helper functions
    static bool isOnPolygonEdge(const glm::vec2& point,
        const std::vector<glm::vec2>& polygon,
        float threshold) {
        for (size_t i = 0; i < polygon.size(); i++) {
            size_t j = (i + 1) % polygon.size();

            glm::vec2 closest = GeometryUtils::closestPointOnSegment(point, polygon[i], polygon[j]);
            if (glm::length(point - closest) < threshold) {
                return true;
            }
        }
        return false;
    }

    static void addUniqueNode(std::vector<glm::vec2>& nodes,
        const glm::vec2& node,
        float threshold) {
        for (const auto& n : nodes) {
            if (glm::length(n - node) < threshold) {
                return;  // Already exists
            }
        }
        nodes.push_back(node);
    }

    static int findNode(const std::vector<glm::vec2>& nodes,
        const glm::vec2& pos,
        float threshold) {
        for (size_t i = 0; i < nodes.size(); i++) {
            if (glm::length(nodes[i] - pos) < threshold) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    // BFS pathfinding
    static std::vector<int> findPath(const std::vector<std::vector<int>>& adjacency,
        int start, int end) {
        if (start == end) return {};

        std::queue<int> queue;
        std::unordered_map<int, int> parent;
        std::unordered_set<int> visited;

        queue.push(start);
        visited.insert(start);
        parent[start] = -1;

        while (!queue.empty()) {
            int current = queue.front();
            queue.pop();

            if (current == end) {
                // Reconstruct path
                std::vector<int> path;
                int node = end;
                while (node != -1) {
                    path.push_back(node);
                    node = parent[node];
                }
                std::reverse(path.begin(), path.end());
                return path;
            }

            for (int neighbor : adjacency[current]) {
                if (visited.find(neighbor) == visited.end()) {
                    visited.insert(neighbor);
                    parent[neighbor] = current;
                    queue.push(neighbor);
                }
            }
        }

        return {};  // No path found
    }

    // Create thin rectangle along line segment
    static Clipper2Lib::PathD createThinRect(const glm::vec2& start,
        const glm::vec2& end,
        float width) {
        glm::vec2 dir = end - start;
        float len = glm::length(dir);
        if (len < 0.001f) return Clipper2Lib::PathD();

        dir /= len;
        glm::vec2 perp(-dir.y, dir.x);

        Clipper2Lib::PathD rect;
        rect.push_back(Clipper2Lib::PointD(start.x + perp.x * width, start.y + perp.y * width));
        rect.push_back(Clipper2Lib::PointD(end.x + perp.x * width, end.y + perp.y * width));
        rect.push_back(Clipper2Lib::PointD(end.x - perp.x * width, end.y - perp.y * width));
        rect.push_back(Clipper2Lib::PointD(start.x - perp.x * width, start.y - perp.y * width));

        return rect;
    }

    // Split polygon by polyline (series of connected points)
    static std::vector<std::vector<glm::vec2>> splitPolygonByPolyline(
        const std::vector<glm::vec2>& polygon,
        const std::vector<glm::vec2>& polyline) {

        if (polyline.size() < 2) {
            return { polygon };
        }

        // For simplicity, use first and last point as cutting line
        // In future, could do multiple cuts along polyline
        glm::vec2 start = polyline.front();
        glm::vec2 end = polyline.back();

        return GeometryUtils::splitPolygonByLine(polygon, start, end);
    }
};