#pragma once

#include <vector>
#include "Vector.hpp"

std::vector<Vector3f> refocus(
    const std::vector<Vector3f>& lightField,
    int width,
    int height,
    int gridSize,
    float spacing,
    float fov,
    float focusDepth
);