#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Perlin.hpp"

// 行为层：原始游戏数据加载（v1.9.1 内容全量移植）
struct ItemDef {
    std::string id, name, type, description, equip_slot, special_effect, ammo_type;
    double weight = 0.0, value = 0.0;
    int damage = 0, defense = 0, durability = 0, capacity_bonus = 0;
    int health_restore = 0, stamina_restore = 0, mental_restore = 0;
    int max_stack = 1;
    double efficiency = 1.0;
    bool stackable = false, addictive = false, caffeine = false;
    nlohmann::json effects = nlohmann::json::array();
};

struct EnemyDef {
    std::string id, name, description;
    int level = 1, health = 20, max_health = 20, attack = 5, defense = 2, speed = 8, exp_reward = 10, loot_chance = 50;
    nlohmann::json loot_table = nlohmann::json::object();
    std::vector<std::string> abilities;
    bool boss = false;
};

struct QuestObjectiveDef {
    std::string id, description, type, target;
    int required = 1;
};

struct QuestDef {
    std::string id, name, category, description, giver_npc, story_text;
    int difficulty = 1;
    std::vector<QuestObjectiveDef> objectives;
    std::vector<std::string> prerequisites, unlocks;
    int reward_exp = 0, reward_money = 0;
    std::map<std::string, int> reward_items;
    bool repeatable = false;
};

struct RecipeDef {
    std::string id, name, category, description;
    int difficulty = 1, exp = 0;
    std::map<std::string, int> materials, products;
};

struct NpcDef {
    std::string id, name, faction, location, type, description, greeting, farewell, shop;
    std::map<std::string, std::string> topics;
    std::vector<std::string> services, quests;
    int reputation_required = 0;
};

struct TerrainDef {
    std::string id, name, description, color;
    std::map<std::string, double> resources;
    std::vector<std::string> enemies;
    int safety = 5;
};

struct CropDef {
    std::string id, name, type, description, harvest_product;
    int growth_stages = 4, growth_days_per_stage = 10, seed_cost = 2, water_requirement = 2;
    int fertility_requirement = 2, exp_reward = 10;
    std::vector<int> yield_amount{1, 2};
    std::vector<std::string> season_preference;
    std::map<std::string, std::vector<int>> special_products;
};

struct WildlifeDef {
    std::string id, name, description;
    std::vector<std::string> habitats;
    std::map<std::string, std::vector<int>> loot;
};

struct LocationDef {
    std::string id, name, description, terrain;
    int safety_level = 5;
    double x = 0.0, y = 0.0;
    std::map<std::string, int> resources;
    std::vector<std::string> connected_locations, special_events;
    bool discovered = false, explored = false;
};

struct StoryDef {
    std::string id, title, author, category, summary, content;
    std::vector<std::string> paragraphs;
    bool official = true;
    bool generated = false;
    bool finished = true;
    std::string status;
    std::string sourceMod;
    nlohmann::json params = nlohmann::json::object();
    std::vector<std::string> chapterTitles;
};

struct ActionDef {
    std::string id, name, description, skill;
    int stamina_cost = 0, time_cost = 0, exp_reward = 0, stamina_recovery = 0, health_recovery = 0;
};

struct GameData {
    std::string root;
    std::map<std::string, ItemDef> items;
    std::map<std::string, EnemyDef> enemies;
    std::map<std::string, QuestDef> quests;
    std::map<std::string, RecipeDef> recipes;
    std::map<std::string, NpcDef> npcs;
    std::map<std::string, TerrainDef> terrains;
    std::map<std::string, CropDef> crops;
    std::map<std::string, WildlifeDef> wildlife;
    std::map<std::string, LocationDef> locations;
    std::map<std::string, StoryDef> stories;
    std::map<std::string, ActionDef> actions;
    std::set<std::string> defaultStories{"core_whisper", "river_pulse", "word_gatherer", "core_echo"};

    static nlohmann::json readJson(const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) throw std::runtime_error("无法读取文件: " + path.string());
        nlohmann::json j;
        in >> j;
        return j;
    }

    static int jint(const nlohmann::json& j, const char* key, int def = 0) {
        if (!j.is_object() || !j.contains(key) || j[key].is_null()) return def;
        try { return j[key].get<int>(); } catch (...) { return def; }
    }
    static double jdouble(const nlohmann::json& j, const char* key, double def = 0.0) {
        if (!j.is_object() || !j.contains(key) || j[key].is_null()) return def;
        try { return j[key].get<double>(); } catch (...) { return def; }
    }
    static std::string jstr(const nlohmann::json& j, const char* key, const std::string& def = "") {
        if (!j.is_object() || !j.contains(key) || j[key].is_null()) return def;
        try { return j[key].get<std::string>(); } catch (...) { return def; }
    }
    static std::vector<std::string> jstrs(const nlohmann::json& j, const char* key) {
        std::vector<std::string> out;
        if (j.is_object() && j.contains(key) && j[key].is_array()) {
            for (const auto& v : j[key]) if (v.is_string()) out.push_back(v.get<std::string>());
        }
        return out;
    }
    static std::map<std::string, int> jintmap(const nlohmann::json& j, const char* key) {
        std::map<std::string, int> out;
        if (j.is_object() && j.contains(key) && j[key].is_object()) {
            for (auto it = j[key].begin(); it != j[key].end(); ++it) {
                if (it.value().is_number()) out[it.key()] = it.value().get<int>();
            }
        }
        return out;
    }

    void load(const std::string& assetRoot) {
        root = assetRoot;
        std::filesystem::path base = std::filesystem::path(assetRoot) / "data";

        auto itemsJson = readJson(base / "items.json");
        const auto& im = itemsJson.contains("items") ? itemsJson["items"] : itemsJson;
        for (auto it = im.begin(); it != im.end(); ++it) {
            const auto& j = it.value();
            ItemDef d;
            d.id = it.key();
            d.name = jstr(j, "name", d.id);
            d.type = jstr(j, "type");
            d.description = jstr(j, "description");
            d.equip_slot = jstr(j, "equip_slot");
            d.special_effect = jstr(j, "special_effect");
            d.ammo_type = jstr(j, "ammo_type");
            d.weight = jdouble(j, "weight");
            d.value = jdouble(j, "value");
            d.damage = jint(j, "damage");
            d.defense = jint(j, "defense");
            d.durability = jint(j, "durability");
            d.capacity_bonus = jint(j, "capacity_bonus");
            d.health_restore = jint(j, "health_restore");
            d.stamina_restore = jint(j, "stamina_restore");
            d.mental_restore = jint(j, "mental_restore");
            d.stackable = j.value("stackable", false);
            d.max_stack = jint(j, "max_stack", d.stackable ? 20 : 1);
            d.efficiency = jdouble(j, "efficiency", 1.0);
            d.addictive = j.value("addictive", false);
            if (j.contains("caffeine")) {
                d.caffeine = j["caffeine"].is_boolean() ? j["caffeine"].get<bool>() : jdouble(j, "caffeine", 0) > 0;
            }
            if (j.contains("effects")) d.effects = j["effects"];
            items[d.id] = d;
        }

        {
            auto enemiesJson = readJson(base / "enemies.json");
            for (auto it = enemiesJson.begin(); it != enemiesJson.end(); ++it) {
                const auto& j = it.value();
                EnemyDef d;
                d.id = it.key();
                d.name = jstr(j, "name", d.id);
                d.description = jstr(j, "description");
                d.level = jint(j, "level", 1);
                d.health = jint(j, "health", 20);
                d.max_health = jint(j, "max_health", d.health);
                d.attack = jint(j, "attack", 5);
                d.defense = jint(j, "defense", 2);
                d.speed = jint(j, "speed", 8);
                d.exp_reward = jint(j, "exp_reward", 10);
                d.loot_chance = jint(j, "loot_chance", 50);
                d.abilities = jstrs(j, "abilities");
                if (j.contains("loot_table")) d.loot_table = j["loot_table"];
                d.boss = (d.id == "mutant_behemoth" || d.id == "raider_commander" || d.id == "rust_colossus" || d.id == "spore_titan" || d.level >= 7);
                enemies[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "quests.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& q = it.value();
                QuestDef d;
                d.id = it.key();
                d.name = jstr(q, "name", d.id);
                d.category = jstr(q, "category", "side");
                d.description = jstr(q, "description");
                d.difficulty = jint(q, "difficulty", 1);
                d.giver_npc = jstr(q, "giver_npc");
                d.story_text = jstr(q, "story_text");
                d.prerequisites = jstrs(q, "prerequisites");
                d.repeatable = q.value("repeatable", false);
                if (q.contains("objectives") && q["objectives"].is_array()) {
                    for (const auto& o : q["objectives"]) {
                        QuestObjectiveDef od;
                        od.id = jstr(o, "id");
                        od.description = jstr(o, "description");
                        od.type = jstr(o, "type");
                        od.target = jstr(o, "target");
                        od.required = jint(o, "required", 1);
                        d.objectives.push_back(od);
                    }
                }
                if (q.contains("rewards") && q["rewards"].is_object()) {
                    const auto& rw = q["rewards"];
                    d.reward_exp = jint(rw, "exp", 0);
                    d.reward_money = jint(rw, "money", 0);
                    d.unlocks = jstrs(rw, "unlocks");
                    if (rw.contains("items") && rw["items"].is_object()) {
                        for (auto rit = rw["items"].begin(); rit != rw["items"].end(); ++rit) {
                            if (rit.value().is_number()) d.reward_items[rit.key()] = rit.value().get<int>();
                        }
                    }
                }
                quests[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "recipes.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& r = it.value();
                RecipeDef d;
                d.id = it.key();
                d.name = jstr(r, "name", d.id);
                d.category = jstr(r, "category");
                d.description = jstr(r, "description");
                d.difficulty = jint(r, "difficulty", 1);
                d.exp = jint(r, "exp", 0);
                d.materials = jintmap(r, "materials");
                d.products = jintmap(r, "products");
                recipes[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "npcs.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& n = it.value();
                NpcDef d;
                d.id = it.key();
                d.name = jstr(n, "name", d.id);
                d.faction = jstr(n, "faction");
                d.location = jstr(n, "location");
                d.type = jstr(n, "type");
                d.description = jstr(n, "description");
                d.services = jstrs(n, "services");
                d.quests = jstrs(n, "quests");
                d.shop = jstr(n, "shop");
                d.reputation_required = jint(n, "reputation_required", 0);
                if (n.contains("dialogue") && n["dialogue"].is_object()) {
                    const auto& dlg = n["dialogue"];
                    d.greeting = jstr(dlg, "greeting");
                    d.farewell = jstr(dlg, "farewell");
                    if (dlg.contains("topics") && dlg["topics"].is_object()) {
                        for (auto tit = dlg["topics"].begin(); tit != dlg["topics"].end(); ++tit) {
                            if (tit.value().is_string()) d.topics[tit.key()] = tit.value().get<std::string>();
                        }
                    }
                }
                npcs[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "terrains.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& t = it.value();
                TerrainDef d;
                d.id = it.key();
                d.name = jstr(t, "name", d.id);
                d.description = jstr(t, "description");
                d.color = jstr(t, "color", "#555555");
                d.safety = jint(t, "safety", 5);
                d.enemies = jstrs(t, "enemies");
                if (t.contains("resources") && t["resources"].is_object()) {
                    for (auto rit = t["resources"].begin(); rit != t["resources"].end(); ++rit) {
                        if (rit.value().is_number()) d.resources[rit.key()] = rit.value().get<double>();
                    }
                }
                terrains[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "crops.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& c = it.value();
                CropDef d;
                d.id = it.key();
                d.name = jstr(c, "name", d.id);
                d.type = jstr(c, "type");
                d.description = jstr(c, "description");
                d.growth_stages = jint(c, "growth_stages", 4);
                d.growth_days_per_stage = jint(c, "growth_days_per_stage", 10);
                d.seed_cost = jint(c, "seed_cost", 2);
                d.water_requirement = jint(c, "water_requirement", 2);
                d.fertility_requirement = jint(c, "fertility_requirement", 2);
                d.exp_reward = jint(c, "exp_reward", 10);
                d.harvest_product = jstr(c, "harvest_product", "food");
                d.season_preference = jstrs(c, "season_preference");
                if (c.contains("yield_amount") && c["yield_amount"].is_array() && c["yield_amount"].size() >= 2) {
                    d.yield_amount = {c["yield_amount"][0].get<int>(), c["yield_amount"][1].get<int>()};
                }
                if (c.contains("special_products") && c["special_products"].is_object()) {
                    for (auto sit = c["special_products"].begin(); sit != c["special_products"].end(); ++sit) {
                        if (sit.value().is_array() && sit.value().size() >= 2) {
                            d.special_products[sit.key()] = {sit.value()[0].get<int>(), sit.value()[1].get<int>()};
                        }
                    }
                }
                crops[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "wildlife.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& w = it.value();
                WildlifeDef d;
                d.id = it.key();
                d.name = jstr(w, "name", d.id);
                d.description = jstr(w, "description");
                d.habitats = jstrs(w, "habitats");
                if (w.contains("loot") && w["loot"].is_object()) {
                    for (auto lit = w["loot"].begin(); lit != w["loot"].end(); ++lit) {
                        if (lit.value().is_array() && lit.value().size() >= 2) {
                            d.loot[lit.key()] = {lit.value()[0].get<int>(), lit.value()[1].get<int>()};
                        }
                    }
                }
                wildlife[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "locations.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& l = it.value();
                LocationDef d;
                d.id = it.key();
                d.name = jstr(l, "name", d.id);
                d.description = jstr(l, "description");
                d.terrain = jstr(l, "terrain", "plain");
                d.safety_level = jint(l, "safety_level", 5);
                d.x = jdouble(l, "x", 400.0);
                d.y = jdouble(l, "y", 400.0);
                d.resources = jintmap(l, "resources");
                d.connected_locations = jstrs(l, "connected_locations");
                d.special_events = jstrs(l, "special_events");
                d.discovered = l.value("discovered", false);
                d.explored = l.value("explored", false);
                locations[d.id] = d;
            }
        }

        {
            auto j = readJson(base / "actions.json");
            for (auto it = j.begin(); it != j.end(); ++it) {
                const auto& a = it.value();
                ActionDef d;
                d.id = it.key();
                d.name = jstr(a, "name", d.id);
                d.description = jstr(a, "description");
                d.skill = jstr(a, "skill");
                d.stamina_cost = jint(a, "stamina_cost");
                d.time_cost = jint(a, "time_cost");
                d.exp_reward = jint(a, "exp_reward");
                d.stamina_recovery = jint(a, "stamina_recovery");
                d.health_recovery = jint(a, "health_recovery");
                actions[d.id] = d;
            }
        }

        // 故事：从 stories/*.txt 读取（第一行 # 标题，作者：xxx）
        std::filesystem::path storyDir = std::filesystem::path(assetRoot) / "stories";
        if (std::filesystem::exists(storyDir)) {
            for (const auto& entry : std::filesystem::directory_iterator(storyDir)) {
                if (!entry.is_regular_file() || entry.path().extension() != ".txt") continue;
                std::ifstream in(entry.path());
                std::string line;
                StoryDef s;
                s.id = entry.path().stem().string();
                s.official = true;
                std::string body;
                bool first = true;
                while (std::getline(in, line)) {
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    if (first) {
                        first = false;
                        if (!line.empty() && line[0] == '#') {
                            s.title = line.substr(1);
                            while (!s.title.empty() && s.title[0] == ' ') s.title.erase(s.title.begin());
                            continue;
                        }
                    }
                    if (s.author.empty() && line.rfind("作者", 0) == 0) {
                        auto pos = line.find("：");
                        if (pos == std::string::npos) pos = line.find(':');
                        if (pos != std::string::npos) s.author = line.substr(pos + 1);
                        while (!s.author.empty() && s.author[0] == ' ') s.author.erase(s.author.begin());
                        continue;
                    }
                    body += line + "\n";
                }
                if (s.title.empty()) s.title = s.id;
                if (s.author.empty()) s.author = "官方";
                // 去掉开头空行
                while (!body.empty() && body[0] == '\n') body.erase(body.begin());
                s.content = body;
                s.summary = noise::utf8Truncate(body, 48);
                std::string id = s.id;
                if (id.rfind("origin", 0) == 0) s.category = "灾难起源";
                else if (id.rfind("character", 0) == 0) s.category = "人物传记";
                else if (id.rfind("location", 0) == 0) s.category = "地区历史";
                else if (id.rfind("red_dawn", 0) == 0) s.category = "科研日志";
                else if (id.rfind("core", 0) == 0) s.category = "核心低语";
                else if (id.rfind("mystery", 0) == 0 || id.rfind("epic", 0) == 0) s.category = "神秘档案";
                else s.category = "生存手记";
                // 段落拆分
                std::string para;
                for (char c : body) {
                    if (c == '\n') {
                        if (!para.empty()) {
                            s.paragraphs.push_back(para);
                            para.clear();
                        }
                    } else {
                        para += c;
                    }
                }
                if (!para.empty()) s.paragraphs.push_back(para);
                stories[s.id] = s;
            }
        }
    }

    void loadModsFromDirectory(const std::string& modDir);
};
