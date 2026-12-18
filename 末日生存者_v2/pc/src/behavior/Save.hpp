#pragma once
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "../engine/Compat.hpp"

// 行为层：存档系统（PC/手机共用同一 JSON 存档格式）
struct SaveSlotInfo {
    std::string slot;
    bool exists = false;
    nlohmann::json meta = nlohmann::json::object();
    long long savedAt = 0;
};

class SaveManager {
public:
    std::filesystem::path dir = "saves";

    explicit SaveManager(const std::string& saveDir = "saves") : dir(saveDir) {}

    std::filesystem::path pathFor(const std::string& slot) const {
        return dir / ("slot_" + slot + ".json");
    }

    bool save(const std::string& slot, nlohmann::json payload) {
        try {
            std::filesystem::create_directories(dir);
            payload["format"] = "doomsday-survivor-save";
            payload["version"] = compat::kSaveVersion;
            payload["savedAt"] = static_cast<long long>(std::time(nullptr));
            nlohmann::json env = compat::makeEnvelope(payload);
            std::ofstream out(pathFor(slot), std::ios::binary);
            if (!out) return false;
            out << env.dump(2);
            return true;
        } catch (const std::exception& e) {
            std::cerr << "[Save] 写入失败: " << e.what() << "\n";
            return false;
        }
    }

    nlohmann::json load(const std::string& slot) const {
        try {
            auto p = pathFor(slot);
            if (!std::filesystem::exists(p)) return nullptr;
            std::ifstream in(p, std::ios::binary);
            nlohmann::json j;
            in >> j;
            if (j.is_object() && j.contains("payload") && j.contains("signature")) {
                return compat::verifyEnvelope(j);
            }
            // 兼容直接存放的 payload（跨端手动拷贝的裸存档）
            if (j.is_object() && j.contains("format") && j["format"] == "doomsday-survivor-save") {
                return compat::migrateSave(j);
            }
            return nullptr;
        } catch (const std::exception&) {
            return nullptr;
        }
    }

    bool remove(const std::string& slot) const {
        try {
            return std::filesystem::remove(pathFor(slot));
        } catch (const std::exception&) {
            return false;
        }
    }

    std::vector<SaveSlotInfo> list() const {
        std::vector<SaveSlotInfo> out;
        for (const char* s : {"auto", "1", "2", "3"}) {
            SaveSlotInfo info;
            info.slot = s;
            auto data = load(s);
            if (data.is_object()) {
                info.exists = true;
                info.meta = data.value("meta", nlohmann::json::object());
                info.savedAt = data.value("savedAt", 0LL);
            }
            out.push_back(info);
        }
        return out;
    }
};
