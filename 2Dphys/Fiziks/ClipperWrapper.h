#pragma once

#include <glm/glm.hpp>
#include <vector>
#define CLIPPER2_HEADER_ONLY
#include "clipper2/clipper.h"

namespace ClipperWrapper {

    // Convert glm::vec2 vertices to Clipper2 PathD
    inline Clipper2Lib::PathD toClipperPath(const std::vector<glm::vec2>& vertices) {
        Clipper2Lib::PathD path;
        path.reserve(vertices.size());

        for (const auto& v : vertices) {
            path.push_back(Clipper2Lib::PointD(v.x, v.y));
        }

        return path;
    }

    // Convert Clipper2 PathD to glm::vec2 vertices
    inline std::vector<glm::vec2> fromClipperPath(const Clipper2Lib::PathD& path) {
        std::vector<glm::vec2> vertices;
        vertices.reserve(path.size());

        for (const auto& p : path) {
            vertices.push_back(glm::vec2(p.x, p.y));
        }

        return vertices;
    }

    // Subtract chip polygon from original polygon (boolean difference)
    inline std::vector<glm::vec2> subtractPolygon(
        const std::vector<glm::vec2>& original,
        const std::vector<glm::vec2>& chip
    ) {
        if (original.size() < 3 || chip.size() < 3) {
            return original; // Invalid polygons
        }

        // Convert to Clipper2 format
        Clipper2Lib::PathD originalPath = toClipperPath(original);
        Clipper2Lib::PathD chipPath = toClipperPath(chip);

        // Create paths containers
        Clipper2Lib::PathsD subject;
        subject.push_back(originalPath);

        Clipper2Lib::PathsD clip;
        clip.push_back(chipPath);

        // Perform boolean difference (original - chip)
        Clipper2Lib::PathsD solution = Clipper2Lib::Difference(subject, clip, Clipper2Lib::FillRule::NonZero);

        // Handle result
        if (solution.empty()) {
            // Chip completely removed the polygon - return original to be safe
            return original;
        }

        // Take the largest resulting polygon (in case difference creates multiple pieces)
        size_t largestIndex = 0;
        double largestArea = 0.0;

        for (size_t i = 0; i < solution.size(); i++) {
            double area = std::abs(Clipper2Lib::Area(solution[i]));
            if (area > largestArea) {
                largestArea = area;
                largestIndex = i;
            }
        }

        // Convert back to glm::vec2
        return fromClipperPath(solution[largestIndex]);
    }

    // Union two polygons together
    inline std::vector<glm::vec2> unionPolygons(
        const std::vector<glm::vec2>& poly1,
        const std::vector<glm::vec2>& poly2
    ) {
        if (poly1.size() < 3) return poly2;
        if (poly2.size() < 3) return poly1;

        Clipper2Lib::PathsD subject;
        subject.push_back(toClipperPath(poly1));

        Clipper2Lib::PathsD clip;
        clip.push_back(toClipperPath(poly2));

        Clipper2Lib::PathsD solution = Clipper2Lib::Union(subject, clip, Clipper2Lib::FillRule::NonZero);

        if (solution.empty()) return poly1;

        return fromClipperPath(solution[0]);
    }

    // Intersect two polygons
    inline std::vector<glm::vec2> intersectPolygons(
        const std::vector<glm::vec2>& poly1,
        const std::vector<glm::vec2>& poly2
    ) {
        if (poly1.size() < 3 || poly2.size() < 3) {
            return std::vector<glm::vec2>();
        }

        Clipper2Lib::PathsD subject;
        subject.push_back(toClipperPath(poly1));

        Clipper2Lib::PathsD clip;
        clip.push_back(toClipperPath(poly2));

        Clipper2Lib::PathsD solution = Clipper2Lib::Intersect(subject, clip, Clipper2Lib::FillRule::NonZero);

        if (solution.empty()) return std::vector<glm::vec2>();

        return fromClipperPath(solution[0]);
    }

} // namespace ClipperWrapper