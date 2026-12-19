#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "raylib.h"
#include "behavior/Game.hpp"
#include "behavior/View.hpp"
#include "engine/Renderer.hpp"
#include "engine/Input.hpp"
#include "resources/AssetManager.hpp"

// 表现层：PC 端 HUD / 标题 / 面板 / 对话 / 死亡界面（Raylib 即时模式 UI）
class UI {
public:
    bool clickConsumed = false;
    bool modalOpen = false;
    std::string activePanel;
    double scroll = 0.0;
    Rectangle activeClip{0, 0, 0, 0};
    Rectangle bodyRect{0, 0, 0, 0};

    Game* gameRef = nullptr;
    AssetManager* assetsRef = nullptr;

    // 输入状态
    int activeField = -1;
    std::string* boundField = nullptr;
    bool boundMultiline = false;
    int boundMaxLen = 200;

    // 新游戏草稿
    std::string ngName = "幸存者";
    std::string ngSeed;
    int ngStoryMode = 0;  // 0 existing / 1 generate
    int ngStoryIndex = 0;
    StoryParams ngParams;

    // 故事书
    std::string storyFilter = "all";
    std::string readingStoryId;
    std::string subTitle, subAuthor, subContent;

    // MOD 导入路径
    std::string modPath;

    // 对话商店
    bool shopOpen = false;
    Game* gamePtr = nullptr;

    static std::string uiFontText() {
        return "末日生存者 红色黎明之后，活下去。 新游戏 继续游戏 故事书 MOD管理 操作说明 端游PC独立工程 引擎层资源层行为层 "
               "幸存者名字 世界种子 留空随机创建后不可更改 剧情来源 从已有剧情集抽取 使用剧情生成器 选择已有剧情 "
               "写作模式 事前生成型 实时续写型 恐怖元素 无 局部 贯穿全文 好坏程度 明暗程度 内容丰富度 适应走向 随机参数 进入废土 取消 "
               "自动存档 存档槽位 读取 保存 删除 空存档 背包 制作 任务 地图 菜单 农田 帮助 返回标题 继续 使用 装备 制作 领取 "
               "材料不足 背包已满 负重 生命 体力 精神 疲劳 辐射 经验 金币 等级 攻击 防御 幸运 力量 敏捷 智力 耐力 "
               "官方故事 生成剧情 玩家投稿 MOD故事 全部 连载中 已完结 续写下一章 投稿到故事书 标题 作者署名 正文至少十个字 "
               "已安装 启用 停用 移除 导入MOD 粘贴JSON 选择JSON文件 填入示例 示例 官方 玩家导入 "
               "世界地图 位置信息 坐标 当前地形 季节天气 地标距离 图例 水域 河岸 荒原 密林 废墟 灰烬高地 平原 森林 山地 河流 城市废墟 沼泽 海岸 冻原 "
               "继续游戏 保存到槽位 读取存档 音效 开 关 返回标题 当前进度 当前剧情 农田管理 种植 浇水 除草 收获 清除杂草 未成熟 成熟 "
               "交谈 探索 休息 采集 问候 打听消息 聊故事 夜间话题 告别 治疗 治疗辐射 任务 交易 购买 出售 广播 钓鱼指导 耕作建议 武器训练 冥想 训练 地图信息 情报 生存技巧 安全提示 地点提示 烹饪 研究 修理 制作服务 科技物品 "
               "接受治疗生命与体力已恢复 辐射已被清除 金币不足 任务已记录 完成服务 购买了 出售了 获得 发现新地点 发现新地形 故事书解锁 任务可领取 领取任务奖励 "
               "你倒下了 废土不会记住每一个名字 在营地醒来 读取自动存档 返回标题 你从营地醒来 "
               "WASD移动 鼠标左键点击行走 右键或空格攻击 E互动 F快捷恢复 Tab背包 C制作 Q任务 B故事书 M地图 Esc菜单 按住右键或空格连续攻击 武器 弹药 空手 弹药不足 首领 冲锋 范围攻击 咆哮 闪现 闪避 阶段 种植 收获 浇水 除草 查看农田 选择 已选择 作物正在生长 请选择要种植的作物 9mm子弹 霰弹 5.56mm子弹 箭矢 空地 移动 攻击 互动 恢复 工作台 告示板 目标 距离 拾取 故事残页 药 食 水 抗 快捷栏没有可用物品 发现补给与故事残页 靠近拾取 探索时惊动了附近的敌人 交付 领取 营地 研究所 格 数字1 2 3 4 战斗 探索 采集 制作 任务 生存 换武器 闪避 搜索 补给箱 已搜索 没有可切换的武器 收起武器 切换武器 体力不足 无法闪避 这个补给箱已经搜过了 搜索补给箱 发现物资 交谈 采集 探索 休息 农田 设施 互动 空手 搜索：补给箱 已搜索的补给箱 按住 "
               "编号 名称 数量 描述 状态 进度 奖励 材料 产物 所需材料 拥有 目标 前置 分类 难度 "
               "第一 二 三 四 五 六 七 八 九 十 百 千 万 零 一二三四五六七八九 "
               "设置 游戏 画面与音频 难度 轻松 标准 硬核 自动存档间隔 秒 屏幕震动 伤害数字 目标锁定 小地图 显示帧率 亮度 界面缩放 粒子密度 低 中 高 全屏 主音量 音效音量 音乐音量 恢复默认 保存并返回 开启 关闭 继续游戏 读取存档 ";
    }

    void openPanel(const std::string& name) {
        activePanel = name;
        if (gamePtr) gamePtr->panel = name;
        scroll = 0.0;
        activeField = -1;
        boundField = nullptr;
        if (name == "storybook") {
            storyFilter = "all";
            readingStoryId.clear();
        }
        if (gameRef) gameRef->playSound("open");
        if (name == "newgame") {
            ngName = "幸存者";
            ngSeed.clear();
            ngStoryMode = 0;
            ngStoryIndex = 0;
            ngParams = StoryParams{};
        }
    }

    void closePanel() {
        if (gameRef) gameRef->playSound("close");
        activePanel.clear();
        if (gamePtr) gamePtr->panel.clear();
        scroll = 0.0;
        activeField = -1;
        boundField = nullptr;
    }

    bool isModalOpen() const { return !activePanel.empty() || modalOpen; }

    static void appendUtf8(std::string& s, int cp) {
        if (cp < 0x80) s.push_back(static_cast<char>(cp));
        else if (cp < 0x800) {
            s.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            s.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            s.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            s.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    static void popUtf8(std::string& s) {
        if (s.empty()) return;
        s.pop_back();
        while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
    }

    bool inClip(Vector2 m) const {
        return activeClip.width <= 0 || CheckCollisionPointRec(m, activeClip);
    }

    bool btn(Renderer& r, Rectangle rect, const std::string& label, bool enabled = true, bool primary = false, float fontSize = 16.0f) {
        Vector2 m = GetMousePosition();
        bool hover = enabled && inClip(m) && CheckCollisionPointRec(m, rect);
        Color fill = primary ? (hover ? Color{255, 180, 94, 255} : Color{231, 154, 69, 255}) : (hover ? Renderer::kPanel2 : Color{28, 22, 16, 235});
        Color border = primary ? Color{255, 200, 130, 255} : (hover ? Renderer::kAccent : Renderer::kBorder);
        Color textColor = primary ? Color{26, 17, 9, 255} : (enabled ? Renderer::kText : Renderer::kMuted);
        DrawRectangleRounded(rect, 0.18f, 6, fill);
        DrawRectangleRoundedLinesEx(rect, 0.18f, 6, 1.0f, border);
        float tw = r.textWidth(label, fontSize);
        r.text(label, rect.x + (rect.width - tw) / 2.0f, rect.y + (rect.height - fontSize) / 2.0f - 1.0f, fontSize, textColor);
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            clickConsumed = true;
            if (gameRef) gameRef->playSound("click");
            return true;
        }
        return false;
    }

    void textField(Renderer& r, Rectangle rect, int id, std::string& value, const std::string& placeholder, bool multiline = false, int maxLen = 200) {
        Vector2 m = GetMousePosition();
        bool hover = inClip(m) && CheckCollisionPointRec(m, rect);
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            activeField = id;
            boundField = &value;
            boundMultiline = multiline;
            boundMaxLen = maxLen;
            clickConsumed = true;
        }
        bool focused = activeField == id && boundField == &value;
        DrawRectangleRounded(rect, 0.12f, 5, Color{12, 10, 8, 220});
        DrawRectangleRoundedLinesEx(rect, 0.12f, 5, focused ? 2.0f : 1.0f, focused ? Renderer::kAccent : Renderer::kBorder);
        std::string shown = value.empty() ? placeholder : value;
        Color c = value.empty() ? Renderer::kMuted : Renderer::kText;
        if (multiline) r.drawWrapped(shown, rect.x + 8, rect.y + 6, rect.width - 16, 13.0f, c, 18.0f);
        else r.text(shown, rect.x + 8, rect.y + (rect.height - 15.0f) / 2.0f, 15.0f, c);
        if (focused) {
            int cp;
            while ((cp = GetCharPressed()) > 0) {
                if (static_cast<int>(value.size()) + 4 <= maxLen) appendUtf8(value, cp);
            }
            if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) popUtf8(value);
            if (multiline && IsKeyPressed(KEY_ENTER)) value += "\n";
            float tw = r.textWidth(value, 15.0f);
            if (std::fmod(GetTime(), 1.0) < 0.5) DrawRectangle(static_cast<int>(rect.x + 8 + std::min(tw, rect.width - 18)), static_cast<int>(rect.y + 8), 2, static_cast<int>(rect.height - 16), Renderer::kAccent2);
        }
    }

    bool intStepper(Renderer& r, Rectangle rect, const std::string& label, int& value, int minV = 0, int maxV = 100) {
        float s = r.uiScale;
        r.text(label, rect.x, rect.y, 14.0f * s, Renderer::kMuted);
        Rectangle minus{rect.x + 140.0f * s, rect.y - 2.0f, 30.0f * s, 26.0f * s};
        Rectangle plus{rect.x + rect.width - 30.0f * s, rect.y - 2.0f, 30.0f * s, 26.0f * s};
        Rectangle bar{minus.x + minus.width + 6.0f * s, rect.y + 8.0f * s, plus.x - minus.x - minus.width - 12.0f * s, 8.0f * s};
        bool changed = false;
        if (btn(r, minus, "-", value > minV, false, 16.0f * s)) { value = std::max(minV, value - 5); changed = true; }
        if (btn(r, plus, "+", value < maxV, false, 16.0f * s)) { value = std::min(maxV, value + 5); changed = true; }
        DrawRectangleRounded(bar, 0.5f, 6, Color{0, 0, 0, 130});
        float ratio = static_cast<float>(value - minV) / static_cast<float>(std::max(1, maxV - minV));
        DrawRectangleRounded({bar.x, bar.y, std::max(bar.height, bar.width * ratio), bar.height}, 0.5f, 6, Renderer::kAccent);
        r.textRight(std::to_string(value), plus.x - 8.0f * s, rect.y, 14.0f * s, Renderer::kAccent2);
        return changed;
    }

    static void drawCover(Renderer& r, Texture2D* tex, Rectangle dst, Color tint = WHITE) {
        if (!tex || tex->id == 0) return;
        float tw = static_cast<float>(tex->width);
        float th = static_cast<float>(tex->height);
        float scale = std::max(dst.width / tw, dst.height / th);
        float sw = dst.width / scale;
        float sh = dst.height / scale;
        Rectangle src{(tw - sw) / 2.0f, (th - sh) / 2.0f, sw, sh};
        DrawTexturePro(*tex, src, dst, {0, 0}, 0.0f, tint);
    }

    // ===== 主渲染入口 =====
    void render(Game& game, Renderer& r, AssetManager& assets, InputSystem& input, double dt) {
        gamePtr = &game;
        if (!game.panel.empty() && activePanel.empty()) openPanel(game.panel);
        else if (game.panel.empty() && !activePanel.empty()) { activePanel.clear(); scroll = 0.0; activeField = -1; boundField = nullptr; }
        clickConsumed = false;
        activeClip = {0, 0, 0, 0};
        modalOpen = false;
        gameRef = &game;
        assetsRef = &assets;
        float s = r.uiScale;

        if (game.state == GameState::Title) {
            renderTitle(game, r, assets, s);
        } else {
            renderHUD(game, r, assets, s, input);
            if (game.state == GameState::Dead) renderDeath(game, r, s);
        }

        if (game.dialogue.active) renderDialogue(game, r, assets, s);
        if (!activePanel.empty()) renderPanel(game, r, assets, s);

        renderToasts(game, r, s);
    }

    // ===== 纹理面板 / 物品图标 / 小地图 =====
    void panelTextured(Renderer& r, Rectangle rect, Color fill = Color{22, 20, 17, 240}, Color border = Color{168, 146, 112, 85}) {
        DrawRectangleRounded(rect, 0.04f, 5, fill);
        Texture2D* tex = assetsRef ? assetsRef->texture("ui_panel_tex") : nullptr;
        if (tex && tex->id != 0 && rect.width > 12.0f && rect.height > 12.0f) {
            Rectangle src{0, 0, static_cast<float>(tex->width), static_cast<float>(tex->height)};
            Rectangle dst{rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4};
            DrawTexturePro(*tex, src, dst, {0, 0}, 0.0f, Color{255, 255, 255, 46});
        }
        DrawRectangleRoundedLinesEx(rect, 0.04f, 5, 1.0f, border);
    }

    void drawItemIcon(Renderer& r, const std::string& id, Rectangle q) {
        if (!gameRef || id.empty()) return;
        auto it = gameRef->data.items.find(id);
        if (it == gameRef->data.items.end()) return;
        const ItemDef& d = it->second;
        float cx = q.x + q.width / 2.0f, cy = q.y + q.height / 2.0f;
        float sz = std::min(q.width, q.height) * 0.30f;
        bool gun = id.find("gun") != std::string::npos || id.find("pistol") != std::string::npos ||
                   id.find("rifle") != std::string::npos || id.find("shotgun") != std::string::npos ||
                   id.find("bow") != std::string::npos;
        if (d.type == "weapon" || d.equip_slot == "weapon") {
            if (gun) {
                DrawRectangleRounded({cx - sz * 1.3f, cy - sz * 0.35f, sz * 2.0f, sz * 0.55f}, 0.2f, 4, Color{196, 190, 176, 255});
                DrawRectangleRounded({cx - sz * 0.45f, cy + sz * 0.1f, sz * 0.45f, sz * 0.9f}, 0.2f, 4, Color{116, 94, 66, 255});
                DrawLineEx({cx + sz * 0.5f, cy - sz * 0.35f}, {cx + sz * 1.35f, cy - sz * 0.35f}, 2.2f, Color{196, 190, 176, 255});
            } else {
                DrawLineEx({cx - sz, cy + sz}, {cx + sz, cy - sz}, 3.0f, Color{206, 200, 186, 255});
                DrawLineEx({cx - sz * 1.1f, cy + sz * 0.55f}, {cx - sz * 0.55f, cy + sz * 1.1f}, 4.0f, Color{128, 92, 54, 255});
            }
        } else if (d.type == "armor" || d.type == "helmet" || d.equip_slot == "head" || d.equip_slot == "chest") {
            DrawRectangleRounded({cx - sz * 0.9f, cy - sz, sz * 1.8f, sz * 2.0f}, 0.25f, 5, Color{112, 118, 100, 255});
            DrawRectangleLinesEx({cx - sz * 0.9f, cy - sz, sz * 1.8f, sz * 2.0f}, 1.5f, Color{196, 190, 170, 180});
            DrawLineEx({cx, cy - sz * 0.7f}, {cx, cy + sz * 0.7f}, 1.5f, Color{70, 72, 62, 200});
        } else if (d.type == "food") {
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy), sz * 0.85f, Color{158, 88, 52, 255});
            DrawLineEx({cx, cy - sz * 0.8f}, {cx + sz * 0.25f, cy - sz * 1.25f}, 2.0f, Color{112, 140, 80, 255});
        } else if (d.type == "medicine") {
            DrawRectangleRounded({cx - sz * 0.65f, cy - sz * 0.8f, sz * 1.3f, sz * 1.8f}, 0.2f, 5, Color{196, 190, 174, 255});
            DrawRectangle(static_cast<int>(cx - sz * 0.15f), static_cast<int>(cy - sz * 0.2f), static_cast<int>(sz * 0.3f), static_cast<int>(sz * 0.8f), Color{164, 64, 50, 255});
            DrawRectangle(static_cast<int>(cx - sz * 0.45f), static_cast<int>(cy + sz * 0.05f), static_cast<int>(sz * 0.9f), static_cast<int>(sz * 0.3f), Color{164, 64, 50, 255});
        } else if (d.type == "drink" || id.find("water") != std::string::npos) {
            DrawRectangleRounded({cx - sz * 0.55f, cy - sz * 0.85f, sz * 1.1f, sz * 1.8f}, 0.25f, 5, Color{96, 136, 148, 255});
            DrawRectangle(static_cast<int>(cx - sz * 0.3f), static_cast<int>(cy - sz * 1.1f), static_cast<int>(sz * 0.6f), static_cast<int>(sz * 0.3f), Color{176, 170, 150, 255});
        } else if (d.type == "seed") {
            DrawLineEx({cx, cy + sz * 0.8f}, {cx, cy - sz * 0.3f}, 2.2f, Color{112, 140, 80, 255});
            DrawCircle(static_cast<int>(cx - sz * 0.5f), static_cast<int>(cy - sz * 0.4f), sz * 0.45f, Color{128, 156, 90, 255});
            DrawCircle(static_cast<int>(cx + sz * 0.5f), static_cast<int>(cy - sz * 0.4f), sz * 0.45f, Color{128, 156, 90, 255});
        } else if (d.type == "ammo") {
            for (int i = -1; i <= 1; ++i) {
                DrawRectangleRounded({cx + i * sz * 0.55f - sz * 0.2f, cy - sz * 0.8f, sz * 0.4f, sz * 1.5f}, 0.4f, 4, Color{196, 154, 74, 255});
            }
        } else {
            DrawRectangleRounded({cx - sz * 0.85f, cy - sz * 0.75f, sz * 1.7f, sz * 1.5f}, 0.15f, 4, Color{132, 104, 68, 255});
            DrawRectangleLinesEx({cx - sz * 0.85f, cy - sz * 0.75f, sz * 1.7f, sz * 1.5f}, 1.5f, Color{60, 46, 30, 200});
        }
    }

    void drawMinimap(Game& game, Renderer& r, float x, float y, float size, float s) {
        panelTextured(r, {x, y, size, size}, Color{18, 17, 14, 225}, Color{168, 146, 112, 85});
        int tiles = static_cast<int>(World::WORLD_W / World::TILE);
        int step = 4;
        int cols = (tiles + step - 1) / step;
        float inner = size - 8.0f * s;
        float cell = inner / static_cast<float>(cols);
        for (int row = 0, ty = 0; ty < tiles; ty += step, ++row) {
            for (int col = 0, tx = 0; tx < tiles; tx += step, ++col) {
                double cx = tx * World::TILE + World::TILE * step / 2.0;
                double cy = ty * World::TILE + World::TILE * step / 2.0;
                std::string tid = game.world.terrainAt(cx, cy, game.data);
                Color c = WorldView::hexColor(game.data.terrains.count(tid) ? game.data.terrains.at(tid).color : "#555555");
                c.a = 175;
                DrawRectangle(static_cast<int>(x + 4.0f * s + col * cell), static_cast<int>(y + 4.0f * s + row * cell),
                              static_cast<int>(cell) + 1, static_cast<int>(cell) + 1, c);
            }
        }
        for (const auto& [id, loc] : game.world.locations) {
            if (!game.world.discovered.count(id)) continue;
            float lx = x + 4.0f * s + static_cast<float>(loc.x * World::LOC_SCALE / World::WORLD_W) * inner;
            float ly = y + 4.0f * s + static_cast<float>(loc.y * World::LOC_SCALE / World::WORLD_H) * inner;
            Color c = id == "starting_area" ? Renderer::kGood : (id == "research_lab" ? Renderer::kDanger : Renderer::kAccent2);
            DrawCircle(static_cast<int>(lx), static_cast<int>(ly), 2.2f * s, c);
        }
        for (const auto& e : game.enemies.enemies) {
            if (!e.aggro) continue;
            float ex = x + 4.0f * s + static_cast<float>(e.x / World::WORLD_W) * inner;
            float ey = y + 4.0f * s + static_cast<float>(e.y / World::WORLD_H) * inner;
            DrawCircle(static_cast<int>(ex), static_cast<int>(ey), 1.7f * s, Renderer::kDanger);
        }
        float px = x + 4.0f * s + static_cast<float>(game.player.x / World::WORLD_W) * inner;
        float py = y + 4.0f * s + static_cast<float>(game.player.y / World::WORLD_H) * inner;
        DrawCircle(static_cast<int>(px), static_cast<int>(py), 3.0f * s, Color{240, 232, 214, 255});
        DrawCircleLines(static_cast<int>(px), static_cast<int>(py), 4.8f * s, Renderer::kAccent2);
        auto comp = game.questCompass();
        if (comp.valid) {
            float qx = x + 4.0f * s + static_cast<float>(comp.x / World::WORLD_W) * inner;
            float qy = y + 4.0f * s + static_cast<float>(comp.y / World::WORLD_H) * inner;
            DrawCircleLines(static_cast<int>(qx), static_cast<int>(qy), 4.0f * s, Renderer::kAccent2);
        }
        r.textCentered("N", x + size / 2.0f, y + 5.0f * s, 9.0f * s, Renderer::kMuted);
    }

    // ===== 标题 =====
    void renderTitle(Game& game, Renderer& r, AssetManager& assets, float s) {
        Texture2D* bg = assets.texture("title_bg_v2");
        if (!bg || bg->id == 0) bg = assets.texture("title_bg");
        drawCover(r, bg, {0, 0, r.width, r.height}, Color{230, 230, 230, 255});
        DrawRectangleGradientV(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{10, 9, 7, 45}, Color{10, 9, 7, 195});
        DrawRectangleGradientH(0, 0, static_cast<int>(r.width * 0.60f), static_cast<int>(r.height), Color{10, 9, 7, 185}, Color{10, 9, 7, 0});

        float left = r.width * 0.075f;
        float top = r.height * 0.19f;
        r.text("末日生存者", left + 3.0f * s, top + 3.0f * s, 76.0f * s, Color{0, 0, 0, 150});
        r.text("末日生存者", left, top, 76.0f * s, Color{232, 222, 204, 255});
        r.text("红色黎明之后，活下去。", left + 3.0f * s, top + 94.0f * s, 19.0f * s, Color{198, 186, 164, 230});
        DrawRectangle(static_cast<int>(left), static_cast<int>(top + 130.0f * s), static_cast<int>(92.0f * s), 2, Color{201, 154, 74, 200});

        float by = top + 154.0f * s;
        float bw = 250.0f * s;
        float bh = 40.0f * s;
        float gap = 8.0f * s;
        auto menuBtn = [&](const std::string& label, bool enabled, bool primary, std::function<void()> fn) {
            if (btn(r, {left, by, bw, bh}, label, enabled, primary, 17.0f * s)) fn();
            by += bh + gap;
        };
        bool hasAuto = false, hasAny = false;
        for (const auto& slot : game.saves.list()) {
            if (slot.exists) hasAny = true;
            if (slot.slot == "auto" && slot.exists) hasAuto = true;
        }
        menuBtn("新游戏", true, true, [&]() { openPanel("newgame"); });
        menuBtn("继续游戏", hasAuto, false, [&]() { game.load("auto"); });
        menuBtn("读取存档", hasAny, false, [&]() { openPanel("saves"); });
        menuBtn("故事书", true, false, [&]() { openPanel("storybook"); });
        menuBtn("MOD 管理", true, false, [&]() { openPanel("mods"); });
        menuBtn("设置", true, false, [&]() { openPanel("settings"); });
        menuBtn("操作说明", true, false, [&]() { openPanel("help"); });

        r.text("v2.0.0", left, r.height - 32.0f * s, 12.0f * s, Color{220, 210, 190, 150});
    }

    // ===== HUD =====
    void renderHUD(Game& game, Renderer& r, AssetManager& assets, float s, InputSystem& input) {
        const Player& p = game.player;
        // 顶部信息条
        std::string terrainId = game.world.terrainAt(p.x, p.y, game.data);
        std::string terrainName = game.data.terrains.count(terrainId) ? game.data.terrains.at(terrainId).name : terrainId;
        std::string info = "第 " + std::to_string(game.clock.day()) + " 天 · " + game.clock.season() + " · " + game.clock.format() + " " + game.clock.phase()
                         + "   |   " + World::weatherName(game.weather) + " " + std::to_string(game.temperature) + "°C   |   " + terrainName;
        float infoW = r.textWidth(info, 13.0f * s) + 34.0f * s;
        DrawRectangleRounded({r.width / 2.0f - infoW / 2.0f, 10.0f * s, infoW, 28.0f * s}, 0.25f, 5, Color{17, 16, 14, 175});
        r.textCentered(info, r.width / 2.0f, 17.0f * s, 13.0f * s, Renderer::kText);

        // 左上状态卡
        Rectangle card{14.0f * s, 48.0f * s, 320.0f * s, 152.0f * s};
        panelTextured(r, card, Color{20, 18, 15, 238}, Color{168, 146, 112, 80});
        Texture2D* portrait = assets.texture("player_portrait");
        Rectangle pr{card.x + 10.0f * s, card.y + 10.0f * s, 64.0f * s, 64.0f * s};
        if (portrait && portrait->id != 0) drawCover(r, portrait, pr);
        else DrawRectangleRec(pr, Color{50, 40, 30, 255});
        DrawRectangleLinesEx(pr, 1.0f, Color{168, 146, 112, 110});
        float vx = pr.x + pr.width + 10.0f * s;
        r.text(p.name, vx, card.y + 10.0f * s, 15.0f * s, Renderer::kText);
        r.textRight("Lv." + std::to_string(p.level), card.x + card.width - 12.0f * s, card.y + 10.0f * s, 14.0f * s, Renderer::kAccent2);
        float barX = card.x + 92.0f * s;
        float barW = card.width - 92.0f * s - 56.0f * s;
        float barY = card.y + 34.0f * s;
        struct Row { const char* label; double v; double max; Color c; };
        Row rows[] = {
            {"生命", p.hp, p.maxHp, Color{176, 82, 64, 255}},
            {"体力", p.stamina, p.maxStamina, Color{201, 162, 74, 255}},
            {"精神", p.mental, p.maxMental, Color{116, 148, 160, 255}},
            {"疲劳", p.fatigue, p.maxFatigue, Color{164, 118, 70, 255}},
            {"辐射", p.radiation, p.maxRadiation, Color{134, 154, 92, 255}},
        };
        for (int i = 0; i < 5; ++i) {
            float y = barY + i * 19.0f * s;
            r.text(rows[i].label, barX, y - 2.0f * s, 11.0f * s, Renderer::kMuted);
            r.bar({barX + 34.0f * s, y + 3.0f * s, barW, 7.0f * s}, static_cast<float>(rows[i].v / std::max(1.0, rows[i].max)), rows[i].c);
            r.textRight(std::to_string(static_cast<int>(rows[i].v)), card.x + card.width - 12.0f * s, y - 2.0f * s, 10.0f * s, Renderer::kMuted);
        }
        float exY = card.y + card.height - 22.0f * s;
        r.text("经验", card.x + 12.0f * s, exY, 11.0f * s, Renderer::kMuted);
        r.bar({card.x + 46.0f * s, exY + 4.0f * s, 120.0f * s, 6.0f * s}, static_cast<float>(p.xp) / std::max(1, p.xpNext), Color{146, 132, 166, 255});
        r.text(std::to_string(p.xp) + "/" + std::to_string(p.xpNext), card.x + 172.0f * s, exY, 10.0f * s, Renderer::kMuted);
        r.textRight("金币 " + std::to_string(p.money), card.x + card.width - 12.0f * s, exY, 11.0f * s, Renderer::kAccent2);

        // 右上小地图 + 任务追踪
        float rightX = r.width - 14.0f * s;
        float nextY = 48.0f * s;
        if (game.config.minimap) {
            float mapSize = 148.0f * s;
            drawMinimap(game, r, rightX - mapSize, nextY, mapSize, s);
            nextY += mapSize + 8.0f * s;
        }
        Rectangle qcard{rightX - 250.0f * s, nextY, 250.0f * s, 126.0f * s};
        panelTextured(r, qcard, Color{20, 18, 15, 225}, Color{168, 146, 112, 75});
        r.text("任务", qcard.x + 12.0f * s, qcard.y + 8.0f * s, 12.0f * s, Renderer::kAccent2);
        float qy = qcard.y + 28.0f * s;
        int shown = 0;
        for (const auto& [id, q] : game.data.quests) {
            const auto& st = game.quests.states[id];
            if (st.status == "locked" || st.status == "claimed") continue;
            std::string title = q.name + (st.status == "ready" ? " · 可领取" : "");
            auto tl = r.wrap(title, qcard.width - 24.0f * s, 12.0f * s);
            r.text(tl.empty() ? title : tl[0], qcard.x + 12.0f * s, qy, 12.0f * s, st.status == "ready" ? Renderer::kGood : Renderer::kText);
            qy += 16.0f * s;
            for (const auto& o : q.objectives) {
                int cur = game.quests.progress(id, o.id);
                std::string line = "· " + o.description + " (" + std::to_string(cur) + "/" + std::to_string(o.required) + ")";
                auto lines = r.wrap(line, qcard.width - 30.0f * s, 11.0f * s);
                for (const auto& l : lines) {
                    r.text(l, qcard.x + 18.0f * s, qy, 11.0f * s, Renderer::kMuted);
                    qy += 14.0f * s;
                    if (qy > qcard.y + qcard.height - 10.0f * s) break;
                }
            }
            qy += 3.0f * s;
            if (++shown >= 2 || qy > qcard.y + qcard.height - 12.0f * s) break;
        }

        // 首领血条
        const EnemyInstance* boss = nullptr;
        for (const auto& e : game.enemies.enemies) {
            if (e.boss && e.aggro && !e.dead) { boss = &e; break; }
        }
        if (boss) {
            float bw2 = 360.0f * s;
            float bx2 = r.width / 2.0f - bw2 / 2.0f;
            float by2 = 46.0f * s;
            DrawRectangleRounded({bx2 - 10.0f * s, by2 - 4.0f * s, bw2 + 20.0f * s, 32.0f * s}, 0.18f, 5, Color{17, 12, 10, 230});
            r.textCentered(boss->name + "  Lv." + std::to_string(boss->level) + "  阶段 " + std::to_string(boss->phase), r.width / 2.0f, by2 - 1.0f * s, 13.0f * s, Color{230, 196, 170, 255});
            r.bar({bx2, by2 + 19.0f * s, bw2, 6.0f * s}, static_cast<float>(boss->hp / std::max(1.0, boss->maxHp)), Color{170, 66, 48, 255});
        }

        // 任务指引文字
        auto comp = game.questCompass();
        if (comp.valid) {
            double dist = std::hypot(comp.x - p.x, comp.y - p.y) / World::TILE;
            std::string txt = "目标：" + comp.label + " · 距离 " + std::to_string(static_cast<int>(dist)) + " 格";
            float cw2 = r.textWidth(txt, 12.0f * s) + 22.0f * s;
            DrawRectangleRounded({r.width / 2.0f - cw2 / 2.0f, 86.0f * s, cw2, 24.0f * s}, 0.25f, 5, Color{20, 18, 15, 190});
            r.textCentered(txt, r.width / 2.0f, 91.0f * s, 12.0f * s, Color{214, 186, 128, 255});
        }

        // 武器信息 + 快捷物品栏（方格）
        r.textCentered(game.weaponInfo(), r.width / 2.0f, r.height - 128.0f * s, 12.0f * s, Renderer::kMuted);
        float slotSize = 44.0f * s, slotGap = 6.0f * s;
        float qsTotal = (slotSize + slotGap) * 4.0f - slotGap;
        float qsX = r.width / 2.0f - qsTotal / 2.0f;
        float qsY = r.height - 102.0f * s;
        Vector2 mouse = GetMousePosition();
        for (int i = 0; i < 4; ++i) {
            Rectangle slot{qsX + i * (slotSize + slotGap), qsY, slotSize, slotSize};
            std::string itemId = game.quickSlotItem(i);
            bool hover = inClip(mouse) && CheckCollisionPointRec(mouse, slot);
            DrawRectangleRounded(slot, 0.12f, 4, hover ? Color{40, 36, 30, 245} : Color{20, 18, 15, 235});
            DrawRectangleRoundedLinesEx(slot, 0.12f, 4, 1.0f, itemId.empty() ? Renderer::kBorder : Color{201, 154, 74, 130});
            r.text(std::to_string(i + 1), slot.x + 4.0f * s, slot.y + 2.0f * s, 9.0f * s, Renderer::kMuted);
            if (!itemId.empty()) {
                drawItemIcon(r, itemId, slot);
                int cnt = p.countItem(itemId);
                if (cnt > 1) r.textRight(std::to_string(cnt), slot.x + slot.width - 4.0f * s, slot.y + slot.height - 13.0f * s, 10.0f * s, Renderer::kText);
            }
            if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                clickConsumed = true;
                game.quickUse(i);
            }
        }

        // 底部功能栏（含设置）
        struct HB { const char* label; const char* panel; };
        HB hb[] = {{"背包", "inventory"}, {"制作", "crafting"}, {"任务", "quests"}, {"故事", "storybook"},
                   {"地图", "map"}, {"农田", "farm"}, {"设置", "settings"}, {"菜单", "menu"}};
        float bw = 78.0f * s, bh = 30.0f * s, gap = 6.0f * s;
        float totalW = (bw + gap) * 8.0f - gap;
        float bx = (r.width - totalW) / 2.0f;
        float by = r.height - 48.0f * s;
        for (int i = 0; i < 8; ++i) {
            if (btn(r, {bx + i * (bw + gap), by, bw, bh}, hb[i].label, true, false, 13.0f * s)) {
                if (std::string(hb[i].panel) == "menu") shopOpen = false;
                openPanel(hb[i].panel);
            }
        }
        r.textCentered("WASD 移动 · 右键/空格 攻击 · Ctrl 闪避 · R 换武器 · E 互动 · F 恢复 · Tab 背包 · Esc 菜单", r.width / 2.0f, r.height - 15.0f * s, 11.0f * s, Color{140, 132, 116, 190});
        if (game.config.showFps) {
            r.text("FPS " + std::to_string(static_cast<int>(GetFPS())), r.width - 74.0f * s, 14.0f * s, 11.0f * s, Color{150, 141, 124, 200});
        }
        (void)input;
    }

    void renderToasts(Game& game, Renderer& r, float s) {
        float y = 218.0f * s;
        for (const auto& t : game.toasts) {
            float alpha = std::clamp(static_cast<float>(t.life / 0.6), 0.0f, 1.0f);
            float w = r.textWidth(t.message, 14.0f * s) + 26.0f * s;
            float x = r.width / 2.0f - w / 2.0f;
            Color border = Renderer::kAccent;
            if (t.kind == "good") border = Renderer::kGood;
            else if (t.kind == "danger") border = Renderer::kDanger;
            else if (t.kind == "story") border = Renderer::kStory;
            else if (t.kind == "info") border = Renderer::kInfo;
            border.a = static_cast<unsigned char>(alpha * 255);
            DrawRectangleRounded({x, y, w, 30.0f * s}, 0.3f, 6, Color{20, 16, 12, static_cast<unsigned char>(230 * alpha)});
            DrawRectangle(static_cast<int>(x), static_cast<int>(y), 3, static_cast<int>(30.0f * s), border);
            Color tc = Renderer::kText;
            tc.a = static_cast<unsigned char>(alpha * 255);
            r.text(t.message, x + 14.0f * s, y + 7.0f * s, 14.0f * s, tc);
            y += 36.0f * s;
        }
    }

    // ===== 面板 =====
    void renderPanel(Game& game, Renderer& r, AssetManager& assets, float s) {
        modalOpen = true;
        Vector2 m = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) clickConsumed = true;
        if (IsKeyPressed(KEY_ESCAPE)) {
            closePanel();
            clickConsumed = true;
            return;
        }
        DrawRectangle(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{6, 5, 4, 185});
        float mw = std::min(980.0f * s, r.width - 40.0f);
        float mh = std::min(660.0f * s, r.height - 40.0f);
        Rectangle modal{r.width / 2.0f - mw / 2.0f, r.height / 2.0f - mh / 2.0f, mw, mh};
        panelTextured(r, modal, Color{26, 23, 19, 252}, Color{168, 146, 112, 100});
        bodyRect = {modal.x + 20.0f, modal.y + 58.0f, modal.width - 40.0f, modal.height - 76.0f};
        r.text(panelTitle(activePanel), modal.x + 22.0f, modal.y + 15.0f, 21.0f * s, Renderer::kText);
        DrawRectangle(static_cast<int>(modal.x + 22.0f), static_cast<int>(modal.y + 48.0f), static_cast<int>(46.0f * s), 2, Color{201, 154, 74, 200});
        Rectangle closeBtn{modal.x + modal.width - 50.0f, modal.y + 12.0f, 34.0f, 34.0f};
        if (btn(r, closeBtn, "×", true, false, 24.0f * s)) { closePanel(); return; }
        DrawRectangle(static_cast<int>(modal.x + 20.0f), static_cast<int>(modal.y + 54.0f), static_cast<int>(modal.width - 40.0f), 1, Renderer::kBorder);

        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) scroll = std::max(0.0, scroll - wheel * 48.0 * s);

        activeClip = bodyRect;
        BeginScissorMode(static_cast<int>(bodyRect.x), static_cast<int>(bodyRect.y), static_cast<int>(bodyRect.width), static_cast<int>(bodyRect.height));
        float x = bodyRect.x;
        float y = bodyRect.y + 8.0f * s - static_cast<float>(scroll);
        float w = bodyRect.width;
        if (activePanel == "newgame") panelNewGame(game, r, s, x, y, w);
        else if (activePanel == "saves") panelSaves(game, r, s, x, y, w);
        else if (activePanel == "inventory") panelInventory(game, r, assets, s, x, y, w);
        else if (activePanel == "crafting") panelCrafting(game, r, s, x, y, w);
        else if (activePanel == "quests") panelQuests(game, r, s, x, y, w);
        else if (activePanel == "storybook") panelStorybook(game, r, assets, s, x, y, w);
        else if (activePanel == "map") panelMap(game, r, s, x, y, w);
        else if (activePanel == "mods") panelMods(game, r, s, x, y, w);
        else if (activePanel == "farm") panelFarm(game, r, s, x, y, w);
        else if (activePanel == "menu") panelMenu(game, r, s, x, y, w);
        else if (activePanel == "help") panelHelp(game, r, s, x, y, w);
        else if (activePanel == "settings") panelSettings(game, r, s, x, y, w);
        EndScissorMode();
        activeClip = {0, 0, 0, 0};
        // 滚轮越界修正（简单估算：内容底部留白）
        (void)m;
    }

    std::string panelTitle(const std::string& id) {
        if (id == "newgame") return "新游戏";
        if (id == "saves") return "存档";
        if (id == "inventory") return "背包";
        if (id == "crafting") return "制作";
        if (id == "quests") return "任务";
        if (id == "storybook") return "故事书";
        if (id == "map") return "世界地图";
        if (id == "mods") return "MOD 管理";
        if (id == "farm") return "农田管理";
        if (id == "menu") return "游戏菜单";
        if (id == "help") return "操作说明";
        if (id == "settings") return "设置";
        return id;
    }

    void panelNewGame(Game& game, Renderer& r, float s, float x, float y, float w) {
        float rowH = 34.0f * s;
        r.text("幸存者名字", x, y, 13.0f * s, Renderer::kMuted);
        textField(r, {x + 150.0f * s, y - 4.0f * s, 260.0f * s, rowH}, 101, ngName, "输入名字", false, 48);
        y += rowH + 12.0f * s;
        r.text("世界种子（留空随机，创建后不可改）", x, y, 13.0f * s, Renderer::kMuted);
        textField(r, {x + 240.0f * s, y - 4.0f * s, 300.0f * s, rowH}, 102, ngSeed, "例如：red-dawn-2026", false, 64);
        y += rowH + 16.0f * s;

        r.text("剧情来源", x, y + 6.0f * s, 13.0f * s, Renderer::kMuted);
        if (btn(r, {x + 120.0f * s, y, 200.0f * s, rowH}, "从已有剧情集抽取", ngStoryMode == 0, ngStoryMode == 0, 13.0f * s)) ngStoryMode = 0;
        if (btn(r, {x + 330.0f * s, y, 220.0f * s, rowH}, "使用剧情生成器", ngStoryMode == 1, ngStoryMode == 1, 13.0f * s)) ngStoryMode = 1;
        y += rowH + 14.0f * s;

        if (ngStoryMode == 0) {
            std::vector<const StoryDef*> pool;
            for (const auto& st : game.story.official) pool.push_back(&st);
            for (const auto& st : game.story.modStories) pool.push_back(&st);
            if (ngStoryIndex >= static_cast<int>(pool.size())) ngStoryIndex = 0;
            const StoryDef* sel = pool.empty() ? nullptr : pool[ngStoryIndex];
            r.text("选择已有剧情", x, y + 6.0f * s, 13.0f * s, Renderer::kMuted);
            if (btn(r, {x + 120.0f * s, y, 34.0f * s, rowH}, "<", ngStoryIndex > 0)) ngStoryIndex = std::max(0, ngStoryIndex - 1);
            r.panel({x + 160.0f * s, y, 360.0f * s, rowH}, Color{12, 10, 8, 220});
            r.textCentered(sel ? sel->title + "（" + sel->category + "）" : "暂无", x + 340.0f * s, y + 8.0f * s, 13.0f * s, Renderer::kText);
            if (btn(r, {x + 526.0f * s, y, 34.0f * s, rowH}, ">", ngStoryIndex + 1 < static_cast<int>(pool.size()))) ngStoryIndex = std::min(static_cast<int>(pool.size()) - 1, ngStoryIndex + 1);
            y += rowH + 10.0f * s;
            if (sel) {
                r.drawWrapped(sel->summary, x, y, w - 20.0f * s, 12.0f * s, Renderer::kMuted, 18.0f * s);
                y += r.wrappedHeight(sel->summary, w - 20.0f * s, 12.0f * s, 18.0f * s) + 10.0f * s;
            }
        } else {
            r.text("写作模式", x, y + 6.0f * s, 13.0f * s, Renderer::kMuted);
            if (btn(r, {x + 120.0f * s, y, 180.0f * s, rowH}, "事前生成型", ngParams.mode == "pre", ngParams.mode == "pre", 13.0f * s)) ngParams.mode = "pre";
            if (btn(r, {x + 310.0f * s, y, 180.0f * s, rowH}, "实时续写型", ngParams.mode == "live", ngParams.mode == "live", 13.0f * s)) ngParams.mode = "live";
            y += rowH + 8.0f * s;
            r.text("恐怖元素", x, y + 6.0f * s, 13.0f * s, Renderer::kMuted);
            const char* hLabels[] = {"无", "局部", "贯穿全文"};
            const char* hVals[] = {"none", "partial", "full"};
            for (int i = 0; i < 3; ++i) {
                if (btn(r, {x + 120.0f * s + i * 120.0f * s, y, 108.0f * s, rowH}, hLabels[i], ngParams.horror == hVals[i], ngParams.horror == hVals[i], 13.0f * s)) ngParams.horror = hVals[i];
            }
            y += rowH + 10.0f * s;
            intStepper(r, {x, y, 360.0f * s, rowH}, "好坏程度", ngParams.goodness); y += rowH + 6.0f * s;
            intStepper(r, {x, y, 360.0f * s, rowH}, "明暗程度", ngParams.brightness); y += rowH + 6.0f * s;
            intStepper(r, {x, y, 360.0f * s, rowH}, "内容丰富度", ngParams.richness); y += rowH + 6.0f * s;
            intStepper(r, {x, y, 360.0f * s, rowH}, "适应走向", ngParams.coherence); y += rowH + 10.0f * s;
            if (btn(r, {x, y, 140.0f * s, rowH}, "随机参数", true, false, 13.0f * s)) {
                ngParams = StoryGenerator::randomParams(static_cast<uint32_t>(GetTime() * 1000) + 7);
            }
            y += rowH + 12.0f * s;
        }
        if (btn(r, {x + w - 300.0f * s, y, 130.0f * s, 40.0f * s}, "取消", true, false, 15.0f * s)) { closePanel(); return; }
        if (btn(r, {x + w - 160.0f * s, y, 140.0f * s, 40.0f * s}, "进入废土", true, true, 15.0f * s)) {
            std::string storyId;
            if (ngStoryMode == 0) {
                std::vector<const StoryDef*> pool;
                for (const auto& st : game.story.official) pool.push_back(&st);
                for (const auto& st : game.story.modStories) pool.push_back(&st);
                if (!pool.empty()) storyId = pool[ngStoryIndex % pool.size()]->id;
            }
            closePanel();
            game.newGame(ngName, ngSeed, ngStoryMode == 1 ? "generate" : "existing", ngParams, storyId);
        }
    }

    void panelSaves(Game& game, Renderer& r, float s, float x, float y, float w) {
        auto slots = game.saves.list();
        bool inGame = game.state == GameState::Playing || game.state == GameState::Dead;
        for (const auto& slot : slots) {
            Rectangle card{x, y, w, 74.0f * s};
            r.panel(card, Color{20, 16, 12, 160});
            std::string label = slot.slot == "auto" ? "自动存档" : "存档槽位 " + slot.slot;
            if (slot.exists) {
                std::string name = slot.meta.value("name", "幸存者");
                int level = slot.meta.value("level", 1);
                int day = slot.meta.value("day", 1);
                std::string story = slot.meta.value("storyTitle", "");
                std::string seed = slot.meta.value("seed", "");
                r.text(name + " · Lv." + std::to_string(level) + " · 第 " + std::to_string(day) + " 天", x + 14.0f * s, y + 10.0f * s, 15.0f * s, Renderer::kText);
                r.text("《" + story + "》 · 种子 " + seed, x + 14.0f * s, y + 34.0f * s, 12.0f * s, Renderer::kMuted);
            } else {
                r.text(label, x + 14.0f * s, y + 10.0f * s, 15.0f * s, Renderer::kText);
                r.text("空存档", x + 14.0f * s, y + 34.0f * s, 12.0f * s, Renderer::kMuted);
            }
            float bx = x + w - 290.0f * s;
            if (slot.exists && btn(r, {bx, y + 20.0f * s, 84.0f * s, 34.0f * s}, "读取", true, false, 13.0f * s)) {
                closePanel();
                game.load(slot.slot);
            }
            if (inGame && slot.slot != "auto" && btn(r, {bx + 92.0f * s, y + 20.0f * s, 84.0f * s, 34.0f * s}, "保存", true, false, 13.0f * s)) {
                game.save(slot.slot);
            }
            if (slot.exists && btn(r, {bx + 184.0f * s, y + 20.0f * s, 84.0f * s, 34.0f * s}, "删除", true, false, 13.0f * s)) {
                game.saves.remove(slot.slot);
            }
            y += 84.0f * s;
        }
        r.drawWrapped("存档保存在 saves/ 目录，采用与手机端一致的 JSON 格式（含校验签名），可在两端之间复制使用。", x, y + 6.0f * s, w - 20.0f * s, 12.0f * s, Renderer::kMuted);
    }

    void panelInventory(Game& game, Renderer& r, AssetManager& assets, float s, float x, float y, float w) {
        const Player& p = game.player;
        float leftW = w * 0.62f;
        float rightX = x + leftW + 20.0f * s;
        float rightW = w - leftW - 20.0f * s;
        // 右侧装备/属性
        r.panel({rightX, y, rightW, 330.0f * s}, Color{20, 16, 12, 150});
        float ry = y + 12.0f * s;
        r.text("角色状态", rightX + 12.0f * s, ry, 14.0f * s, Renderer::kAccent2);
        ry += 24.0f * s;
        auto kv = [&](const std::string& k, const std::string& v) {
            r.text(k, rightX + 12.0f * s, ry, 12.0f * s, Renderer::kMuted);
            r.textRight(v, rightX + rightW - 12.0f * s, ry, 12.0f * s, Renderer::kText);
            ry += 20.0f * s;
        };
        kv("等级 / 经验", "Lv." + std::to_string(p.level) + "  " + std::to_string(p.xp) + "/" + std::to_string(p.xpNext));
        kv("金币", std::to_string(p.money));
        kv("负重", std::to_string(static_cast<int>(p.weight(game.data))) + " / " + std::to_string(static_cast<int>(p.capacity(game.data))));
        kv("攻击力", std::to_string(static_cast<int>(p.attackPower(game.data))));
        kv("防御力", std::to_string(static_cast<int>(p.defense(game.data))));
        kv("力量 / 敏捷", std::to_string(p.attr("strength")) + " / " + std::to_string(p.attr("agility")));
        kv("智力 / 耐力 / 幸运", std::to_string(p.attr("intelligence")) + " / " + std::to_string(p.attr("endurance")) + " / " + std::to_string(p.attr("luck")));
        kv("击败 / 采集 / 制作", std::to_string(p.stats.count("kills") ? p.stats.at("kills") : 0) + " / " + std::to_string(p.stats.count("gathered") ? p.stats.at("gathered") : 0) + " / " + std::to_string(p.stats.count("crafted") ? p.stats.at("crafted") : 0));
        ry += 4.0f * s;
        r.text("装备", rightX + 12.0f * s, ry, 13.0f * s, Renderer::kAccent2);
        ry += 20.0f * s;
        const std::pair<const char*, const char*> slots[] = {{"weapon", "武器"}, {"head", "头部"}, {"chest", "胸甲"}, {"legs", "腿部"}, {"backpack", "背包"}, {"accessory1", "饰品1"}, {"accessory2", "饰品2"}};
        for (const auto& [slot, label] : slots) {
            std::string id = p.equipment.count(slot) ? p.equipment.at(slot) : "";
            std::string name = "空";
            if (!id.empty() && game.data.items.count(id)) name = game.data.items.at(id).name;
            kv(label, name);
        }
        // 左侧物品列表
        int totalItems = 0;
        for (const auto& e : p.inventory) totalItems += e.count;
        r.text("背包物品 " + std::to_string(totalItems) + " 件", x, y, 14.0f * s, Renderer::kAccent2);
        float iy = y + 26.0f * s;
        for (const auto& e : p.inventory) {
            auto iit = game.data.items.find(e.id);
            if (iit == game.data.items.end()) continue;
            const ItemDef& item = iit->second;
            Rectangle card{x, iy, leftW, 70.0f * s};
            r.panel(card, Color{20, 16, 12, 150});
            Rectangle glyph{x + 8.0f * s, iy + 12.0f * s, 44.0f * s, 44.0f * s};
            DrawRectangleRounded(glyph, 0.14f, 5, Color{36, 32, 27, 255});
            DrawRectangleRoundedLinesEx(glyph, 0.14f, 5, 1.0f, Renderer::kBorder);
            drawItemIcon(r, e.id, glyph);
            r.text(item.name + " ×" + std::to_string(e.count), x + 62.0f * s, iy + 8.0f * s, 14.0f * s, Renderer::kText);
            r.text(item.type + " · 重量 " + std::to_string(static_cast<int>(item.weight * 10) / 10.0) + " · " + item.description, x + 62.0f * s, iy + 30.0f * s, 11.0f * s, Renderer::kMuted);
            float ax = x + leftW - 150.0f * s;
            bool equippable = !item.equip_slot.empty() || item.type == "weapon" || item.type == "armor" || item.type == "helmet" || item.type == "backpack";
            bool usable = !equippable && (item.health_restore > 0 || item.stamina_restore > 0 || item.mental_restore > 0 || item.special_effect == "reduce_radiation");
            if (usable && btn(r, {ax, iy + 18.0f * s, 64.0f * s, 32.0f * s}, "使用", true, false, 12.0f * s)) game.useItem(e.id);
            if (equippable && btn(r, {ax + 72.0f * s, iy + 18.0f * s, 64.0f * s, 32.0f * s}, "装备", true, false, 12.0f * s)) game.equipItem(e.id);
            iy += 78.0f * s;
        }
        if (p.inventory.empty()) r.text("背包是空的", x, iy, 14.0f * s, Renderer::kMuted);
    }

    void panelCrafting(Game& game, Renderer& r, float s, float x, float y, float w) {
        const Player& p = game.player;
        for (const auto& [rid, recipe] : game.data.recipes) {
            Rectangle card{x, y, w, 78.0f * s};
            r.panel(card, Color{20, 16, 12, 150});
            r.text(recipe.name, x + 12.0f * s, y + 8.0f * s, 15.0f * s, Renderer::kText);
            r.text(recipe.description, x + 150.0f * s, y + 10.0f * s, 12.0f * s, Renderer::kMuted);
            float mx = x + 12.0f * s;
            bool can = true;
            for (const auto& [mat, need] : recipe.materials) {
                int have = p.countItem(mat);
                if (have < need) can = false;
                std::string mname = game.data.items.count(mat) ? game.data.items.at(mat).name : mat;
                std::string tag = mname + " " + std::to_string(have) + "/" + std::to_string(need);
                float tw = r.textWidth(tag, 11.0f * s) + 16.0f * s;
                Rectangle tr{mx, y + 38.0f * s, tw, 24.0f * s};
                DrawRectangleRounded(tr, 0.5f, 5, Color{20, 16, 12, 200});
                DrawRectangleRoundedLinesEx(tr, 0.5f, 5, 1.0f, have >= need ? Color{125, 255, 176, 110} : Color{255, 107, 92, 110});
                r.text(tag, mx + 8.0f * s, y + 43.0f * s, 11.0f * s, have >= need ? Renderer::kGood : Renderer::kDanger);
                mx += tw + 6.0f * s;
            }
            if (btn(r, {x + w - 96.0f * s, y + 22.0f * s, 84.0f * s, 34.0f * s}, "制作", can, can, 13.0f * s)) game.craft(rid);
            y += 86.0f * s;
        }
    }

    void panelQuests(Game& game, Renderer& r, float s, float x, float y, float w) {
        for (const auto& [qid, q] : game.data.quests) {
            const QuestState& st = game.quests.states.at(qid);
            if (st.status == "locked") continue;
            Rectangle card{x, y, w, 86.0f * s};
            r.panel(card, Color{20, 16, 12, 150});
            Color titleColor = st.status == "ready" ? Renderer::kGood : (st.status == "claimed" ? Renderer::kMuted : Renderer::kText);
            r.text(q.name + "  [" + q.category + "]", x + 12.0f * s, y + 8.0f * s, 15.0f * s, titleColor);
            r.text(q.description, x + 12.0f * s, y + 30.0f * s, 11.0f * s, Renderer::kMuted);
            float ox = x + 12.0f * s;
            for (const auto& o : q.objectives) {
                int cur = game.quests.progress(qid, o.id);
                std::string t = o.description + " " + std::to_string(cur) + "/" + std::to_string(o.required);
                r.text(t, ox, y + 50.0f * s, 11.0f * s, cur >= o.required ? Renderer::kGood : Renderer::kAccent2);
                ox += r.textWidth(t, 11.0f * s) + 16.0f * s;
            }
            std::string rw = "奖励：经验 " + std::to_string(q.reward_exp) + " · 金币 " + std::to_string(q.reward_money);
            r.text(rw, x + 12.0f * s, y + 66.0f * s, 10.5f * s, Renderer::kMuted);
            if (st.status == "ready") {
                if (btn(r, {x + w - 100.0f * s, y + 26.0f * s, 88.0f * s, 34.0f * s}, "领取", true, true, 13.0f * s)) game.claimQuest(qid);
            } else if (st.status == "claimed") {
                r.textRight("已完成", x + w - 14.0f * s, y + 34.0f * s, 13.0f * s, Renderer::kMuted);
            }
            y += 94.0f * s;
        }
    }

    static std::string storyKind(const StoryDef& s) {
        if (!s.sourceMod.empty() || s.category == "MOD故事") return "mod";
        if (s.generated || s.id.rfind("gen_", 0) == 0) return "generated";
        if (s.id.rfind("sub_", 0) == 0) return "submission";
        return "official";
    }

    void panelStorybook(Game& game, Renderer& r, AssetManager& assets, float s, float x, float y, float w) {
        float leftW = w * 0.44f;
        float rightX = x + leftW + 16.0f * s;
        float rightW = w - leftW - 16.0f * s;
        // 筛选标签
        struct Tab { const char* key; const char* label; };
        Tab tabs[] = {{"all", "全部"}, {"official", "官方故事"}, {"generated", "生成剧情"}, {"submission", "玩家投稿"}, {"mod", "MOD故事"}};
        float tx = x;
        for (const auto& t : tabs) {
            bool active = storyFilter == t.key;
            if (btn(r, {tx, y, 96.0f * s, 28.0f * s}, t.label, true, active, 12.0f * s)) {
                storyFilter = t.key;
                readingStoryId.clear();
            }
            tx += 102.0f * s;
        }
        float listY = y + 36.0f * s;
        float listMaxY = y + 36.0f * s + 360.0f * s;
        auto all = game.story.all();
        for (const auto* st : all) {
            if (listY + 62.0f * s > listMaxY) break;
            if (storyFilter != "all" && storyKind(*st) != storyFilter) continue;
            bool active = readingStoryId == st->id;
            Rectangle card{x, listY, leftW, 62.0f * s};
            r.panel(card, active ? Color{54, 40, 26, 190} : Color{20, 16, 12, 150}, active ? Renderer::kAccent : Renderer::kBorder);
            r.text(st->title, x + 10.0f * s, listY + 6.0f * s, 14.0f * s, Renderer::kText);
            r.text(st->category + " · " + st->author, x + 10.0f * s, listY + 26.0f * s, 10.5f * s, Renderer::kMuted);
            r.text(noise::utf8Truncate(st->summary, 36), x + 10.0f * s, listY + 42.0f * s, 10.5f * s, Renderer::kMuted);
            Vector2 m = GetMousePosition();
            if (inClip(m) && CheckCollisionPointRec(m, card) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                clickConsumed = true;
                readingStoryId = st->id;
                if (game.state == GameState::Playing) game.readStory(st->id);
            }
            listY += 68.0f * s;
        }

        // 右侧阅读器
        const StoryDef* story = readingStoryId.empty() ? nullptr : game.story.find(readingStoryId);
        Rectangle reader{rightX, y + 36.0f * s, rightW, 360.0f * s};
        r.panel(reader, Color{20, 16, 12, 180});
        Texture2D* cover = assets.texture("storybook_cover");
        if (cover && cover->id != 0) drawCover(r, cover, {reader.x + 10.0f * s, reader.y + 10.0f * s, reader.width - 20.0f * s, 92.0f * s}, Color{255, 255, 255, 210});
        float ry = reader.y + 110.0f * s;
        if (story) {
            r.text(story->title, reader.x + 12.0f * s, ry, 18.0f * s, Renderer::kText);
            ry += 26.0f * s;
            r.text(story->category + " · " + story->author + (story->finished ? " · 已完结" : " · 连载中"), reader.x + 12.0f * s, ry, 11.0f * s, Renderer::kMuted);
            ry += 20.0f * s;
            std::string text = story->content;
            // 简单截断显示（阅读器滚动可用滚轮）
            auto lines = r.wrap(text, reader.width - 24.0f * s, 12.0f * s);
            float maxLines = static_cast<float>(static_cast<int>((reader.height - (ry - reader.y) - 46.0f * s) / (18.0f * s)));
            for (size_t i = 0; i < lines.size() && i < static_cast<size_t>(maxLines); ++i) {
                r.text(lines[i], reader.x + 12.0f * s, ry + i * 18.0f * s, 12.0f * s, Renderer::kText);
            }
            if (story->id == game.story.activeStoryId && !story->finished && story->generated) {
                if (btn(r, {reader.x + 12.0f * s, reader.y + reader.height - 40.0f * s, 120.0f * s, 30.0f * s}, "续写下一章", true, true, 12.0f * s)) {
                    game.continueStory();
                }
            }
        } else {
            r.text("废土书馆", reader.x + 12.0f * s, ry, 18.0f * s, Renderer::kText);
            ry += 28.0f * s;
            r.drawWrapped("游戏内的独立书馆：收录官方世界观小说、剧情生成器产出的存档剧情，以及玩家投稿的二创作品。点击左侧任意故事开始阅读。", reader.x + 12.0f * s, ry, reader.width - 24.0f * s, 12.0f * s, Renderer::kMuted, 20.0f * s);
        }

        // 投稿表单
        float fy = y + 412.0f * s;
        r.text("投稿二创小说 · 收录后可获得创作基金", x, fy, 14.0f * s, Renderer::kAccent2);
        fy += 24.0f * s;
        r.text("标题", x, fy + 6.0f * s, 12.0f * s, Renderer::kMuted);
        textField(r, {x + 50.0f * s, fy, 220.0f * s, 30.0f * s}, 201, subTitle, "作品标题", false, 60);
        r.text("作者", x + 290.0f * s, fy + 6.0f * s, 12.0f * s, Renderer::kMuted);
        textField(r, {x + 340.0f * s, fy, 160.0f * s, 30.0f * s}, 202, subAuthor, "匿名幸存者", false, 40);
        fy += 38.0f * s;
        textField(r, {x, fy, w - 20.0f * s, 80.0f * s}, 203, subContent, "写下你的废土故事（至少 10 个字，可换行）……", true, 1200);
        fy += 88.0f * s;
        if (btn(r, {x + w - 190.0f * s, fy, 170.0f * s, 34.0f * s}, "投稿到故事书", true, true, 13.0f * s)) {
            if (game.submitStory(subTitle, subAuthor, subContent)) {
                subTitle.clear();
                subAuthor.clear();
                subContent.clear();
                storyFilter = "submission";
                readingStoryId = game.story.submissions.back().id;
            }
        }
    }

    void panelMap(Game& game, Renderer& r, float s, float x, float y, float w) {
        float mapSize = std::min(460.0f * s, w * 0.62f);
        Rectangle mapRect{x, y, mapSize, mapSize};
        DrawRectangleRounded(mapRect, 0.03f, 6, Color{18, 14, 10, 255});
        DrawRectangleRoundedLinesEx(mapRect, 0.03f, 6, 1.0f, Renderer::kBorder);
        // 全图缩略：世界 1600x1600 -> mapSize
        float scale = mapSize / static_cast<float>(World::WORLD_W);
        int step = 4;  // 每 4 瓦片采样一次
        for (int ty = 0; ty < World::WORLD_H / World::TILE; ty += step) {
            for (int tx = 0; tx < World::WORLD_W / World::TILE; tx += step) {
                double cx = tx * World::TILE + World::TILE / 2;
                double cy = ty * World::TILE + World::TILE / 2;
                std::string terrain = game.world.terrainAt(cx, cy, game.data);
                Color c = terrainColorsFor(game, terrain);
                DrawRectangle(static_cast<int>(mapRect.x + cx * scale), static_cast<int>(mapRect.y + cy * scale),
                              static_cast<int>(World::TILE * step * scale) + 1, static_cast<int>(World::TILE * step * scale) + 1, c);
            }
        }
        for (const auto& [id, loc] : game.world.locations) {
            float lx = mapRect.x + static_cast<float>(loc.x * World::LOC_SCALE) * scale;
            float ly = mapRect.y + static_cast<float>(loc.y * World::LOC_SCALE) * scale;
            bool known = game.world.discovered.count(id) > 0;
            Color c = known ? (id == "starting_area" ? Renderer::kGood : (id == "research_lab" ? Renderer::kDanger : Renderer::kAccent2)) : Color{120, 110, 100, 180};
            DrawCircle(static_cast<int>(lx), static_cast<int>(ly), known ? 5.0f : 3.0f, c);
            if (known) r.textCentered(loc.name, lx, ly - 18.0f * s, 9.5f * s, Renderer::kText);
        }
        float px = mapRect.x + static_cast<float>(game.player.x) * scale;
        float py = mapRect.y + static_cast<float>(game.player.y) * scale;
        DrawCircle(static_cast<int>(px), static_cast<int>(py), 5.0f, WHITE);
        DrawCircleLines(static_cast<int>(px), static_cast<int>(py), 6.0f, Renderer::kAccent);

        // 右侧信息
        float rx = x + mapSize + 20.0f * s;
        float rw = w - mapSize - 20.0f * s;
        r.panel({rx, y, rw, 300.0f * s}, Color{20, 16, 12, 160});
        float ry = y + 12.0f * s;
        r.text("位置信息", rx + 12.0f * s, ry, 14.0f * s, Renderer::kAccent2);
        ry += 24.0f * s;
        int ptx = static_cast<int>(game.player.x / World::TILE);
        int pty = static_cast<int>(game.player.y / World::TILE);
        auto kv = [&](const std::string& k, const std::string& v) {
            r.text(k, rx + 12.0f * s, ry, 12.0f * s, Renderer::kMuted);
            r.textRight(v, rx + rw - 12.0f * s, ry, 12.0f * s, Renderer::kText);
            ry += 20.0f * s;
        };
        kv("坐标", "(" + std::to_string(ptx) + ", " + std::to_string(pty) + ")");
        std::string tn = game.world.terrainAt(game.player.x, game.player.y, game.data);
        kv("当前地形", game.data.terrains.count(tn) ? game.data.terrains.at(tn).name : tn);
        kv("世界种子", game.world.seedText);
        kv("季节 / 天气", std::string(game.clock.season()) + " · " + World::weatherName(game.weather));
        kv("已发现地点", std::to_string(game.world.discovered.size()) + " / " + std::to_string(game.world.locations.size()));
        ry += 6.0f * s;
        r.text("地标距离", rx + 12.0f * s, ry, 13.0f * s, Renderer::kAccent2);
        ry += 20.0f * s;
        for (const auto& [id, loc] : game.world.locations) {
            if (!game.world.discovered.count(id)) continue;
            double d = std::hypot(loc.x * World::LOC_SCALE - game.player.x, loc.y * World::LOC_SCALE - game.player.y) / World::TILE;
            r.text(loc.name, rx + 12.0f * s, ry, 11.0f * s, Renderer::kMuted);
            r.textRight(std::to_string(static_cast<int>(d)) + " 格", rx + rw - 12.0f * s, ry, 11.0f * s, Renderer::kText);
            ry += 17.0f * s;
            if (ry > y + 290.0f * s) break;
        }
        // 图例
        float ly = y + mapSize + 12.0f * s;
        float lx = x;
        for (const auto& [id, t] : game.data.terrains) {
            Color c = WorldView::hexColor(t.color);
            DrawRectangle(static_cast<int>(lx), static_cast<int>(ly + 3.0f * s), 12, 12, c);
            r.text(t.name, lx + 18.0f * s, ly, 11.0f * s, Renderer::kMuted);
            lx += r.textWidth(t.name, 11.0f * s) + 36.0f * s;
            if (lx > x + w - 100.0f * s) { lx = x; ly += 22.0f * s; }
        }
    }

    static Color terrainColorsFor(Game& game, const std::string& terrain) {
        auto it = game.data.terrains.find(terrain);
        if (it == game.data.terrains.end()) return Color{100, 110, 80, 255};
        return WorldView::hexColor(it->second.color);
    }

    void panelMods(Game& game, Renderer& r, float s, float x, float y, float w) {
        r.drawWrapped("MOD 为 JSON 数据包，放在 assets/mods/ 目录并在 index.json 中登记即可加载；支持追加物品、配方、故事、任务。", x, y, w - 20.0f * s, 12.0f * s, Renderer::kMuted, 18.0f * s);
        y += 44.0f * s;
        for (const auto& m : game.mods.mods) {
            Rectangle card{x, y, w, 78.0f * s};
            r.panel(card, Color{20, 16, 12, 150});
            r.text(m.name + "  v" + m.version + "  · " + m.author + (m.official ? " · 官方" : " · 玩家导入"), x + 12.0f * s, y + 8.0f * s, 14.0f * s, Renderer::kText);
            r.text(m.description, x + 12.0f * s, y + 30.0f * s, 11.5f * s, Renderer::kMuted);
            r.text("ID: " + m.id, x + 12.0f * s, y + 52.0f * s, 10.5f * s, Renderer::kAccent2);
            if (btn(r, {x + w - 110.0f * s, y + 22.0f * s, 92.0f * s, 34.0f * s}, m.enabled ? "停用" : "启用", true, !m.enabled, 13.0f * s)) {
                game.mods.toggle(m.id);
                game.applyModsAtTitle();
            }
            y += 86.0f * s;
        }
        if (game.mods.mods.empty()) r.text("暂无已加载的 MOD", x, y, 14.0f * s, Renderer::kMuted);
        y += 10.0f * s;
        r.text("导入 MOD 文件（输入 JSON 路径）", x, y, 13.0f * s, Renderer::kMuted);
        y += 24.0f * s;
        textField(r, {x, y, w - 140.0f * s, 32.0f * s}, 301, modPath, "例如：mods/my_pack.json", false, 200);
        if (btn(r, {x + w - 130.0f * s, y, 110.0f * s, 32.0f * s}, "导入", !modPath.empty(), false, 13.0f * s)) {
            if (game.mods.importFile(modPath)) {
                game.applyModsAtTitle();
                game.toast("MOD 导入成功", "good");
                modPath.clear();
            } else {
                game.toast("导入失败：文件不存在或格式错误", "danger");
            }
        }
    }

    void panelFarm(Game& game, Renderer& r, float s, float x, float y, float w) {
        r.text("当前地块", x, y, 14.0f * s, Renderer::kAccent2);
        y += 24.0f * s;
        if (game.farm.plots.empty()) {
            r.text("还没有开垦农田。选择下方作物即可在当前位置种植。", x, y, 12.0f * s, Renderer::kMuted);
            y += 24.0f * s;
        }
        for (const auto& p : game.farm.plots) {
            auto cit = game.data.crops.find(p.cropId);
            std::string cname = p.cropId.empty() ? "空地块" : (cit != game.data.crops.end() ? cit->second.name : p.cropId);
            int stages = cit != game.data.crops.end() ? cit->second.growth_stages : 4;
            Rectangle card{x, y, w, 56.0f * s};
            r.panel(card, Color{20, 16, 12, 150});
            std::string line = p.cropId.empty() ? ("空地块 · 可直接种植 " + (game.data.crops.count(game.selectedCrop) ? game.data.crops.at(game.selectedCrop).name : game.selectedCrop))
                : (cname + "  阶段 " + std::to_string(p.stage) + "/" + std::to_string(stages) + (p.watered ? " · 已浇水" : " · 缺水") + (p.weeds > 0 ? " · 杂草 " + std::to_string(p.weeds) : ""));
            r.text(line, x + 12.0f * s, y + 8.0f * s, 13.0f * s, Renderer::kText);
            r.text("地块 #" + std::to_string(p.id) + " · " + p.locationId, x + 12.0f * s, y + 30.0f * s, 10.5f * s, Renderer::kMuted);
            if (p.cropId.empty()) {
                if (btn(r, {x + w - 100.0f * s, y + 12.0f * s, 84.0f * s, 32.0f * s}, "种植", true, true, 12.0f * s)) game.plantSelectedAtPlot(p.id);
            } else {
                if (btn(r, {x + w - 310.0f * s, y + 12.0f * s, 76.0f * s, 32.0f * s}, "浇水", !p.watered, false, 12.0f * s)) game.waterPlot(p.id);
                if (btn(r, {x + w - 226.0f * s, y + 12.0f * s, 76.0f * s, 32.0f * s}, "除草", p.weeds > 0, false, 12.0f * s)) game.removeWeedsAt(p.id);
                bool canH = game.farm.canHarvest(p.id, game.data);
                if (btn(r, {x + w - 142.0f * s, y + 12.0f * s, 76.0f * s, 32.0f * s}, "收获", canH, canH, 12.0f * s)) game.harvestPlot(p.id);
            }
            y += 64.0f * s;
        }
        y += 8.0f * s;
        r.text("种植作物（当前地点：" + game.player.currentLocation + "）", x, y, 14.0f * s, Renderer::kAccent2);
        y += 26.0f * s;
        for (const auto& [cid, crop] : game.data.crops) {
            bool sel = game.selectedCrop == cid;
            Rectangle card{x, y, w, 54.0f * s};
            r.panel(card, sel ? Color{54, 40, 26, 180} : Color{20, 16, 12, 150}, sel ? Renderer::kAccent : Renderer::kBorder);
            r.text(crop.name + " · " + crop.type + (sel ? " · 已选择" : ""), x + 12.0f * s, y + 7.0f * s, 13.0f * s, Renderer::kText);
            r.text(crop.description + " · 种子 " + std::to_string(crop.seed_cost) + " 金 · 每阶段 " + std::to_string(crop.growth_days_per_stage) + " 天", x + 12.0f * s, y + 28.0f * s, 10.5f * s, Renderer::kMuted);
            if (btn(r, {x + w - 190.0f * s, y + 10.0f * s, 76.0f * s, 32.0f * s}, sel ? "已选择" : "选择", !sel, false, 12.0f * s)) game.selectCrop(cid);
            if (btn(r, {x + w - 106.0f * s, y + 10.0f * s, 90.0f * s, 32.0f * s}, "种植", game.player.money >= crop.seed_cost, false, 12.0f * s)) game.plantCrop(cid, game.player.currentLocation);
            y += 62.0f * s;
        }
    }

    void toggleRow(Game& game, Renderer& r, float s, float x, float y, float w, const std::string& label, bool value, const std::function<void()>& toggle) {
        r.text(label, x, y + 6.0f * s, 13.0f * s, Renderer::kText);
        Rectangle br{x + w - 68.0f * s, y, 60.0f * s, 28.0f * s};
        if (btn(r, br, value ? "开启" : "关闭", true, value, 12.0f * s)) toggle();
    }

    float stepperSetting(Game& game, Renderer& r, float s, float x, float y, float w, const std::string& label, int value, int minV, int maxV, int step, const std::string& suffix, const std::function<void(int)>& set) {
        float rowH = 30.0f * s;
        r.text(label, x, y + 7.0f * s, 13.0f * s, Renderer::kText);
        Rectangle minus{x + w - 148.0f * s, y, 28.0f * s, rowH};
        Rectangle plus{x + w - 30.0f * s, y, 30.0f * s, rowH};
        if (btn(r, minus, "-", value > minV, false, 16.0f * s)) set(std::max(minV, value - step));
        if (btn(r, plus, "+", value < maxV, false, 16.0f * s)) set(std::min(maxV, value + step));
        r.textRight(std::to_string(value) + suffix, plus.x - 8.0f * s, y + 7.0f * s, 13.0f * s, Renderer::kAccent2);
        return y + rowH + 6.0f * s;
    }

    void panelSettings(Game& game, Renderer& r, float s, float x, float y, float w) {
        float colW = (w - 34.0f * s) / 2.0f;
        float lx = x;
        float rx = x + colW + 34.0f * s;
        float ly = y + 2.0f * s;
        float ry = y + 2.0f * s;
        GameSettings& cfg = game.config;

        r.text("游戏", lx, ly, 14.0f * s, Renderer::kAccent2);
        r.text("画面与音频", rx, ry, 14.0f * s, Renderer::kAccent2);
        ly += 28.0f * s;
        ry += 28.0f * s;

        // 难度
        r.text("难度", lx, ly + 6.0f * s, 13.0f * s, Renderer::kText);
        const char* dLabels[] = {"轻松", "标准", "硬核"};
        const char* dVals[] = {"easy", "normal", "hard"};
        for (int i = 0; i < 3; ++i) {
            bool active = cfg.difficulty == dVals[i];
            if (btn(r, {lx + colW - 210.0f * s + i * 72.0f * s, ly, 66.0f * s, 28.0f * s}, dLabels[i], true, active, 12.0f * s)) {
                cfg.difficulty = dVals[i];
                game.saveSettings();
            }
        }
        ly += 38.0f * s;
        ly = stepperSetting(game, r, s, lx, ly, colW, "自动存档", cfg.autosaveInterval, 10, 120, 5, "秒", [&](int v) { cfg.autosaveInterval = v; game.saveSettings(); });
        toggleRow(game, r, s, lx, ly, colW, "屏幕震动", cfg.screenShake, [&]() { cfg.screenShake = !cfg.screenShake; game.saveSettings(); }); ly += 34.0f * s;
        toggleRow(game, r, s, lx, ly, colW, "伤害数字", cfg.damageNumbers, [&]() { cfg.damageNumbers = !cfg.damageNumbers; game.saveSettings(); }); ly += 34.0f * s;
        toggleRow(game, r, s, lx, ly, colW, "目标锁定", cfg.targetLock, [&]() { cfg.targetLock = !cfg.targetLock; game.saveSettings(); }); ly += 34.0f * s;
        toggleRow(game, r, s, lx, ly, colW, "小地图", cfg.minimap, [&]() { cfg.minimap = !cfg.minimap; game.saveSettings(); }); ly += 34.0f * s;
        toggleRow(game, r, s, lx, ly, colW, "显示帧率", cfg.showFps, [&]() { cfg.showFps = !cfg.showFps; game.saveSettings(); }); ly += 34.0f * s;
        toggleRow(game, r, s, lx, ly, colW, "震动反馈", cfg.vibration, [&]() { cfg.vibration = !cfg.vibration; game.saveSettings(); }); ly += 34.0f * s;

        // 右列
        ry = stepperSetting(game, r, s, rx, ry, colW, "亮度", cfg.brightness, 70, 130, 5, "", [&](int v) { cfg.brightness = v; game.saveSettings(); });
        ry = stepperSetting(game, r, s, rx, ry, colW, "界面缩放", cfg.uiScale, 85, 120, 5, "%", [&](int v) { cfg.uiScale = v; game.saveSettings(); });
        r.text("粒子密度", rx, ry + 6.0f * s, 13.0f * s, Renderer::kText);
        const char* pLabels[] = {"低", "中", "高"};
        const char* pVals[] = {"low", "medium", "high"};
        for (int i = 0; i < 3; ++i) {
            bool active = cfg.particleDensity == pVals[i];
            if (btn(r, {rx + colW - 210.0f * s + i * 72.0f * s, ry, 66.0f * s, 28.0f * s}, pLabels[i], true, active, 12.0f * s)) {
                cfg.particleDensity = pVals[i];
                game.saveSettings();
            }
        }
        ry += 38.0f * s;
        toggleRow(game, r, s, rx, ry, colW, "全屏", cfg.fullscreen, [&]() { cfg.fullscreen = !cfg.fullscreen; game.saveSettings(); }); ry += 34.0f * s;
        ry = stepperSetting(game, r, s, rx, ry, colW, "主音量", cfg.masterVolume, 0, 100, 5, "", [&](int v) { cfg.masterVolume = v; game.saveSettings(); });
        ry = stepperSetting(game, r, s, rx, ry, colW, "音效音量", cfg.sfxVolume, 0, 100, 5, "", [&](int v) { cfg.sfxVolume = v; game.saveSettings(); });
        ry = stepperSetting(game, r, s, rx, ry, colW, "音乐音量", cfg.musicVolume, 0, 100, 5, "", [&](int v) { cfg.musicVolume = v; game.saveSettings(); });

        float bottom = std::max(ly, ry) + 10.0f * s;
        if (btn(r, {lx, bottom, 150.0f * s, 36.0f * s}, "恢复默认", true, false, 13.0f * s)) {
            cfg.reset();
            game.saveSettings();
        }
        if (btn(r, {x + w - 170.0f * s, bottom, 170.0f * s, 36.0f * s}, "保存并返回", true, true, 14.0f * s)) {
            game.saveSettings();
            closePanel();
        }
    }

    void panelMenu(Game& game, Renderer& r, float s, float x, float y, float w) {
        float half = w * 0.44f;
        panelTextured(r, {x, y, half, 286.0f * s}, Color{18, 16, 13, 190}, Color{168, 146, 112, 70});
        float ly = y + 12.0f * s;
        r.text("当前进度", x + 12.0f * s, ly, 14.0f * s, Renderer::kAccent2);
        ly += 26.0f * s;
        auto kv = [&](const std::string& k, const std::string& v) {
            r.text(k, x + 12.0f * s, ly, 12.0f * s, Renderer::kMuted);
            r.textRight(v, x + half - 12.0f * s, ly, 12.0f * s, Renderer::kText);
            ly += 21.0f * s;
        };
        const StoryDef* active = game.story.active();
        kv("幸存者", game.player.name + " · Lv." + std::to_string(game.player.level));
        kv("时间", "第 " + std::to_string(game.clock.day()) + " 天 · " + game.clock.format() + " · " + game.clock.season());
        kv("天气", std::string(World::weatherName(game.weather)) + " · " + std::to_string(game.temperature) + "°C");
        kv("世界种子", game.world.seedText);
        kv("当前剧情", active ? active->title : "无");
        kv("难度", game.config.difficulty == "easy" ? "轻松" : (game.config.difficulty == "hard" ? "硬核" : "标准"));
        kv("已击败敌人", std::to_string(game.player.stats.count("kills") ? game.player.stats.at("kills") : 0));

        float bx = x + half + 22.0f * s;
        float bw = w - half - 22.0f * s;
        float by = y;
        float bh = 34.0f * s;
        float gap = 7.0f * s;
        if (btn(r, {bx, by, bw, bh}, "继续游戏", true, true, 14.0f * s)) closePanel();
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "保存到槽位 1", true, false, 13.0f * s)) game.save("1");
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "保存到槽位 2", true, false, 13.0f * s)) game.save("2");
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "保存到槽位 3", true, false, 13.0f * s)) game.save("3");
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "读取存档", true, false, 13.0f * s)) { openPanel("saves"); return; }
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "故事书", true, false, 13.0f * s)) { openPanel("storybook"); return; }
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "MOD 管理", true, false, 13.0f * s)) { openPanel("mods"); return; }
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "设置", true, false, 13.0f * s)) { openPanel("settings"); return; }
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "保存并返回标题", true, false, 13.0f * s)) {
            closePanel();
            game.returnToTitle();
        }
    }

    void panelHelp(Game& game, Renderer& r, float s, float x, float y, float w) {
        (void)game;
        std::string text =
            "操作：WASD / 方向键移动（Shift 冲刺）；鼠标左键点击地面行走；按住右键或空格朝鼠标方向连续攻击；Ctrl 翻滚闪避（消耗体力、带无敌帧）；R 切换武器；E 互动（采集、搜索补给箱、交谈、探索、农田、工作台/告示板）；F 快捷恢复；1-4 快捷物品；Tab/I 背包；C 制作；Q 任务；B 故事书；M 地图；Esc 菜单；F11 全屏。\n\n"
            "战斗：近战武器弧形攻击；远程武器消耗弹药；敌人攻击前有前摇与范围预警圈；击败敌人掉落地面拾取物，靠近自动拾取；BOSS 分三阶段。\n\n"
            "生存：探索地点、搜索补给箱、采集资源、制作装备与药品、在营地工作台制作、告示板查看任务、世界农田种植作物、在营地休息保存。\n\n"
            "设置：可在标题或游戏内「设置」调整难度、自动存档间隔、屏幕震动、伤害数字、目标锁定、小地图、帧率、亮度、界面缩放、粒子密度、全屏与音量。\n\n"
            "存档：自动存档 + 3 个手动槽位；存档为 JSON 格式，与手机端互通。";
        r.drawWrapped(text, x, y, w - 20.0f * s, 13.0f * s, Renderer::kText, 22.0f * s);
    }

    // ===== 对话 / 死亡 =====
    void renderDialogue(Game& game, Renderer& r, AssetManager& assets, float s) {
        auto it = game.data.npcs.find(game.dialogue.npcId);
        if (it == game.data.npcs.end()) return;
        const NpcDef& npc = it->second;
        float w = std::min(860.0f * s, r.width - 60.0f);
        float h = 360.0f * s;
        Rectangle card{r.width / 2.0f - w / 2.0f, r.height - h - 30.0f * s, w, h};
        DrawRectangle(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{6, 5, 4, 100});
        DrawRectangleRounded(card, 0.04f, 8, Color{36, 27, 19, 250});
        DrawRectangleRoundedLinesEx(card, 0.04f, 8, 1.5f, Renderer::kBorder);
        Texture2D* portrait = assets.texture("npc_merchant");
        Rectangle pr{card.x + 16.0f * s, card.y + 16.0f * s, 110.0f * s, 110.0f * s};
        if (portrait && portrait->id != 0) drawCover(r, portrait, pr);
        else DrawRectangleRec(pr, Color{60, 45, 30, 255});
        DrawRectangleLinesEx(pr, 1.0f, Renderer::kBorder);
        r.text(npc.name + " · " + npc.type, pr.x + pr.width + 14.0f * s, card.y + 16.0f * s, 16.0f * s, Renderer::kAccent2);
        r.drawWrapped(game.dialogue.reply, pr.x + pr.width + 14.0f * s, card.y + 44.0f * s, w - 190.0f * s, 13.5f * s, Renderer::kText, 21.0f * s);
        if (btn(r, {card.x + w - 44.0f * s, card.y + 10.0f * s, 32.0f * s, 32.0f * s}, "×", true, false, 22.0f * s)) { game.closeDialogue(); return; }

        float ty = card.y + 142.0f * s;
        float tx = card.x + 16.0f * s;
        // 话题按钮
        std::vector<std::pair<std::string, std::string>> topics = {{"greet", "问候"}, {"farewell", "告别"}};
        for (const auto& [key, val] : npc.topics) topics.push_back({key, key});
        for (const auto& [key, label] : topics) {
            std::string text = key == "greet" ? "问候" : (key == "farewell" ? "告别" : key);
            if (btn(r, {tx, ty, 96.0f * s, 30.0f * s}, text, true, game.dialogue.topic == key, 12.0f * s)) {
                if (key == "farewell") game.closeDialogue();
                else game.dialogueTopic(key);
                return;
            }
            tx += 102.0f * s;
            if (tx > card.x + w - 110.0f * s) { tx = card.x + 16.0f * s; ty += 36.0f * s; }
        }
        ty += 42.0f * s;
        // 服务
        for (const auto& service : npc.services) {
            std::string label = service;
            if (service == "healing") label = "治疗（20金）";
            else if (service == "radiation_treatment") label = "治疗辐射（35金）";
            else if (service == "quests") label = "任务";
            else if (service == "trade") label = "交易";
            else if (service == "broadcast") label = "广播";
            else if (service == "fishing_tips") label = "钓鱼指导";
            else if (service == "farming_tips") label = "耕作建议";
            else if (service == "weapon_training") label = "武器训练";
            else if (service == "meditation") label = "冥想";
            else if (service == "crafting") label = "制作服务";
            else if (service == "repair") label = "修理";
            else if (service == "map_info") label = "地图信息";
            else if (service == "information") label = "情报";
            else if (service == "survival_tips") label = "生存技巧";
            else if (service == "security_tips") label = "安全提示";
            else if (service == "location_tips") label = "地点提示";
            else if (service == "cooking") label = "烹饪";
            else if (service == "research") label = "研究";
            else if (service == "tech_items") label = "科技物品";
            else if (service == "training") label = "训练";
            if (btn(r, {tx, ty, 110.0f * s, 30.0f * s}, label, true, false, 11.5f * s)) {
                if (service == "trade") shopOpen = !shopOpen;
                else game.npcService(service);
                return;
            }
            tx += 116.0f * s;
            if (tx > card.x + w - 120.0f * s) { tx = card.x + 16.0f * s; ty += 36.0f * s; }
        }
        // 任务交付（医生诊所）
        if (npc.id == "doctor_li" && game.player.countItem("medicine") >= 5 && game.player.countItem("rare_herbs") >= 3) {
            if (btn(r, {tx, ty, 150.0f * s, 30.0f * s}, "交付诊所物资", true, true, 11.5f * s)) {
                game.deliverClinic();
                return;
            }
            tx += 156.0f * s;
        }
        // 商店
        if ((shopOpen || npc.shop == "general_shop") && !npc.shop.empty()) {
            ty += 42.0f * s;
            r.text("购买（金币 " + std::to_string(game.player.money) + "）", card.x + 16.0f * s, ty, 12.0f * s, Renderer::kAccent2);
            ty += 22.0f * s;
            float sx = card.x + 16.0f * s;
            for (const auto& entry : game.shopStock(npc.shop)) {
                std::string name = game.data.items.count(entry.itemId) ? game.data.items.at(entry.itemId).name : entry.itemId;
                if (btn(r, {sx, ty, 130.0f * s, 28.0f * s}, name + " " + std::to_string(entry.price) + "金", game.player.money >= entry.price, false, 11.0f * s)) {
                    game.buyItem(entry.itemId, entry.price);
                    return;
                }
                sx += 136.0f * s;
                if (sx > card.x + w - 140.0f * s) { sx = card.x + 16.0f * s; ty += 34.0f * s; }
            }
            ty += 38.0f * s;
            r.text("出售（点击背包物品出售）", card.x + 16.0f * s, ty, 12.0f * s, Renderer::kAccent2);
            ty += 22.0f * s;
            sx = card.x + 16.0f * s;
            for (const auto& e : game.player.inventory) {
                if (e.count <= 0) continue;
                std::string name = game.data.items.count(e.id) ? game.data.items.at(e.id).name : e.id;
                if (btn(r, {sx, ty, 130.0f * s, 28.0f * s}, "卖 " + name, true, false, 11.0f * s)) {
                    game.sellItem(e.id);
                    return;
                }
                sx += 136.0f * s;
                if (sx > card.x + w - 140.0f * s) { sx = card.x + 16.0f * s; ty += 34.0f * s; }
                if (ty > card.y + h - 40.0f * s) break;
            }
        }
    }

    void renderDeath(Game& game, Renderer& r, float s) {
        DrawRectangle(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{30, 6, 4, 170});
        float cw = 420.0f * s, ch = 280.0f * s;
        Rectangle card{r.width / 2.0f - cw / 2.0f, r.height / 2.0f - ch / 2.0f, cw, ch};
        DrawRectangleRounded(card, 0.06f, 8, Color{20, 12, 10, 240});
        DrawRectangleRoundedLinesEx(card, 0.06f, 8, 1.5f, Color{255, 107, 92, 120});
        r.textCentered("你倒下了", card.x + cw / 2.0f, card.y + 24.0f * s, 34.0f * s, Color{255, 138, 122, 255});
        r.textCentered("第 " + std::to_string(game.clock.day()) + " 天 · Lv." + std::to_string(game.player.level) + " · 击败 " + std::to_string(game.player.stats.count("kills") ? game.player.stats.at("kills") : 0) + " 个敌人",
                       card.x + cw / 2.0f, card.y + 78.0f * s, 13.0f * s, Renderer::kMuted);
        float bw = cw - 60.0f * s, bh = 42.0f * s;
        float bx = card.x + 30.0f * s;
        float by = card.y + 120.0f * s;
        if (btn(r, {bx, by, bw, bh}, "在营地醒来", true, true, 15.0f * s)) game.revive();
        by += bh + 10.0f * s;
        if (btn(r, {bx, by, bw, bh}, "读取自动存档", true, false, 15.0f * s)) { if (!game.load("auto")) game.returnToTitle(); }
        by += bh + 10.0f * s;
        if (btn(r, {bx, by, bw, bh}, "返回标题", true, false, 15.0f * s)) game.returnToTitle();
    }
};
