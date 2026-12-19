#pragma once
#include <algorithm>
#include <string>
#include <nlohmann/json.hpp>

// 行为层：全局设置（与手机端字段保持一致）
struct GameSettings {
    int masterVolume = 70;
    int sfxVolume = 80;
    int musicVolume = 50;
    bool screenShake = true;
    bool damageNumbers = true;
    bool targetLock = true;
    bool showFps = false;
    bool minimap = true;
    bool fullscreen = false;
    bool vibration = true;
    std::string particleDensity = "high";  // low / medium / high
    std::string difficulty = "normal";     // easy / normal / hard
    int brightness = 100;                  // 70 - 130
    int uiScale = 100;                     // 85 - 120
    int autosaveInterval = 25;             // 秒

    double damageMul() const {
        if (difficulty == "easy") return 0.75;
        if (difficulty == "hard") return 1.3;
        return 1.0;
    }

    double particleFactor() const {
        if (particleDensity == "low") return 0.35;
        if (particleDensity == "medium") return 0.65;
        return 1.0;
    }

    double uiScaleFactor() const { return uiScale / 100.0; }

    void reset() { *this = GameSettings{}; }

    nlohmann::json toJson() const {
        return nlohmann::json{
            {"masterVolume", masterVolume}, {"sfxVolume", sfxVolume}, {"musicVolume", musicVolume},
            {"screenShake", screenShake}, {"damageNumbers", damageNumbers}, {"targetLock", targetLock},
            {"showFps", showFps}, {"minimap", minimap}, {"fullscreen", fullscreen}, {"vibration", vibration},
            {"particleDensity", particleDensity}, {"difficulty", difficulty},
            {"brightness", brightness}, {"uiScale", uiScale}, {"autosaveInterval", autosaveInterval},
        };
    }

    void load(const nlohmann::json& j) {
        if (!j.is_object()) return;
        auto getInt = [&](const char* k, int d) {
            return (j.contains(k) && j[k].is_number()) ? j[k].get<int>() : d;
        };
        auto getBool = [&](const char* k, bool d) {
            return (j.contains(k) && j[k].is_boolean()) ? j[k].get<bool>() : d;
        };
        masterVolume = std::clamp(getInt("masterVolume", masterVolume), 0, 100);
        sfxVolume = std::clamp(getInt("sfxVolume", sfxVolume), 0, 100);
        musicVolume = std::clamp(getInt("musicVolume", musicVolume), 0, 100);
        screenShake = getBool("screenShake", screenShake);
        damageNumbers = getBool("damageNumbers", damageNumbers);
        targetLock = getBool("targetLock", targetLock);
        showFps = getBool("showFps", showFps);
        minimap = getBool("minimap", minimap);
        fullscreen = getBool("fullscreen", fullscreen);
        vibration = getBool("vibration", vibration);
        particleDensity = j.value("particleDensity", particleDensity);
        if (particleDensity != "low" && particleDensity != "medium" && particleDensity != "high") particleDensity = "high";
        difficulty = j.value("difficulty", difficulty);
        if (difficulty != "easy" && difficulty != "normal" && difficulty != "hard") difficulty = "normal";
        brightness = std::clamp(getInt("brightness", brightness), 70, 130);
        uiScale = std::clamp(getInt("uiScale", uiScale), 85, 120);
        autosaveInterval = std::clamp(getInt("autosaveInterval", autosaveInterval), 10, 120);
    }
};
