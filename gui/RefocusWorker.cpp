#include "RefocusWorker.hpp"
#include "Refocusing.hpp"
#include <chrono>
#include <mutex>
#include <utility>

RefocusWorker::RefocusWorker(const LightField &field) : field(field),worker(&RefocusWorker::run, this){}

RefocusWorker::~RefocusWorker(){
    {
        std::lock_guard<std::mutex> lock(mutex);
        stopping = true;
    }

    cv.notify_one();
    if (worker.joinable()) {
        worker.join();
    }
}

void RefocusWorker::request(float depth) {
    {
        std::lock_guard<std::mutex> lock(mutex);
        requestedDepth = depth;
        hasRequest = true;
        hasResult = false;
    }
    cv.notify_one();
}
bool RefocusWorker::tryTakeResult(std::vector<Vector3f> &outImage, double &outMs) {
    std::lock_guard<std::mutex> lock(mutex);

    if (!hasResult) {
        return false;
    }
    outImage = std::move(result);
    outMs = elapsedMs;
    hasResult = false;
    
    return true;
}

void RefocusWorker::run() {
    while (true) {

        float depth; 
        {
            std::unique_lock<std::mutex> lock(mutex);
            cv.wait(lock, [this] {
                return stopping || hasRequest;
            });
            if (stopping) {
                break;
            }

            depth = requestedDepth;
            hasRequest = false;
        }
        const auto start = std::chrono::steady_clock::now();

        auto image = refocus(
            field.pixels,
            field.width,
            field.height,
            field.gridSize,
            field.spacing,
            field.fov,
            depth
        );

        const double ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start
        ).count();

        {
            std::lock_guard<std::mutex> lock(mutex);

            if (stopping || hasRequest)
                continue;

            result = std::move(image);
            elapsedMs = ms;
            hasResult = true;
        }
    }
}