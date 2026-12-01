//
// Created by goksu on 2/25/20.
//

#include <fstream>
#include "Scene.hpp"
#include "Vector.hpp"
#include "global.hpp"
#include "Renderer.hpp"
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>

inline float deg2rad(const float& deg) { return deg * M_PI / 180.0; }

const float EPSILON = 0.00001;

const int cameraGridSize = 3; // cameras = cameraGridSize * cameraGridSize
const float spacing = 4.0f;   // camera space
const int spp = 64;    // change the spp value to change sample ammount

// The main render function. This where we iterate over all pixels in the image,
// generate primary rays and cast these rays into the scene. The content of the
// framebuffer is saved to a file.
void Renderer::Render(const Scene& scene)
{

    float scale = tan(deg2rad(scene.fov * 0.5));
    float imageAspectRatio = scene.width / (float)scene.height;
    
    Vector3f eye_pos(278, 273, -800);
    
    std::vector<Vector3f> cameraPositions;
    cameraPositions.reserve(cameraGridSize * cameraGridSize);

    const int pixelsPerView = scene.width * scene.height;
    


    for (int v = 0; v < cameraGridSize; ++v) {
        for (int u = 0; u < cameraGridSize; ++u) {
            float offsetX = (u - cameraGridSize / 2) * spacing;
            float offsetY = (v - cameraGridSize / 2) * spacing;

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
            UpdateProgress(completedRows / float(scene.height) * cameras);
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


    // save framebuffer to file
    for (int cameraIndex = 0; cameraIndex < cameras; ++cameraIndex) {

        std::string filename = "view_" + std::to_string(cameraIndex) + ".ppm";
        FILE* fp = fopen(filename.c_str(), "wb");

        (void)fprintf(fp, "P6\n%d %d\n255\n", scene.width, scene.height);

        for (auto i = 0; i < scene.height * scene.width; ++i) {


            int index = cameraIndex * pixelsPerView + i;

            static unsigned char color[3];
            color[0] = (unsigned char)(255 * std::pow(clamp(0, 1, lightField[index].x), 0.6f));
            color[1] = (unsigned char)(255 * std::pow(clamp(0, 1, lightField[index].y), 0.6f));
            color[2] = (unsigned char)(255 * std::pow(clamp(0, 1, lightField[index].z), 0.6f));
            fwrite(color, 1, 3, fp);
        }
        fclose(fp);  
        std::cout << "Saved: " << filename << "\n";
    }
  
}
