#pragma once

struct FractureConfig {
    // Chip generation parameters
    int minChipVerts = 3;
    int chipVertVariation = 3;           // Total vertices = minChipVerts + rand(0, chipVertVariation)
    float chipSizeRatio = 0.15f;         // Chip radius = impactStrength × chipSizeRatio

    // Crack generation parameters
    float crackLengthRatio = 0.4f;       // Crack length = impactStrength × crackLengthRatio
    float baseCrackProbability = 0.7f;   // Base probability of crack appearing on chip vertex

    // Crack propagation parameters
    float averageSegmentLength = 0.3f;   // Average distance before crack deviates or branches
    float deviationAngle = 0.3f;         // Max angle deviation in radians (~17 degrees)
    float branchProbability = 0.3f;      // Probability of branching instead of deviating
    float branchAngle = 0.5f;            // Angle of branch from parent crack (~28 degrees)

    // Crack extension parameters
    float crackExtensionRadius = 0.4f;   // Radius around impact to extend existing cracks
    float crackExtensionRatio = 0.3f;    // Extension length = impactStrength × crackExtensionRatio

    // Tolerances
    float edgeSnapThreshold = 0.02f;     // Distance to consider point "on edge"
    float crackSnapThreshold = 0.01f;    // Distance to snap crack endpoints together
    float crackIntersectionThreshold = 0.01f;  // Distance to detect crack intersection
};