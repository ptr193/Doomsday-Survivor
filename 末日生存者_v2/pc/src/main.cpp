// C++ 端游入口：引擎层启动流程 + 资源层 + 行为层 + 表现层
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include "raylib.h"

#include "engine/Clock.hpp"
#include "engine/Tasks.hpp"
#include "engine/Perf.hpp"
#include "engine/Kernel.hpp"
#include "engine/Input.hpp"
#include "engine/Renderer.hpp"
#include "engine/Startup.hpp"
#include "resources/AssetManager.hpp"
#include "resources/AudioFx.hpp"
#include "behavior/Game.hpp"
#include "behavior/View.hpp"
#include "ui/UI.hpp"

static std::string findAssetRoot() {
    const char* env = std::getenv("DS_ASSET_ROOT");
    if (env && *env) return env;
    const std::vector<std::string> candidates = {"assets", "../assets", "../../pc/assets", "../pc/assets", "../../assets"};
    for (const auto& c : candidates) {
        if (std::filesystem::exists(std::filesystem::path(c) / "data/items.json")) return c;
    }
    return "assets";
}

static void collectDataText(const GameData& d, std::vector<std::string>& out) {
    for (const auto& [id, v] : d.items) out.push_back(v.name + v.description + v.type);
    for (const auto& [id, v] : d.enemies) out.push_back(v.name + v.description);
    for (const auto& [id, v] : d.quests) {
        out.push_back(v.name + v.description + v.story_text + v.category);
        for (const auto& o : v.objectives) out.push_back(o.description);
    }
    for (const auto& [id, v] : d.recipes) out.push_back(v.name + v.description + v.category);
    for (const auto& [id, v] : d.npcs) {
        out.push_back(v.name + v.description + v.greeting + v.farewell + v.type + v.faction);
        for (const auto& [k, s] : v.topics) out.push_back(k + s);
        for (const auto& s : v.services) out.push_back(s);
    }
    for (const auto& [id, v] : d.terrains) out.push_back(v.name + v.description);
    for (const auto& [id, v] : d.crops) out.push_back(v.name + v.description + v.type);
    for (const auto& [id, v] : d.wildlife) out.push_back(v.name + v.description);
    for (const auto& [id, v] : d.locations) out.push_back(v.name + v.description);
    for (const auto& [id, v] : d.stories) out.push_back(v.title + v.author + v.category + v.content + v.summary);
    for (const auto& [id, v] : d.actions) out.push_back(v.name + v.description);
}

int main() {
    std::string assetRoot = findAssetRoot();
    std::string saveDir = std::getenv("DS_SAVE_DIR") ? std::getenv("DS_SAVE_DIR") : "saves";

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "末日生存者 v2.0.0 · C++ 端游");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    Renderer renderer;
    renderer.init(GetScreenWidth(), GetScreenHeight());

    AssetManager assets;
    assets.root = assetRoot + "/";
    assets.registerDefaults();
    AudioFx audio;

    Game game;
    UI ui;
    WorldView view;
    InputSystem input;

    StartupSystem startup;
    std::vector<std::string> bootLog;
    startup.add("初始化行为层与数据", [&]() { game.init(assetRoot, saveDir); });
    startup.add("加载素材资源", [&]() { assets.loadAll(); });
    startup.add("初始化音效", [&]() { audio.init(); });
    startup.add("加载中文字体", [&]() {
        std::vector<std::string> texts;
        texts.push_back(UI::uiFontText());
        collectDataText(game.data, texts);
        for (const auto& [id, s] : game.data.stories) texts.push_back(s.content);
        for (const auto& m : game.mods.mods) texts.push_back(m.name + m.description);
        std::string fontPath = assetRoot + "/fonts/NotoSansSC.ttf";
        if (!renderer.loadFont(fontPath, texts)) {
            std::cerr << "[Warn] 中文字体加载失败，将使用默认字体: " << fontPath << "\n";
        }
    });
    if (!startup.boot(&bootLog)) {
        std::cerr << "启动失败\n";
        for (const auto& l : bootLog) std::cerr << l << "\n";
        CloseWindow();
        return 1;
    }
    for (const auto& l : bootLog) std::cout << "[Startup] " << l << "\n";
    game.soundHook = [&](const std::string& name) {
        float vol = static_cast<float>(game.config.masterVolume) / 100.0f * static_cast<float>(game.config.sfxVolume) / 100.0f;
        audio.play(name, vol);
    };

    TaskSystem tasks;
    PerformanceMonitor perf;
    EngineKernel kernel(game.clock, tasks, perf);

    if (std::getenv("DS_AUTOTEST")) {
        std::cout << "[AutoTest] fontLoaded=" << renderer.fontLoaded << " glyphs=" << renderer.font.glyphCount
                  << " items=" << game.data.items.size() << " stories=" << game.data.stories.size() << "\n";
        StoryParams sp;
        sp.mode = "pre"; sp.goodness = 70; sp.brightness = 70; sp.richness = 60; sp.coherence = 80; sp.horror = "partial";
        game.newGame("测试员", "autotest-seed", "generate", sp);
        renderer.setCamera(static_cast<float>(game.player.x), static_cast<float>(game.player.y));
        // 生成近战敌人与技能敌人，验证即时战斗表现
        {
            EnemyInstance w = game.enemies.spawn("mutant_wolf", game.player.x + 90.0, game.player.y + 10.0, game.data);
            w.hp = 40.0; w.maxHp = 40.0;
            game.enemies.enemies.push_back(w);
            EnemyInstance spider = game.enemies.spawn("giant_spider", game.player.x - 130.0, game.player.y + 50.0, game.data);
            spider.specialTimer = 0.0;
            game.enemies.enemies.push_back(spider);
        }
        game.attackAutoAim();
        for (int i = 0; i < 3; ++i) {
            game.update(0.016, 0.0f, 0.0f, false);
            BeginDrawing();
            view.render(game, renderer, assets, 0.016);
            ui.render(game, renderer, assets, input, 0.016);
            EndDrawing();
        }
        TakeScreenshot("autotest_world.png");
        ui.openPanel("inventory");
        BeginDrawing();
        view.render(game, renderer, assets, 0.016);
        ui.render(game, renderer, assets, input, 0.016);
        EndDrawing();
        TakeScreenshot("autotest_inventory.png");
        ui.closePanel();
        ui.openPanel("storybook");
        BeginDrawing();
        view.render(game, renderer, assets, 0.016);
        ui.render(game, renderer, assets, input, 0.016);
        EndDrawing();
        TakeScreenshot("autotest_storybook.png");
        std::cout << "[AutoTest] state=" << (game.state == GameState::Playing ? "playing" : "other")
                  << " story=" << (game.story.active() ? game.story.active()->title : "none")
                  << " player=(" << game.player.x << "," << game.player.y << ")\n";
        assets.unloadAll();
        audio.unload();
        renderer.unload();
        CloseWindow();
        return 0;
    }

    double camX = game.player.x;
    double camY = game.player.y;

    auto update = [&](double dt) {
        // 面板 / 对话快捷键
        if (game.dialogue.active) {
            if (IsKeyPressed(KEY_ESCAPE)) game.closeDialogue();
        } else if (game.state == GameState::Playing && game.panel.empty()) {
            if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_I)) ui.openPanel("inventory");
            else if (IsKeyPressed(KEY_C)) ui.openPanel("crafting");
            else if (IsKeyPressed(KEY_Q)) ui.openPanel("quests");
            else if (IsKeyPressed(KEY_B)) ui.openPanel("storybook");
            else if (IsKeyPressed(KEY_M)) ui.openPanel("map");
            else if (IsKeyPressed(KEY_ESCAPE)) ui.openPanel("menu");
            else if (IsKeyPressed(KEY_E)) game.interact();
            else if (IsKeyPressed(KEY_F)) game.quickHeal();
            else if (IsKeyPressed(KEY_ONE)) game.quickUse(0);
            else if (IsKeyPressed(KEY_TWO)) game.quickUse(1);
            else if (IsKeyPressed(KEY_THREE)) game.quickUse(2);
            else if (IsKeyPressed(KEY_FOUR)) game.quickUse(3);
            else if (IsKeyPressed(KEY_R)) game.cycleWeapon();
            else if (IsKeyPressed(KEY_LEFT_CONTROL) || IsKeyPressed(KEY_RIGHT_CONTROL)) game.dodge();
        }
        if (game.state == GameState::Title) {
            if (IsKeyPressed(KEY_ESCAPE) && ui.isModalOpen()) ui.closePanel();
        }
        if (IsKeyPressed(KEY_F11)) {
            game.config.fullscreen = !game.config.fullscreen;
            game.saveSettings();
        }
        static bool lastFullscreen = game.config.fullscreen;
        if (game.config.fullscreen != lastFullscreen) {
            lastFullscreen = game.config.fullscreen;
            ToggleFullscreen();
        }
        Vector2 axis = input.axis();
        game.update(dt, axis.x, axis.y, input.shift());
        // 摄像机跟随
        if (game.state == GameState::Playing || game.state == GameState::Dead) {
            if (std::hypot(game.player.x - camX, game.player.y - camY) > 900.0) {
                camX = game.player.x;
                camY = game.player.y;
            }
            double k = 1.0 - std::exp(-dt * 6.0);
            camX += (game.player.x - camX) * k;
            camY += (game.player.y - camY) * k;
            renderer.setCamera(static_cast<float>(camX), static_cast<float>(camY));
        }
    };

    auto render = [&]() {
        renderer.width = static_cast<float>(GetScreenWidth());
        renderer.height = static_cast<float>(GetScreenHeight());
        renderer.uiScale = std::clamp(std::min(renderer.width / 1280.0f, renderer.height / 720.0f) * static_cast<float>(game.config.uiScaleFactor()), 0.7f, 1.9f);
        BeginDrawing();
        if (game.state == GameState::Title) {
            renderer.clear(Renderer::kBg);
        } else {
            view.render(game, renderer, assets, GetFrameTime());
        }
        ui.render(game, renderer, assets, input, GetFrameTime());

        // 画布点击（在 UI 处理之后，避免穿透面板/按钮）
        if (game.state == GameState::Playing && !ui.isModalOpen() && !game.dialogue.active && !ui.clickConsumed) {
            Vector2 mouse = GetMousePosition();
            Vector2 world = renderer.screenToWorld(mouse.x, mouse.y);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                game.setMoveTarget(world.x, world.y);
            }
            if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsKeyDown(KEY_SPACE)) {
                game.attack(world.x, world.y, true);
            }
        }
    };

    kernel.start(update, render);

    assets.unloadAll();
    audio.unload();
    renderer.unload();
    CloseWindow();
    return 0;
}
