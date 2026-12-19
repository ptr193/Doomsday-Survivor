#include <iostream>
#include <fstream>
#include <cassert>
#include <filesystem>
#include <string>
#include "behavior/Perlin.hpp"
#include "behavior/Data.hpp"
#include "behavior/World.hpp"
#include "behavior/Player.hpp"
#include "behavior/Quests.hpp"
#include "behavior/Story.hpp"
#include "behavior/Mods.hpp"
#include "behavior/Save.hpp"
#include "behavior/Combat.hpp"
#include "behavior/Farming.hpp"
#include "behavior/Wildlife.hpp"
#include "behavior/Game.hpp"
#include "engine/Clock.hpp"
#include "engine/Compat.hpp"

static int gPassed = 0;
static int gFailed = 0;

#define CHECK(cond)                                                                   \
    do {                                                                              \
        if (!(cond)) {                                                                \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << " " #cond << "\n"; \
            ++gFailed;                                                                \
        } else {                                                                      \
            ++gPassed;                                                                \
        }                                                                             \
    } while (0)

static std::string assetRoot() {
    const char* env = std::getenv("DS_ASSET_ROOT");
    if (env && *env) return env;
    if (std::filesystem::exists("assets/data/items.json")) return "assets";
    if (std::filesystem::exists("../assets/data/items.json")) return "../assets";
    return "assets";
}

int main() {
    const std::string root = assetRoot();
    std::cout << "asset root: " << root << "\n";

    // 1. 数据全量加载
    GameData data;
    data.load(root);
    CHECK(data.items.size() >= 90);
    CHECK(data.enemies.size() == 22);
    CHECK(data.quests.size() == 13);
    CHECK(data.recipes.size() >= 30);
    CHECK(data.npcs.size() == 15);
    CHECK(data.terrains.size() == 9);
    CHECK(data.crops.size() == 11);
    CHECK(data.wildlife.size() == 11);
    CHECK(data.locations.size() == 19);
    CHECK(data.stories.size() == 16);
    CHECK(data.items.count("knife"));
    CHECK(data.items["knife"].damage == 8);
    CHECK(data.enemies["mutant_behemoth"].boss);
    CHECK(data.quests["main_01"].objectives.size() == 3);
    CHECK(data.recipes["make_knife"].materials["metal"] == 2);

    // 2. 柏林噪音与随机
    noise::PerlinNoise2D p1(42), p2(42);
    for (int i = 0; i < 20; ++i) CHECK(std::fabs(p1.fbm(i * 0.13, i * 0.29, 4) - p2.fbm(i * 0.13, i * 0.29, 4)) < 1e-12);
    CHECK(noise::hashString("abc") == noise::hashString("abc"));

    // 3. 世界
    World w1, w2;
    w1.init("cpp-seed", data);
    w2.init("cpp-seed", data);
    for (int i = 0; i < 30; ++i) CHECK(w1.terrainAt(i * 50.0, i * 37.0, data) == w2.terrainAt(i * 50.0, i * 37.0, data));
    CHECK(w1.discovered.count("starting_area"));
    CHECK(w1.weatherAt(1, 8).size() > 0);
    // 找一个资源点
    bool foundNode = false;
    for (int ty = 0; ty < 25 && !foundNode; ++ty) {
        for (int tx = 0; tx < 25 && !foundNode; ++tx) {
            ResourceNode n = w1.nodeAt(tx, ty, data);
            if (n.exists) {
                foundNode = true;
                CHECK(data.items.count(n.itemId));
                ResourceNode h = w1.harvestAt(tx, ty, data);
                CHECK(h.exists);
                CHECK(!w1.nodeAt(tx, ty, data).exists);
            }
        }
    }
    CHECK(foundNode);

    // 4. 玩家
    Player pl;
    pl.name = "测试员";
    CHECK(pl.addItem("wood", 3, data));
    CHECK(pl.countItem("wood") == 3);
    CHECK(pl.addItem("knife", 1, data));
    CHECK(pl.equipItem("knife", data).find("已装备") != std::string::npos);
    CHECK(pl.equipment["weapon"] == "knife");
    CHECK(pl.attackPower(data) > 8.0);
    pl.hp = 50;
    pl.addItem("bandage", 1, data);
    pl.useItem("bandage", data);
    CHECK(pl.hp > 50.0);
    int beforeLevel = pl.level;
    pl.gainXp(150);
    CHECK(pl.level > beforeLevel);
    auto pj = pl.serialize();
    Player pl2;
    pl2.load(pj, data);
    CHECK(pl2.name == "测试员");
    CHECK(pl2.countItem("wood") == 3);
    CHECK(pl2.equipment["weapon"] == "knife");

    // 5. 任务
    QuestSystem qs;
    qs.init(data);
    CHECK(qs.states["main_01"].status == "active");
    CHECK(qs.states["main_02"].status == "locked");
    qs.handleEvent("explore_location", "starting_area");
    for (int i = 0; i < 5; ++i) qs.handleEvent("collect_items", "materials", 1);
    qs.handleEvent("craft_item", "bandage", 1);
    CHECK(qs.states["main_01"].status == "ready");
    CHECK(qs.claim("main_01"));
    CHECK(qs.states["main_01"].status == "claimed");
    CHECK(qs.states["main_02"].status == "active");

    // 6. 故事系统
    StoryParams sp;
    sp.mode = "pre"; sp.goodness = 80; sp.brightness = 80; sp.richness = 80; sp.coherence = 90; sp.horror = "partial";
    StoryDef s1 = StoryGenerator::generate(sp, "seed-x");
    StoryDef s2 = StoryGenerator::generate(sp, "seed-x");
    CHECK(s1.title == s2.title);
    CHECK(s1.finished);
    CHECK(s1.chapterTitles.size() >= 4);
    StoryParams live = sp;
    live.mode = "live";
    StoryDef sl = StoryGenerator::generate(live, "seed-y");
    CHECK(!sl.finished);
    int guard = 0;
    while (!sl.finished && guard++ < 20) StoryGenerator::continueStory(sl);
    CHECK(sl.finished);

    StorySystem ss;
    ss.init(data);
    CHECK(ss.official.size() == 16);
    CHECK(ss.unlocked.count("core_whisper"));
    CHECK(!ss.publishSubmission("", "a", "short"));
    CHECK(ss.publishSubmission("我的废土", "阿明", "这是一段足够长的废土故事正文。"));
    CHECK(ss.submissions.size() == 1);
    CHECK(ss.submissions[0].status.find("创作基金") != std::string::npos);
    ss.modStories.push_back(s1);
    ss.generated.push_back(s1);
    CHECK(ss.all().size() >= 18);
    auto reply = StorySystem::npcReply(data.npcs["wandering_merchant"], "greet", {"上次买了绷带"}, true, "dark");
    CHECK(reply.size() > 0);
    auto unlockRules = ss.checkUnlocks({"research_lab"}, {}, 1, 0, "research_lab");
    CHECK(ss.unlocked.count("origin_01"));

    // 7. MOD
    ModManager mm;
    mm.loadFrom(root);
    CHECK(!mm.mods.empty());
    GameData modded = data;
    mm.apply(modded);
    CHECK(modded.items.count("official_beacon"));
    CHECK(modded.stories.count("s_lighthouse"));
    CHECK(modded.quests.count("q_mod_beacon"));

    // 8. 存档与校验
    SaveManager sm((std::filesystem::temp_directory_path() / "ds_test_saves").string());
    nlohmann::json payload = {{"meta", {{"name", "A"}}}, {"value", 1}};
    CHECK(sm.save("1", payload));
    auto loaded = sm.load("1");
    CHECK(loaded.is_object() && loaded["value"] == 1);
    // 篡改
    std::string path = (std::filesystem::temp_directory_path() / "ds_test_saves" / "slot_1.json").string();
    {
        std::ifstream in(path);
        nlohmann::json env;
        in >> env;
        env["payload"]["value"] = 999;
        std::ofstream out(path);
        out << env.dump(2);
    }
    CHECK(!sm.load("1").is_object());
    CHECK(compat::verifyEnvelope({{"payload", {{"a", 1}}}, {"signature", compat::checksum(nlohmann::json{{"a", 1}})}}).is_object());
    CHECK(compat::migrateSave({{"version", 1}})["version"] == 2);

    // 9. 战斗
    EnemySystem es;
    Player warrior;
    warrior.x = 800; warrior.y = 800; warrior.dir = 0;
    warrior.addItem("knife", 1, data);
    warrior.equipItem("knife", data);
    EnemyInstance e = es.spawn("mutant_wolf", 830, 800, data);
    e.hp = 1;
    es.enemies.push_back(e);
    int killsBefore = warrior.stats["kills"];
    es.playerAttack(warrior, data, CombatHooks{});
    CHECK(warrior.stats["kills"] == killsBefore + 1);

    // 10. 农业
    FarmingSystem fs;
    auto* plot = fs.plant("rice", "abandoned_farm", data);
    CHECK(plot != nullptr);
    CHECK(!fs.canHarvest(plot->id, data));
    int riceId = plot->id;
    int riceDays = data.crops["rice"].growth_stages * data.crops["rice"].growth_days_per_stage + 2;
    for (int i = 0; i < riceDays; ++i) {
        fs.water(riceId);
        fs.advanceDay(data);
    }
    plot = nullptr;
    CHECK(fs.canHarvest(riceId, data));
    auto hr = fs.harvest(riceId, data);
    CHECK(hr.ok);
    CHECK(hr.items.count(data.crops["rice"].harvest_product));

    // 11. 游戏总控集成
    std::string saveDir = (std::filesystem::temp_directory_path() / "ds_test_game_saves").string();
    std::filesystem::remove_all(saveDir);
    Game game;
    game.init(root, saveDir);
    CHECK(game.state == GameState::Title);
    CHECK(game.data.items.size() >= 90);
    StoryParams gp;
    gp.mode = "pre"; gp.goodness = 70; gp.brightness = 70; gp.richness = 60; gp.coherence = 80; gp.horror = "none";
    game.newGame("阿兔", "cpp-integration", "generate", gp);
    CHECK(game.state == GameState::Playing);
    CHECK(game.player.name == "阿兔");
    CHECK(game.world.seedText == "cpp-integration");
    CHECK(game.story.generated.size() == 1);
    CHECK(game.story.active() != nullptr);
    CHECK(game.player.discoveredLocations.count("starting_area"));
    CHECK(game.quests.states["main_01"].status == "active");
    CHECK(game.quests.states["main_01"].objectives["explore_start"] >= 1);

    // 制作
    game.player.addItem("cloth", 4, game.data);
    CHECK(game.craft("make_bandage"));
    CHECK(game.player.countItem("bandage") >= 2);

    // 交易
    game.player.addItem("metal", 4, game.data);
    int moneyBefore = game.player.money;
    game.buyItem("food", 10);
    CHECK(game.player.money == moneyBefore - 10);
    CHECK(game.player.countItem("food") >= 2);

    // 采集：走到最近的资源点
    bool harvested = false;
    for (int r = 0; r < 12 && !harvested; ++r) {
        for (int dy = -r; dy <= r && !harvested; ++dy) {
            for (int dx = -r; dx <= r && !harvested; ++dx) {
                int tx = static_cast<int>(game.player.x / World::TILE) + dx;
                int ty = static_cast<int>(game.player.y / World::TILE) + dy;
                ResourceNode node = game.world.nodeAt(tx, ty, game.data);
                if (!node.exists) continue;
                game.player.x = node.x;
                game.player.y = node.y;
                int before = game.player.stats["gathered"];
                game.interact();
                CHECK(game.player.stats["gathered"] > before);
                harvested = true;
            }
        }
    }
    CHECK(harvested);

    // 探索地点
    auto startLoc = game.world.locations["north_forest"];
    game.player.x = startLoc.x * World::LOC_SCALE;
    game.player.y = startLoc.y * World::LOC_SCALE;
    game.exploreLocation("north_forest");
    CHECK(game.world.explored.count("north_forest"));
    CHECK(game.world.discovered.count("north_forest"));

    // 存档与读档
    CHECK(game.save("2"));
    game.player.hp = 1;
    std::string savedName = game.player.name;
    CHECK(game.load("2"));
    CHECK(game.player.name == savedName);
    CHECK(game.player.hp > 1.0);
    CHECK(game.world.seedText == "cpp-integration");
    CHECK(game.story.active() != nullptr);

    // NPC 对话
    auto npcLoc = game.world.locations["starting_area"];
    game.player.x = npcLoc.x * World::LOC_SCALE + 46;
    game.player.y = npcLoc.y * World::LOC_SCALE + 34;
    game.openDialogue("wandering_merchant");
    CHECK(game.dialogue.active);
    game.dialogueTopic("world");
    CHECK(game.dialogue.reply.size() > 0);
    game.closeDialogue();

    // 复活
    game.gameOver();
    CHECK(game.state == GameState::Dead);
    game.revive();
    CHECK(game.state == GameState::Playing);
    CHECK(game.player.alive);

    // 12. 跨端存档互通：导出 C++ 存档给 Kotlin 测试，并读取 Kotlin 端生成的存档
    std::filesystem::path sharedDir;
    if (std::filesystem::exists("../shared/data/items.json")) sharedDir = "../shared";
    else if (std::filesystem::exists("../../shared/data/items.json")) sharedDir = "../../shared";
    if (!sharedDir.empty()) {
        std::filesystem::create_directories(sharedDir / "fixtures");
        // 导出 C++ 存档（信封格式）供 Kotlin 测试读取
        std::filesystem::copy_file(std::filesystem::path(saveDir) / "slot_2.json",
                                   sharedDir / "fixtures" / "save_from_cpp.json",
                                   std::filesystem::copy_options::overwrite_existing);
        // 读取 Kotlin 端生成的存档（若存在）
        auto kotlinFixture = sharedDir / "fixtures" / "save_from_kotlin.json";
        if (std::filesystem::exists(kotlinFixture)) {
            std::string tmpDir = (std::filesystem::temp_directory_path() / "ds_test_kt_interop").string();
            std::filesystem::create_directories(tmpDir);
            std::filesystem::copy_file(kotlinFixture, std::filesystem::path(tmpDir) / "slot_3.json",
                                       std::filesystem::copy_options::overwrite_existing);
            Game game2;
            game2.init(root, tmpDir);
            CHECK(game2.load("3"));
            CHECK(game2.state == GameState::Playing);
            CHECK(game2.player.name == "阿兔");
            CHECK(game2.world.seedText == "kt-integration");
            CHECK(game2.story.active() != nullptr);
            CHECK(game2.data.items.size() >= 90);
        }
    }


    // 13. 动作战斗与场景交互：无敌帧、远程武器、世界农田、范围预警
    {
        Player pp;
        pp.hp = 100.0;
        int d1 = pp.damage(10.0, data);
        int d2 = pp.damage(10.0, data);
        CHECK(d1 > 0 && d2 == 0);
    }
    {
        std::string saveDir3 = (std::filesystem::temp_directory_path() / "ds_test_action").string();
        std::filesystem::remove_all(saveDir3);
        Game ag;
        ag.init(root, saveDir3);
        StoryParams ap;
        ap.mode = "pre"; ap.goodness = 70; ap.brightness = 70; ap.richness = 60; ap.coherence = 80; ap.horror = "none";
        ag.newGame("动作测试", "action-cpp", "generate", ap);
        CHECK(!ag.farm.plots.empty());
        auto ppos = ag.plotWorldPos(0);
        ag.player.x = ppos.first;
        ag.player.y = ppos.second;
        Interactable nearPlot = ag.nearestInteractable();
        CHECK(nearPlot.type == Interactable::Farm);
        ag.interact();
        CHECK(!ag.farm.plots[0].cropId.empty());

        ag.player.addItem("pistol", 1, ag.data);
        ag.player.addItem("ammo_9mm", 5, ag.data);
        ag.equipItem("pistol");
        CHECK(ag.player.equipment["weapon"] == "pistol");
        EnemyInstance te = ag.enemies.spawn("mutant_rat", ag.player.x + 120.0, ag.player.y, ag.data);
        te.hp = 100.0; te.maxHp = 100.0;
        ag.enemies.enemies.push_back(te);
        ag.player.attackCooldown = 0.0;
        int ammoBefore = ag.player.countItem("ammo_9mm");
        ag.attackAutoAim();
        CHECK(ag.player.countItem("ammo_9mm") <= ammoBefore - 1);
        bool damaged = false;
        for (const auto& en : ag.enemies.enemies) if (en.hp < 100.0) damaged = true;
        CHECK(damaged);

        EnemySystem tes;
        Player tp; tp.x = 1200.0; tp.y = 1200.0;
        EnemyInstance sp = tes.spawn("giant_spider", 1280.0, 1200.0, ag.data);
        sp.specialTimer = 0.0;
        tes.enemies.push_back(sp);
        CombatHooks th;
        tes.update(0.016, tp, ag.world, ag.data, th);
        CHECK(!tes.telegraphs.empty());
    }


    // 14. 世界拾取物、营地设施、任务指引、快捷栏
    {
        std::string saveDir4 = (std::filesystem::temp_directory_path() / "ds_test_world").string();
        std::filesystem::remove_all(saveDir4);
        Game wg;
        wg.init(root, saveDir4);
        StoryParams wp;
        wp.mode = "pre"; wp.goodness = 60; wp.brightness = 60; wp.richness = 50; wp.coherence = 70; wp.horror = "none";
        wg.newGame("世界测试", "world-cpp", "generate", wp);
        int woodBefore = wg.player.countItem("wood");
        wg.spawnPickup("item", "wood", 2, wg.player.x, wg.player.y);
        wg.updatePickups(0.016);
        CHECK(wg.player.countItem("wood") == woodBefore + 2);
        size_t readBefore = wg.story.read.size();
        for (const auto& st : wg.story.official) {
            if (!wg.story.read.count(st.id)) {
                wg.spawnPickup("story", st.id, 1, wg.player.x, wg.player.y);
                break;
            }
        }
        wg.updatePickups(0.016);
        CHECK(wg.story.read.size() > readBefore);

        auto wb = wg.stationPos("starting_area", "workbench");
        wg.player.x = wb.first; wg.player.y = wb.second;
        Interactable nearStation = wg.nearestInteractable();
        CHECK(nearStation.type == Interactable::Station);
        wg.interact();
        CHECK(wg.panel == "crafting");
        wg.panel.clear();
        CHECK(wg.questCompass().valid);

        wg.player.addItem("bandage", 2, wg.data);
        CHECK(wg.quickSlotItem(0) == "bandage");
        int bandBefore = wg.player.countItem("bandage");
        CHECK(wg.quickUse(0));
        CHECK(wg.player.countItem("bandage") == bandBefore - 1);

        // 补给箱搜索 / 换武器 / 翻滚闪避
        CHECK(!wg.containers.empty());
        wg.player.x = wg.containers[0].x;
        wg.player.y = wg.containers[0].y;
        Interactable nearCont = wg.nearestInteractable();
        CHECK(nearCont.type == Interactable::Container);
        wg.interact();
        CHECK(wg.containers[0].searched);
        CHECK(!wg.pickups.empty());
        wg.player.addItem("baseball_bat", 1, wg.data);
        std::string wBefore = wg.player.equipment["weapon"];
        wg.cycleWeapon();
        CHECK(wg.player.equipment["weapon"] != wBefore);
        wg.player.stamina = 100.0;
        wg.dodge();
        CHECK(wg.player.dodgeTimer > 0.0 && wg.player.invuln > 0.0);
        CHECK(wg.interactShortLabel().size() > 0);
    }

    std::cout << "passed=" << gPassed << " failed=" << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
