#pragma once
#include <algorithm>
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

// 行为层：即时动作战斗系统（22 种敌人 / BOSS / 技能前摇 / 范围预警 / 硬直 / 击退）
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
    double specialTimer = 2.5;
    double windupTimer = 0.0;
    double staggerTimer = 0.0;
    double chargeTimer = 0.0;
    double chargeAngle = 0.0;
    double buffTimer = 0.0;
    int phase = 1;
    bool aggro = false;
    bool dead = false;
    bool boss = false;
};

struct Telegraph {
    double x = 0, y = 0;
    double radius = 70;
    double timer = 0.7;
    double maxTimer = 0.7;
    double damage = 5;
};

struct AttackResult {
    bool hit = false;
    double hitX = 0, hitY = 0;
    int targets = 0;
};

struct CombatHooks {
    std::function<void(int)> onPlayerHurt;
    std::function<void(const EnemyInstance&)> onEnemyKilled;
    std::function<bool(const std::string&, int)> giveItem;
    std::function<void(const std::string&, const std::string&)> toast;
    std::function<void(double, double, const std::string&, const std::string&)> addFloater;
    std::function<void(double, double, const std::string&)> addParticle;
    std::function<void(double, double, int, const std::string&)> addParticleBurst;
    std::function<void(double, double, double, double, const std::string&)> addTracer;
    std::function<void(double)> shake;
    std::function<void(double, double, const std::string&, int)> dropLoot;
    std::function<void(const std::string&)> onSound;
};

class EnemySystem {
public:
    std::vector<EnemyInstance> enemies;
    std::vector<Telegraph> telegraphs;
    double spawnTimer = 2.5;
    std::set<std::string> bossSpawned;
    uint32_t rng = 12345;
    int nextUid = 1;

    void reset() {
        enemies.clear();
        telegraphs.clear();
        spawnTimer = 2.5;
        bossSpawned.clear();
    }

    static bool hasAbility(const EnemyDef& d, const std::string& a) {
        return std::find(d.abilities.begin(), d.abilities.end(), a) != d.abilities.end();
    }

    static bool isChargeAbility(const EnemyDef& d) {
        return hasAbility(d, "pounce") || hasAbility(d, "ferocious_charge") || hasAbility(d, "pack_rush");
    }
    static bool isRangedAbility(const EnemyDef& d) {
        static const char* names[] = {"web_shot", "acid_spray", "precision_shot", "energy_blast", "spore_burst",
                                      "grenade_throw", "earth_shatter", "tail_sting", "irradiate"};
        for (const char* n : names) if (hasAbility(d, n)) return true;
        return false;
    }
    static bool isBlinkAbility(const EnemyDef& d) {
        return hasAbility(d, "burrow") || hasAbility(d, "ambush") || hasAbility(d, "phase_shift") || hasAbility(d, "teleport");
    }
    static bool isRoarAbility(const EnemyDef& d) {
        return hasAbility(d, "howl") || hasAbility(d, "roar");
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
        e.specialTimer = 2.0 + noise::rand01(rng) * 2.5;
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
                    if (hooks.shake) hooks.shake(0.4);
                }
            }
        }
    }

    void update(double dt, Player& player, const World& world, const GameData& data, const CombatHooks& hooks, double damageMul = 1.0) {
        spawnTimer -= dt;
        if (spawnTimer <= 0.0) {
            spawnTimer = 3.8;
            int normals = 0;
            for (const auto& e : enemies) if (!e.boss) ++normals;
            if (normals < 10) spawnNear(player, world, data);
        }
        spawnBosses(player, world, data, hooks);

        for (auto& e : enemies) {
            auto defIt = data.enemies.find(e.type);
            const EnemyDef* def = defIt != data.enemies.end() ? &defIt->second : nullptr;
            e.attackCooldown = std::max(0.0, e.attackCooldown - dt);
            e.hitFlash = std::max(0.0, e.hitFlash - dt);
            e.staggerTimer = std::max(0.0, e.staggerTimer - dt);
            e.buffTimer = std::max(0.0, e.buffTimer - dt);
            double dx = player.x - e.x;
            double dy = player.y - e.y;
            double dist = std::hypot(dx, dy);
            if (dist < 1.0) dist = 1.0;
            if (dist < 480.0 && player.alive) e.aggro = true;
            if (dist > 900.0) e.aggro = false;

            double speed = e.speed;
            if (e.buffTimer > 0.0) speed *= 1.2;
            if (e.boss) {
                e.phase = (e.hp / e.maxHp > 0.66) ? 1 : (e.hp / e.maxHp > 0.33 ? 2 : 3);
                if (e.phase == 2) speed *= 1.1;
                if (e.phase == 3) speed *= 1.25;
            }
            if (def && hasAbility(*def, "regenerate") && e.hitFlash <= 0.0 && e.hp < e.maxHp) {
                e.hp = std::min(e.maxHp, e.hp + e.maxHp * 0.012 * dt);
            }

            // 击退衰减
            double kx = e.knockX, ky = e.knockY;
            e.knockX *= std::pow(0.02, dt);
            e.knockY *= std::pow(0.02, dt);
            e.x = std::clamp(e.x + kx * dt, 20.0, World::WORLD_W - 20.0);
            e.y = std::clamp(e.y + ky * dt, 20.0, World::WORLD_H - 20.0);

            // 硬直中无法行动
            if (e.staggerTimer > 0.0) continue;

            // 攻击前摇：前摇结束时若玩家仍在范围则造成伤害
            if (e.windupTimer > 0.0) {
                e.windupTimer -= dt;
                if (e.windupTimer <= 0.0 && player.alive) {
                    if (dist <= e.radius + 40.0) {
                        double dmg = e.attack * (e.buffTimer > 0.0 ? 1.1 : 1.0);
                        if (e.boss && e.phase == 3) dmg *= 1.2;
                        int reduced = player.damage(dmg, data);
                        if (hooks.onPlayerHurt && reduced > 0) hooks.onPlayerHurt(reduced);
                    }
                    e.attackCooldown = 1.15;
                }
                continue;
            }

            // 冲刺技能
            if (e.chargeTimer > 0.0) {
                e.chargeTimer -= dt;
                e.dir = e.chargeAngle;
                e.x = std::clamp(e.x + std::cos(e.chargeAngle) * speed * 2.6 * dt, 20.0, World::WORLD_W - 20.0);
                e.y = std::clamp(e.y + std::sin(e.chargeAngle) * speed * 2.6 * dt, 20.0, World::WORLD_H - 20.0);
                if (dist < e.radius + 34.0 && e.attackCooldown <= 0.0 && player.alive) {
                    int reduced = player.damage(e.attack * 1.1, data);
                    if (hooks.onPlayerHurt && reduced > 0) hooks.onPlayerHurt(reduced);
                    e.attackCooldown = 1.0;
                }
                continue;
            }

            double vx = 0.0, vy = 0.0;
            if (e.aggro) {
                e.dir = std::atan2(dy, dx);
                // 技能冷却
                if (def && e.specialTimer <= 0.0) {
                    if (isChargeAbility(*def) && dist > 140.0 && dist < 460.0) {
                        e.chargeTimer = 0.5;
                        e.chargeAngle = std::atan2(dy, dx);
                        e.specialTimer = 4.5;
                        if (hooks.addFloater) hooks.addFloater(e.x, e.y - e.radius - 8, "冲锋！", "warn");
                        continue;
                    } else if (isRangedAbility(*def) && dist < 380.0) {
                        Telegraph t;
                        t.x = player.x; t.y = player.y;
                        t.radius = e.boss ? 115.0 : 78.0;
                        t.maxTimer = 0.75; t.timer = 0.75;
                        t.damage = e.attack * 0.9;
                        telegraphs.push_back(t);
                        e.specialTimer = 5.5;
                        if (hooks.addFloater) hooks.addFloater(e.x, e.y - e.radius - 8, "范围攻击！", "warn");
                        if (hooks.addParticleBurst) hooks.addParticleBurst(player.x, player.y, 6, "warn");
                    } else if (isBlinkAbility(*def) && dist > 200.0) {
                        double a = noise::rand01(rng) * 6.2831853;
                        e.x = std::clamp(player.x + std::cos(a) * 110.0, 30.0, World::WORLD_W - 30.0);
                        e.y = std::clamp(player.y + std::sin(a) * 110.0, 30.0, World::WORLD_H - 30.0);
                        e.specialTimer = 6.0;
                        if (hooks.addParticleBurst) hooks.addParticleBurst(e.x, e.y, 8, "blink");
                    } else if (isRoarAbility(*def)) {
                        e.buffTimer = 3.5;
                        e.specialTimer = 9.0;
                        for (auto& other : enemies) {
                            if (std::hypot(other.x - e.x, other.y - e.y) < 260.0) other.buffTimer = 3.5;
                        }
                        if (hooks.addFloater) hooks.addFloater(e.x, e.y - e.radius - 8, "咆哮！", "warn");
                        if (hooks.shake) hooks.shake(0.15);
                    } else if (e.boss) {
                        e.specialTimer = 4.5;
                        if (dist < 170.0 && e.phase >= 2) {
                            Telegraph t;
                            t.x = e.x; t.y = e.y; t.radius = 150.0; t.maxTimer = 0.7; t.timer = 0.7;
                            t.damage = e.attack * 0.8;
                            telegraphs.push_back(t);
                            if (hooks.addFloater) hooks.addFloater(e.x, e.y - e.radius - 8, "范围冲击！", "warn");
                        }
                    }
                }
                if (e.attackCooldown <= 0.0) {
                    if (dist > e.radius + 26.0) {
                        vx = dx / dist * speed;
                        vy = dy / dist * speed;
                    } else {
                        e.windupTimer = 0.32;
                        if (hooks.addFloater) hooks.addFloater(e.x, e.y - e.radius - 8, "!", "warn");
                        continue;
                    }
                } else if (dist > e.radius + 20.0) {
                    vx = dx / dist * speed * 0.85;
                    vy = dy / dist * speed * 0.85;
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
            // 敌人间分离，避免堆叠
            for (const auto& other : enemies) {
                if (&other == &e) continue;
                double ox = e.x - other.x, oy = e.y - other.y;
                double od = std::hypot(ox, oy);
                double minD = e.radius + other.radius;
                if (od > 0.01 && od < minD) {
                    vx += ox / od * 60.0;
                    vy += oy / od * 60.0;
                }
            }
            e.x = std::clamp(e.x + vx * dt, 20.0, World::WORLD_W - 20.0);
            e.y = std::clamp(e.y + vy * dt, 20.0, World::WORLD_H - 20.0);
        }

        // 范围预警结算
        for (auto& t : telegraphs) t.timer -= dt;
        for (auto it = telegraphs.begin(); it != telegraphs.end();) {
            if (it->timer <= 0.0) {
                if (player.alive && std::hypot(player.x - it->x, player.y - it->y) <= it->radius + 14.0) {
                    int reduced = player.damage(it->damage, data);
                    if (hooks.onPlayerHurt && reduced > 0) hooks.onPlayerHurt(reduced);
                }
                if (hooks.addParticleBurst) hooks.addParticleBurst(it->x, it->y, 14, "blast");
                if (hooks.shake) hooks.shake(0.18);
                it = telegraphs.erase(it);
            } else {
                ++it;
            }
        }

        for (auto& e : enemies) {
            if (!e.boss && std::hypot(e.x - player.x, e.y - player.y) > 1500.0) e.dead = true;
        }
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const EnemyInstance& e) { return e.dead; }), enemies.end());
    }

    void applyLoot(const EnemyDef& def, const GameData& data, const CombatHooks& hooks, uint32_t& rngState, double dropX, double dropY) {
        if (noise::rand01(rngState) * 100.0 > def.loot_chance) return;
        for (auto it = def.loot_table.begin(); it != def.loot_table.end(); ++it) {
            if (!it.value().is_array() || it.value().size() < 2) continue;
            int minC = it.value()[0].get<int>();
            int maxC = it.value()[1].get<int>();
            int chance = it.value().size() >= 3 ? it.value()[2].get<int>() : 100;
            if (noise::rand01(rngState) * 100.0 > chance) continue;
            std::string itemId = it.key();
            if (!data.items.count(itemId)) {
                if (itemId == "food") itemId = "food";
                else if (itemId == "materials") itemId = "materials";
                else if (itemId == "medicine") itemId = "medicine";
                else if (itemId == "wood") itemId = "wood";
                else if (itemId == "metal") itemId = "metal";
                else if (itemId == "cloth") itemId = "cloth";
                else continue;
            }
            int count = minC + static_cast<int>(noise::rand01(rngState) * (maxC - minC + 1));
            if (count > 0) {
                if (hooks.dropLoot) hooks.dropLoot(dropX + (noise::rand01(rngState) - 0.5) * 30.0, dropY + (noise::rand01(rngState) - 0.5) * 30.0, itemId, count);
                else if (hooks.giveItem) hooks.giveItem(itemId, count);
            }
        }
        // 人形敌人额外掉落弹药
        if ((def.id == "scavenger" || def.id == "raider_elite" || def.id == "raider_commander") && noise::rand01(rngState) < 0.45) {
            const char* ammo = def.id == "raider_commander" ? "ammo_556" : "ammo_9mm";
            if (data.items.count(ammo)) {
                if (hooks.dropLoot) hooks.dropLoot(dropX + 14.0, dropY - 8.0, ammo, 3);
                else if (hooks.giveItem) hooks.giveItem(ammo, 3);
            }
        }
    }

    AttackResult playerAttack(Player& player, const GameData& data, const CombatHooks& hooks,
                              double angleRange = 1.25, double range = 88.0, int maxTargets = 999) {
        AttackResult result;
        std::vector<EnemyInstance*> candidates;
        for (auto& e : enemies) {
            double dx = e.x - player.x;
            double dy = e.y - player.y;
            double dist = std::hypot(dx, dy);
            if (dist > range + e.radius) continue;
            double diff = std::atan2(dy, dx) - player.dir;
            while (diff > 3.14159265) diff -= 6.2831853;
            while (diff < -3.14159265) diff += 6.2831853;
            if (std::fabs(diff) > angleRange) continue;
            candidates.push_back(&e);
        }
        if (maxTargets < static_cast<int>(candidates.size())) {
            std::sort(candidates.begin(), candidates.end(), [&](EnemyInstance* a, EnemyInstance* b) {
                return std::hypot(a->x - player.x, a->y - player.y) < std::hypot(b->x - player.x, b->y - player.y);
            });
            candidates.resize(maxTargets);
        }
        for (auto* ep : candidates) {
            EnemyInstance& e = *ep;
            double dx = e.x - player.x;
            double dy = e.y - player.y;
            double base = player.attackPower(data) * (0.85 + noise::rand01(rng) * 0.3);
            bool crit = noise::rand01(rng) < player.attr("luck") * 0.008;
            double dmg = std::max(1.0, base * (crit ? 1.8 : 1.0) - e.defense * 0.4);
            if (!result.hit) {
                result.hit = true;
                result.hitX = e.x;
                result.hitY = e.y;
            }
            result.targets++;
            damageEnemy(e, dmg, crit, player, data, hooks);
            double angle = std::atan2(dy, dx);
            e.knockX = std::cos(angle) * 190.0;
            e.knockY = std::sin(angle) * 190.0;
        }
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const EnemyInstance& e) { return e.dead; }), enemies.end());
        return result;
    }

    void damageEnemy(EnemyInstance& e, double dmg, bool crit, Player& player, const GameData& data, const CombatHooks& hooks) {
        auto defIt = data.enemies.find(e.type);
        if (defIt != data.enemies.end() && hasAbility(defIt->second, "dodge") && noise::rand01(rng) < 0.25) {
            if (hooks.addFloater) hooks.addFloater(e.x, e.y - e.radius, "闪避", "warn");
            return;
        }
        e.hp -= dmg;
        e.hitFlash = 0.18;
        e.aggro = true;
        if (hooks.onSound) hooks.onSound("hit");
        if (!e.boss && (crit || dmg > e.maxHp * 0.12)) e.staggerTimer = 0.22;
        else if (e.boss && crit) e.staggerTimer = 0.08;
        if (hooks.addFloater) {
            hooks.addFloater(e.x, e.y - e.radius, std::to_string(static_cast<int>(std::round(dmg))) + (crit ? "!" : ""),
                             crit ? "crit" : "dmg");
        }
        if (hooks.addParticleBurst) hooks.addParticleBurst(e.x, e.y, 4, "blood");
        if (hooks.shake) hooks.shake(0.05);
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
                applyLoot(dit->second, data, hooks, local, e.x, e.y);
            }
            if (hooks.addParticleBurst) hooks.addParticleBurst(e.x, e.y, 10, "death");
            if (hooks.onEnemyKilled) hooks.onEnemyKilled(e);
        }
    }
};
