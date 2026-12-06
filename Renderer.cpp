//
// Created by goksu on 2/25/20.
//

#include <fstream>
#include "Scene.hpp"
#include "Vector.hpp"
#include "global.hpp"
#include "LightField.hpp"
#include "Renderer.hpp"
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>
#include <stdexcept>
#include <string>


inline float deg2rad(const float& deg) { return deg * M_PI / 180.0; }

const float EPSILON = 0.00001;

const int cameraGridSize = 7; // cameras = cameraGridSize * cameraGridSize
const float spacing = 16.0f;   // camera space
const int spp = 16;    // change the spp value to change sample ammount

// The main render function. This where we iterate over all pixels in the image,
// generate primary rays and cast these rays into the scene. The content of the
// linear light field is returned for persistence by the caller.
LightField Renderer::Render(const Scene& scene)
{

    float scale = tan(deg2rad(scene.fov * 0.5));
    float imageAspectRatio = scene.width / (float)scene.height;
    
    Vector3f eye_pos(278, 273, -800);
    
    std::vector<Vector3f> cameraPositions;
    cameraPositions.reserve(cameraGridSize * cameraGridSize);

    const int pixelsPerView = scene.width * scene.height;
    


    for (int v = 0; v < cameraGridSize; ++v) {
        for (int u = 0; u < cameraGridSize; ++u) {

            float center = (cameraGridSize - 1) / 2.0f;
            float offsetX = (u - center) * spacing;
            float offsetY = (v - center) * spacing;

            Vector3f cameraPos =
                eye_pos + Vector3f(offsetX, offsetY, 0);

            cameraPositions.push_back(cameraPos);
        }
    }       //初始化每个摄像机的位置

    const int cameras = cameraPositions.size();
    std::vector<Vector3f> lightField(cameras * pixelsPerView);

    unsigned int threadCount = std::thread::hardware_concurrency();
    if (threadCount == 0) {
        threadCount = 1;
    }
    
    int completedRows = 0;
    std::mutex progressMutex;
    for (int cameraIndex = 0; cameraIndex < cameras; cameraIndex++) {

        const Vector3f cameraPos = cameraPositions[cameraIndex];
        std::atomic<int> nextRow{0};

        auto worker = [&]() {
        while (true) {
            int j = nextRow.fetch_add(1);
            if (j >= scene.height)
                break;

            for (int i = 0; i < scene.width; ++i) {
                float x = (2 * (i + 0.5) / (float)scene.width - 1) *
                      imageAspectRatio * scale;
                float y = (1 - 2 * (j + 0.5) / (float)scene.height) * scale;
                Vector3f dir = normalize(Vector3f(-x, y, 1));

                int index = cameraIndex * pixelsPerView + j * scene.width + i;

                for (int k = 0; k < spp; ++k) {
                    lightField[index] += scene.castRay(Ray(cameraPos,dir), 0) / spp;
                }
            }

            std::lock_guard<std::mutex> lock(progressMutex);
            ++completedRows;
            UpdateProgress(completedRows / (float(scene.height) * cameras));
            }
        };

        std::vector<std::thread> threads;
        for (unsigned int t = 0; t < threadCount; ++t) {
            threads.emplace_back(worker);
        }

        for (auto& thread : threads) {
            thread.join();
        }

        std::cout << "\nCamera "
          << cameraIndex + 1
          << "/" << cameras
          << " completed." << std::endl;
    };


    return {scene.width, scene.height, cameraGridSize, spacing,
            static_cast<float>(scene.fov), std::move(lightField)};
}
