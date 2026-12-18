#pragma once
#include <algorithm>
#include <string>

// 引擎层：性能优化系统
class PerformanceMonitor {
public:
    double frameMs = 16.6;
    double fps = 60.0;
    double quality = 1.0;

    void sample(double dt) {
        double ms = dt * 1000.0;
        frameMs = frameMs * 0.9 + ms * 0.1;
        fps = 1000.0 / std::max(1.0, frameMs);
        if (frameMs > 30.0) {
            low_++;
            if (low_ > 45 && quality > 0.55) {
                quality = std::max(0.55, quality - 0.1);
                low_ = 0;
            }
        } else {
            low_ = 0;
        }
    }

    std::string label() const {
        return std::to_string(static_cast<int>(fps + 0.5)) + " FPS";
    }

private:
    int low_ = 0;
};
