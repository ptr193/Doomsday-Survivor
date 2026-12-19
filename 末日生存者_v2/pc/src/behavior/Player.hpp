#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Data.hpp"

// 行为层：玩家系统
struct InvEntry {
    std::string id;
    int count = 0;
};

class Player {
public:
    std::string name = "幸存者";
    double x = 800.0, y = 800.0;
    double dir = 0.0;
    bool moving = false;
    double walkPhase = 0.0;
    double attackCooldown = 0.0;
    double attackTimer = 0.0;
    double hitFlash = 0.0;
    double invuln = 0.0;
    double dodgeTimer = 0.0;
    double dodgeCooldown = 0.0;
    double dodgeDirX = 0.0;
    double dodgeDirY = 0.0;

    double hp = 100.0, maxHp = 100.0;
    double stamina = 100.0, maxStamina = 100.0;
    double mental = 100.0, maxMental = 100.0;
    double fatigue = 0.0, maxFatigue = 100.0;
    double radiation = 0.0, maxRadiation = 100.0;

    int level = 1;
    int xp = 0;
    int xpNext = 100;
    int money = 0;
    std::map<std::string, int> attributes{{"strength", 5}, {"agility", 5}, {"intelligence", 5}, {"endurance", 5}, {"luck", 5}};

    std::vector<InvEntry> inventory;
    std::map<std::string, std::string> equipment;  // slot -> item id
    std::set<std::string> discoveredLocations;
    std::string currentLocation = "starting_area";
    std::map<std::string, int> stats{{"kills", 0}, {"gathered", 0}, {"crafted", 0}, {"storiesRead", 0}, {"trades", 0}};
    bool alive = true;
    bool hasTarget = false;
    double targetX = 0.0, targetY = 0.0;

    Player() {
        for (const char* s : {"weapon", "head", "chest", "legs", "backpack", "accessory1", "accessory2"}) equipment[s] = "";
    }

    int attr(const std::string& key) const {
        auto it = attributes.find(key);
        return it == attributes.end() ? 5 : it->second;
    }

    double attackPower(const GameData& data) const {
        double power = 4.0 + attr("strength") * 0.8 + attr("agility") * 0.2;
        auto it = equipment.find("weapon");
        if (it != equipment.end() && !it->second.empty()) {
            auto item = data.items.find(it->second);
            if (item != data.items.end()) power += item->second.damage;
        }
        return power;
    }

    double defense(const GameData& data) const {
        double def = 0.0;
        for (const auto& [slot, id] : equipment) {
            if (id.empty()) continue;
            auto item = data.items.find(id);
            if (item != data.items.end()) def += item->second.defense;
        }
        return def + attr("endurance") * 0.2;
    }

    double capacity(const GameData& data) const {
        double cap = 40.0 + attr("strength") * 4.0;
        auto it = equipment.find("backpack");
        if (it != equipment.end() && !it->second.empty()) {
            auto item = data.items.find(it->second);
            if (item != data.items.end()) cap += item->second.capacity_bonus > 0 ? item->second.capacity_bonus : 20;
        }
        return cap;
    }

    double weight(const GameData& data) const {
        double w = 0.0;
        for (const auto& e : inventory) {
            auto it = data.items.find(e.id);
            if (it != data.items.end()) w += it->second.weight * e.count;
        }
        for (const auto& [slot, id] : equipment) {
            if (id.empty()) continue;
            auto it = data.items.find(id);
            if (it != data.items.end()) w += it->second.weight;
        }
        return w;
    }

    int countItem(const std::string& id) const {
        for (const auto& e : inventory) if (e.id == id) return e.count;
        return 0;
    }

    bool addItem(const std::string& id, int count, const GameData& data) {
        auto it = data.items.find(id);
        if (it == data.items.end()) return false;
        const ItemDef& def = it->second;
        double newWeight = weight(data) + def.weight * count;
        if (newWeight > capacity(data) + 0.01) return false;
        int maxStack = std::max(1, def.max_stack);
        int remaining = count;
        for (auto& e : inventory) {
            if (e.id == id && def.stackable && e.count < maxStack) {
                int add = std::min(remaining, maxStack - e.count);
                e.count += add;
                remaining -= add;
                if (remaining <= 0) return true;
            }
        }
        while (remaining > 0) {
            int add = def.stackable ? std::min(remaining, maxStack) : 1;
            inventory.push_back({id, add});
            remaining -= add;
        }
        return true;
    }

    bool removeItem(const std::string& id, int count = 1) {
        int remaining = count;
        for (auto it = inventory.begin(); it != inventory.end() && remaining > 0;) {
            if (it->id == id) {
                int take = std::min(remaining, it->count);
                it->count -= take;
                remaining -= take;
                if (it->count <= 0) it = inventory.erase(it);
                else ++it;
            } else ++it;
        }
        return remaining == 0;
    }

    std::string equipItem(const std::string& id, const GameData& data) {
        auto it = data.items.find(id);
        if (it == data.items.end()) return "未知物品";
        const ItemDef& def = it->second;
        std::string slot = def.equip_slot;
        if (slot.empty()) {
            if (def.type == "weapon") slot = "weapon";
            else if (def.type == "armor") slot = "chest";
            else if (def.type == "helmet") slot = "head";
            else if (def.type == "backpack") slot = "backpack";
            else return "该物品无法装备";
        }
        if (!removeItem(id, 1)) return "背包中没有该物品";
        std::string old = equipment[slot];
        equipment[slot] = id;
        if (!old.empty()) addItem(old, 1, data);
        return "已装备 " + def.name;
    }

    std::string useItem(const std::string& id, const GameData& data) {
        auto it = data.items.find(id);
        if (it == data.items.end()) return "未知物品";
        const ItemDef& def = it->second;
        if (!def.equip_slot.empty() || def.type == "weapon" || def.type == "armor" || def.type == "helmet" || def.type == "backpack") {
            return equipItem(id, data);
        }
        if (def.type == "seed" || def.type == "material" || def.type == "special" || def.type == "ammo" || def.type == "electronic") {
            return def.name + " 无法直接使用";
        }
        if (!removeItem(id, 1)) return "背包中没有该物品";
        if (def.health_restore) hp = std::min(maxHp, hp + def.health_restore);
        if (def.stamina_restore) stamina = std::min(maxStamina, stamina + def.stamina_restore);
        if (def.mental_restore) mental = std::min(maxMental, mental + def.mental_restore);
        if (def.special_effect == "reduce_radiation") radiation = std::max(0.0, radiation - 35.0);
        if (def.addictive) mental = std::max(0.0, mental - 2.0);
        return "使用了 " + def.name;
    }

    int gainXp(int amount) {
        xp += amount;
        int levels = 0;
        while (xp >= xpNext) {
            xp -= xpNext;
            ++level;
            ++levels;
            xpNext = static_cast<int>(xpNext * 1.35);
            maxHp += 12;
            hp = maxHp;
            maxStamina += 6;
            stamina = maxStamina;
            attributes["endurance"] += 1;
            attributes["strength"] += 1;
        }
        return levels;
    }

    int damage(double amount, const GameData& data) {
        if (invuln > 0.0) return 0;
        double reduced = std::max(1.0, amount - defense(data) * 0.5);
        hp = std::max(0.0, hp - reduced);
        hitFlash = 0.25;
        invuln = 0.45;
        if (hp <= 0.0) alive = false;
        return static_cast<int>(std::round(reduced));
    }

    void update(double dt, const std::string& weather, const std::string& terrain, bool isNight) {
        attackCooldown = std::max(0.0, attackCooldown - dt);
        attackTimer = std::max(0.0, attackTimer - dt);
        hitFlash = std::max(0.0, hitFlash - dt);
        invuln = std::max(0.0, invuln - dt);
        dodgeCooldown = std::max(0.0, dodgeCooldown - dt);
        dodgeTimer = std::max(0.0, dodgeTimer - dt);
        // 疲劳：夜晚/移动缓慢增加
        fatigue = std::min(maxFatigue, fatigue + (isNight ? 0.25 : 0.12) * dt);
        // 辐射：辐射风暴与灰烬荒原
        double radRate = 0.0;
        if (weather == "radstorm") radRate += 0.7;
        if (terrain == "wasteland") radRate += 0.25;
        radiation = std::min(maxRadiation, radiation + radRate * dt);
        if (fatigue > 80.0) stamina = std::max(0.0, stamina - 1.5 * dt);
        if (radiation > 60.0) hp = std::max(0.0, hp - 0.4 * dt);
        if (hp <= 0.0) alive = false;
        if (stamina < maxStamina) stamina = std::min(maxStamina, stamina + 12.0 * dt);
        if (hp > 0.0 && fatigue < 60.0 && radiation < 40.0) hp = std::min(maxHp, hp + 0.3 * dt);
        if (mental < maxMental) mental = std::min(maxMental, mental + 0.15 * dt);
    }

    nlohmann::json serialize() const {
        nlohmann::json j;
        j["name"] = name;
        j["x"] = x; j["y"] = y; j["dir"] = dir;
        j["hp"] = hp; j["maxHp"] = maxHp;
        j["stamina"] = stamina; j["maxStamina"] = maxStamina;
        j["mental"] = mental; j["maxMental"] = maxMental;
        j["fatigue"] = fatigue; j["maxFatigue"] = maxFatigue;
        j["radiation"] = radiation; j["maxRadiation"] = maxRadiation;
        j["level"] = level; j["xp"] = xp; j["xpNext"] = xpNext; j["money"] = money;
        j["attributes"] = attributes;
        j["inventory"] = nlohmann::json::array();
        for (const auto& e : inventory) j["inventory"].push_back({{"id", e.id}, {"count", e.count}});
        j["equipment"] = equipment;
        j["discoveredLocations"] = nlohmann::json::array();
        for (const auto& d : discoveredLocations) j["discoveredLocations"].push_back(d);
        j["currentLocation"] = currentLocation;
        j["stats"] = stats;
        return j;
    }

    void load(const nlohmann::json& j, const GameData& data) {
        if (!j.is_object()) return;
        name = j.value("name", name);
        x = j.value("x", x); y = j.value("y", y); dir = j.value("dir", dir);
        hp = j.value("hp", hp); maxHp = j.value("maxHp", maxHp);
        stamina = j.value("stamina", stamina); maxStamina = j.value("maxStamina", maxStamina);
        mental = j.value("mental", mental); maxMental = j.value("maxMental", maxMental);
        fatigue = j.value("fatigue", fatigue); maxFatigue = j.value("maxFatigue", maxFatigue);
        radiation = j.value("radiation", radiation); maxRadiation = j.value("maxRadiation", maxRadiation);
        level = j.value("level", level); xp = j.value("xp", xp); xpNext = j.value("xpNext", xpNext);
        money = j.value("money", money);
        if (j.contains("attributes")) for (auto it = j["attributes"].begin(); it != j["attributes"].end(); ++it) attributes[it.key()] = it.value().get<int>();
        inventory.clear();
        if (j.contains("inventory")) {
            for (const auto& e : j["inventory"]) {
                InvEntry entry;
                entry.id = e.value("id", "");
                entry.count = e.value("count", 0);
                if (!entry.id.empty() && entry.count > 0) inventory.push_back(entry);
            }
        }
        if (j.contains("equipment")) for (auto it = j["equipment"].begin(); it != j["equipment"].end(); ++it) equipment[it.key()] = it.value().get<std::string>();
        discoveredLocations.clear();
        if (j.contains("discoveredLocations")) for (const auto& d : j["discoveredLocations"]) if (d.is_string()) discoveredLocations.insert(d.get<std::string>());
        currentLocation = j.value("currentLocation", currentLocation);
        if (j.contains("stats")) for (auto it = j["stats"].begin(); it != j["stats"].end(); ++it) stats[it.key()] = it.value().get<int>();
        alive = hp > 0.0;
    }
};
