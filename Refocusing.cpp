#include "Refocusing.hpp"

#include <cmath>
#include <cstdint>
#include <algorithm>
#include <stdexcept>
#include "Vector.hpp"
#include "global.hpp"

std::vector<Vector3f> refocus(
    const std::vector<Vector3f>& lightField,
    int width,
    int height,
    int gridSize,
    float spacing,
    float fov,
    float focusDepth
) {
    if (width <= 0 || height <= 0 || gridSize <= 0 ||
        !std::isfinite(focusDepth) || focusDepth <= 0.0f ||
        !std::isfinite(spacing) || spacing < 0.0f ||
        !std::isfinite(fov) || fov <= 0.0f || fov >= 180.0f) {
        throw std::invalid_argument("Invalid refocusing parameters");
    }

    // Bound products before the algorithm's integer indexing.
    size_t count = 1;
    for (int dimension : {width, height, gridSize, gridSize}) {
        if (size_t(dimension) > size_t(INT32_MAX) / count)
            throw std::invalid_argument("Light field dimensions are too large");
        count *= dimension;
    }
    const int pixelsPerView = width * height;
    const int cameraCount = gridSize * gridSize;

    if (lightField.size() !=
        static_cast<size_t>(cameraCount) * pixelsPerView) {
        throw std::invalid_argument("Invalid light field buffer size");
    }

    
    const float scale = std::tan(fov * M_PI / 360.0f);
    const float aspectRatio = float(width) / height;
    const float center = (gridSize - 1) / 2.0f;

    std::vector<Vector3f> result(pixelsPerView);

    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {

            Vector3f sum(0.0f);
            int validSamples = 0;

            for (int v = 0; v < gridSize; ++v) {
                for (int u = 0; u < gridSize; ++u) {

                    float offsetX = (u - center) * spacing;
                    float offsetY = (v - center) * spacing;

                    // Pixel disparity at the desired focus depth
                    float shiftX =
                        offsetX * width /
                        (2.0f * focusDepth * aspectRatio * scale);

                    float shiftY =
                        offsetY * height /
                        (2.0f * focusDepth * scale);

                    // Coordinates in the current sub-aperture image
                    float sampleX = i + shiftX;
                    float sampleY = j + shiftY;

                    if (!std::isfinite(sampleX) || !std::isfinite(sampleY) ||
                        sampleX < 0 || sampleX > width - 1||
                        sampleY < 0 || sampleY > height - 1)
                        continue;

                    int x0 = std::floor(sampleX);            //采样点左上角横坐标
                    int x1 = std::min(x0 + 1,width - 1);  //采样点右上角横坐标
                    int y0 = std::floor(sampleY);           //采样点左上角纵坐标
                    int y1 = std::min(y0 + 1,height - 1);//采样点左下角纵坐标

                    int viewStart = (v * gridSize + u)* pixelsPerView;
                        
                    Vector3f topLeft = lightField[viewStart + y0 * width + x0];
                    Vector3f topRight = lightField[viewStart + y0 * width + x1];
                    Vector3f botLeft = lightField[viewStart + y1 * width + x0];
                    Vector3f botRight = lightField[viewStart + y1 * width + x1];

                    float tx = sampleX - x0;    //tx ty得到比例
                    float ty = sampleY - y0;

                    Vector3f Top = (1 - tx) * topLeft + tx * topRight;
                    Vector3f Bot = (1 - tx) * botLeft + tx * botRight;                    

                    sum += (1 - ty) * Top + ty * Bot;
                    ++validSamples;
                }
            }

            if (validSamples > 0) {
                result[j * width + i] =
                    sum / static_cast<float>(validSamples);
            }
        }
    }

    return result;
}
