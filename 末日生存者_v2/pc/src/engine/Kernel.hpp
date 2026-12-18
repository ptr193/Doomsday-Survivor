#pragma once
#include <functional>
#include <algorithm>
#include "raylib.h"
#include "Clock.hpp"
#include "Tasks.hpp"
#include "Perf.hpp"

// 引擎层：连接调用系统 + 主循环
class EngineKernel {
public:
    EngineKernel(GameClock& clock, TaskSystem& tasks, PerformanceMonitor& perf)
        : clock_(clock), tasks_(tasks), perf_(perf) {}

    void start(const std::function<void(double)>& update, const std::function<void()>& render) {
        double last = GetTime();
        while (!WindowShouldClose()) {
            double now = GetTime();
            double dt = std::min(now - last, 0.05);
            last = now;
            perf_.sample(dt);
            clock_.update(dt);
            tasks_.update(dt);
            update(dt);
            render();
            EndDrawing();
        }
    }

private:
    GameClock& clock_;
    TaskSystem& tasks_;
    PerformanceMonitor& perf_;
};
