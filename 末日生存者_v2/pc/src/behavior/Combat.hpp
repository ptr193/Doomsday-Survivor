#pragma once
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Data.hpp"
#include "Player.hpp"
#include "World.hpp"
#include "Perlin.hpp"

// 行为层：战斗系统（22 种敌人 / BOSS 分阶段）
struct EnemyInstance {
    int uid = 0;
    std::string type, name, description;
    double x = 0.0, y = 0.0;
    double hp = 20.0, maxHp = 20.0;
    double attack = 5.0, defense = 2.0, speed = 100.0;
    int level = 1, xp = 10;
    double radius = 16.0;
    double dir = 0.0;
    double attackCooldown = 0.0;
    double hitFlash = 0.0;
    double knockX = 0.0, knockY = 0.0;
    double wanderAngle = 0.0, wanderTimer = 1.0;
    double specialTimer = 3.0;
    int phase = 1;
    bool aggro = false;
    bool dead = false;
    bool boss = false;
};

struct CombatHooks {
    std::function<void(int)> onPlayerHurt;
    std::function<void(const EnemyInstance&)> onEnemyKilled;
    std::function<bool(const std::string&, int)> giveItem;
    std::function<void(const std::string&, const std::string&)> toast;
    std::function<void(double, double, const std::string&, const std::string&)> addFloater;
};

class EnemySystem {
public:
    std::vector<EnemyInstance> enemies;
    double spawnTimer = 2.5;
    std::set<std::string> bossSpawned;
    uint32_t rng = 12345;
    int nextUid = 1;

    void reset() {
        enemies.clear();
        spawnTimer = 2.5;
        bossSpawned.clear();
    }

    EnemyInstance spawn(const std::string& type, double x, double y, const GameData& data) {
        EnemyInstance e;
        auto it = data.enemies.find(type);
        if (it == data.enemies.end()) return e;
        const EnemyDef& d = it->second;
        e.uid = nextUid++;
        e.type = type;
        e.name = d.name;
        e.description = d.description;
        e.x = x; e.y = y;
        e.hp = d.health; e.maxHp = d.max_health;
        e.attack = d.attack; e.defense = d.defense;
        e.speed = d.speed * 13.0;
        e.level = d.level; e.xp = d.exp_reward;
        e.radius = d.boss ? 28.0 : (d.health >= 60 ? 20.0 : 15.0);
        e.boss = d.boss;
        e.wanderAngle = noise::rand01(rng) * 6.2831853;
        e.wanderTimer = 1.0 + noise::rand01(rng) * 2.0;
        return e;
    }

    void spawnNear(Player& player, const World& world, const GameData& data) {
        double angle = noise::rand01(rng) * 6.2831853;
        double dist = 380.0 + noise::rand01(rng) * 220.0;
        double x = std::clamp(player.x + std::cos(angle) * dist, 40.0, World::WORLD_W - 40.0);
        double y = std::clamp(player.y + std::sin(angle) * dist, 40.0, World::WORLD_H - 40.0);
        std::string terrain = world.terrainAt(x, y, data);
        auto tit = data.terrains.find(terrain);
        std::string type = "mutant_rat";
        if (tit != data.terrains.end() && !tit->second.enemies.empty()) {
            const auto& list = tit->second.enemies;
            // 普通刷怪避开 BOSS
            for (int tries = 0; tries < 4; ++tries) {
                const std::string& cand = list[static_cast<size_t>(noise::rand01(rng) * list.size()) % list.size()];
                auto eit = data.enemies.find(cand);
                if (eit != data.enemies.end() && !eit->second.boss) { type = cand; break; }
            }
        }
        if (!data.enemies.count(type)) return;
        enemies.push_back(spawn(type, x, y, data));
    }

    void spawnBosses(Player& player, const World& world, const GameData& data, const CombatHooks& hooks) {
        struct BossSpot { const char* locId; const char* enemyId; const char* label; };
        static const BossSpot spots[] = {
            {"ash_wasteland", "mutant_behemoth", "灰烬荒原传来低沉的咆哮……变异巨兽出现了！"},
            {"research_lab", "rust_colossus", "研究所深处，锈蚀巨像睁开了眼睛……"},
            {"west_swamp", "spore_titan", "沼泽里传来孢子的爆裂声……孢子泰坦出现了！"},
            {"trading_post", "raider_commander", "掠夺者指挥官带着手下拦住了去路！"},
        };
        for (const auto& spot : spots) {
            if (bossSpawned.count(spot.enemyId)) continue;
            auto lit = world.locations.find(spot.locId);
            if (lit == world.locations.end()) continue;
            double lx = lit->second.x * World::LOC_SCALE;
            double ly = lit->second.y * World::LOC_SCALE;
            if (std::hypot(player.x - lx, player.y - ly) < 260.0) {
                bossSpawned.insert(spot.enemyId);
                if (data.enemies.count(spot.enemyId)) {
                    enemies.push_back(spawn(spot.enemyId, lx + 60.0, ly + 40.0, data));
                    if (hooks.toast) hooks.toast(spot.label, "danger");
                }
            }
        }
    }

    void update(double dt, Player& player, const World& world, const GameData& data, const CombatHooks& hooks) {
        spawnTimer -= dt;
        if (spawnTimer <= 0.0) {
            spawnTimer = 3.8;
            int normals = 0;
            for (const auto& e : enemies) if (!e.boss) ++normals;
            if (normals < 10) spawnNear(player, world, data);
        }
        spawnBosses(player, world, data, hooks);

        for (auto& e : enemies) {
            e.attackCooldown = std::max(0.0, e.attackCooldown - dt);
            e.hitFlash = std::max(0.0, e.hitFlash - dt);
            double dx = player.x - e.x;
            double dy = player.y - e.y;
            double dist = std::hypot(dx, dy);
            if (dist < 1.0) dist = 1.0;
            if (dist < 480.0 && player.alive) e.aggro = true;
            if (dist > 900.0) e.aggro = false;

            double speed = e.speed;
            if (e.boss) {
                e.phase = (e.hp / e.maxHp > 0.66) ? 1 : (e.hp / e.maxHp > 0.33 ? 2 : 3);
                if (e.phase == 2) speed *= 1.1;
                if (e.phase == 3) speed *= 1.25;
            }

            double vx = 0.0, vy = 0.0;
            if (e.aggro) {
                e.dir = std::atan2(dy, dx);
                if (dist > e.radius + 24.0) {
                    vx = dx / dist * speed;
                    vy = dy / dist * speed;
                } else if (e.attackCooldown <= 0.0) {
                    e.attackCooldown = 1.15;
                    double dmg = e.attack * (0.85 + noise::rand01(rng) * 0.3);
                    if (e.boss && e.phase == 3) dmg *= 1.2;
                    int reduced = player.damage(dmg, data);
                    if (hooks.onPlayerHurt) hooks.onPlayerHurt(reduced);
                }
                // BOSS 特殊技能：范围冲击 / 回血
                if (e.boss) {
                    e.specialTimer -= dt;
                    if (e.specialTimer <= 0.0) {
                        e.specialTimer = 5.0;
                        if (dist < 170.0 && e.phase >= 2) {
                            double dmg = e.attack * 0.8;
                            int reduced = player.damage(dmg, data);
                            if (hooks.onPlayerHurt) hooks.onPlayerHurt(reduced);
                            if (hooks.toast) hooks.toast(e.name + " 发动了范围冲击！", "danger");
                        }
                        if (e.phase == 3) {
                            e.hp = std::min(e.maxHp, e.hp + e.maxHp * 0.04);
                        }
                    }
                }
            } else {
                e.wanderTimer -= dt;
                if (e.wanderTimer <= 0.0) {
                    e.wanderTimer = 1.5 + noise::rand01(rng) * 2.5;
                    e.wanderAngle = noise::rand01(rng) * 6.2831853;
                }
                vx = std::cos(e.wanderAngle) * speed * 0.28;
                vy = std::sin(e.wanderAngle) * speed * 0.28;
                e.dir = e.wanderAngle;
            }
            vx += e.knockX;
            vy += e.knockY;
            e.knockX *= std::pow(0.02, dt);
            e.knockY *= std::pow(0.02, dt);
            e.x = std::clamp(e.x + vx * dt, 20.0, World::WORLD_W - 20.0);
            e.y = std::clamp(e.y + vy * dt, 20.0, World::WORLD_H - 20.0);
            if (e.boss && e.phase == 3) e.hp = std::min(e.maxHp, e.hp + 1.5 * dt);
        }

        for (auto& e : enemies) {
            if (!e.boss && std::hypot(e.x - player.x, e.y - player.y) > 1500.0) e.dead = true;
        }
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const EnemyInstance& e) { return e.dead; }), enemies.end());
    }

    void applyLoot(const EnemyDef& def, const GameData& data, const CombatHooks& hooks, uint32_t& rngState) {
        if (noise::rand01(rngState) * 100.0 > def.loot_chance) return;
        for (auto it = def.loot_table.begin(); it != def.loot_table.end(); ++it) {
            if (!it.value().is_array() || it.value().size() < 2) continue;
            int minC = it.value()[0].get<int>();
            int maxC = it.value()[1].get<int>();
            int chance = it.value().size() >= 3 ? it.value()[2].get<int>() : 100;
            if (noise::rand01(rngState) * 100.0 > chance) continue;
            std::string itemId = it.key();
            if (!data.items.count(itemId)) {
                // 类别兜底映射
                if (itemId == "food") itemId = "food";
                else if (itemId == "materials") itemId = "materials";
                else if (itemId == "medicine") itemId = "medicine";
                else if (itemId == "wood") itemId = "wood";
                else if (itemId == "metal") itemId = "metal";
                else if (itemId == "cloth") itemId = "cloth";
                else continue;
            }
            int count = minC + static_cast<int>(noise::rand01(rngState) * (maxC - minC + 1));
            if (count > 0 && hooks.giveItem) hooks.giveItem(itemId, count);
        }
    }

    void playerAttack(Player& player, const GameData& data, const CombatHooks& hooks, double angleRange = 1.25, double range = 88.0) {
        if (player.attackCooldown > 0.0 || player.stamina < 5.0) return;
        double weaponSpeed = 1.0;
        auto wit = player.equipment.find("weapon");
        if (wit != player.equipment.end() && data.items.count(wit->second)) weaponSpeed = 1.0;
        player.attackCooldown = 0.44 / weaponSpeed;
        player.attackTimer = 0.22;
        player.stamina = std::max(0.0, player.stamina - 5.0);
        bool hitAny = false;
        for (auto& e : enemies) {
            double dx = e.x - player.x;
            double dy = e.y - player.y;
            double dist = std::hypot(dx, dy);
            if (dist > range + e.radius) continue;
            double diff = std::atan2(dy, dx) - player.dir;
            while (diff > 3.14159265) diff -= 6.2831853;
            while (diff < -3.14159265) diff += 6.2831853;
            if (std::fabs(diff) > angleRange) continue;
            hitAny = true;
            double base = player.attackPower(data) * (0.85 + noise::rand01(rng) * 0.3);
            bool crit = noise::rand01(rng) < player.attr("luck") * 0.008;
            double dmg = std::max(1.0, base * (crit ? 1.8 : 1.0) - e.defense * 0.4);
            damageEnemy(e, dmg, crit, player, data, hooks);
            double angle = std::atan2(dy, dx);
            e.knockX = std::cos(angle) * 170.0;
            e.knockY = std::sin(angle) * 170.0;
        }
        (void)hitAny;
    }

    void damageEnemy(EnemyInstance& e, double dmg, bool crit, Player& player, const GameData& data, const CombatHooks& hooks) {
        e.hp -= dmg;
        e.hitFlash = 0.18;
        e.aggro = true;
        if (hooks.addFloater) {
            hooks.addFloater(e.x, e.y - e.radius, std::to_string(static_cast<int>(std::round(dmg))) + (crit ? "!" : ""),
                             crit ? "crit" : "dmg");
        }
        if (e.hp <= 0.0) {
            e.dead = true;
            player.stats["kills"]++;
            int levels = player.gainXp(e.xp);
            if (levels > 0 && hooks.addFloater) {
                hooks.addFloater(player.x, player.y - 34, "升级！Lv." + std::to_string(player.level), "levelup");
            }
            auto dit = data.enemies.find(e.type);
            if (dit != data.enemies.end()) {
                uint32_t local = rng + static_cast<uint32_t>(e.uid * 7919);
                applyLoot(dit->second, data, hooks, local);
            }
            if (hooks.onEnemyKilled) hooks.onEnemyKilled(e);
        }
    }
};
