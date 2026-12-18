#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

// 引擎层：启动系统
class StartupSystem {
public:
    void add(const std::string& name, std::function<void()> fn) {
        steps_.emplace_back(name, std::move(fn));
    }

    bool boot(std::vector<std::string>* log = nullptr) {
        for (auto& step : steps_) {
            try {
                step.second();
                if (log) log->push_back("OK " + step.first);
            } catch (const std::exception& e) {
                if (log) log->push_back("FAIL " + step.first + ": " + e.what());
                return false;
            }
        }
        return true;
    }

private:
    std::vector<std::pair<std::string, std::function<void()>>> steps_;
};
