#pragma once
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "../engine/Clock.hpp"
#include "Data.hpp"
#include "Mods.hpp"
#include "Save.hpp"
#include "World.hpp"
#include "Player.hpp"
#include "Quests.hpp"
#include "Combat.hpp"
#include "Wildlife.hpp"
#include "Farming.hpp"
#include "Story.hpp"
#include "Perlin.hpp"

// 行为层：游戏总控（不依赖 raylib，可在测试中直接驱动）
enum class GameState { Title, Playing, Dead };

struct ToastMsg {
    std::string message;
    std::string kind;
    double life = 3.2;
};

struct FloaterMsg {
    double x = 0, y = 0;
    std::string text;
    std::string kind;
    double life = 0.8;
    double maxLife = 0.8;
};

struct DialogueState {
    bool active = false;
    std::string npcId;
    std::string topic;
    std::string reply;
};

struct Interactable {
    enum Type { None, Npc, Node, Location, Rest };
    Type type = None;
    std::string id;
    std::string label;
    double x = 0, y = 0, dist = 0;
    int tx = 0, ty = 0;
};

class Game {
public:
    GameData baseData;
    GameData data;
    ModManager mods;
    SaveManager saves{"saves"};
    World world;
    Player player;
    EnemySystem enemies;
    WildlifeSystem wildlife;
    FarmingSystem farm;
    QuestSystem quests;
    StorySystem story;
    GameClock clock{240.0, 8};

    GameState state = GameState::Title;
    std::string panel;
    std::string saveName = "幸存者";
    std::string weather = "clear";
    int temperature = 18;
    int day = 1;
    int lastWeatherHour = -1;
    double autosaveTimer = 25.0;
    double playTime = 0.0;
    bool labLooted = false;
    bool initialized = false;
    std::string lastStoryToast;
    std::map<std::string, std::vector<std::string>> npcMemory;
    std::set<std::string> metNpcs;
    DialogueState dialogue;
    std::vector<ToastMsg> toasts;
    std::vector<FloaterMsg> floaters;
    std::map<std::string, bool> settings{{"audio", true}, {"haptics", true}};
    uint32_t rng = 1234567;
    std::string assetRoot = "assets";

    // ===== 初始化 =====
    void init(const std::string& assets, const std::string& saveDir) {
        assetRoot = assets;
        saves = SaveManager(saveDir);
        baseData.load(assets);
        ensureSyntheticItems(baseData);
        mods.loadFrom(assets);
        reloadDataWithMods();
        story.init(data);
        loadGlobalLibrary();
        quests.init(data);
        world.init("preview", data);
        player = Player();
        state = GameState::Title;
        initialized = true;
    }

    static void ensureSyntheticItems(GameData& d) {
        auto ensure = [&](const std::string& id, const std::string& name, const std::string& type = "special") {
            if (d.items.count(id)) return;
            ItemDef it;
            it.id = id;
            it.name = name;
            it.type = type;
            it.description = "特殊物品";
            it.weight = 0.2;
            it.value = 10;
            it.stackable = true;
            it.max_stack = 20;
            d.items[id] = it;
        };
        for (const auto& [rid, r] : d.recipes) {
            for (const auto& [pid, cnt] : r.products) {
                std::string nm = pid == "shelter" ? "简易庇护所" : pid;
                ensure(pid, nm, "special");
            }
            for (const auto& [mid, cnt] : r.materials) ensure(mid, mid, "material");
        }
        for (const auto& [qid, q] : d.quests) {
            for (const auto& [iid, cnt] : q.reward_items) ensure(iid, iid == "advanced_map" ? "高级地图" : (iid == "advanced_tools" ? "高级工具" : iid), "special");
        }
        for (const auto& [eid, e] : d.enemies) {
            for (auto it = e.loot_table.begin(); it != e.loot_table.end(); ++it) ensure(it.key(), it.key(), "material");
        }
    }

    void reloadDataWithMods() {
        data = baseData;
        mods.apply(data);
        ensureSyntheticItems(data);
        story.modStories.clear();
        for (const auto& [id, s] : data.stories) {
            if (!s.official) story.modStories.push_back(s);
        }
    }

    void applyModsAtTitle() {
        reloadDataWithMods();
        story.official.clear();
        for (const auto& [id, s] : data.stories) if (s.official) story.official.push_back(s);
        story.init(data);
        quests.init(data);
    }

    void loadGlobalLibrary() {
        std::filesystem::path p = saves.dir / "library.json";
        if (!std::filesystem::exists(p)) return;
        try {
            std::ifstream in(p);
            nlohmann::json j;
            in >> j;
            story.loadLibrary(j);
        } catch (const std::exception&) {
        }
    }

    void saveGlobalLibrary() {
        try {
            std::filesystem::create_directories(saves.dir);
            std::ofstream out(saves.dir / "library.json", std::ios::binary);
            out << story.serializeLibrary().dump(2);
        } catch (const std::exception&) {
        }
    }

    // ===== 消息 =====
    void toast(const std::string& message, const std::string& kind = "info") {
        toasts.push_back({message, kind, 3.2});
        if (toasts.size() > 6) toasts.erase(toasts.begin());
    }

    void addFloater(double x, double y, const std::string& text, const std::string& kind) {
        floaters.push_back({x, y, text, kind, 0.8, 0.8});
    }

    // ===== 新游戏 =====
    void newGame(const std::string& name, const std::string& seed, const std::string& storyMode,
                 const StoryParams& params, const std::string& storyId = "") {
        reloadDataWithMods();
        world.init(seed, data);
        player = Player();
        player.name = name.empty() ? "幸存者" : name;
        saveName = player.name;
        auto sit = world.locations.find("starting_area");
        if (sit != world.locations.end()) {
            player.x = sit->second.x * World::LOC_SCALE;
            player.y = sit->second.y * World::LOC_SCALE;
        }
        player.discoveredLocations = world.discovered;
        player.currentLocation = "starting_area";
        for (const auto& [id, n] : std::vector<std::pair<std::string, int>>{{"food", 2}, {"water", 2}, {"materials", 2}, {"cloth", 1}, {"bandage", 1}, {"wood", 1}, {"knife", 1}}) {
            player.addItem(id, n, data);
        }
        player.equipItem("knife", data);
        player.money = 20;

        clock = GameClock(240.0, 8);
        quests.init(data);
        farm.reset();
        enemies.reset();
        wildlife.reset();
        metNpcs.clear();
        npcMemory.clear();
        labLooted = false;
        dialogue = DialogueState{};
        day = 1;
        weather = world.weatherAt(1, 8);
        temperature = world.temperatureAt(1, 8, weather);
        lastWeatherHour = 8;
        autosaveTimer = 25.0;
        playTime = 0.0;
        lastStoryToast.clear();

        if (storyMode == "generate") {
            story.generateNew(params, world.seedText + "|" + std::to_string(std::time(nullptr)));
        } else {
            std::vector<std::string> pool;
            for (const auto& s : story.official) pool.push_back(s.id);
            for (const auto& s : story.modStories) pool.push_back(s.id);
            if (!storyId.empty() && story.find(storyId)) story.activeStoryId = storyId;
            else if (!pool.empty()) story.activeStoryId = pool[static_cast<size_t>(noise::rand01(rng) * pool.size()) % pool.size()];
        }
        state = GameState::Playing;
        panel.clear();
        quests.handleEvent("explore_location", "starting_area", 1);
        discoverLocation("starting_area");
        save("auto");
        saveGlobalLibrary();
        const StoryDef* active = story.active();
        toast("你从营地醒来。故事《" + (active ? active->title : "无题") + "》已经开始。", "good");
    }

    // ===== 主更新 =====
    void update(double dt, float axisX, float axisY, bool sprint) {
        for (auto& t : toasts) t.life -= dt;
        toasts.erase(std::remove_if(toasts.begin(), toasts.end(), [](const ToastMsg& t) { return t.life <= 0; }), toasts.end());
        for (auto& f : floaters) {
            f.life -= dt;
            f.y -= 30.0 * dt;
        }
        floaters.erase(std::remove_if(floaters.begin(), floaters.end(), [](const FloaterMsg& f) { return f.life <= 0; }), floaters.end());
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        playTime += dt;

        // 移动
        double speed = 168.0 + player.attr("agility") * 2.0;
        double vx = axisX, vy = axisY;
        bool moving = false;
        if (std::fabs(axisX) > 0.01f || std::fabs(axisY) > 0.01f) {
            player.hasTarget = false;
            double mag = std::hypot(vx, vy);
            if (mag > 1.0) { vx /= mag; vy /= mag; }
            moving = true;
        } else if (player.hasTarget) {
            double dx = player.targetX - player.x;
            double dy = player.targetY - player.y;
            double dist = std::hypot(dx, dy);
            if (dist < 6.0) {
                player.hasTarget = false;
            } else {
                vx = dx / dist;
                vy = dy / dist;
                moving = true;
            }
        }
        if (moving) {
            if (sprint && player.stamina > 1.0) {
                speed *= 1.5;
                player.stamina = std::max(0.0, player.stamina - 18.0 * dt);
            }
            player.x = std::clamp(player.x + vx * speed * dt, 20.0, World::WORLD_W - 20.0);
            player.y = std::clamp(player.y + vy * speed * dt, 20.0, World::WORLD_H - 20.0);
            player.dir = std::atan2(vy, vx);
            player.moving = true;
            player.walkPhase += dt * 12.0;
            player.stats["distance"] = player.stats["distance"] + static_cast<int>(speed * dt);
        } else {
            player.moving = false;
        }

        // 环境
        int hour = static_cast<int>(clock.hour());
        if (hour != lastWeatherHour) {
            lastWeatherHour = hour;
            weather = world.weatherAt(clock.day(), hour);
            temperature = world.temperatureAt(clock.day(), hour, weather);
        }
        std::string terrain = world.terrainAt(player.x, player.y, data);
        player.update(dt, weather, terrain, clock.isNight());
        if (!player.alive) {
            gameOver();
            return;
        }

        // 位置发现
        const LocationDef* nearLoc = world.nearestLocation(player.x, player.y, 110.0);
        if (nearLoc && nearLoc->id != player.currentLocation) {
            player.currentLocation = nearLoc->id;
            if (!world.discovered.count(nearLoc->id)) discoverLocation(nearLoc->id);
        }

        // 敌人 / 野生动物 / 农田
        enemies.update(dt, player, world, data, hooks());
        wildlife.update(dt, player, world, data);
        if (clock.day() != day) onNewDay();

        autosaveTimer -= dt;
        if (autosaveTimer <= 0.0) {
            autosaveTimer = 25.0;
            save("auto");
            saveGlobalLibrary();
        }
        checkStoryUnlocks();
    }

    void setMoveTarget(double wx, double wy) {
        player.targetX = wx;
        player.targetY = wy;
        player.hasTarget = true;
    }

    void onNewDay() {
        day = clock.day();
        world.resetHarvested();
        farm.advanceDay(data);
        toast("第 " + std::to_string(day) + " 天开始了（" + clock.season() + "）", "info");
        if (story.continueActive()) {
            saveGlobalLibrary();
            const StoryDef* active = story.active();
            if (active && !active->paragraphs.empty()) {
                const std::string& last = active->paragraphs.back();
                std::string preview = noise::utf8Truncate(last, 24);
                toast("剧情续写：" + preview + "…", "story");
            }
        }
        checkStoryUnlocks();
        save("auto");
    }

    void discoverLocation(const std::string& id) {
        if (!world.discovered.count(id)) {
            world.discovered.insert(id);
            player.discoveredLocations.insert(id);
            auto lit = world.locations.find(id);
            if (lit != world.locations.end()) {
                toast("发现新地点：" + lit->second.name, "good");
                notifyReady(quests.handleEvent("discover_locations", id, 1, lit->second.safety_level));
            }
        }
    }

    void notifyReady(const std::vector<std::string>& readyIds) {
        for (const auto& qid : readyIds) {
            auto qit = data.quests.find(qid);
            if (qit != data.quests.end()) toast("任务可领取：" + qit->second.name, "good");
        }
    }

    // ===== 交互 =====
    Interactable nearestInteractable() const {
        Interactable best;
        best.dist = 1e9;
        auto consider = [&](Interactable::Type type, const std::string& id, const std::string& label, double x, double y, double radius) {
            double d = std::hypot(x - player.x, y - player.y);
            if (d <= radius && d < best.dist) {
                best.type = type;
                best.id = id;
                best.label = label;
                best.x = x;
                best.y = y;
                best.dist = d;
            }
        };
        // NPC
        for (const auto& [id, npc] : data.npcs) {
            auto lit = world.locations.find(npc.location);
            if (lit == world.locations.end()) continue;
            double nx = lit->second.x * World::LOC_SCALE + 46.0;
            double ny = lit->second.y * World::LOC_SCALE + 34.0;
            consider(Interactable::Npc, id, "交谈：" + npc.name, nx, ny, 82.0);
        }
        // 地点
        for (const auto& [id, loc] : world.locations) {
            double lx = loc.x * World::LOC_SCALE;
            double ly = loc.y * World::LOC_SCALE;
            bool rest = (id == "starting_area" || id == "survivor_camp" || id == "trading_post");
            consider(rest ? Interactable::Rest : Interactable::Location, id, (rest ? "休息：" : "探索：") + loc.name, lx, ly, 110.0);
        }
        // 资源点（周围 3x3 瓦片）
        int ptx = static_cast<int>(player.x / World::TILE);
        int pty = static_cast<int>(player.y / World::TILE);
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                ResourceNode node = world.nodeAt(ptx + dx, pty + dy, data);
                if (!node.exists) continue;
                auto iit = data.items.find(node.itemId);
                std::string name = iit != data.items.end() ? iit->second.name : node.itemId;
                Interactable it;
                it.type = Interactable::Node;
                it.id = node.itemId;
                it.label = "采集：" + name;
                it.x = node.x;
                it.y = node.y;
                it.tx = node.tx;
                it.ty = node.ty;
                it.dist = std::hypot(node.x - player.x, node.y - player.y);
                if (it.dist <= 86.0 && it.dist < best.dist) best = it;
            }
        }
        if (best.type == Interactable::None) return Interactable{};
        return best;
    }

    void interact() {
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        Interactable target = nearestInteractable();
        if (target.type == Interactable::None) {
            toast("附近没有可互动的东西");
            return;
        }
        if (target.type == Interactable::Npc) {
            openDialogue(target.id);
        } else if (target.type == Interactable::Node) {
            ResourceNode node = world.harvestAt(target.tx, target.ty, data);
            if (node.exists) {
                if (giveItem(node.itemId, node.count)) {
                    player.stats["gathered"] += node.count;
                }
            }
        } else if (target.type == Interactable::Rest) {
            restAt(target.id);
        } else if (target.type == Interactable::Location) {
            exploreLocation(target.id);
        }
    }

    void exploreLocation(const std::string& id) {
        auto lit = world.locations.find(id);
        if (lit == world.locations.end()) return;
        LocationDef& loc = lit->second;
        discoverLocation(id);
        if (world.explored.count(id)) {
            toast(loc.name + "：" + loc.description);
            return;
        }
        world.explored.insert(id);
        notifyReady(quests.handleEvent("explore_location", id));
        int count = 0;
        for (const auto& [res, n] : loc.resources) {
            if (n > 0 && data.items.count(res)) {
                int amt = std::min(n, 3);
                if (giveItem(res, amt)) count += amt;
            }
        }
        clock.totalSeconds += 1.0 * 3600.0;
        player.gainXp(8);
        toast("探索了 " + loc.name + "，获得 " + std::to_string(count) + " 份物资。", "good");
        save("auto");
    }

    void restAt(const std::string& id) {
        auto lit = world.locations.find(id);
        if (lit == world.locations.end()) return;
        clock.totalSeconds += 2.0 * 3600.0;
        player.hp = std::min(player.maxHp, player.hp + 30.0);
        player.stamina = player.maxStamina;
        player.fatigue = std::max(0.0, player.fatigue - 25.0);
        player.mental = std::min(player.maxMental, player.mental + 10.0);
        toast("你在" + lit->second.name + "休息了两小时，恢复了体力。", "good");
        save("auto");
    }

    bool giveItem(const std::string& id, int count) {
        if (!player.addItem(id, count, data)) {
            toast("背包已满或负重超限", "danger");
            return false;
        }
        auto iit = data.items.find(id);
        std::string name = iit != data.items.end() ? iit->second.name : id;
        toast("获得 " + name + " ×" + std::to_string(count));
        notifyReady(quests.handleEvent("collect_items", id, count));
        return true;
    }

    void useItem(const std::string& id) {
        std::string msg = player.useItem(id, data);
        toast(msg, "good");
    }

    void equipItem(const std::string& id) {
        std::string msg = player.equipItem(id, data);
        toast(msg, "good");
    }

    void quickHeal() {
        auto tryUse = [&](const std::string& id) {
            if (player.countItem(id) > 0) {
                useItem(id);
                return true;
            }
            return false;
        };
        if (player.radiation > 40.0 && tryUse("radiation_pills")) return;
        if (player.hp < player.maxHp * 0.65) {
            if (tryUse("first_aid_kit") || tryUse("medkit") || tryUse("medicine") || tryUse("bandage") || tryUse("rare_herbs")) return;
        }
        if (player.stamina < 40.0 && (tryUse("energy_drink") || tryUse("clean_water") || tryUse("water"))) return;
        if (tryUse("canned_food") || tryUse("food") || tryUse("energy_bar") || tryUse("jerky")) return;
        toast("当前不需要使用恢复物品");
    }

    bool craft(const std::string& recipeId) {
        auto it = data.recipes.find(recipeId);
        if (it == data.recipes.end()) return false;
        const RecipeDef& r = it->second;
        for (const auto& [mat, need] : r.materials) {
            if (player.countItem(mat) < need) {
                toast("材料不足：" + (data.items.count(mat) ? data.items[mat].name : mat), "danger");
                return false;
            }
        }
        // 重量检查：先扣材料再尝试加入产物
        for (const auto& [mat, need] : r.materials) player.removeItem(mat, need);
        bool allAdded = true;
        for (const auto& [prod, cnt] : r.products) {
            if (!player.addItem(prod, cnt, data)) {
                allAdded = false;
                // 回滚
                for (const auto& [m, n] : r.materials) player.addItem(m, n, data);
                for (const auto& [p, c] : r.products) if (p != prod) player.removeItem(p, c);
                break;
            }
        }
        if (!allAdded) {
            toast("背包已满，无法制作", "danger");
            return false;
        }
        player.stats["crafted"]++;
        player.gainXp(r.exp);
        for (const auto& [prod, cnt] : r.products) {
            notifyReady(quests.handleEvent("craft_item", prod, cnt));
            notifyReady(quests.handleEvent("collect_items", prod, cnt));
        }
        toast("制作了 " + r.name, "good");
        return true;
    }

    void attack(double aimX, double aimY, bool hasAim) {
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        if (player.attackCooldown > 0.0 || player.stamina < 5.0) return;
        if (hasAim) player.dir = std::atan2(aimY - player.y, aimX - player.x);
        enemies.playerAttack(player, data, hooks());
        wildlife.playerAttack(player, data,
                              [this](const std::string& id, int cnt) { return giveItem(id, cnt); },
                              [this](double x, double y, const std::string& t, const std::string& k) { addFloater(x, y, t, k); });
    }

    CombatHooks hooks() {
        CombatHooks h;
        h.onPlayerHurt = [this](int dmg) {
            addFloater(player.x, player.y - 30, "-" + std::to_string(dmg), "hurt");
            if (!player.alive) gameOver();
        };
        h.onEnemyKilled = [this](const EnemyInstance& e) {
            notifyReady(quests.handleEvent("defeat_enemies", e.type));
            if (e.boss) toast("你击败了 " + e.name + "！", "good");
        };
        h.giveItem = [this](const std::string& id, int cnt) { return giveItem(id, cnt); };
        h.toast = [this](const std::string& msg, const std::string& kind) { toast(msg, kind); };
        h.addFloater = [this](double x, double y, const std::string& t, const std::string& k) { addFloater(x, y, t, k); };
        return h;
    }

    // ===== NPC 对话 / 服务 / 交易 =====
    void openDialogue(const std::string& npcId) {
        auto it = data.npcs.find(npcId);
        if (it == data.npcs.end()) return;
        dialogue.active = true;
        dialogue.npcId = npcId;
        dialogue.topic = "greet";
        dialogue.reply = StorySystem::npcReply(it->second, "greet", npcMemory[npcId], clock.isNight(), storyTone());
        if (!metNpcs.count(npcId)) {
            metNpcs.insert(npcId);
            notifyReady(quests.handleEvent("meet_npcs", npcId));
        }
        notifyReady(quests.handleEvent("talk_npc", npcId));
    }

    void dialogueTopic(const std::string& topic) {
        if (!dialogue.active) return;
        auto it = data.npcs.find(dialogue.npcId);
        if (it == data.npcs.end()) return;
        dialogue.topic = topic;
        dialogue.reply = StorySystem::npcReply(it->second, topic, npcMemory[dialogue.npcId], clock.isNight(), storyTone());
        npcMemory[dialogue.npcId].push_back(topic + ": " + dialogue.reply);
        if (npcMemory[dialogue.npcId].size() > 6) npcMemory[dialogue.npcId].erase(npcMemory[dialogue.npcId].begin());
    }

    void closeDialogue() { dialogue.active = false; }

    std::string storyTone() const {
        const StoryDef* s = const_cast<StorySystem&>(story).active();
        if (!s || !s->params.is_object()) return "neutral";
        int b = s->params.value("brightness", 50);
        if (b >= 60) return "bright";
        if (b <= 35) return "dark";
        return "neutral";
    }

    void npcService(const std::string& service) {
        if (!dialogue.active) return;
        auto it = data.npcs.find(dialogue.npcId);
        if (it == data.npcs.end()) return;
        const NpcDef& npc = it->second;
        if (service == "healing" || service == "radiation_treatment") {
            int cost = service == "healing" ? 20 : 35;
            if (player.money < cost) {
                toast("金币不足（需要 " + std::to_string(cost) + "）", "danger");
                return;
            }
            player.money -= cost;
            if (service == "healing") {
                player.hp = player.maxHp;
                player.stamina = player.maxStamina;
                player.fatigue = 0;
                toast("接受了治疗，生命与体力已恢复。", "good");
            } else {
                player.radiation = 0;
                toast("辐射已被清除。", "good");
            }
        } else if (service == "quests") {
            if (!npc.quests.empty()) {
                std::string names;
                for (const auto& qid : npc.quests) {
                    auto qit = data.quests.find(qid);
                    if (qit != data.quests.end()) names += qit->second.name + " ";
                }
                toast("任务已记录：" + names, "info");
            } else {
                toast("目前没有新的委托。", "info");
            }
        } else if (service == "broadcast" || service == "fishing_tips" || service == "farming_tips" ||
                   service == "weapon_training" || service == "meditation" || service == "training" ||
                   service == "map_info" || service == "information" || service == "survival_tips" ||
                   service == "security_tips" || service == "location_tips" || service == "cooking" ||
                   service == "research" || service == "repair" || service == "crafting" || service == "tech_items") {
            notifyReady(quests.handleEvent("special_action", service));
            if (service == "meditation") player.mental = std::min(player.maxMental, player.mental + 20.0);
            if (service == "weapon_training") player.gainXp(15);
            toast("完成服务：" + service, "good");
        } else if (service == "trade") {
            // 交易面板由 UI 打开
        }
    }

    struct ShopEntry { std::string itemId; int price; };
    std::vector<ShopEntry> shopStock(const std::string& shopId) const {
        std::vector<std::string> ids;
        if (shopId == "medical_shop") ids = {"bandage", "medicine", "first_aid_kit", "antidote", "radiation_pills", "painkiller"};
        else if (shopId == "weapon_shop") ids = {"knife", "baseball_bat", "cloth_armor", "leather_armor", "pistol", "bow"};
        else if (shopId == "crafting_shop") ids = {"wood", "metal", "cloth", "rope", "trap", "electronic"};
        else if (shopId == "tech_shop") ids = {"electronic", "battery", "research_data", "solar_panel", "glow_lantern"};
        else ids = {"food", "water", "bandage", "cloth", "materials", "knife"};
        std::vector<ShopEntry> out;
        for (const auto& id : ids) {
            auto iit = data.items.find(id);
            if (iit == data.items.end()) continue;
            int price = std::max(1, static_cast<int>(std::ceil(iit->second.value * 1.5)));
            out.push_back({id, price});
        }
        return out;
    }

    void buyItem(const std::string& itemId, int price) {
        if (player.money < price) {
            toast("金币不足", "danger");
            return;
        }
        if (player.weight(data) + (data.items.count(itemId) ? data.items[itemId].weight : 0.2) > player.capacity(data)) {
            toast("背包已满", "danger");
            return;
        }
        player.money -= price;
        giveItem(itemId, 1);
        player.stats["trades"]++;
        notifyReady(quests.handleEvent("trade", itemId));
        toast("购买了 " + (data.items.count(itemId) ? data.items[itemId].name : itemId), "good");
    }

    void sellItem(const std::string& itemId) {
        if (player.countItem(itemId) <= 0) return;
        auto iit = data.items.find(itemId);
        int price = iit != data.items.end() ? std::max(1, static_cast<int>(iit->second.value * 0.6)) : 1;
        player.removeItem(itemId, 1);
        player.money += price;
        player.stats["trades"]++;
        notifyReady(quests.handleEvent("trade", itemId));
        toast("出售了 " + (iit != data.items.end() ? iit->second.name : itemId) + "，获得 " + std::to_string(price) + " 金币", "good");
    }

    void deliverClinic() {
        if (player.countItem("medicine") >= 5 && player.countItem("rare_herbs") >= 3) {
            player.removeItem("medicine", 5);
            player.removeItem("rare_herbs", 3);
            notifyReady(quests.handleEvent("deliver_items", "clinic"));
            toast("已将物资送到诊所。", "good");
        } else {
            toast("需要 药品×5 与 稀有草药×3", "danger");
        }
    }

    // ===== 任务领取 =====
    void claimQuest(const std::string& id) {
        auto qit = data.quests.find(id);
        auto sit = quests.states.find(id);
        if (qit == data.quests.end() || sit == quests.states.end() || sit->second.status != "ready") return;
        const QuestDef& q = qit->second;
        player.gainXp(q.reward_exp);
        player.money += q.reward_money;
        for (const auto& [item, cnt] : q.reward_items) {
            if (!player.addItem(item, cnt, data)) {
                // 任务奖励尽量发放，超重时直接放入背包（忽略重量）
                player.inventory.push_back({item, cnt});
            }
        }
        quests.claim(id);
        if (q.category == "side") notifyReady(quests.handleEvent("complete_quests", "side"));
        checkStoryUnlocks();
        toast("领取任务奖励：" + q.name, "good");
    }

    // ===== 农业 =====
    void plantCrop(const std::string& cropId, const std::string& locationId) {
        auto cit = data.crops.find(cropId);
        if (cit == data.crops.end()) return;
        const CropDef& c = cit->second;
        if (player.money < c.seed_cost) {
            toast("金币不足（种子需要 " + std::to_string(c.seed_cost) + "）", "danger");
            return;
        }
        player.money -= c.seed_cost;
        farm.plant(cropId, locationId, data);
        notifyReady(quests.handleEvent("plant_crops", cropId));
        toast("种下了 " + c.name, "good");
    }

    void waterPlot(int plotId) {
        if (farm.water(plotId)) toast("已浇水");
    }

    void removeWeedsAt(int plotId) {
        if (farm.removeWeeds(plotId)) {
            notifyReady(quests.handleEvent("farm_action", "remove_weeds"));
            toast("清除了杂草");
        } else {
            toast("这块地没有杂草");
        }
    }

    void harvestPlot(int plotId) {
        if (!farm.canHarvest(plotId, data)) {
            toast("作物尚未成熟", "info");
            return;
        }
        auto res = farm.harvest(plotId, data);
        if (!res.ok) return;
        for (const auto& [item, cnt] : res.items) {
            if (player.addItem(item, cnt, data)) {
                notifyReady(quests.handleEvent("collect_items", item, cnt));
            }
        }
        player.gainXp(res.exp);
        notifyReady(quests.handleEvent("harvest_crops", res.cropId));
        toast("收获作物：" + (data.crops.count(res.cropId) ? data.crops[res.cropId].name : res.cropId), "good");
    }

    // ===== 故事 =====
    void readStory(const std::string& id) {
        const StoryDef* s = story.find(id);
        if (!s) return;
        bool first = !story.read.count(id);
        story.markRead(id);
        if (first) {
            player.stats["storiesRead"]++;
            notifyReady(quests.handleEvent("read_document", id));
        }
    }

    void generateNewStory(const StoryParams& params) {
        story.generateNew(params, world.seedText + "|" + std::to_string(std::time(nullptr)) + "|" + std::to_string(noise::rand01(rng)));
        saveGlobalLibrary();
        toast("剧情生成器写出了新故事。", "story");
    }

    bool continueStory() {
        bool ok = story.continueActive();
        if (ok) saveGlobalLibrary();
        return ok;
    }

    bool submitStory(const std::string& title, const std::string& author, const std::string& content) {
        bool ok = story.publishSubmission(title, author, content);
        if (ok) saveGlobalLibrary();
        return ok;
    }

    void checkStoryUnlocks() {
        if (state != GameState::Playing) return;
        auto newly = story.checkUnlocks(world.discovered, quests.completedIds(), clock.day(), static_cast<int>(farm.plots.size()), player.currentLocation);
        for (const auto& title : newly) toast("故事书解锁：" + title, "story");
    }

    // ===== 结束 / 复活 =====
    void gameOver() {
        if (state == GameState::Dead) return;
        state = GameState::Dead;
        player.alive = false;
        panel.clear();
        dialogue.active = false;
    }

    void revive() {
        player.alive = true;
        player.hp = std::round(player.maxHp * 0.6);
        player.stamina = 60;
        player.radiation = std::max(0.0, player.radiation - 30.0);
        auto sit = world.locations.find("starting_area");
        if (sit != world.locations.end()) {
            player.x = sit->second.x * World::LOC_SCALE;
            player.y = sit->second.y * World::LOC_SCALE;
        }
        player.hasTarget = false;
        state = GameState::Playing;
        panel.clear();
        dialogue.active = false;
        toast("你在营地的帐篷里醒来。", "info");
        save("auto");
    }

    // ===== 存档 =====
    nlohmann::json buildSavePayload() {
        nlohmann::json j;
        const StoryDef* active = story.active();
        j["meta"] = {{"name", saveName}, {"seed", world.seedText}, {"day", clock.day()},
                     {"level", player.level}, {"storyTitle", active ? active->title : ""}};
        j["clock"] = clock.serialize();
        j["world"] = world.serialize();
        j["player"] = player.serialize();
        j["quests"] = quests.serialize();
        j["farm"] = farm.serialize();
        nlohmann::json sj = story.serializeLibrary();
        sj["activeStoryId"] = story.activeStoryId;
        sj["unlocked"] = nlohmann::json::array();
        for (const auto& u : story.unlocked) sj["unlocked"].push_back(u);
        sj["read"] = nlohmann::json::array();
        for (const auto& r : story.read) sj["read"].push_back(r);
        j["story"] = sj;
        j["settings"] = settings;
        nlohmann::json metArr = nlohmann::json::array();
        for (const auto& m : metNpcs) metArr.push_back(m);
        j["flags"] = {{"labLooted", labLooted}, {"metNpcs", metArr}, {"day", day}, {"weather", weather}};
        j["npcMemory"] = npcMemory;
        return j;
    }

    bool save(const std::string& slot) {
        if (state == GameState::Title) return false;
        bool ok = saves.save(slot, buildSavePayload());
        if (ok && slot != "auto") toast("游戏已保存", "good");
        return ok;
    }

    bool load(const std::string& slot) {
        auto j = saves.load(slot);
        if (!j.is_object()) {
            toast("没有可读取的存档", "danger");
            return false;
        }
        return applySave(j);
    }

    bool applySave(const nlohmann::json& j) {
        reloadDataWithMods();
        story.loadLibrary(j.contains("story") ? j["story"] : nlohmann::json::object());
        if (j.contains("story")) {
            story.activeStoryId = j["story"].value("activeStoryId", story.activeStoryId);
            story.unlocked.clear();
            if (j["story"].contains("unlocked")) for (const auto& u : j["story"]["unlocked"]) if (u.is_string()) story.unlocked.insert(u.get<std::string>());
            if (story.unlocked.empty()) story.unlocked = baseData.defaultStories;
            story.read.clear();
            if (j["story"].contains("read")) for (const auto& r : j["story"]["read"]) if (r.is_string()) story.read.insert(r.get<std::string>());
        }
        if (j.contains("world")) world.load(j["world"], data);
        player = Player();
        if (j.contains("player")) player.load(j["player"], data);
        if (j.contains("clock")) clock.load(j["clock"]);
        quests.init(data);
        if (j.contains("quests")) quests.load(j["quests"]);
        farm.reset();
        if (j.contains("farm")) farm.load(j["farm"]);
        enemies.reset();
        wildlife.reset();
        metNpcs.clear();
        if (j.contains("flags")) {
            labLooted = j["flags"].value("labLooted", false);
            if (j["flags"].contains("metNpcs")) for (const auto& n : j["flags"]["metNpcs"]) if (n.is_string()) metNpcs.insert(n.get<std::string>());
            day = j["flags"].value("day", clock.day());
            weather = j["flags"].value("weather", "clear");
        } else day = clock.day();
        temperature = world.temperatureAt(day, static_cast<int>(clock.hour()), weather);
        lastWeatherHour = static_cast<int>(clock.hour());
        npcMemory.clear();
        if (j.contains("npcMemory") && j["npcMemory"].is_object()) {
            for (auto it = j["npcMemory"].begin(); it != j["npcMemory"].end(); ++it) {
                if (it.value().is_array()) for (const auto& m : it.value()) if (m.is_string()) npcMemory[it.key()].push_back(m.get<std::string>());
            }
        }
        if (j.contains("settings") && j["settings"].is_object()) {
            for (auto it = j["settings"].begin(); it != j["settings"].end(); ++it) {
                if (it.value().is_boolean()) settings[it.key()] = it.value().get<bool>();
            }
        }
        if (j.contains("meta")) saveName = j["meta"].value("name", player.name);
        if (story.activeStoryId.empty() || !story.find(story.activeStoryId)) {
            if (!story.official.empty()) story.activeStoryId = story.official.front().id;
        }
        state = GameState::Playing;
        panel.clear();
        dialogue.active = false;
        autosaveTimer = 25.0;
        discoverLocation(player.currentLocation.empty() ? "starting_area" : player.currentLocation);
        toast("读取存档：" + saveName, "good");
        return true;
    }

    void returnToTitle() {
        if (state == GameState::Playing && player.alive) save("auto");
        saveGlobalLibrary();
        state = GameState::Title;
        panel.clear();
        dialogue.active = false;
    }
};
