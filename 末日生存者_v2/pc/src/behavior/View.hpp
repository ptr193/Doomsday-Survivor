#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include "raylib.h"
#include "Game.hpp"
#include "../engine/Renderer.hpp"
#include "../resources/AssetManager.hpp"

// 表现层：俯视角 2D 世界渲染（参考《阿瑞斯病毒》的俯视表现）
class WorldView {
public:
    std::map<std::string, Color> terrainColors;
    double time_ = 0.0;

    static Color hexColor(const std::string& hex, Color fallback = {110, 120, 90, 255}) {
        if (hex.size() < 7 || hex[0] != '#') return fallback;
        auto hexVal = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return 0;
        };
        return Color{static_cast<unsigned char>(hexVal(hex[1]) * 16 + hexVal(hex[2])),
                     static_cast<unsigned char>(hexVal(hex[3]) * 16 + hexVal(hex[4])),
                     static_cast<unsigned char>(hexVal(hex[5]) * 16 + hexVal(hex[6])), 255};
    }

    static Color entityColor(const std::string& id) {
        uint32_t h = noise::hashString(id);
        return Color{static_cast<unsigned char>(90 + (h & 0x7F)), static_cast<unsigned char>(70 + ((h >> 8) & 0x7F)),
                     static_cast<unsigned char>(55 + ((h >> 16) & 0x7F)), 255};
    }

    void render(Game& game, Renderer& r, AssetManager& assets, double dt) {
        time_ += dt;
        if (terrainColors.empty()) {
            for (const auto& [id, t] : game.data.terrains) terrainColors[id] = hexColor(t.color);
        }
        r.clear(Renderer::kBg);
        r.beginWorld();

        const double T = World::TILE;
        double camX = r.camera.x;
        double camY = r.camera.y;
        if (game.screenShake > 0.001 && game.config.screenShake) {
            r.setCamera(static_cast<float>(camX + std::sin(time_ * 97.0) * game.screenShake * 16.0),
                        static_cast<float>(camY + std::cos(time_ * 83.0) * game.screenShake * 16.0));
            camX = r.camera.x;
            camY = r.camera.y;
        }
        int tx0 = static_cast<int>(std::floor((camX - r.width / 2 - T) / T));
        int tx1 = static_cast<int>(std::floor((camX + r.width / 2 + T) / T));
        int ty0 = static_cast<int>(std::floor((camY - r.height / 2 - T) / T));
        int ty1 = static_cast<int>(std::floor((camY + r.height / 2 + T) / T));

        Texture2D* texGrass = assets.texture("terrain_grass");
        Texture2D* texRuins = assets.texture("terrain_ruins");
        Texture2D* texWater = assets.texture("terrain_water");

        // 地形瓦片
        for (int ty = ty0; ty <= ty1; ++ty) {
            for (int tx = tx0; tx <= tx1; ++tx) {
                double wx = tx * T;
                double wy = ty * T;
                if (wx < 0 || wy < 0 || wx >= World::WORLD_W || wy >= World::WORLD_H) {
                    DrawRectangle(static_cast<int>(wx), static_cast<int>(wy), static_cast<int>(T), static_cast<int>(T), Color{14, 12, 10, 255});
                    continue;
                }
                std::string terrain = game.world.terrainAt(wx + T / 2, wy + T / 2, game.data);
                Color base = terrainColors.count(terrain) ? terrainColors[terrain] : Color{100, 110, 80, 255};
                DrawRectangle(static_cast<int>(wx), static_cast<int>(wy), static_cast<int>(T) + 1, static_cast<int>(T) + 1, base);
                Texture2D* tex = nullptr;
                if (terrain == "river" || terrain == "coast" || terrain == "swamp") tex = texWater;
                else if (terrain == "urban" || terrain == "wasteland" || terrain == "mountain") tex = texRuins;
                else tex = texGrass;
                if (tex && tex->id != 0) {
                    float srcSize = static_cast<float>(std::min(tex->width, tex->height) / 2);
                    double h = noise::hash2D(tx, ty, 17);
                    Rectangle src{static_cast<float>(h * (tex->width - srcSize)), static_cast<float>(((h * 7.3) - std::floor(h * 7.3)) * (tex->height - srcSize)), srcSize, srcSize};
                    Rectangle dst{static_cast<float>(wx), static_cast<float>(wy), static_cast<float>(T) + 1, static_cast<float>(T) + 1};
                    DrawTexturePro(*tex, src, dst, {0, 0}, 0.0f, Fade(WHITE, 0.55f));
                }
                // 轻微地形差异
                double v = noise::hash2D(tx, ty, game.world.seed);
                if (v > 0.86) DrawRectangle(static_cast<int>(wx) + 8, static_cast<int>(wy) + 10, 6, 5, Color{255, 240, 200, 22});
                if (terrain == "river") {
                    double wave = std::sin(time_ * 1.3 + tx * 0.7 + ty * 0.5) * 0.05;
                    DrawRectangle(static_cast<int>(wx), static_cast<int>(wy), static_cast<int>(T) + 1, static_cast<int>(T) + 1,
                                  Color{140, 220, 220, static_cast<unsigned char>(16 + wave * 120)});
                }
            }
        }

        // 地点
        Texture2D* campTex = assets.texture("camp_shelter");
        for (const auto& [id, loc] : game.world.locations) {
            double lx = loc.x * World::LOC_SCALE;
            double ly = loc.y * World::LOC_SCALE;
            if (lx < camX - r.width / 2 - 140 || lx > camX + r.width / 2 + 140 || ly < camY - r.height / 2 - 140 || ly > camY + r.height / 2 + 140) continue;
            bool known = game.world.discovered.count(id) > 0;
            bool safe = (id == "starting_area" || id == "survivor_camp" || id == "abandoned_farm" || id == "farmhouse" || id == "trading_post");
            if (known) {
                if (safe && campTex && campTex->id != 0) {
                    Rectangle dst{static_cast<float>(lx - 78), static_cast<float>(ly - 86), 156, 156};
                    DrawTexturePro(*campTex, {0, 0, static_cast<float>(campTex->width), static_cast<float>(campTex->height)}, dst, {0, 0}, 0.0f, WHITE);
                } else {
                    Color c = terrainColors.count(loc.terrain) ? terrainColors[loc.terrain] : Color{120, 110, 100, 255};
                    DrawRectangleRounded({static_cast<float>(lx - 34), static_cast<float>(ly - 30), 68, 60}, 0.12f, 6, Color{static_cast<unsigned char>(c.r / 2), static_cast<unsigned char>(c.g / 2), static_cast<unsigned char>(c.b / 2), 255});
                    DrawRectangleRoundedLinesEx({static_cast<float>(lx - 34), static_cast<float>(ly - 30), 68, 60}, 0.12f, 6, 2.0f, Color{200, 180, 140, 180});
                    DrawRectangle(static_cast<int>(lx - 14), static_cast<int>(ly - 12), 12, 18, Color{200, 170, 90, 220});
                    DrawRectangle(static_cast<int>(lx + 4), static_cast<int>(ly - 12), 12, 18, Color{200, 170, 90, 220});
                }
            } else {
                DrawCircle(static_cast<int>(lx), static_cast<int>(ly), 16, Color{60, 55, 48, 180});
                r.textCentered("?", static_cast<float>(lx), static_cast<float>(ly - 12), 20, Color{200, 190, 170, 200});
            }
            std::string label = known ? loc.name : "未知区域";
            float lw = r.textWidth(label, 14);
            DrawRectangleRounded({static_cast<float>(lx - lw / 2 - 6), static_cast<float>(ly + 66), lw + 12, 22}, 0.3f, 6, Color{0, 0, 0, 140});
            r.textCentered(label, static_cast<float>(lx), static_cast<float>(ly + 70), 14, known ? Renderer::kText : Renderer::kMuted);
        }

        // 农田地块（世界内可见、可互动）
        for (int i = 0; i < static_cast<int>(game.farm.plots.size()); ++i) {
            const FarmPlot& plot = game.farm.plots[static_cast<size_t>(i)];
            auto pos = game.plotWorldPos(i);
            float px = static_cast<float>(pos.first);
            float py = static_cast<float>(pos.second);
            if (std::fabs(px - camX) > r.width / 2 + 80 || std::fabs(py - camY) > r.height / 2 + 80) continue;
            DrawEllipse(static_cast<int>(px), static_cast<int>(py + 10), 30, 15, Color{48, 34, 22, 255});
            DrawEllipse(static_cast<int>(px), static_cast<int>(py + 6), 26, 12, Color{86, 60, 36, 255});
            DrawLineEx({px - 18, py + 2}, {px + 18, py + 2}, 2.0f, Color{60, 42, 26, 200});
            DrawLineEx({px - 18, py + 8}, {px + 18, py + 8}, 2.0f, Color{60, 42, 26, 200});
            if (!plot.cropId.empty()) {
                auto cit = game.data.crops.find(plot.cropId);
                int stages = cit != game.data.crops.end() ? cit->second.growth_stages : 4;
                float ratio = static_cast<float>(plot.stage) / static_cast<float>(std::max(1, stages));
                Color leaf = entityColor(plot.cropId);
                int plants = 3;
                for (int k = 0; k < plants; ++k) {
                    float sx = px - 14.0f + k * 14.0f;
                    float sy = py + 2.0f;
                    if (plot.stage == 0) {
                        DrawLineEx({sx, sy + 4}, {sx, sy - 2}, 2.0f, Color{110, 170, 90, 255});
                        DrawCircle(static_cast<int>(sx - 2), static_cast<int>(sy - 2), 3.0f, Color{120, 180, 100, 255});
                    } else {
                        float h = 8.0f + ratio * 16.0f;
                        DrawLineEx({sx, sy + 4}, {sx, sy - h}, 2.5f, Color{70, 120, 60, 255});
                        DrawCircle(static_cast<int>(sx), static_cast<int>(sy - h), 4.0f + ratio * 3.0f, leaf);
                        if (plot.stage >= stages) DrawCircle(static_cast<int>(sx + 3), static_cast<int>(sy - h + 2), 2.5f, Color{240, 200, 80, 255});
                    }
                }
            }
            if (!plot.watered && !plot.cropId.empty()) {
                DrawCircle(static_cast<int>(px + 18), static_cast<int>(py - 12), 2.5f, Color{100, 180, 220, 180});
            }
            for (int w = 0; w < plot.weeds; ++w) {
                float wx = px - 16.0f + w * 12.0f;
                DrawLineEx({wx, py + 12}, {wx + 3, py + 2}, 1.5f, Color{90, 130, 60, 220});
            }
        }

        // 世界补给箱
        for (const auto& cont : game.containers) {
            float cx = static_cast<float>(cont.x);
            float cy = static_cast<float>(cont.y);
            if (std::fabs(cx - camX) > r.width / 2 + 70 || std::fabs(cy - camY) > r.height / 2 + 70) continue;
            if (!cont.searched) {
                float pulse = 0.5f + std::sin(static_cast<float>(time_) * 3.5f + cont.id) * 0.25f;
                DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 24.0f + pulse * 5.0f, Color{255, 210, 94, static_cast<unsigned char>(28 + pulse * 28)});
            }
            DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + 12), 20, 8, Color{0, 0, 0, 70});
            DrawRectangleRounded({cx - 17, cy - 12, 34, 26}, 0.12f, 5, cont.searched ? Color{86, 72, 56, 255} : Color{132, 96, 54, 255});
            DrawRectangleRoundedLinesEx({cx - 17, cy - 12, 34, 26}, 0.12f, 5, 2.0f, Color{58, 42, 26, 255});
            DrawLineEx({cx - 17, cy - 2}, {cx + 17, cy - 2}, 2.0f, Color{58, 42, 26, 220});
            DrawRectangle(static_cast<int>(cx - 5), static_cast<int>(cy - 6), 10, 8, cont.searched ? Color{90, 80, 70, 255} : Color{220, 180, 90, 255});
            if (cont.searched) {
                DrawLineEx({cx - 7, cy + 4}, {cx - 1, cy + 10}, 2.5f, Color{150, 140, 120, 220});
                DrawLineEx({cx - 1, cy + 10}, {cx + 9, cy - 2}, 2.5f, Color{150, 140, 120, 220});
            }
        }

        // 世界拾取物（战利品 / 故事残页）
        for (const auto& pk : game.pickups) {
            float px = static_cast<float>(pk.x);
            float py = static_cast<float>(pk.y);
            if (std::fabs(px - camX) > r.width / 2 + 60 || std::fabs(py - camY) > r.height / 2 + 60) continue;
            float pulse = 0.5f + std::sin(static_cast<float>(time_) * 5.0f + pk.id) * 0.25f;
            if (pk.kind == "story") {
                DrawCircle(static_cast<int>(px), static_cast<int>(py), 16.0f + pulse * 6.0f, Color{217, 179, 255, static_cast<unsigned char>(50 + pulse * 50)});
                DrawRectangle(static_cast<int>(px - 8), static_cast<int>(py - 10), 16, 20, Color{240, 230, 210, 255});
                DrawRectangleLines(static_cast<int>(px - 8), static_cast<int>(py - 10), 16, 20, Color{120, 100, 80, 255});
                DrawLineEx({px - 4, py - 4}, {px + 4, py - 4}, 1.5f, Color{120, 100, 80, 255});
                DrawLineEx({px - 4, py}, {px + 4, py}, 1.5f, Color{120, 100, 80, 255});
            } else {
                DrawCircle(static_cast<int>(px), static_cast<int>(py), 13.0f + pulse * 5.0f, Color{255, 210, 94, static_cast<unsigned char>(40 + pulse * 45)});
                DrawRectangleRounded({px - 9, py - 9, 18, 18}, 0.3f, 5, Color{140, 100, 50, 255});
                DrawRectangleRoundedLinesEx({px - 9, py - 9, 18, 18}, 0.3f, 5, 1.5f, Color{255, 220, 140, 220});
                DrawCircle(static_cast<int>(px), static_cast<int>(py), 3.0f, Color{255, 230, 150, 255});
            }
        }

        // 营地设施：工作台 / 告示板
        for (const char* campId : {"starting_area", "survivor_camp"}) {
            if (!game.world.locations.count(campId)) continue;
            auto wb = game.stationPos(campId, "workbench");
            float wx = static_cast<float>(wb.first);
            float wy = static_cast<float>(wb.second);
            if (std::fabs(wx - camX) < r.width / 2 + 80 && std::fabs(wy - camY) < r.height / 2 + 80) {
                DrawRectangleRounded({wx - 26, wy - 10, 52, 20}, 0.15f, 5, Color{104, 74, 44, 255});
                DrawRectangleRoundedLinesEx({wx - 26, wy - 10, 52, 20}, 0.15f, 5, 1.5f, Color{60, 42, 26, 255});
                DrawLineEx({wx - 14, wy - 10}, {wx - 8, wy - 26}, 3.0f, Color{180, 180, 190, 255});
                DrawLineEx({wx + 8, wy - 10}, {wx + 14, wy - 24}, 3.0f, Color{200, 160, 90, 255});
                r.textCentered("工作台", wx, wy + 14.0f, 11.0f, Color{255, 220, 160, 220});
            }
            auto qb = game.stationPos(campId, "questboard");
            float qx = static_cast<float>(qb.first);
            float qy = static_cast<float>(qb.second);
            if (std::fabs(qx - camX) < r.width / 2 + 80 && std::fabs(qy - camY) < r.height / 2 + 80) {
                DrawRectangle(static_cast<int>(qx - 4), static_cast<int>(qy - 4), 8, 26, Color{80, 58, 36, 255});
                DrawRectangleRounded({qx - 22, qy - 28, 44, 26}, 0.1f, 5, Color{122, 90, 52, 255});
                DrawRectangle(static_cast<int>(qx - 16), static_cast<int>(qy - 23), 14, 16, Color{235, 225, 200, 255});
                DrawRectangle(static_cast<int>(qx + 2), static_cast<int>(qy - 23), 14, 16, Color{235, 225, 200, 255});
                r.textCentered("告示板", qx, qy + 24.0f, 11.0f, Color{255, 220, 160, 220});
            }
        }

        // 任务指引信标
        auto compass = game.questCompass();
        if (compass.valid) {
            float tx = static_cast<float>(compass.x);
            float ty = static_cast<float>(compass.y);
            if (std::fabs(tx - camX) < r.width / 2 + 60 && std::fabs(ty - camY) < r.height / 2 + 60) {
                float pulse = 0.5f + std::sin(static_cast<float>(time_) * 4.0f) * 0.3f;
                DrawCircle(static_cast<int>(tx), static_cast<int>(ty), 28.0f + pulse * 10.0f, Color{255, 210, 94, static_cast<unsigned char>(35 + pulse * 35)});
                DrawCircleLines(static_cast<int>(tx), static_cast<int>(ty), 24.0f, Color{255, 210, 94, 190});
                DrawLineEx({tx, ty - 30}, {tx, ty - 96}, 3.0f, Color{255, 210, 94, 150});
            }
            double ang = std::atan2(compass.y - game.player.y, compass.x - game.player.x);
            float ax = static_cast<float>(game.player.x + std::cos(ang) * 46.0);
            float ay = static_cast<float>(game.player.y + std::sin(ang) * 46.0);
            Vector2 tip{ax + std::cos(ang) * 12.0f, ay + std::sin(ang) * 12.0f};
            Vector2 left{ax + std::cos(ang + 2.4) * 8.0f, ay + std::sin(ang + 2.4) * 8.0f};
            Vector2 right{ax + std::cos(ang - 2.4) * 8.0f, ay + std::sin(ang - 2.4) * 8.0f};
            DrawTriangle(tip, left, right, Color{255, 210, 94, 220});
        }

        // 资源点
        for (int ty = ty0 - 1; ty <= ty1 + 1; ++ty) {
            for (int tx = tx0 - 1; tx <= tx1 + 1; ++tx) {
                ResourceNode node = game.world.nodeAt(tx, ty, game.data);
                if (!node.exists) continue;
                drawNode(node);
            }
        }

        // 野生动物
        for (const auto& a : game.wildlife.animals) {
            if (std::fabs(a.x - camX) > r.width / 2 + 80 || std::fabs(a.y - camY) > r.height / 2 + 80) continue;
            DrawEllipse(static_cast<int>(a.x), static_cast<int>(a.y + 10), 12, 6, Color{0, 0, 0, 70});
            Color c = a.hitFlash > 0 ? WHITE : Color{170, 150, 110, 255};
            DrawCircle(static_cast<int>(a.x), static_cast<int>(a.y), 10, c);
            DrawCircle(static_cast<int>(a.x + std::cos(a.dir) * 8), static_cast<int>(a.y + std::sin(a.dir) * 8), 6, Color{150, 130, 95, 255});
            DrawCircle(static_cast<int>(a.x + std::cos(a.dir) * 11 - 2), static_cast<int>(a.y + std::sin(a.dir) * 11 - 2), 1.5f, Color{30, 20, 15, 255});
            r.textCentered(a.name, static_cast<float>(a.x), static_cast<float>(a.y - 26), 11, Color{220, 210, 190, 200});
        }

        // 敌人
        for (const auto& e : game.enemies.enemies) {
            if (std::fabs(e.x - camX) > r.width / 2 + 100 || std::fabs(e.y - camY) > r.height / 2 + 100) continue;
            drawEnemy(e, r);
        }

        // 当前自动瞄准目标标记
        if (game.config.targetLock) if (const EnemyInstance* target = game.nearestEnemyInRange(24.0)) {
            float tx = static_cast<float>(target->x);
            float ty = static_cast<float>(target->y);
            float rr = static_cast<float>(target->radius) + 12.0f;
            float rot = static_cast<float>(time_) * 1.8f;
            for (int k = 0; k < 4; ++k) {
                float a0 = rot + k * 1.5707963f;
                DrawRing({tx, ty}, rr, rr + 3.0f, a0 * 57.2958f, (a0 + 0.7f) * 57.2958f, 8, Color{255, 120, 70, 220});
            }
            DrawLineEx({tx - rr - 8, ty}, {tx - rr - 2, ty}, 2.0f, Color{255, 120, 70, 220});
            DrawLineEx({tx + rr + 2, ty}, {tx + rr + 8, ty}, 2.0f, Color{255, 120, 70, 220});
        }

        // NPC（按地点分散站位 + 任务标记）
        for (const auto& [id, npc] : game.data.npcs) {
            auto pos = game.npcWorldPos(id);
            double nx = pos.first;
            double ny = pos.second;
            if (std::fabs(nx - camX) > r.width / 2 + 80 || std::fabs(ny - camY) > r.height / 2 + 80) continue;
            DrawEllipse(static_cast<int>(nx), static_cast<int>(ny + 12), 13, 6, Color{0, 0, 0, 80});
            DrawCircle(static_cast<int>(nx), static_cast<int>(ny), 12, Color{180, 138, 74, 255});
            DrawCircle(static_cast<int>(nx), static_cast<int>(ny - 9), 9, Color{95, 69, 38, 255});
            DrawCircle(static_cast<int>(nx + 13), static_cast<int>(ny + 5), 4, Color{255, 210, 122, 255});
            DrawCircleGradient(static_cast<int>(nx + 13), static_cast<int>(ny + 5), 26, Color{255, 200, 90, 70}, Color{255, 200, 90, 0});
            r.textCentered(npc.name, static_cast<float>(nx), static_cast<float>(ny + 20), 12, Renderer::kAccent2);
            bool hasReady = false, hasActive = false;
            for (const auto& qid : npc.quests) {
                auto qit = game.quests.states.find(qid);
                if (qit == game.quests.states.end()) continue;
                if (qit->second.status == "ready") hasReady = true;
                else if (qit->second.status == "active") hasActive = true;
            }
            if (hasReady || hasActive) {
                std::string mark = hasReady ? "?" : "!";
                DrawCircle(static_cast<int>(nx), static_cast<int>(ny - 36), 10, hasReady ? Color{125, 255, 176, 230} : Color{255, 210, 94, 230});
                r.textCentered(mark, static_cast<float>(nx), static_cast<float>(ny - 45), 16, Color{26, 17, 9, 255});
            }
        }

        // 玩家
        drawPlayer(game, r);

        // 飘字
        for (const auto& f : game.floaters) {
            float alpha = std::clamp(static_cast<float>(f.life / f.maxLife), 0.0f, 1.0f);
            Color c = Renderer::kText;
            if (f.kind == "dmg") c = Color{255, 208, 160, 255};
            else if (f.kind == "crit") c = Color{255, 230, 109, 255};
            else if (f.kind == "hurt") c = Color{255, 107, 107, 255};
            else if (f.kind == "levelup") c = Color{125, 255, 176, 255};
            c.a = static_cast<unsigned char>(alpha * 255);
            r.textCentered(f.text, static_cast<float>(f.x), static_cast<float>(f.y), 16, c);
        }

        // 敌人范围预警
        for (const auto& tg : game.enemies.telegraphs) {
            float tx = static_cast<float>(tg.x);
            float ty = static_cast<float>(tg.y);
            float ratio = 1.0f - static_cast<float>(tg.timer / std::max(0.01, tg.maxTimer));
            DrawCircle(static_cast<int>(tx), static_cast<int>(ty), static_cast<float>(tg.radius), Color{255, 60, 40, 38});
            DrawCircle(static_cast<int>(tx), static_cast<int>(ty), static_cast<float>(tg.radius * ratio), Color{255, 60, 40, 70});
            DrawCircleLines(static_cast<int>(tx), static_cast<int>(ty), static_cast<float>(tg.radius), Color{255, 90, 70, 200});
        }
        // 粒子与弹道
        for (const auto& pt : game.particles) {
            float alpha = static_cast<float>(pt.life / std::max(0.01, pt.maxLife));
            Color c = Color{255, 220, 160, 255};
            if (pt.kind == "blood") c = Color{190, 40, 32, 255};
            else if (pt.kind == "muzzle") c = Color{255, 220, 120, 255};
            else if (pt.kind == "leaf") c = Color{110, 190, 90, 255};
            else if (pt.kind == "blast") c = Color{255, 140, 50, 255};
            else if (pt.kind == "death") c = Color{120, 30, 30, 255};
            else if (pt.kind == "blink") c = Color{180, 140, 255, 255};
            else if (pt.kind == "warn") c = Color{255, 210, 94, 255};
            else if (pt.kind == "dust") c = Color{190, 170, 140, 255};
            c.a = static_cast<unsigned char>(std::clamp(alpha, 0.0f, 1.0f) * 255);
            DrawCircle(static_cast<int>(pt.x), static_cast<int>(pt.y), static_cast<float>(pt.size), c);
        }
        for (const auto& tr : game.tracers) {
            float alpha = static_cast<float>(tr.life / std::max(0.01, tr.maxLife));
            Color c = tr.kind == "shell" ? Color{255, 170, 80, 255} : (tr.kind == "arrow" ? Color{230, 210, 160, 255} : Color{255, 236, 150, 255});
            c.a = static_cast<unsigned char>(std::clamp(alpha, 0.0f, 1.0f) * 255);
            DrawLineEx({static_cast<float>(tr.x1), static_cast<float>(tr.y1)}, {static_cast<float>(tr.x2), static_cast<float>(tr.y2)}, 2.5f, c);
            DrawCircle(static_cast<int>(tr.x2), static_cast<int>(tr.y2), 3.0f, c);
        }

        // 交互提示
        Interactable near = game.nearestInteractable();
        if (near.type != Interactable::None && game.state == GameState::Playing && game.panel.empty() && !game.dialogue.active) {
            std::string label = "[E] " + near.label;
            float w = r.textWidth(label, 14) + 18;
            Rectangle rr{static_cast<float>(near.x - w / 2), static_cast<float>(near.y - 48), w, 24};
            DrawRectangleRounded(rr, 0.35f, 6, Color{20, 15, 10, 210});
            DrawRectangleRoundedLinesEx(rr, 0.35f, 6, 1.0f, Color{255, 210, 140, 150});
            r.textCentered(label, static_cast<float>(near.x), static_cast<float>(near.y - 44), 14, Color{255, 230, 184, 255});
        }

        r.endWorld();

        // 天气
        drawWeather(game, r);
        // 昼夜
        double darkness = game.clock.darkness();
        if (darkness > 0.0) {
            DrawRectangle(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{8, 10, 28, static_cast<unsigned char>(darkness * 255)});
            Vector2 ps = r.worldToScreen(static_cast<float>(game.player.x), static_cast<float>(game.player.y));
            DrawCircleGradient(static_cast<int>(ps.x), static_cast<int>(ps.y), 300.0f, Color{8, 10, 28, 0}, Color{8, 10, 28, static_cast<unsigned char>(darkness * 220)});
        }
        if (game.config.brightness < 100) {
            int a = static_cast<int>((100 - game.config.brightness) * 2.2f);
            DrawRectangle(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{0, 0, 0, static_cast<unsigned char>(std::min(180, a))});
        } else if (game.config.brightness > 100) {
            int a = static_cast<int>((game.config.brightness - 100) * 1.2f);
            DrawRectangle(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{255, 248, 235, static_cast<unsigned char>(std::min(60, a))});
        }
        if (game.player.hitFlash > 0.0) {
            DrawRectangle(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{190, 30, 20, static_cast<unsigned char>(game.player.hitFlash * 140)});
        }
        if (game.player.hp < game.player.maxHp * 0.3 && game.state == GameState::Playing) {
            float a = 0.18f + std::sin(time_ * 4.0) * 0.06f;
            DrawRectangleGradientH(0, 0, static_cast<int>(r.width * 0.12f), static_cast<int>(r.height), Color{160, 20, 20, static_cast<unsigned char>(a * 255)}, Color{160, 20, 20, 0});
            DrawRectangleGradientH(static_cast<int>(r.width * 0.88f), 0, static_cast<int>(r.width * 0.12f), static_cast<int>(r.height), Color{160, 20, 20, 0}, Color{160, 20, 20, static_cast<unsigned char>(a * 255)});
        }
    }

private:
    void drawNode(const ResourceNode& node) {
        float x = static_cast<float>(node.x);
        float y = static_cast<float>(node.y);
        if (node.visual == "tree") {
            DrawEllipse(static_cast<int>(x + 5), static_cast<int>(y + 12), 22, 10, Color{0, 0, 0, 60});
            DrawRectangle(static_cast<int>(x - 4), static_cast<int>(y - 4), 8, 18, Color{74, 53, 36, 255});
            DrawCircle(static_cast<int>(x - 9), static_cast<int>(y - 14), 14, Color{47, 74, 43, 255});
            DrawCircle(static_cast<int>(x + 10), static_cast<int>(y - 12), 13, Color{60, 94, 53, 255});
            DrawCircle(static_cast<int>(x), static_cast<int>(y - 24), 15, Color{74, 112, 64, 255});
        } else if (node.visual == "rock") {
            DrawEllipse(static_cast<int>(x + 3), static_cast<int>(y + 8), 15, 7, Color{0, 0, 0, 60});
            DrawTriangle({x - 14, y + 7}, {x - 8, y - 10}, {x + 5, y - 15}, Color{111, 106, 98, 255});
            DrawTriangle({x - 14, y + 7}, {x + 5, y - 15}, {x + 15, y - 3}, Color{124, 118, 108, 255});
            DrawTriangle({x - 14, y + 7}, {x + 15, y - 3}, {x + 10, y + 9}, Color{95, 90, 84, 255});
        } else if (node.visual == "plant") {
            DrawEllipse(static_cast<int>(x + 2), static_cast<int>(y + 7), 15, 7, Color{0, 0, 0, 50});
            DrawCircle(static_cast<int>(x), static_cast<int>(y - 2), 13, Color{55, 82, 47, 255});
            DrawCircle(static_cast<int>(x - 6), static_cast<int>(y - 8), 8, Color{72, 104, 60, 255});
            for (int i = 0; i < 4; ++i) {
                float a = i * 1.7f + static_cast<float>(node.tx);
                DrawCircle(static_cast<int>(x + std::cos(a) * 8), static_cast<int>(y - 2 + std::sin(a) * 6), 2.4f, Color{210, 69, 63, 255});
            }
        } else if (node.visual == "water") {
            DrawCircle(static_cast<int>(x), static_cast<int>(y), 13, Color{50, 120, 130, 150});
            DrawCircle(static_cast<int>(x), static_cast<int>(y), 7, Color{110, 200, 210, 120});
        } else if (node.visual == "rubble") {
            DrawRectangle(static_cast<int>(x - 14), static_cast<int>(y - 3), 12, 10, Color{111, 103, 92, 255});
            DrawRectangle(static_cast<int>(x + 2), static_cast<int>(y - 9), 14, 12, Color{133, 123, 109, 255});
            DrawRectangle(static_cast<int>(x - 4), static_cast<int>(y - 14), 9, 9, Color{90, 83, 74, 255});
        } else {
            DrawRectangle(static_cast<int>(x - 12), static_cast<int>(y - 12), 24, 22, Color{122, 90, 52, 255});
            DrawRectangleLines(static_cast<int>(x - 12), static_cast<int>(y - 12), 24, 22, Color{74, 53, 30, 255});
            DrawRectangle(static_cast<int>(x - 3), static_cast<int>(y - 3), 6, 5, Color{200, 161, 94, 255});
        }
    }

    void drawEnemy(const EnemyInstance& e, Renderer& r) {
        float x = static_cast<float>(e.x);
        float y = static_cast<float>(e.y);
        if (e.boss) {
            float pulse = 0.5f + std::sin(static_cast<float>(time_) * 3.0f) * 0.15f;
            DrawCircle(static_cast<int>(x), static_cast<int>(y), e.radius + 16.0f, Color{200, 60, 50, static_cast<unsigned char>(pulse * 80)});
        }
        DrawEllipse(static_cast<int>(x), static_cast<int>(y + e.radius * 0.7f), e.radius * 1.05f, e.radius * 0.5f, Color{0, 0, 0, 80});
        Color c = e.hitFlash > 0 ? Color{255, 240, 224, 255} : entityColor(e.type);
        DrawCircle(static_cast<int>(x), static_cast<int>(y), static_cast<float>(e.radius), c);
        DrawCircleLines(static_cast<int>(x), static_cast<int>(y), static_cast<float>(e.radius), Color{20, 12, 10, 180});
        // 尖刺
        for (int i = 0; i < 7; ++i) {
            float a = i / 7.0f * 6.2831853f + e.uid;
            DrawLineEx({x + std::cos(a) * (e.radius - 2), y + std::sin(a) * (e.radius - 2)},
                       {x + std::cos(a) * (e.radius + 6), y + std::sin(a) * (e.radius + 6)}, 3.0f, c);
        }
        // 眼睛
        float ex = std::cos(static_cast<float>(e.dir)) * static_cast<float>(e.radius) * 0.45f;
        float ey = std::sin(static_cast<float>(e.dir)) * static_cast<float>(e.radius) * 0.45f;
        Color eye = e.boss ? Color{255, 75, 58, 255} : Color{255, 230, 109, 255};
        DrawCircle(static_cast<int>(x + ex - std::sin(static_cast<float>(e.dir)) * 5), static_cast<int>(y + ey + std::cos(static_cast<float>(e.dir)) * 5), 2.5f, eye);
        DrawCircle(static_cast<int>(x + ex + std::sin(static_cast<float>(e.dir)) * 5), static_cast<int>(y + ey - std::cos(static_cast<float>(e.dir)) * 5), 2.5f, eye);
        if (e.windupTimer > 0.0) {
            float t = static_cast<float>(e.windupTimer / 0.32);
            DrawCircleLines(static_cast<int>(x), static_cast<int>(y), e.radius + 14.0f, Color{255, 80, 60, static_cast<unsigned char>(120 + 120 * (1.0f - t))});
            DrawRing({x, y}, e.radius + 8.0f, e.radius + 12.0f, 0, 360, 24, Color{255, 80, 60, static_cast<unsigned char>(180 * (1.0f - t))});
            r.textCentered("!", x, y - e.radius - 42.0f, 20.0f, Color{255, 90, 70, 255});
        }
        if (e.staggerTimer > 0.0) {
            DrawCircleLines(static_cast<int>(x), static_cast<int>(y), e.radius + 6.0f, Color{255, 255, 200, 160});
        }
        if (e.hp < e.maxHp || e.aggro) {
            float w = e.boss ? 64.0f : 34.0f;
            DrawRectangle(static_cast<int>(x - w / 2), static_cast<int>(y - e.radius - 14), static_cast<int>(w), 5, Color{0, 0, 0, 140});
            DrawRectangle(static_cast<int>(x - w / 2), static_cast<int>(y - e.radius - 14), static_cast<int>(w * std::max(0.0, e.hp / e.maxHp)), 5, e.boss ? Color{255, 107, 53, 255} : Color{224, 90, 71, 255});
            if (e.boss || e.level >= 4) {
                r.textCentered(e.name + " Lv." + std::to_string(e.level), x, y - e.radius - 28, 12, Color{255, 230, 200, 255});
            }
        }
    }

    void drawPlayer(Game& game, Renderer& r) {
        const Player& p = game.player;
        float x = static_cast<float>(p.x);
        float y = static_cast<float>(p.y);
        float bob = p.moving ? std::sin(static_cast<float>(p.walkPhase)) * 2.0f : 0.0f;
        DrawEllipse(static_cast<int>(x), static_cast<int>(y + 14), 16, 8, Color{0, 0, 0, 90});
        if (p.attackTimer > 0.0) {
            float alpha = static_cast<float>(p.attackTimer / 0.22);
            DrawCircleSector({x, y}, 62.0f, static_cast<float>(p.dir - 1.05), static_cast<float>(p.dir + 1.05), 16, Color{255, 226, 160, static_cast<unsigned char>(120 * alpha)});
            DrawRing({x, y}, 58.0f, 64.0f, static_cast<float>((p.dir - 1.05) * 57.2958), static_cast<float>((p.dir + 1.05) * 57.2958), 16, Color{255, 226, 160, static_cast<unsigned char>(200 * alpha)});
        }
        float bx = x - std::cos(static_cast<float>(p.dir)) * 12.0f;
        float by = y - std::sin(static_cast<float>(p.dir)) * 12.0f + 2.0f;
        DrawCircle(static_cast<int>(bx), static_cast<int>(by), 10.0f, Color{78, 59, 42, 255});
        Color body = p.hitFlash > 0 ? Color{178, 84, 63, 255} : Color{109, 80, 56, 255};
        DrawCircle(static_cast<int>(x), static_cast<int>(y + bob), 15.0f, body);
        DrawCircleLines(static_cast<int>(x), static_cast<int>(y + bob), 15.0f, Color{58, 42, 29, 255});
        float hx = x + std::cos(static_cast<float>(p.dir)) * 6.0f;
        float hy = y + std::sin(static_cast<float>(p.dir)) * 6.0f + bob;
        DrawCircle(static_cast<int>(hx), static_cast<int>(hy), 9.0f, Color{60, 44, 32, 255});
        DrawCircle(static_cast<int>(hx + std::cos(static_cast<float>(p.dir)) * 3.0f), static_cast<int>(hy + std::sin(static_cast<float>(p.dir)) * 3.0f), 4.5f, Color{216, 176, 140, 255});
        // 手持武器
        auto wit = p.equipment.find("weapon");
        if (wit != p.equipment.end() && !wit->second.empty()) {
            const ItemDef* w = game.data.items.count(wit->second) ? &game.data.items.at(wit->second) : nullptr;
            if (w) {
                bool ranged = w->id == "bow" || !w->ammo_type.empty();
                float swing = static_cast<float>(p.dir);
                if (!ranged && p.attackTimer > 0.0) {
                    swing += static_cast<float>(0.9 - (p.attackTimer / 0.22) * 1.8);
                }
                float hx = x + std::cos(swing) * 14.0f;
                float hy = y + std::sin(swing) * 14.0f;
                if (ranged) {
                    DrawLineEx({hx, hy}, {hx + std::cos(swing) * 24.0f, hy + std::sin(swing) * 24.0f}, 4.0f, Color{60, 55, 50, 255});
                    DrawCircle(static_cast<int>(hx), static_cast<int>(hy), 4.0f, Color{160, 140, 110, 255});
                } else {
                    DrawLineEx({hx, hy}, {hx + std::cos(swing) * 28.0f, hy + std::sin(swing) * 28.0f}, 3.5f, Color{210, 210, 220, 255});
                }
            }
        }
        DrawLineEx({x + std::cos(static_cast<float>(p.dir)) * 17.0f, y + std::sin(static_cast<float>(p.dir)) * 17.0f},
                   {x + std::cos(static_cast<float>(p.dir)) * 24.0f, y + std::sin(static_cast<float>(p.dir)) * 24.0f}, 2.0f, Color{255, 230, 170, 160});
        r.textCentered(p.name, x, y - 34.0f, 12, Color{232, 223, 208, 220});
    }

    void drawWeather(Game& game, Renderer& r) {
        if (game.weather == "clear") return;
        float w = r.width;
        float h = r.height;
        float t = static_cast<float>(time_);
        if (game.weather == "rain") {
            for (int i = 0; i < 100; ++i) {
                float x = std::fmod(i * 173.0f + t * 420.0f, w + 60.0f) - 30.0f;
                float y = std::fmod(i * 97.0f + t * 760.0f, h + 60.0f) - 30.0f;
                DrawLineEx({x, y}, {x - 5, y + 14}, 1.4f, Color{170, 210, 220, 90});
            }
        } else if (game.weather == "snow") {
            for (int i = 0; i < 80; ++i) {
                float x = std::fmod(i * 211.0f + std::sin(t + i) * 26.0f + t * 36.0f, w);
                float y = std::fmod(i * 137.0f + t * 80.0f, h);
                DrawCircle(static_cast<int>(x), static_cast<int>(y), 1.6f + (i % 3) * 0.5f, Color{235, 242, 255, 190});
            }
        } else if (game.weather == "radstorm") {
            DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h), Color{120, 180, 60, 18});
            for (int i = 0; i < 50; ++i) {
                float x = std::fmod(i * 197.0f + t * 110.0f, w);
                float y = std::fmod(i * 89.0f + std::sin(t * 2 + i) * 26.0f + t * 140.0f, h);
                DrawCircle(static_cast<int>(x), static_cast<int>(y), 1.8f, Color{160, 230, 90, 140});
            }
        } else if (game.weather == "fog") {
            for (int i = 0; i < 4; ++i) {
                float x = std::fmod(i * 180.0f + t * 16.0f, w + 200.0f) - 100.0f;
                float y = std::fmod(i * 230.0f + t * 8.0f, h + 200.0f) - 100.0f;
                DrawCircleGradient(static_cast<int>(x), static_cast<int>(y), 180.0f, Color{200, 205, 195, 40}, Color{200, 205, 195, 0});
            }
        }
    }
};
