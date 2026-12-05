#include "Renderer.hpp"
#include "Scene.hpp"
#include "Triangle.hpp"
#include "Sphere.hpp"
#include "Vector.hpp"
#include "global.hpp"
#include <chrono>
#include <string>
#include "LightField.hpp"
#include "Refocusing.hpp"

// In the main function of the program, we create the scene (create objects and
// lights) as well as set the options for the render (image width and height,
// maximum recursion depth, field-of-view, etc.). We then call the render
// function().
int main(int argc, char** argv)
{

    try {
        if (argc >= 2 && std::string(argv[1]) == "refocus") {
            if (argc < 3 || argc > 5)
                throw std::invalid_argument("Usage: LumenRenderer refocus <depth> [lightfield.bin] [output.ppm]");
            size_t used = 0;
            const float depth = std::stof(argv[2], &used);
            if (used != std::string(argv[2]).size() || !std::isfinite(depth) || depth <= 0)
                throw std::invalid_argument("Depth must be a finite positive number");
            const auto field = loadLightField(argc >= 4 ? argv[3] : "lightfield.bin");
            const auto image = refocus(field.pixels, field.width, field.height,
                                       field.gridSize, field.spacing, field.fov, depth);
            const std::string output = argc >= 5 ? argv[4] : "refocused.ppm";
            savePPM(output, field.width, field.height, image.data());
            std::cout << "Saved: " << output << "\n";
            return 0;
        }
        if (argc < 2 || std::string(argv[1]) != "render" ||
            (argc != 2 && argc != 3 && argc != 5))
            throw std::invalid_argument("Usage: LumenRenderer render [lightfield.bin [width height]]\n"
                                        "       LumenRenderer refocus <depth> [lightfield.bin] [output.ppm]");
        int width = 784, height = 784;
        if (argc == 5) {
            size_t wUsed = 0, hUsed = 0;
            width = std::stoi(argv[3], &wUsed);
            height = std::stoi(argv[4], &hUsed);
            if (wUsed != std::string(argv[3]).size() || hUsed != std::string(argv[4]).size() ||
                width <= 0 || height <= 0 || uint64_t(width) * height > 512ull * 1024 * 1024 / (9 * 12))
                throw std::invalid_argument("Invalid render dimensions (512 MiB light field limit)");
        }
        Scene scene(width, height);

        Material* red = new Material(DIFFUSE, Vector3f(0.0f));
        red->Kd = Vector3f(0.63f, 0.065f, 0.05f);
        Material* green = new Material(DIFFUSE, Vector3f(0.0f));
        green->Kd = Vector3f(0.14f, 0.45f, 0.091f);
        Material* white = new Material(DIFFUSE, Vector3f(0.0f));
        white->Kd = Vector3f(0.725f, 0.71f, 0.68f);
        Material* light = new Material(DIFFUSE, (8.0f * Vector3f(0.747f+0.058f, 0.747f+0.258f, 0.747f) + 15.6f * Vector3f(0.740f+0.287f,0.740f+0.160f,0.740f) + 18.4f *Vector3f(0.737f+0.642f,0.737f+0.159f,0.737f)));
        light->Kd = Vector3f(0.65f);
        Material* glossy = new Material(MICROFACET);
        glossy->Kd = Vector3f(0.725f, 0.71f, 0.68f);
        glossy->roughness = 0.4f;
        glossy->F0 = Vector3f(0.04f);
        MeshTriangle floor("../models/cornellbox/floor.obj", white);
        MeshTriangle shortbox("../models/cornellbox/shortbox.obj", glossy);
        MeshTriangle tallbox("../models/cornellbox/tallbox.obj", white);
        MeshTriangle left("../models/cornellbox/left.obj", red);
        MeshTriangle right("../models/cornellbox/right.obj", green);
        MeshTriangle light_("../models/cornellbox/light.obj", light);
        scene.Add(&floor);
        scene.Add(&shortbox);
        scene.Add(&tallbox);
        scene.Add(&left);
        scene.Add(&right);
        scene.Add(&light_);

        scene.buildBVH();

        Renderer r;

        auto start = std::chrono::system_clock::now();
        const auto field = r.Render(scene);
        const std::string filename = argc >= 3 ? argv[2] : "lightfield.bin";
        saveLightField(filename, field);
        std::cout << "Saved: " << filename << "\n";
        for (int camera = 0; camera < field.gridSize * field.gridSize; ++camera)
            savePPM("view_" + std::to_string(camera) + ".ppm", field.width, field.height,
                    field.pixels.data() + size_t(camera) * field.width * field.height);
        auto stop = std::chrono::system_clock::now();

        std::cout << "Render complete: \n";
        std::cout << "Time taken: " << std::chrono::duration_cast<std::chrono::hours>(stop - start).count() << " hours\n";
        std::cout << "          : " << std::chrono::duration_cast<std::chrono::minutes>(stop - start).count() << " minutes\n";
        std::cout << "          : " << std::chrono::duration_cast<std::chrono::seconds>(stop - start).count() << " seconds\n";

        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
