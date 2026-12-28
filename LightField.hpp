#pragma once

#include <string>
#include <vector>
#include "Vector.hpp"

struct LightField
{
    int width;
    int height;
    int gridSize;
    float spacing;
    float fov;
    std::vector<Vector3f> pixels;
};

void saveLightField(const std::string& filename, const LightField& field);
LightField loadLightField(const std::string& filename);
void savePPM(const std::string& filename, int width, int height,
             const Vector3f* pixels);
