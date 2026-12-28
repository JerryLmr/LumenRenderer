#pragma once

#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <cstdint>

#include "LightField.hpp"
#include "Vector.hpp"

class RefocusWorker
{
public:
    explicit RefocusWorker(const LightField& field);
    ~RefocusWorker();
    void request(float depth);
    bool tryTakeResult(std::vector<Vector3f>& image,double& ms);

private:
    const LightField& field;

    // 线程同步
    std::mutex mutex;
    std::condition_variable cv;
    bool stopping = false;

    // GUI -> Worker
    bool hasRequest = false;
    float requestedDepth = 800.0f;

    // Worker -> GUI
    bool hasResult = false;
    std::vector<Vector3f> result;
    double elapsedMs = 0.0;

    void run();

    // 工作线程
    std::thread worker;
    
};