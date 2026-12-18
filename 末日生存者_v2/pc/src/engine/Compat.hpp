#pragma once
#include <cstdint>
#include <string>
#include <nlohmann/json.hpp>

// 引擎层：跨版本兼容 + 存档校验（FNV-1a，与手机端算法一致）
namespace compat {

inline constexpr const char* kEngineVersion = "2.0.0";
inline constexpr int kSaveVersion = 2;

inline std::string checksum(const std::string& text) {
    uint32_t h = 2166136261u;
    for (unsigned char c : text) {
        h ^= c;
        h = static_cast<uint32_t>(h * 16777619u);
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%x", h);
    return buf;
}

inline std::string checksum(const nlohmann::json& j) {
    return checksum(j.dump());
}

inline nlohmann::json migrateSave(nlohmann::json data) {
    if (!data.is_object()) return nullptr;
    if (!data.contains("version")) data["version"] = 1;
    if (data["version"].get<int>() < 2) {
        if (!data.contains("story")) data["story"] = nlohmann::json::object();
        if (!data["story"].contains("generated")) data["story"]["generated"] = nlohmann::json::array();
        if (!data["story"].contains("submissions")) data["story"]["submissions"] = nlohmann::json::array();
        data["version"] = 2;
    }
    return data;
}

inline nlohmann::json makeEnvelope(const nlohmann::json& payload) {
    nlohmann::json env;
    env["signature"] = checksum(payload);
    env["payload"] = payload;
    return env;
}

inline nlohmann::json verifyEnvelope(const nlohmann::json& env) {
    if (!env.is_object() || !env.contains("payload") || !env.contains("signature")) return nullptr;
    std::string sig = env["signature"].get<std::string>();
    if (checksum(env["payload"]) != sig) return nullptr;
    return migrateSave(env["payload"]);
}

}  // namespace compat
