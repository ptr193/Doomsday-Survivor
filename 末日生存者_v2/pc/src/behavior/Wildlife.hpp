#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "Data.hpp"
#include "Player.hpp"
#include "World.hpp"
#include "Perlin.hpp"

// 行为层：野生动物系统（11 种可狩猎生物）
struct AnimalInstance {
    int uid = 0;
    std::string type, name;
    double x = 0.0, y = 0.0;
    double dir = 0.0;
    double hp = 18.0, maxHp = 18.0;
    double radius = 12.0;
    double hitFlash = 0.0;
    double wanderAngle = 0.0;
    double wanderTimer = 1.0;
    bool dead = false;
};

class WildlifeSystem {
public:
    std::vector<AnimalInstance> animals;
    double spawnTimer = 3.0;
    uint32_t rng = 777;
    int nextUid = 1;

    void reset() {
        animals.clear();
        spawnTimer = 3.0;
    }

    void spawnNear(const Player& player, const World& world, const GameData& data) {
        std::string terrain = world.terrainAt(player.x, player.y, data);
        std::vector<std::string> pool;
        for (const auto& [id, w] : data.wildlife) {
            if (std::find(w.habitats.begin(), w.habitats.end(), terrain) != w.habitats.end()) pool.push_back(id);
        }
        if (pool.empty()) return;
        double angle = noise::rand01(rng) * 6.2831853;
        double dist = 260.0 + noise::rand01(rng) * 260.0;
        AnimalInstance a;
        a.uid = nextUid++;
        a.type = pool[static_cast<size_t>(noise::rand01(rng) * pool.size()) % pool.size()];
        auto wdef = data.wildlife.find(a.type);
        a.name = wdef != data.wildlife.end() ? wdef->second.name : a.type;
        a.x = std::clamp(player.x + std::cos(angle) * dist, 40.0, World::WORLD_W - 40.0);
        a.y = std::clamp(player.y + std::sin(angle) * dist, 40.0, World::WORLD_H - 40.0);
        a.hp = 16.0 + noise::rand01(rng) * 12.0;
        a.maxHp = a.hp;
        a.wanderAngle = noise::rand01(rng) * 6.2831853;
        a.wanderTimer = 1.0 + noise::rand01(rng) * 2.0;
        animals.push_back(a);
    }

    void update(double dt, const Player& player, const World& world, const GameData& data) {
        spawnTimer -= dt;
        if (spawnTimer <= 0.0) {
            spawnTimer = 4.5;
            if (animals.size() < 8) spawnNear(player, world, data);
        }
        for (auto& a : animals) {
            a.hitFlash = std::max(0.0, a.hitFlash - dt);
            double dx = a.x - player.x;
            double dy = a.y - player.y;
            double dist = std::hypot(dx, dy);
            if (dist < 150.0) {
                // 逃跑
                a.dir = std::atan2(dy, dx);
                a.x = std::clamp(a.x + std::cos(a.dir) * 120.0 * dt, 20.0, World::WORLD_W - 20.0);
                a.y = std::clamp(a.y + std::sin(a.dir) * 120.0 * dt, 20.0, World::WORLD_H - 20.0);
            } else {
                a.wanderTimer -= dt;
                if (a.wanderTimer <= 0.0) {
                    a.wanderTimer = 1.5 + noise::rand01(rng) * 2.5;
                    a.wanderAngle = noise::rand01(rng) * 6.2831853;
                }
                a.dir = a.wanderAngle;
                a.x = std::clamp(a.x + std::cos(a.dir) * 28.0 * dt, 20.0, World::WORLD_W - 20.0);
                a.y = std::clamp(a.y + std::sin(a.dir) * 28.0 * dt, 20.0, World::WORLD_H - 20.0);
            }
            if (dist > 1400.0) a.dead = true;
        }
        animals.erase(std::remove_if(animals.begin(), animals.end(), [](const AnimalInstance& a) { return a.dead; }), animals.end());
    }

    bool playerAttack(Player& player, const GameData& data,
                      const std::function<bool(const std::string&, int)>& giveItem,
                      const std::function<void(double, double, const std::string&, const std::string&)>& addFloater,
                      double angleRange = 1.25, double range = 82.0,
                      const std::function<void(double, double, const std::string&, int)>& dropLoot = nullptr) {
        bool hitAny = false;
        for (auto& a : animals) {
            double dx = a.x - player.x;
            double dy = a.y - player.y;
            double dist = std::hypot(dx, dy);
            if (dist > range + a.radius) continue;
            double diff = std::atan2(dy, dx) - player.dir;
            while (diff > 3.14159265) diff -= 6.2831853;
            while (diff < -3.14159265) diff += 6.2831853;
            if (std::fabs(diff) > angleRange) continue;
            hitAny = true;
            double dmg = player.attackPower(data) * (0.85 + noise::rand01(rng) * 0.3);
            a.hp -= dmg;
            a.hitFlash = 0.18;
            if (addFloater) addFloater(a.x, a.y - 16, std::to_string(static_cast<int>(std::round(dmg))), "dmg");
            if (a.hp <= 0.0) {
                a.dead = true;
                auto wit = data.wildlife.find(a.type);
                if (wit != data.wildlife.end()) {
                    for (const auto& [item, range] : wit->second.loot) {
                        int mn = range.size() > 0 ? range[0] : 0;
                        int mx = range.size() > 1 ? range[1] : mn;
                        int cnt = mn + static_cast<int>(noise::rand01(rng) * (mx - mn + 1));
                        if (cnt > 0 && data.items.count(item)) {
                            if (dropLoot) dropLoot(a.x, a.y, item, cnt);
                            else if (giveItem) giveItem(item, cnt);
                        }
                    }
                }
                player.gainXp(6);
            }
        }
        animals.erase(std::remove_if(animals.begin(), animals.end(), [](const AnimalInstance& a) { return a.dead; }), animals.end());
        return hitAny;
    }
};
