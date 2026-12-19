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
               "第一 二 三 四 五 六 七 八 九 十 百 千 万 零 一二三四五六七八九 ";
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
        if (name == "newgame") {
            ngName = "幸存者";
            ngSeed.clear();
            ngStoryMode = 0;
            ngStoryIndex = 0;
            ngParams = StoryParams{};
        }
    }

    void closePanel() {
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

    // ===== 标题 =====
    void renderTitle(Game& game, Renderer& r, AssetManager& assets, float s) {
        drawCover(r, assets.texture("title_bg"), {0, 0, r.width, r.height}, Color{235, 235, 235, 255});
        DrawRectangleGradientV(0, 0, static_cast<int>(r.width), static_cast<int>(r.height), Color{10, 7, 5, 90}, Color{10, 7, 5, 220});
        DrawRectangleGradientH(0, 0, static_cast<int>(r.width * 0.72f), static_cast<int>(r.height), Color{10, 7, 5, 150}, Color{10, 7, 5, 0});

        float left = r.width * 0.08f;
        float top = r.height * 0.22f;
        Rectangle badge{left, top - 46.0f * s, 280.0f * s, 30.0f * s};
        DrawRectangleRounded(badge, 0.5f, 8, Color{20, 14, 9, 170});
        DrawRectangleRoundedLinesEx(badge, 0.5f, 8, 1.0f, Color{255, 180, 94, 120});
        r.textCentered("v2.0.0 · 俯视角 2D 全新重制", badge.x + badge.width / 2, badge.y + 6.0f * s, 13.0f * s, Renderer::kAccent2);

        r.text("末日生存者", left, top, 78.0f * s, Color{244, 234, 216, 255});
        r.text("红色黎明之后，活下去。", left + 4.0f, top + 96.0f * s, 20.0f * s, Color{213, 196, 171, 255});

        float by = top + 152.0f * s;
        float bw = 260.0f * s;
        float bh = 46.0f * s;
        float gap = 12.0f * s;
        if (btn(r, {left, by, bw, bh}, "新游戏", true, true, 19.0f * s)) openPanel("newgame");
        bool hasSave = false;
        for (const auto& slot : game.saves.list()) if (slot.exists) hasSave = true;
        if (btn(r, {left, by + (bh + gap), bw, bh}, hasSave ? "继续游戏" : "继续游戏（无存档）", hasSave, false, 18.0f * s)) openPanel("saves");
        if (btn(r, {left, by + (bh + gap) * 2, bw, bh}, "故事书", true, false, 18.0f * s)) openPanel("storybook");
        if (btn(r, {left, by + (bh + gap) * 3, bw, bh}, "MOD 管理", true, false, 18.0f * s)) openPanel("mods");
        if (btn(r, {left, by + (bh + gap) * 4, bw, bh}, "操作说明", true, false, 18.0f * s)) openPanel("help");

        r.text("C++ 端游独立工程 · 引擎层 / 资源层 / 行为层 · 素材由 Seedream 生成", left, r.height - 34.0f * s, 12.0f * s, Color{232, 223, 208, 140});
    }

    // ===== HUD =====
    void renderHUD(Game& game, Renderer& r, AssetManager& assets, float s, InputSystem& input) {
        const Player& p = game.player;
        // 顶部状态
        std::string chip1 = "第 " + std::to_string(game.clock.day()) + " 天 · " + game.clock.season() + " · " + game.clock.format() + " · " + game.clock.phase();
        std::string chip2 = std::string(World::weatherName(game.weather)) + " · " + std::to_string(game.temperature) + "°C";
        std::string chip3 = game.world.terrainAt(p.x, p.y, game.data);
        auto tit = game.data.terrains.find(chip3);
        std::string terrainName = tit != game.data.terrains.end() ? tit->second.name : chip3;
        float cx = r.width / 2.0f;
        float cy = 12.0f * s;
        drawChip(r, cx - 310.0f * s, cy, chip1, s);
        drawChip(r, cx - 60.0f * s, cy, chip2, s);
        drawChip(r, cx + 150.0f * s, cy, terrainName, s);

        // 左上状态卡
        Rectangle card{14.0f * s, 52.0f * s, 320.0f * s, 158.0f * s};
        r.panel(card);
        Texture2D* portrait = assets.texture("player_portrait");
        Rectangle pr{card.x + 10.0f * s, card.y + 10.0f * s, 68.0f * s, 68.0f * s};
        if (portrait && portrait->id != 0) drawCover(r, portrait, pr);
        else DrawRectangleRec(pr, Color{50, 40, 30, 255});
        DrawRectangleLinesEx(pr, 1.0f, Renderer::kBorder);
        float vx = pr.x + pr.width + 10.0f * s;
        r.text(p.name, vx, card.y + 10.0f * s, 15.0f * s, Renderer::kText);
        r.textRight("Lv." + std::to_string(p.level), card.x + card.width - 12.0f * s, card.y + 10.0f * s, 14.0f * s, Renderer::kAccent2);
        float barX = card.x + 96.0f * s;
        float barW = card.width - 96.0f * s - 58.0f * s;
        float barY = card.y + 34.0f * s;
        struct Row { const char* label; double v; double max; Color c; };
        Row rows[] = {
            {"生命", p.hp, p.maxHp, Color{255, 107, 92, 255}},
            {"体力", p.stamina, p.maxStamina, Color{255, 224, 102, 255}},
            {"精神", p.mental, p.maxMental, Color{124, 199, 232, 255}},
            {"疲劳", p.fatigue, p.maxFatigue, Color{224, 154, 74, 255}},
            {"辐射", p.radiation, p.maxRadiation, Color{164, 224, 90, 255}},
        };
        for (int i = 0; i < 5; ++i) {
            float y = barY + i * 19.0f * s;
            r.text(rows[i].label, barX, y - 2.0f * s, 11.0f * s, Renderer::kMuted);
            r.bar({barX + 34.0f * s, y + 3.0f * s, barW, 8.0f * s}, static_cast<float>(rows[i].v / std::max(1.0, rows[i].max)), rows[i].c);
            r.textRight(std::to_string(static_cast<int>(rows[i].v)), card.x + card.width - 12.0f * s, y - 2.0f * s, 10.0f * s, Renderer::kMuted);
        }
        // 经验 / 金币
        float exY = card.y + card.height - 22.0f * s;
        r.text("经验", card.x + 12.0f * s, exY, 11.0f * s, Renderer::kMuted);
        r.bar({card.x + 46.0f * s, exY + 4.0f * s, 120.0f * s, 6.0f * s}, static_cast<float>(p.xp) / std::max(1, p.xpNext), Color{199, 155, 255, 255});
        r.text(std::to_string(p.xp) + "/" + std::to_string(p.xpNext), card.x + 172.0f * s, exY, 10.0f * s, Renderer::kMuted);
        r.textRight("金币 " + std::to_string(p.money), card.x + card.width - 12.0f * s, exY, 11.0f * s, Renderer::kAccent2);

        // 右上任务追踪
        Rectangle qcard{r.width - 284.0f * s, 52.0f * s, 270.0f * s, 150.0f * s};
        r.panel(qcard);
        r.text("当前任务", qcard.x + 12.0f * s, qcard.y + 10.0f * s, 13.0f * s, Renderer::kAccent2);
        float qy = qcard.y + 32.0f * s;
        int shown = 0;
        for (const auto& [id, q] : game.data.quests) {
            const auto& st = game.quests.states[id];
            if (st.status == "locked" || st.status == "claimed") continue;
            std::string title = q.name + (st.status == "ready" ? " · 可领取" : "");
            r.text(r.wrap(title, qcard.width - 24.0f * s, 12.0f * s).empty() ? title : r.wrap(title, qcard.width - 24.0f * s, 12.0f * s)[0], qcard.x + 12.0f * s, qy, 12.0f * s, st.status == "ready" ? Renderer::kGood : Renderer::kText);
            qy += 16.0f * s;
            for (const auto& o : q.objectives) {
                int cur = game.quests.progress(id, o.id);
                std::string line = "· " + o.description + " (" + std::to_string(cur) + "/" + std::to_string(o.required) + ")";
                auto lines = r.wrap(line, qcard.width - 30.0f * s, 11.0f * s);
                for (const auto& l : lines) {
                    r.text(l, qcard.x + 18.0f * s, qy, 11.0f * s, Renderer::kMuted);
                    qy += 14.0f * s;
                }
            }
            qy += 4.0f * s;
            if (++shown >= 2 || qy > qcard.y + qcard.height - 14.0f * s) break;
        }

        // 武器与弹药
        std::string winfo = "武器：" + game.weaponInfo();
        float ww = r.textWidth(winfo, 13.0f * s) + 22.0f * s;
        DrawRectangleRounded({r.width / 2.0f - ww / 2.0f, r.height - 86.0f * s, ww, 26.0f * s}, 0.4f, 6, Color{20, 16, 12, 220});
        r.textCentered(winfo, r.width / 2.0f, r.height - 81.0f * s, 13.0f * s, Renderer::kAccent2);

        // 首领血条
        const EnemyInstance* boss = nullptr;
        for (const auto& e : game.enemies.enemies) {
            if (e.boss && e.aggro && !e.dead) { boss = &e; break; }
        }
        if (boss) {
            float bw2 = 360.0f * s;
            float bx2 = r.width / 2.0f - bw2 / 2.0f;
            float by2 = 48.0f * s;
            DrawRectangleRounded({bx2 - 10.0f * s, by2 - 4.0f * s, bw2 + 20.0f * s, 34.0f * s}, 0.25f, 6, Color{20, 12, 10, 230});
            r.textCentered(boss->name + "  Lv." + std::to_string(boss->level) + "  阶段 " + std::to_string(boss->phase), r.width / 2.0f, by2 - 1.0f * s, 13.0f * s, Color{255, 180, 160, 255});
            r.bar({bx2, by2 + 19.0f * s, bw2, 7.0f * s}, static_cast<float>(boss->hp / std::max(1.0, boss->maxHp)), Color{255, 90, 60, 255});
        }

        // 任务指引文字
        auto comp = game.questCompass();
        if (comp.valid) {
            double dist = std::hypot(comp.x - p.x, comp.y - p.y) / World::TILE;
            std::string txt = "目标：" + comp.label + " · 距离 " + std::to_string(static_cast<int>(dist)) + " 格";
            float cw2 = r.textWidth(txt, 13.0f * s) + 24.0f * s;
            DrawRectangleRounded({r.width / 2.0f - cw2 / 2.0f, 88.0f * s, cw2, 26.0f * s}, 0.5f, 6, Color{20, 16, 12, 215});
            r.textCentered(txt, r.width / 2.0f, 93.0f * s, 13.0f * s, Color{255, 224, 150, 255});
        }

        // 快捷物品栏（1-4）
        float qsW = 78.0f * s, qsH = 30.0f * s, qsGap = 6.0f * s;
        float qsTotal = (qsW + qsGap) * 4.0f - qsGap;
        float qsX = r.width / 2.0f - qsTotal / 2.0f;
        float qsY = r.height - 120.0f * s;
        for (int i = 0; i < 4; ++i) {
            std::string qlabel = std::to_string(i + 1) + " " + game.quickSlotLabel(i);
            if (btn(r, {qsX + i * (qsW + qsGap), qsY, qsW, qsH}, qlabel, true, false, 12.0f * s)) game.quickUse(i);
        }

        // 底部快捷栏
        struct HB { const char* label; const char* panel; };
        HB hb[] = {{"背包 Tab", "inventory"}, {"制作 C", "crafting"}, {"任务 Q", "quests"}, {"故事书 B", "storybook"}, {"地图 M", "map"}, {"农田", "farm"}, {"菜单 Esc", "menu"}};
        float totalW = 0.0f;
        float bw = 92.0f * s, bh = 34.0f * s, gap = 8.0f * s;
        totalW = (bw + gap) * 7.0f - gap;
        float bx = (r.width - totalW) / 2.0f;
        float by = r.height - 52.0f * s;
        for (int i = 0; i < 7; ++i) {
            if (btn(r, {bx + i * (bw + gap), by, bw, bh}, hb[i].label, true, false, 13.0f * s)) {
                if (std::string(hb[i].panel) == "menu") shopOpen = false;
                openPanel(hb[i].panel);
            }
        }
        r.textCentered("WASD 移动 · 左键行走 · 右键/空格 攻击 · Ctrl 闪避 · R 换武器 · E 互动 · F 恢复 · 1-4 快捷物品 · Tab 背包 · C 制作 · Q 任务 · B 故事书 · M 地图 · Esc 菜单", r.width / 2.0f, r.height - 16.0f * s, 11.0f * s, Renderer::kMuted);
        r.text("FPS: " + std::to_string(static_cast<int>(GetFPS())), r.width - 80.0f * s, 12.0f * s, 11.0f * s, Color{168, 154, 134, 160});
        (void)input;
    }

    void drawChip(Renderer& r, float x, float y, const std::string& text, float s) {
        float w = r.textWidth(text, 13.0f * s) + 24.0f * s;
        Rectangle rr{x, y, w, 28.0f * s};
        DrawRectangleRounded(rr, 0.5f, 8, Color{24, 19, 14, 235});
        DrawRectangleRoundedLinesEx(rr, 0.5f, 8, 1.0f, Renderer::kBorder);
        r.textCentered(text, x + w / 2.0f, y + 6.0f * s, 13.0f * s, Renderer::kText);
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
        DrawRectangleRounded(modal, 0.03f, 8, Color{32, 24, 17, 252});
        DrawRectangleRoundedLinesEx(modal, 0.03f, 8, 1.5f, Renderer::kBorder);
        bodyRect = {modal.x + 20.0f, modal.y + 58.0f, modal.width - 40.0f, modal.height - 76.0f};
        r.text(panelTitle(activePanel), modal.x + 22.0f, modal.y + 16.0f, 22.0f * s, Renderer::kAccent2);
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
            DrawRectangleRounded(glyph, 0.2f, 5, Color{61, 47, 32, 255});
            DrawRectangleRoundedLinesEx(glyph, 0.2f, 5, 1.0f, Renderer::kBorder);
            r.textCentered(item.name.substr(0, 3), glyph.x + glyph.width / 2, glyph.y + 12.0f * s, 15.0f * s, Renderer::kAccent2);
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

    void panelMenu(Game& game, Renderer& r, float s, float x, float y, float w) {
        float half = w * 0.46f;
        r.panel({x, y, half, 270.0f * s}, Color{20, 16, 12, 150});
        float ly = y + 12.0f * s;
        r.text("当前进度", x + 12.0f * s, ly, 14.0f * s, Renderer::kAccent2);
        ly += 26.0f * s;
        auto kv = [&](const std::string& k, const std::string& v) {
            r.text(k, x + 12.0f * s, ly, 12.0f * s, Renderer::kMuted);
            r.textRight(v, x + half - 12.0f * s, ly, 12.0f * s, Renderer::kText);
            ly += 20.0f * s;
        };
        const StoryDef* active = game.story.active();
        kv("幸存者", game.player.name + " · Lv." + std::to_string(game.player.level));
        kv("时间", "第 " + std::to_string(game.clock.day()) + " 天 · " + game.clock.format() + " · " + game.clock.season());
        kv("天气", std::string(World::weatherName(game.weather)) + " · " + std::to_string(game.temperature) + "°C");
        kv("世界种子", game.world.seedText);
        kv("当前剧情", active ? active->title : "无");
        kv("音效", game.settings["audio"] ? "开启" : "关闭");
        kv("已击败敌人", std::to_string(game.player.stats.count("kills") ? game.player.stats.at("kills") : 0));

        float bx = x + half + 20.0f * s;
        float bw = w - half - 20.0f * s;
        float by = y;
        float bh = 36.0f * s;
        float gap = 8.0f * s;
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
        if (btn(r, {bx, by, bw, bh}, "音效：" + std::string(game.settings["audio"] ? "开" : "关"), true, false, 13.0f * s)) {
            game.settings["audio"] = !game.settings["audio"];
        }
        by += bh + gap;
        if (btn(r, {bx, by, bw, bh}, "保存并返回标题", true, false, 13.0f * s)) {
            closePanel();
            game.returnToTitle();
        }
    }

    void panelHelp(Game& game, Renderer& r, float s, float x, float y, float w) {
        (void)game;
        std::string text =
            "操作：WASD / 方向键移动（Shift 冲刺）；鼠标左键点击地面自动行走；按住右键或空格朝鼠标方向连续攻击（近战弧光 / 远程弹道）；E 互动（采集、搜索补给箱、交谈、探索、农田、工作台/告示板）；Ctrl 翻滚闪避（带无敌帧，消耗体力）；R 切换武器；F 快捷恢复；1-4 快捷物品；Tab/I 背包；C 制作；Q 任务；B 故事书；M 地图；Esc 菜单。\n\n"
            "战斗：装备近战或远程武器（手枪/霰弹枪/突击步枪/弓，远程消耗弹药）；敌人攻击前有红色前摇与范围预警圈，注意走位躲避；受击后有短暂无敌帧；击败敌人获得经验与掉落，BOSS 分阶段并显示顶部血条。\n\n"
            "玩法循环：探索地点 → 采集资源 → 制作武器/护甲/药品/弹药 → 击败变异生物与 BOSS → 完成任务领取奖励 → 在世界农田地块种植作物 → 在营地休息保存。\n\n"
            "世界：每个存档由种子生成独立地图，柏林噪音决定地形、天气、温度与资源；地形与资源来自 v1.9.1 全部内容（90 件物品、22 种敌人、30 个配方、13 个任务、15 个 NPC、9 种地形、11 种作物、11 种野生动物、16 篇官方故事）。\n\n"
            "特色系统：故事书（官方故事 / 剧情生成器 / 玩家投稿 / MOD 故事）；剧情生成器支持事前生成与实时续写，可调好坏、明暗、丰富度、恐怖元素、适应走向；MOD 为 JSON 数据包，放在 assets/mods/ 导入即用。\n\n"
            "存档：自动存档 + 3 个手动槽位，JSON 格式与手机端完全一致，可互相拷贝读取。";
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
