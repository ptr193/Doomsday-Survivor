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
#include "Settings.hpp"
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

struct Particle {
    double x = 0, y = 0, vx = 0, vy = 0;
    double life = 0.5, maxLife = 0.5;
    double size = 3.0;
    std::string kind;
};

struct Tracer {
    double x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    double life = 0.12, maxLife = 0.12;
    std::string kind;
};

struct Container {
    int id = 0;
    std::string locationId;
    double x = 0, y = 0;
    bool searched = false;
};

struct Pickup {
    int id = 0;
    std::string kind;       // "item" / "story"
    std::string targetId;
    int count = 1;
    double x = 0, y = 0;
};

struct DialogueState {
    bool active = false;
    std::string npcId;
    std::string topic;
    std::string reply;
};

struct Interactable {
    enum Type { None, Npc, Node, Location, Rest, Farm, Station, Container };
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
    std::vector<Particle> particles;
    std::vector<Tracer> tracers;
    double screenShake = 0.0;
    std::string selectedCrop = "rice";
    std::vector<Pickup> pickups;
    int nextPickupId = 1;
    double stepTimer = 0.0;
    std::vector<Container> containers;
    int nextContainerId = 1;
    double lastMoveX = 1.0, lastMoveY = 0.0;
    GameSettings config;
    std::function<void(const std::string&)> soundHook;
    uint32_t rng = 1234567;
    std::string assetRoot = "assets";

    // ===== 初始化 =====
    void init(const std::string& assets, const std::string& saveDir) {
        assetRoot = assets;
        saves = SaveManager(saveDir);
        loadSettings();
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

    void playSound(const std::string& name) {
        if (soundHook) soundHook(name);
    }

    void loadSettings() {
        try {
            std::filesystem::path p = saves.dir / "settings.json";
            if (!std::filesystem::exists(p)) return;
            std::ifstream in(p);
            nlohmann::json j;
            in >> j;
            config.load(j);
        } catch (const std::exception&) {
        }
    }

    void saveSettings() {
        try {
            std::filesystem::create_directories(saves.dir);
            std::ofstream out(saves.dir / "settings.json", std::ios::binary);
            out << config.toJson().dump(2);
        } catch (const std::exception&) {
        }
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
        auto ensureAmmo = [&](const std::string& id, const std::string& name) {
            ensure(id, name, "ammo");
            d.items[id].description = "枪械/弓使用的弹药";
            d.items[id].weight = 0.02;
            d.items[id].value = 1;
            d.items[id].stackable = true;
            d.items[id].max_stack = 99;
        };
        ensureAmmo("ammo_9mm", "9mm 子弹");
        ensureAmmo("ammo_shells", "霰弹");
        ensureAmmo("ammo_556", "5.56mm 子弹");
        auto addRecipe = [&](const std::string& id, const std::string& name, const std::map<std::string, int>& mats,
                             const std::map<std::string, int>& prods, int exp) {
            if (d.recipes.count(id)) return;
            RecipeDef r;
            r.id = id; r.name = name; r.category = "crafting"; r.description = "制作弹药";
            r.materials = mats; r.products = prods; r.exp = exp;
            d.recipes[id] = r;
        };
        addRecipe("r_ammo_9mm", "9mm 子弹 ×6", {{"metal", 1}, {"materials", 1}}, {{"ammo_9mm", 6}}, 5);
        addRecipe("r_ammo_shells", "霰弹 ×4", {{"metal", 1}, {"cloth", 1}}, {{"ammo_shells", 4}}, 5);
        addRecipe("r_ammo_556", "5.56mm 子弹 ×8", {{"metal", 2}, {"materials", 1}}, {{"ammo_556", 8}}, 8);
        addRecipe("r_arrow", "箭矢 ×5", {{"wood", 1}, {"stone", 1}}, {{"arrow", 5}}, 4);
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
        if (!config.damageNumbers && (kind == "dmg" || kind == "crit" || kind == "hurt")) return;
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
        farm.seedEmptyPlots({"starting_area", "abandoned_farm", "farmhouse"});
        enemies.reset();
        wildlife.reset();
        particles.clear();
        tracers.clear();
        pickups.clear();
        nextPickupId = 1;
        stepTimer = 0.0;
        lastMoveX = 1.0; lastMoveY = 0.0;
        initContainers();
        screenShake = 0.0;
        selectedCrop = "rice";
        metNpcs.clear();
        npcMemory.clear();
        labLooted = false;
        dialogue = DialogueState{};
        day = 1;
        weather = world.weatherAt(1, 8);
        temperature = world.temperatureAt(1, 8, weather);
        lastWeatherHour = 8;
        autosaveTimer = static_cast<double>(config.autosaveInterval);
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
        for (auto& pt : particles) {
            pt.life -= dt;
            pt.x += pt.vx * dt;
            pt.y += pt.vy * dt;
            pt.vx *= std::pow(0.15, dt);
            pt.vy *= std::pow(0.15, dt);
        }
        particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0; }), particles.end());
        for (auto& tr : tracers) tr.life -= dt;
        tracers.erase(std::remove_if(tracers.begin(), tracers.end(), [](const Tracer& tr) { return tr.life <= 0; }), tracers.end());
        screenShake = std::max(0.0, screenShake - dt * 1.8);
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        playTime += dt;

        // 移动（含翻滚闪避）
        double speed = 168.0 + player.attr("agility") * 2.0;
        double vx = axisX, vy = axisY;
        bool moving = false;
        bool dodging = player.dodgeTimer > 0.0;
        if (dodging) {
            vx = player.dodgeDirX;
            vy = player.dodgeDirY;
            speed = 430.0;
            moving = true;
            player.hasTarget = false;
            if (stepTimer <= 0.0) {
                stepTimer = 0.05;
                addParticle(player.x, player.y + 8.0, "dust");
            }
        } else if (std::fabs(axisX) > 0.01f || std::fabs(axisY) > 0.01f) {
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
            if (sprint && !dodging && player.stamina > 1.0) {
                speed *= 1.5;
                player.stamina = std::max(0.0, player.stamina - 18.0 * dt);
            }
            if (!dodging) {
                double mag = std::hypot(vx, vy);
                if (mag > 0.01) { lastMoveX = vx / mag; lastMoveY = vy / mag; }
            }
            player.x = std::clamp(player.x + vx * speed * dt, 20.0, World::WORLD_W - 20.0);
            player.y = std::clamp(player.y + vy * speed * dt, 20.0, World::WORLD_H - 20.0);
            player.dir = std::atan2(vy, vx);
            player.moving = true;
            player.walkPhase += dt * 12.0;
            player.stats["distance"] = player.stats["distance"] + static_cast<int>(speed * dt);
            stepTimer -= dt;
            if (stepTimer <= 0.0) {
                stepTimer = 0.22;
                addParticle(player.x, player.y + 10.0, "dust");
            }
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
        enemies.update(dt, player, world, data, hooks(), config.damageMul());
        wildlife.update(dt, player, world, data);
        updatePickups(dt);
        if (clock.day() != day) onNewDay();

        autosaveTimer -= dt;
        if (autosaveTimer <= 0.0) {
            autosaveTimer = static_cast<double>(config.autosaveInterval);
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
        for (auto& c : containers) c.searched = false;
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
    // ===== 动作玩法辅助：武器、NPC/农田世界坐标、特效 =====
    struct WeaponSpec {
        bool ranged = false;
        double range = 88.0;
        double arc = 1.25;
        double cooldown = 0.44;
        int maxTargets = 999;
        std::string ammoItem;
        std::string kind = "melee";
        std::string name = "空手";
    };

    WeaponSpec weaponSpec() const {
        WeaponSpec spec;
        auto wit = player.equipment.find("weapon");
        if (wit == player.equipment.end() || wit->second.empty()) return spec;
        auto iit = data.items.find(wit->second);
        if (iit == data.items.end()) return spec;
        const ItemDef& w = iit->second;
        spec.name = w.name;
        if (w.id == "knife" || w.id == "hunting_knife" || w.id == "bone_knife") spec.cooldown = 0.32;
        else if (w.id == "baseball_bat") spec.cooldown = 0.55;
        else spec.cooldown = 0.44;
        if (w.id == "bow" || !w.ammo_type.empty()) {
            spec.ranged = true;
            spec.kind = w.id == "bow" ? "arrow" : "bullet";
            spec.ammoItem = w.id == "bow" ? "arrow" : (w.ammo_type == "9mm" ? "ammo_9mm" : (w.ammo_type == "shells" ? "ammo_shells" : "ammo_556"));
            if (w.id == "pistol") { spec.range = 420; spec.arc = 0.45; spec.cooldown = 0.34; spec.maxTargets = 1; }
            else if (w.id == "shotgun") { spec.range = 270; spec.arc = 0.55; spec.cooldown = 0.78; spec.maxTargets = 3; spec.kind = "shell"; }
            else if (w.id == "assault_rifle") { spec.range = 520; spec.arc = 0.4; spec.cooldown = 0.17; spec.maxTargets = 1; }
            else if (w.id == "bow") { spec.range = 400; spec.arc = 0.4; spec.cooldown = 0.55; spec.maxTargets = 1; }
        }
        return spec;
    }

    std::string weaponInfo() const {
        WeaponSpec spec = weaponSpec();
        if (!spec.ranged) return spec.name;
        int ammo = spec.ammoItem.empty() ? 0 : player.countItem(spec.ammoItem);
        std::string an = data.items.count(spec.ammoItem) ? data.items.at(spec.ammoItem).name : spec.ammoItem;
        return spec.name + " · " + an + " " + std::to_string(ammo);
    }

    std::pair<double, double> npcWorldPos(const std::string& npcId) const {
        auto it = data.npcs.find(npcId);
        if (it == data.npcs.end()) return {player.x, player.y};
        auto lit = world.locations.find(it->second.location);
        if (lit == world.locations.end()) return {player.x, player.y};
        int idx = 0;
        for (const auto& [id, n] : data.npcs) {
            if (id == npcId) break;
            if (n.location == it->second.location) idx++;
        }
        double bx = lit->second.x * World::LOC_SCALE;
        double by = lit->second.y * World::LOC_SCALE;
        double angle = -0.7 + idx * 1.05;
        return {bx + std::cos(angle) * 54.0, by + std::sin(angle) * 54.0};
    }

    std::pair<double, double> plotWorldPos(int plotIndex) const {
        if (plotIndex < 0 || plotIndex >= static_cast<int>(farm.plots.size())) return {player.x, player.y};
        const FarmPlot& plot = farm.plots[static_cast<size_t>(plotIndex)];
        auto lit = world.locations.find(plot.locationId);
        if (lit == world.locations.end()) return {player.x, player.y};
        int idx = 0;
        for (int i = 0; i < plotIndex; ++i) if (farm.plots[static_cast<size_t>(i)].locationId == plot.locationId) idx++;
        static const double ox[] = {-64, 0, 64, -64, 0, 64};
        static const double oy[] = {52, 52, 52, 114, 114, 114};
        int k = idx % 6;
        return {lit->second.x * World::LOC_SCALE + ox[k], lit->second.y * World::LOC_SCALE + oy[k]};
    }

    void addParticle(double x, double y, const std::string& kind) {
        double f = config.particleFactor();
        if (f < 0.99 && noise::rand01(rng) > f) return;
        Particle p;
        p.x = x; p.y = y;
        double a = noise::rand01(rng) * 6.2831853;
        double sp = 30.0 + noise::rand01(rng) * 90.0;
        p.vx = std::cos(a) * sp;
        p.vy = std::sin(a) * sp;
        p.life = p.maxLife = 0.35 + noise::rand01(rng) * 0.3;
        p.size = 2.0 + noise::rand01(rng) * 3.0;
        p.kind = kind;
        particles.push_back(p);
    }

    void addParticleBurst(double x, double y, int count, const std::string& kind) {
        int n = std::max(1, static_cast<int>(count * config.particleFactor()));
        for (int i = 0; i < n; ++i) addParticle(x, y, kind);
    }

    void addTracer(double x1, double y1, double x2, double y2, const std::string& kind) {
        Tracer t;
        t.x1 = x1; t.y1 = y1; t.x2 = x2; t.y2 = y2;
        t.life = t.maxLife = 0.12;
        t.kind = kind;
        tracers.push_back(t);
    }

    // ===== 世界拾取物 / 营地设施 / 任务指引 / 快捷物品栏 =====
    void initContainers() {
        containers.clear();
        nextContainerId = 1;
        for (const auto& [id, loc] : world.locations) {
            double bx = loc.x * World::LOC_SCALE;
            double by = loc.y * World::LOC_SCALE;
            const double offs[2][2] = {{-104.0, 42.0}, {100.0, -18.0}};
            for (int k = 0; k < 2; ++k) {
                Container c;
                c.id = nextContainerId++;
                c.locationId = id;
                c.x = std::clamp(bx + offs[k][0], 30.0, World::WORLD_W - 30.0);
                c.y = std::clamp(by + offs[k][1], 30.0, World::WORLD_H - 30.0);
                containers.push_back(c);
            }
        }
    }

    void cycleWeapon() {
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        std::string current = player.equipment.count("weapon") ? player.equipment.at("weapon") : "";
        std::vector<std::string> candidates;
        for (const auto& e : player.inventory) {
            auto it = data.items.find(e.id);
            if (it == data.items.end()) continue;
            const ItemDef& def = it->second;
            if (def.type == "weapon" || def.equip_slot == "weapon") {
                if (std::find(candidates.begin(), candidates.end(), e.id) == candidates.end()) candidates.push_back(e.id);
            }
        }
        if (!candidates.empty()) {
            std::string next = candidates.front();
            for (const auto& c : candidates) if (c != current) { next = c; break; }
            std::string msg = player.equipItem(next, data);
            toast("切换武器：" + msg, "good");
        } else if (!current.empty()) {
            if (player.addItem(current, 1, data)) {
                player.equipment["weapon"] = "";
                toast("收起武器：空手", "info");
            } else {
                toast("背包已满，无法收起武器", "danger");
            }
        } else {
            toast("没有可切换的武器", "info");
        }
    }

    void dodge() {
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        if (player.dodgeCooldown > 0.0) return;
        if (player.stamina < 18.0) { toast("体力不足，无法闪避", "info"); return; }
        double dx = lastMoveX, dy = lastMoveY;
        double mag = std::hypot(dx, dy);
        if (mag < 0.01) { dx = std::cos(player.dir); dy = std::sin(player.dir); }
        else { dx /= mag; dy /= mag; }
        player.dodgeDirX = dx; player.dodgeDirY = dy;
        player.dodgeTimer = 0.28;
        player.dodgeCooldown = 0.95;
        player.stamina = std::max(0.0, player.stamina - 18.0);
        player.invuln = std::max(player.invuln, 0.42);
        player.hasTarget = false;
        addParticleBurst(player.x, player.y + 6.0, 6, "dust");
        screenShake = std::max(screenShake, 0.06);
        playSound("dodge");
    }

    std::string interactShortLabel() const {
        Interactable near = nearestInteractable();
        switch (near.type) {
            case Interactable::Npc: return "交谈";
            case Interactable::Node: return "采集";
            case Interactable::Location: return "探索";
            case Interactable::Rest: return "休息";
            case Interactable::Farm: return "农田";
            case Interactable::Station: return "设施";
            case Interactable::Container: return "搜索";
            default: return "互动";
        }
    }

    const EnemyInstance* nearestEnemyInRange(double extra = 24.0) const {
        WeaponSpec spec = weaponSpec();
        double bestD = spec.range + extra;
        const EnemyInstance* best = nullptr;
        for (const auto& e : enemies.enemies) {
            double d = std::hypot(e.x - player.x, e.y - player.y) - e.radius;
            if (d < bestD) { bestD = d; best = &e; }
        }
        return best;
    }

    void spawnPickup(const std::string& kind, const std::string& targetId, int count, double x, double y) {
        Pickup pk;
        pk.id = nextPickupId++;
        pk.kind = kind;
        pk.targetId = targetId;
        pk.count = count;
        pk.x = std::clamp(x, 20.0, World::WORLD_W - 20.0);
        pk.y = std::clamp(y, 20.0, World::WORLD_H - 20.0);
        pickups.push_back(pk);
    }

    void updatePickups(double) {
        for (auto it = pickups.begin(); it != pickups.end();) {
            if (std::hypot(it->x - player.x, it->y - player.y) > 46.0) {
                ++it;
                continue;
            }
            if (it->kind == "story") {
                const StoryDef* s = story.find(it->targetId);
                bool first = !story.read.count(it->targetId);
                story.markRead(it->targetId);
                if (first) {
                    player.stats["storiesRead"]++;
                    notifyReady(quests.handleEvent("read_document", it->targetId));
                }
                toast("发现故事残页：《" + (s ? s->title : it->targetId) + "》", "story");
                addParticleBurst(it->x, it->y, 8, "blink");
                it = pickups.erase(it);
            } else {
                if (!player.addItem(it->targetId, it->count, data)) {
                    ++it;
                    continue;
                }
                std::string name = data.items.count(it->targetId) ? data.items.at(it->targetId).name : it->targetId;
                toast("拾取 " + name + " ×" + std::to_string(it->count));
                notifyReady(quests.handleEvent("collect_items", it->targetId, it->count));
                addParticleBurst(it->x, it->y, 5, "warn");
                it = pickups.erase(it);
            }
        }
    }

    std::pair<double, double> stationPos(const std::string& locId, const std::string& station) const {
        auto lit = world.locations.find(locId);
        if (lit == world.locations.end()) return {player.x, player.y};
        double bx = lit->second.x * World::LOC_SCALE;
        double by = lit->second.y * World::LOC_SCALE;
        if (station == "workbench") return {bx - 74.0, by - 46.0};
        if (station == "questboard") return {bx, by - 86.0};
        return {bx, by};
    }

    struct CompassTarget {
        bool valid = false;
        double x = 0, y = 0;
        std::string label;
    };

    CompassTarget questCompass() const {
        CompassTarget best;
        double bestD = 1e18;
        auto consider = [&](double x, double y, const std::string& label) {
            double d = std::hypot(x - player.x, y - player.y);
            if (d < bestD) { bestD = d; best.valid = true; best.x = x; best.y = y; best.label = label; }
        };
        for (const auto& [qid, q] : data.quests) {
            auto sit = quests.states.find(qid);
            if (sit == quests.states.end()) continue;
            const QuestState& st = sit->second;
            if (st.status != "active" && st.status != "ready") continue;
            if (st.status == "ready") {
                if (!q.giver_npc.empty() && data.npcs.count(q.giver_npc)) {
                    auto p = npcWorldPos(q.giver_npc);
                    consider(p.first, p.second, "交付：" + q.name);
                } else if (world.locations.count("starting_area")) {
                    auto lit = world.locations.find("starting_area");
                    consider(lit->second.x * World::LOC_SCALE, lit->second.y * World::LOC_SCALE, "领取：" + q.name);
                }
                continue;
            }
            for (const auto& o : q.objectives) {
                if (quests.progress(qid, o.id) >= o.required) continue;
                if ((o.type == "explore_location" || o.type == "discover_locations") && o.target != "any" && o.target != "safe" && world.locations.count(o.target)) {
                    auto lit = world.locations.find(o.target);
                    consider(lit->second.x * World::LOC_SCALE, lit->second.y * World::LOC_SCALE, q.name + " · " + lit->second.name);
                } else if (o.type == "talk_npc" || o.type == "meet_npcs" || o.type == "deliver_items") {
                    std::string nid = o.type == "deliver_items" ? "doctor_li" : (o.target != "any" ? o.target : q.giver_npc);
                    if (!nid.empty() && data.npcs.count(nid)) {
                        auto p = npcWorldPos(nid);
                        consider(p.first, p.second, q.name + " · " + data.npcs.at(nid).name);
                    }
                } else if (o.type == "read_document" && world.locations.count("research_lab")) {
                    auto lit = world.locations.find("research_lab");
                    consider(lit->second.x * World::LOC_SCALE, lit->second.y * World::LOC_SCALE, q.name + " · 研究所");
                } else if ((o.type == "craft_item" || o.type == "plant_crops" || o.type == "farm_action" || o.type == "harvest_crops" || o.type == "collect_items") && world.locations.count("starting_area")) {
                    auto lit = world.locations.find("starting_area");
                    consider(lit->second.x * World::LOC_SCALE, lit->second.y * World::LOC_SCALE, q.name + " · 营地");
                }
            }
        }
        return best;
    }

    std::string quickSlotItem(int slot) const {
        static const std::vector<std::string> groups[4] = {
            {"first_aid_kit", "medkit", "medicine", "bandage", "rare_herbs"},
            {"cooked_food", "canned_food", "food", "energy_bar", "jerky", "berry"},
            {"clean_water", "water"},
            {"radiation_pills", "antirad", "medicine"},
        };
        if (slot < 0 || slot >= 4) return "";
        for (const auto& id : groups[slot]) if (player.countItem(id) > 0) return id;
        return "";
    }

    std::string quickSlotLabel(int slot) const {
        static const char* names[4] = {"药", "食", "水", "抗"};
        std::string id = quickSlotItem(slot);
        int cnt = id.empty() ? 0 : player.countItem(id);
        return std::string(names[slot]) + " " + std::to_string(cnt);
    }

    bool quickUse(int slot) {
        std::string id = quickSlotItem(slot);
        if (id.empty()) {
            toast("快捷栏没有可用物品", "info");
            return false;
        }
        useItem(id);
        return true;
    }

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
        // NPC（按地点分散站位）
        for (const auto& [id, npc] : data.npcs) {
            auto pos = npcWorldPos(id);
            consider(Interactable::Npc, id, "交谈：" + npc.name, pos.first, pos.second, 82.0);
        }
        // 世界补给箱（搜索获得物资）
        for (const auto& c : containers) {
            consider(Interactable::Container, std::to_string(c.id), c.searched ? "已搜索的补给箱" : "搜索：补给箱", c.x, c.y, 68.0);
        }
        // 农田地块（世界内直接互动）
        for (int i = 0; i < static_cast<int>(farm.plots.size()); ++i) {
            const FarmPlot& plot = farm.plots[static_cast<size_t>(i)];
            auto pos = plotWorldPos(i);
            auto cit = data.crops.find(plot.cropId);
            std::string cname = cit != data.crops.end() ? cit->second.name : "作物";
            std::string label;
            if (plot.cropId.empty()) {
                std::string sc = data.crops.count(selectedCrop) ? data.crops.at(selectedCrop).name : selectedCrop;
                label = "种植：" + sc;
            } else if (farm.canHarvest(plot.id, data)) label = "收获：" + cname;
            else if (plot.weeds > 0) label = "除草：" + cname;
            else if (!plot.watered) label = "浇水：" + cname;
            else label = "查看农田：" + cname;
            consider(Interactable::Farm, std::to_string(plot.id), label, pos.first, pos.second, 76.0);
        }
        // 营地设施：工作台 / 告示板
        for (const char* campId : {"starting_area", "survivor_camp"}) {
            if (!world.locations.count(campId)) continue;
            auto wb = stationPos(campId, "workbench");
            consider(Interactable::Station, "workbench", "工作台：制作", wb.first, wb.second, 66.0);
            auto qb = stationPos(campId, "questboard");
            consider(Interactable::Station, "questboard", "告示板：任务", qb.first, qb.second, 66.0);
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
        } else if (target.type == Interactable::Container) {
            int cid = std::atoi(target.id.c_str());
            Container* cont = nullptr;
            for (auto& c : containers) if (c.id == cid) { cont = &c; break; }
            if (!cont) return;
            if (cont->searched) { toast("这个补给箱已经搜过了", "info"); return; }
            cont->searched = true;
            static const char* pool[] = {"food", "water", "bandage", "cloth", "metal", "wood", "materials",
                                         "ammo_9mm", "arrow", "rare_herbs", "medicine", "electronic"};
            int drops = 2 + (noise::rand01(rng) < 0.45 ? 1 : 0);
            for (int k = 0; k < drops; ++k) {
                std::string itemId = pool[static_cast<size_t>(noise::rand01(rng) * 12) % 12];
                if (!data.items.count(itemId)) continue;
                int cnt = (itemId == "ammo_9mm" || itemId == "arrow") ? 4 + static_cast<int>(noise::rand01(rng) * 5) : 1 + static_cast<int>(noise::rand01(rng) * 2);
                spawnPickup("item", itemId, cnt, cont->x + (noise::rand01(rng) - 0.5) * 46.0, cont->y + (noise::rand01(rng) - 0.5) * 46.0);
            }
            if (noise::rand01(rng) < 0.3) {
                for (const auto& st : story.official) {
                    if (!story.read.count(st.id)) { spawnPickup("story", st.id, 1, cont->x + 20.0, cont->y - 16.0); break; }
                }
            }
            addParticleBurst(cont->x, cont->y, 8, "warn");
            toast("搜索补给箱，发现物资（靠近拾取）", "good");
        } else if (target.type == Interactable::Station) {
            if (target.id == "workbench") panel = "crafting";
            else if (target.id == "questboard") panel = "quests";
        } else if (target.type == Interactable::Farm) {
            int plotId = std::atoi(target.id.c_str());
            FarmPlot* plot = nullptr;
            for (auto& p : farm.plots) if (p.id == plotId) { plot = &p; break; }
            if (!plot) return;
            if (plot->cropId.empty()) {
                auto cit = data.crops.find(selectedCrop);
                if (cit == data.crops.end()) { toast("请选择要种植的作物", "info"); return; }
                if (player.money < cit->second.seed_cost) { toast("金币不足（种子需要 " + std::to_string(cit->second.seed_cost) + "）", "danger"); return; }
                player.money -= cit->second.seed_cost;
                if (farm.plantAtPlot(plotId, selectedCrop, data)) {
                    notifyReady(quests.handleEvent("plant_crops", selectedCrop));
                    addParticleBurst(target.x, target.y, 6, "leaf");
                    toast("种下了 " + cit->second.name, "good");
                }
            } else if (farm.canHarvest(plotId, data)) {
                harvestPlot(plotId);
            } else if (plot->weeds > 0) {
                removeWeedsAt(plotId);
            } else if (!plot->watered) {
                waterPlot(plotId);
            } else {
                auto cit2 = data.crops.find(plot->cropId);
                int stages = cit2 != data.crops.end() ? cit2->second.growth_stages : 4;
                toast("作物正在生长（阶段 " + std::to_string(plot->stage) + "/" + std::to_string(stages) + "）", "info");
            }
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
        double lx = loc.x * World::LOC_SCALE;
        double ly = loc.y * World::LOC_SCALE;
        // 探索事件：故事残页与补给以世界拾取物形式出现
        std::string storyId;
        for (const auto& st : story.official) {
            if (!story.read.count(st.id)) { storyId = st.id; break; }
        }
        if (!storyId.empty()) spawnPickup("story", storyId, 1, lx + 46.0, ly - 24.0);
        int spawned = 0;
        for (const auto& [res, n] : loc.resources) {
            if (spawned >= 2) break;
            if (n > 0 && data.items.count(res)) {
                double ox = spawned == 0 ? -50.0 : 32.0;
                double oy = spawned == 0 ? -28.0 : 48.0;
                spawnPickup("item", res, std::min(n, 3), lx + ox, ly + oy);
                spawned++;
            }
        }
        // 危险地点可能触发敌人伏击
        if (loc.safety_level <= 6) {
            std::string terrain = world.terrainAt(lx, ly, data);
            auto tit = data.terrains.find(terrain);
            if (tit != data.terrains.end() && !tit->second.enemies.empty()) {
                int ambush = 2 + (noise::rand01(rng) < 0.4 ? 1 : 0);
                int spawnedEnemies = 0;
                for (int k = 0; k < ambush; ++k) {
                    const std::string& et = tit->second.enemies[static_cast<size_t>(noise::rand01(rng) * tit->second.enemies.size()) % tit->second.enemies.size()];
                    if (!data.enemies.count(et) || data.enemies.at(et).boss) continue;
                    double a = noise::rand01(rng) * 6.2831853;
                    enemies.enemies.push_back(enemies.spawn(et, lx + std::cos(a) * 130.0, ly + std::sin(a) * 130.0, data));
                    spawnedEnemies++;
                }
                if (spawnedEnemies > 0) {
                    toast("探索时惊动了附近的敌人！", "danger");
                    screenShake = std::max(screenShake, 0.15);
                }
            }
        }
        clock.totalSeconds += 1.0 * 3600.0;
        player.gainXp(8);
        toast("探索了 " + loc.name + "，发现补给与故事残页（靠近拾取）。", "good");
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
        playSound("pickup");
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
        playSound("craft");
        toast("制作了 " + r.name, "good");
        return true;
    }

    void attack(double aimX, double aimY, bool hasAim) {
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        if (player.attackCooldown > 0.0 || player.stamina < 5.0) return;
        WeaponSpec spec = weaponSpec();
        if (spec.ranged) {
            if (!spec.ammoItem.empty()) {
                if (player.countItem(spec.ammoItem) <= 0) {
                    toast("弹药不足：" + (data.items.count(spec.ammoItem) ? data.items.at(spec.ammoItem).name : spec.ammoItem), "danger");
                    return;
                }
                player.removeItem(spec.ammoItem, 1);
            }
            if (!hasAim) {
                // 自动瞄准最近敌人
                double bestD = spec.range;
                for (const auto& e : enemies.enemies) {
                    double d = std::hypot(e.x - player.x, e.y - player.y);
                    if (d < bestD) { bestD = d; aimX = e.x; aimY = e.y; hasAim = true; }
                }
            }
        }
        if (hasAim) player.dir = std::atan2(aimY - player.y, aimX - player.x);
        player.attackCooldown = spec.cooldown;
        player.attackTimer = 0.22;
        player.stamina = std::max(0.0, player.stamina - 5.0);
        CombatHooks h = hooks();
        AttackResult res = enemies.playerAttack(player, data, h, spec.arc, spec.range, spec.ranged ? spec.maxTargets : 999);
        wildlife.playerAttack(player, data,
                              [this](const std::string& id, int cnt) { return giveItem(id, cnt); },
                              [this](double x, double y, const std::string& t, const std::string& k) { addFloater(x, y, t, k); },
                              spec.arc, spec.range,
                              [this](double x, double y, const std::string& id, int cnt) { spawnPickup("item", id, cnt, x, y); });
        if (spec.ranged) {
            double mx = player.x + std::cos(player.dir) * 20.0;
            double my = player.y + std::sin(player.dir) * 20.0;
            double ex = res.hit ? res.hitX : player.x + std::cos(player.dir) * spec.range;
            double ey = res.hit ? res.hitY : player.y + std::sin(player.dir) * spec.range;
            addTracer(mx, my, ex, ey, spec.kind);
            addParticleBurst(mx, my, 5, "muzzle");
            screenShake = std::max(screenShake, spec.kind == "shell" ? 0.22 : 0.1);
        } else if (res.hit) {
            screenShake = std::max(screenShake, 0.08);
        }
    }

    void attackAutoAim() {
        if (state != GameState::Playing || !panel.empty() || dialogue.active) return;
        WeaponSpec spec = weaponSpec();
        double bestD = spec.range + 20.0;
        double tx = player.x + std::cos(player.dir) * 60.0;
        double ty = player.y + std::sin(player.dir) * 60.0;
        bool found = false;
        for (const auto& e : enemies.enemies) {
            double d = std::hypot(e.x - player.x, e.y - player.y);
            if (d < bestD) { bestD = d; tx = e.x; ty = e.y; found = true; }
        }
        if (!found) {
            double bestA = 120.0;
            for (const auto& a : wildlife.animals) {
                double d = std::hypot(a.x - player.x, a.y - player.y);
                if (d < bestA) { bestA = d; tx = a.x; ty = a.y; found = true; }
            }
        }
        attack(tx, ty, found);
    }

        CombatHooks hooks() {
        CombatHooks h;
        h.onPlayerHurt = [this](int dmg) {
            playSound("hurt");
            addFloater(player.x, player.y - 30, "-" + std::to_string(dmg), "hurt");
            addParticleBurst(player.x, player.y, 5, "blood");
            screenShake = std::max(screenShake, 0.18);
            if (!player.alive) gameOver();
        };
        h.onEnemyKilled = [this](const EnemyInstance& e) {
            notifyReady(quests.handleEvent("defeat_enemies", e.type));
            if (e.boss) { toast("你击败了 " + e.name + "！", "good"); screenShake = std::max(screenShake, 0.4); }
        };
        h.giveItem = [this](const std::string& id, int cnt) { return giveItem(id, cnt); };
        h.toast = [this](const std::string& msg, const std::string& kind) { toast(msg, kind); };
        h.addFloater = [this](double x, double y, const std::string& t, const std::string& k) { addFloater(x, y, t, k); };
        h.addParticle = [this](double x, double y, const std::string& k) { addParticle(x, y, k); };
        h.addParticleBurst = [this](double x, double y, int n, const std::string& k) { addParticleBurst(x, y, n, k); };
        h.addTracer = [this](double x1, double y1, double x2, double y2, const std::string& k) { addTracer(x1, y1, x2, y2, k); };
        h.shake = [this](double amount) { screenShake = std::max(screenShake, amount); };
        h.dropLoot = [this](double x, double y, const std::string& id, int cnt) { spawnPickup("item", id, cnt, x, y); };
        h.onSound = [this](const std::string& n) { playSound(n); };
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
        else if (shopId == "weapon_shop") ids = {"knife", "baseball_bat", "cloth_armor", "leather_armor", "pistol", "ammo_9mm", "shotgun", "ammo_shells", "assault_rifle", "ammo_556", "bow", "arrow"};
        else if (shopId == "crafting_shop") ids = {"wood", "metal", "cloth", "rope", "trap", "electronic"};
        else if (shopId == "tech_shop") ids = {"electronic", "battery", "research_data", "solar_panel", "glow_lantern"};
        else ids = {"food", "water", "bandage", "cloth", "materials", "knife", "ammo_9mm", "arrow"};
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
    void selectCrop(const std::string& cropId) {
        if (data.crops.count(cropId)) selectedCrop = cropId;
    }

    bool plantSelectedAtPlot(int plotId) {
        auto cit = data.crops.find(selectedCrop);
        if (cit == data.crops.end()) { toast("请选择要种植的作物", "info"); return false; }
        if (player.money < cit->second.seed_cost) { toast("金币不足（种子需要 " + std::to_string(cit->second.seed_cost) + "）", "danger"); return false; }
        if (!farm.plantAtPlot(plotId, selectedCrop, data)) return false;
        player.money -= cit->second.seed_cost;
        notifyReady(quests.handleEvent("plant_crops", selectedCrop));
        addParticleBurst(player.x, player.y, 6, "leaf");
        toast("种下了 " + cit->second.name, "good");
        return true;
    }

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
        j["settings"] = config.toJson();
        j["selectedCrop"] = selectedCrop;
        j["searchedContainers"] = nlohmann::json::array();
        for (const auto& c : containers) if (c.searched) j["searchedContainers"].push_back(c.id);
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
        if (farm.plots.empty()) farm.seedEmptyPlots({"starting_area", "abandoned_farm", "farmhouse"});
        selectedCrop = j.value("selectedCrop", "rice");
        if (!data.crops.count(selectedCrop)) selectedCrop = "rice";
        enemies.reset();
        wildlife.reset();
        pickups.clear();
        nextPickupId = 1;
        stepTimer = 0.0;
        initContainers();
        if (j.contains("searchedContainers")) {
            for (const auto& idv : j["searchedContainers"]) {
                if (!idv.is_number()) continue;
                int cid = idv.get<int>();
                for (auto& c : containers) if (c.id == cid) c.searched = true;
            }
        }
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
        if (j.contains("settings")) config.load(j["settings"]);
        saveSettings();
        if (j.contains("meta")) saveName = j["meta"].value("name", player.name);
        if (story.activeStoryId.empty() || !story.find(story.activeStoryId)) {
            if (!story.official.empty()) story.activeStoryId = story.official.front().id;
        }
        state = GameState::Playing;
        panel.clear();
        dialogue.active = false;
        autosaveTimer = static_cast<double>(config.autosaveInterval);
        discoverLocation(player.currentLocation.empty() ? "starting_area" : player.currentLocation);
        toast("读取存档：" + saveName, "good");
        return true;
    }

    void returnToTitle() {
        if (state == GameState::Playing && player.alive) save("auto");
        saveGlobalLibrary();
        saveSettings();
        state = GameState::Title;
        panel.clear();
        dialogue.active = false;
    }
};
