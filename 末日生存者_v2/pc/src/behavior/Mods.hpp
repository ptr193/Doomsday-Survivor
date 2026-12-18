#pragma once
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Data.hpp"

// 行为层：MOD 系统（JSON 数据包，导入即可用）
struct ModInfo {
    std::string id, name, version, author, description, sourcePath;
    nlohmann::json data;
    bool enabled = true;
    bool official = true;
};

class ModManager {
public:
    std::vector<ModInfo> mods;

    void loadFrom(const std::string& assetRoot) {
        mods.clear();
        std::filesystem::path modDir = std::filesystem::path(assetRoot) / "mods";
        std::filesystem::path indexPath = modDir / "index.json";
        if (!std::filesystem::exists(indexPath)) return;
        try {
            std::ifstream in(indexPath);
            nlohmann::json idx;
            in >> idx;
            if (idx.contains("mods") && idx["mods"].is_array()) {
                for (const auto& rel : idx["mods"]) {
                    if (!rel.is_string()) continue;
                    std::filesystem::path p = modDir / rel.get<std::string>();
                    if (!std::filesystem::exists(p)) continue;
                    std::ifstream mf(p);
                    nlohmann::json mj;
                    mf >> mj;
                    addMod(mj, p.string(), true);
                }
            }
        } catch (const std::exception&) {
        }
    }

    bool addMod(const nlohmann::json& j, const std::string& source, bool official) {
        if (!j.is_object() || !j.contains("id") || !j.contains("name")) return false;
        ModInfo m;
        m.id = j.value("id", "");
        m.name = j.value("name", m.id);
        m.version = j.value("version", "1.0.0");
        m.author = j.value("author", "未知");
        m.description = j.value("description", "");
        m.sourcePath = source;
        m.data = j;
        m.official = official;
        for (auto& old : mods) {
            if (old.id == m.id) { old = m; return true; }
        }
        mods.push_back(m);
        return true;
    }

    bool importFile(const std::string& path) {
        try {
            std::ifstream in(path);
            if (!in) return false;
            nlohmann::json j;
            in >> j;
            return addMod(j, path, false);
        } catch (const std::exception&) {
            return false;
        }
    }

    void toggle(const std::string& id) {
        for (auto& m : mods) if (m.id == id) m.enabled = !m.enabled;
    }

    bool isEnabled(const std::string& id) const {
        for (const auto& m : mods) if (m.id == id) return m.enabled;
        return false;
    }

    // 将启用的 MOD 合并进 data（在 baseData 基础上）
    void apply(GameData& data) const {
        for (const auto& m : mods) {
            if (!m.enabled) continue;
            const auto& j = m.data;
            if (j.contains("items") && j["items"].is_object()) {
                for (auto it = j["items"].begin(); it != j["items"].end(); ++it) {
                    const auto& v = it.value();
                    ItemDef d;
                    d.id = it.key();
                    d.name = GameData::jstr(v, "name", d.id);
                    d.type = GameData::jstr(v, "type", "special");
                    d.description = GameData::jstr(v, "description", GameData::jstr(v, "desc", ""));
                    d.equip_slot = GameData::jstr(v, "equip_slot", "");
                    d.weight = GameData::jdouble(v, "weight", 0.2);
                    d.value = GameData::jdouble(v, "value", 1.0);
                    d.damage = GameData::jint(v, "damage", 0);
                    d.defense = GameData::jint(v, "defense", 0);
                    d.health_restore = GameData::jint(v, "health_restore", 0);
                    d.stamina_restore = GameData::jint(v, "stamina_restore", 0);
                    d.mental_restore = GameData::jint(v, "mental_restore", 0);
                    d.stackable = v.value("stackable", true);
                    d.max_stack = GameData::jint(v, "max_stack", d.stackable ? 20 : 1);
                    data.items[d.id] = d;
                }
            }
            if (j.contains("recipes") && j["recipes"].is_array()) {
                for (const auto& r : j["recipes"]) {
                    RecipeDef d;
                    d.id = GameData::jstr(r, "id", "");
                    if (d.id.empty()) continue;
                    d.name = GameData::jstr(r, "name", d.id);
                    d.category = GameData::jstr(r, "category", "mod");
                    d.description = GameData::jstr(r, "description", GameData::jstr(r, "desc", ""));
                    d.exp = GameData::jint(r, "exp", 20);
                    if (r.contains("inputs") && r["inputs"].is_object()) {
                        for (auto it = r["inputs"].begin(); it != r["inputs"].end(); ++it) {
                            if (it.value().is_number()) d.materials[it.key()] = it.value().get<int>();
                        }
                    }
                    if (r.contains("materials")) d.materials = GameData::jintmap(r, "materials");
                    std::string out = GameData::jstr(r, "output", "");
                    if (!out.empty()) d.products[out] = GameData::jint(r, "count", 1);
                    if (r.contains("products")) d.products = GameData::jintmap(r, "products");
                    if (!d.products.empty()) data.recipes[d.id] = d;
                }
            }
            if (j.contains("stories") && j["stories"].is_array()) {
                for (const auto& s : j["stories"]) {
                    StoryDef d;
                    d.id = GameData::jstr(s, "id", "");
                    if (d.id.empty()) continue;
                    d.title = GameData::jstr(s, "title", d.id);
                    d.author = GameData::jstr(s, "author", m.author);
                    d.category = GameData::jstr(s, "category", "MOD故事");
                    d.summary = GameData::jstr(s, "summary", "");
                    d.official = false;
                    d.sourceMod = m.id;
                    if (s.contains("content") && s["content"].is_array()) {
                        for (const auto& p : s["content"]) {
                            if (p.is_string()) {
                                d.paragraphs.push_back(p.get<std::string>());
                                d.content += p.get<std::string>() + "\n\n";
                            }
                        }
                    } else {
                        d.content = GameData::jstr(s, "content", "");
                        d.paragraphs.push_back(d.content);
                    }
                    if (d.summary.empty() && !d.content.empty()) d.summary = noise::utf8Truncate(d.content, 40);
                    data.stories[d.id] = d;
                }
            }
            if (j.contains("quests") && j["quests"].is_array()) {
                for (const auto& q : j["quests"]) {
                    QuestDef d;
                    d.id = GameData::jstr(q, "id", "");
                    if (d.id.empty()) continue;
                    d.name = GameData::jstr(q, "name", d.id);
                    d.category = GameData::jstr(q, "category", "mod");
                    d.description = GameData::jstr(q, "description", GameData::jstr(q, "desc", ""));
                    d.reward_exp = 50;
                    d.reward_money = 20;
                    QuestObjectiveDef od;
                    od.id = "mod_obj";
                    od.description = d.description;
                    od.type = GameData::jstr(q, "event", "craft");
                    if (q.contains("target") && q["target"].is_object()) od.target = GameData::jstr(q["target"], "item", "any");
                    od.required = GameData::jint(q, "need", 1);
                    d.objectives.push_back(od);
                    if (q.contains("reward") && q["reward"].is_object()) {
                        d.reward_exp = GameData::jint(q["reward"], "xp", 50);
                        if (q["reward"].contains("items") && q["reward"]["items"].is_object()) {
                            for (auto it = q["reward"]["items"].begin(); it != q["reward"]["items"].end(); ++it) {
                                if (it.value().is_number()) d.reward_items[it.key()] = it.value().get<int>();
                            }
                        }
                    }
                    data.quests[d.id] = d;
                }
            }
        }
    }

    nlohmann::json serialize() const {
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& m : mods) {
            arr.push_back({{"id", m.id}, {"name", m.name}, {"version", m.version}, {"author", m.author},
                           {"description", m.description}, {"enabled", m.enabled}, {"official", m.official}});
        }
        return arr;
    }
};
