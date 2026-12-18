#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

// 引擎层：事件总线
class EventBus {
public:
    using Handler = std::function<void(const std::string&)>;

    void on(const std::string& type, Handler fn) {
        handlers_[type].push_back(std::move(fn));
    }

    void emit(const std::string& type, const std::string& payload = "") const {
        auto it = handlers_.find(type);
        if (it == handlers_.end()) return;
        for (const auto& fn : it->second) {
            try {
                fn(payload);
            } catch (...) {
            }
        }
    }

private:
    std::map<std::string, std::vector<Handler>> handlers_;
};
