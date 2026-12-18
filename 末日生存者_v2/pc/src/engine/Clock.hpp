#pragma once
#include <cmath>
#include <string>
#include <nlohmann/json.hpp>

// 引擎层：时间系统（昼夜 / 季节 / 日期）
class GameClock {
public:
    inline static constexpr const char* kSeasons[4] = {"春", "夏", "秋", "冬"};

    double dayLength = 240.0;   // 现实秒数 = 一个游戏日
    double totalSeconds = 8 * 3600.0;

    explicit GameClock(double dayLen = 240.0, int startHour = 8)
        : dayLength(dayLen), totalSeconds(startHour * 3600.0) {}

    void update(double dt) {
        totalSeconds += dt * (86400.0 / dayLength);
    }

    int day() const { return static_cast<int>(totalSeconds / 86400.0) + 1; }
    double hour() const { return std::fmod(totalSeconds, 86400.0) / 3600.0; }
    int minute() const { return static_cast<int>(std::fmod(totalSeconds, 3600.0) / 60.0); }
    int seasonIndex() const { return ((day() - 1) / 3) % 4; }
    const char* season() const { return kSeasons[seasonIndex()]; }
    bool isNight() const { return hour() < 6.0 || hour() >= 18.0; }

    const char* phase() const {
        double h = hour();
        if (h < 5) return "深夜";
        if (h < 8) return "清晨";
        if (h < 12) return "上午";
        if (h < 14) return "正午";
        if (h < 18) return "下午";
        if (h < 22) return "黄昏";
        return "夜晚";
    }

    double darkness() const {
        double h = hour();
        if (h >= 20 || h < 4) return 0.6;
        if (h >= 18) return 0.6 * (1.0 - (h - 18) / 2.0);
        if (h < 6) return 0.6 * (1.0 - (6 - h) / 2.0);
        return 0.0;
    }

    std::string format() const {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", static_cast<int>(hour()), minute());
        return buf;
    }

    nlohmann::json serialize() const {
        return nlohmann::json{{"dayLength", dayLength}, {"totalSeconds", totalSeconds}};
    }

    void load(const nlohmann::json& j) {
        if (!j.is_object()) return;
        dayLength = j.value("dayLength", dayLength);
        totalSeconds = j.value("totalSeconds", totalSeconds);
    }
};
