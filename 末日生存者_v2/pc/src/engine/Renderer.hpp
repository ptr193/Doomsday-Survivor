#pragma once
#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>
#include "raylib.h"

// 引擎层：输出系统（Raylib 渲染、摄像机、中文字体、UI 基础绘制）
class Renderer {
public:
    Font font{};
    bool fontLoaded = false;
    int baseFontSize = 32;
    float width = 1280.0f;
    float height = 720.0f;
    float uiScale = 1.0f;
    Vector2 camera{0, 0};
    float zoom = 1.0f;

    // 配色（废土风格）
    static constexpr Color kBg{17, 16, 14, 255};
    static constexpr Color kPanel{22, 20, 17, 240};
    static constexpr Color kPanel2{36, 32, 26, 248};
    static constexpr Color kBorder{168, 146, 112, 85};
    static constexpr Color kText{222, 214, 198, 255};
    static constexpr Color kMuted{150, 141, 124, 255};
    static constexpr Color kAccent{156, 90, 50, 255};
    static constexpr Color kAccent2{201, 154, 74, 255};
    static constexpr Color kGood{134, 158, 100, 255};
    static constexpr Color kDanger{176, 70, 54, 255};
    static constexpr Color kInfo{116, 146, 156, 255};
    static constexpr Color kStory{152, 134, 170, 255};

    void init(int w, int h) {
        width = static_cast<float>(w);
        height = static_cast<float>(h);
        uiScale = std::clamp(std::min(width / 1280.0f, height / 720.0f), 0.75f, 1.5f);
    }

    static void collectCodepoints(const std::string& utf8, std::set<int>& out) {
        size_t i = 0;
        while (i < utf8.size()) {
            unsigned char c = static_cast<unsigned char>(utf8[i]);
            int cp = 0;
            int len = 1;
            if (c < 0x80) {
                cp = c;
                len = 1;
            } else if ((c >> 5) == 0x6 && i + 1 < utf8.size()) {
                cp = ((c & 0x1F) << 6) | (utf8[i + 1] & 0x3F);
                len = 2;
            } else if ((c >> 4) == 0xE && i + 2 < utf8.size()) {
                cp = ((c & 0x0F) << 12) | ((utf8[i + 1] & 0x3F) << 6) | (utf8[i + 2] & 0x3F);
                len = 3;
            } else if ((c >> 3) == 0x1E && i + 3 < utf8.size()) {
                cp = ((c & 0x07) << 18) | ((utf8[i + 1] & 0x3F) << 12) | ((utf8[i + 2] & 0x3F) << 6) | (utf8[i + 3] & 0x3F);
                len = 4;
            } else {
                ++i;
                continue;
            }
            if (cp >= 32) out.insert(cp);
            i += static_cast<size_t>(len);
        }
    }

    bool loadFont(const std::string& path, const std::vector<std::string>& texts) {
        std::set<int> cps;
        for (int c = 32; c <= 126; ++c) cps.insert(c);
        // 常用中文标点与界面字符
        collectCodepoints("，。！？：；、（）【】《》「」…—·×°％", cps);
        for (const auto& t : texts) collectCodepoints(t, cps);
        std::vector<int> list(cps.begin(), cps.end());
        font = LoadFontEx(path.c_str(), baseFontSize, list.data(), static_cast<int>(list.size()));
        if (font.texture.id == 0 || font.glyphCount == 0) {
            font = GetFontDefault();
            fontLoaded = false;
            return false;
        }
        fontLoaded = true;
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        return true;
    }

    void unload() {
        if (fontLoaded) UnloadFont(font);
    }

    void setCamera(float x, float y) {
        camera = {x, y};
    }

    Vector2 screenToWorld(float sx, float sy) const {
        return {sx - width / 2.0f + camera.x, sy - height / 2.0f + camera.y};
    }

    Vector2 worldToScreen(float wx, float wy) const {
        return {wx - camera.x + width / 2.0f, wy - camera.y + height / 2.0f};
    }

    void clear(Color c = kBg) const {
        DrawRectangle(0, 0, static_cast<int>(width), static_cast<int>(height), c);
    }

    void beginWorld() const {
        // Camera2D: offset 为屏幕中心，target 为世界坐标
        BeginMode2D(Camera2D{{width / 2.0f, height / 2.0f}, {camera.x, camera.y}, 0.0f, 1.0f});
    }
    void endWorld() const { EndMode2D(); }

    float textWidth(const std::string& s, float size) const {
        Vector2 m = MeasureTextEx(font, s.c_str(), size, 1.0f);
        return m.x;
    }

    void text(const std::string& s, float x, float y, float size, Color color = kText) const {
        DrawTextEx(font, s.c_str(), {x, y}, size, 1.0f, color);
    }

    void textCentered(const std::string& s, float cx, float y, float size, Color color = kText) const {
        float w = textWidth(s, size);
        DrawTextEx(font, s.c_str(), {cx - w / 2.0f, y}, size, 1.0f, color);
    }

    void textRight(const std::string& s, float rightX, float y, float size, Color color = kText) const {
        float w = textWidth(s, size);
        DrawTextEx(font, s.c_str(), {rightX - w, y}, size, 1.0f, color);
    }

    // 按宽度折行（中文按字符，英文按字符近似）
    std::vector<std::string> wrap(const std::string& s, float maxWidth, float size) const {
        std::vector<std::string> lines;
        std::string cur;
        size_t i = 0;
        while (i < s.size()) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            size_t len = 1;
            if ((c >> 5) == 0x6) len = 2;
            else if ((c >> 4) == 0xE) len = 3;
            else if ((c >> 3) == 0x1E) len = 4;
            std::string ch = s.substr(i, len);
            if (ch == "\n") {
                lines.push_back(cur);
                cur.clear();
                i += len;
                continue;
            }
            if (textWidth(cur + ch, size) > maxWidth && !cur.empty()) {
                lines.push_back(cur);
                cur = ch;
            } else {
                cur += ch;
            }
            i += len;
        }
        if (!cur.empty()) lines.push_back(cur);
        return lines;
    }

    void drawWrapped(const std::string& s, float x, float y, float maxWidth, float size, Color color, float lineHeight = 0.0f) const {
        if (lineHeight <= 0.0f) lineHeight = size * 1.55f;
        auto lines = wrap(s, maxWidth, size);
        for (size_t i = 0; i < lines.size(); ++i) {
            text(lines[i], x, y + static_cast<float>(i) * lineHeight, size, color);
        }
    }

    float wrappedHeight(const std::string& s, float maxWidth, float size, float lineHeight = 0.0f) const {
        if (lineHeight <= 0.0f) lineHeight = size * 1.55f;
        return static_cast<float>(wrap(s, maxWidth, size).size()) * lineHeight;
    }

    void panel(Rectangle r, Color fill = kPanel, Color border = kBorder) const {
        DrawRectangleRounded(r, 0.12f, 6, fill);
        DrawRectangleRoundedLinesEx(r, 0.12f, 6, 1.0f, border);
    }

    void bar(Rectangle r, float ratio, Color color) const {
        ratio = std::clamp(ratio, 0.0f, 1.0f);
        DrawRectangleRounded(r, 0.5f, 6, Color{0, 0, 0, 120});
        if (ratio > 0.0f) {
            Rectangle fill{r.x, r.y, std::max(r.height, r.width * ratio), r.height};
            DrawRectangleRounded(fill, 0.5f, 6, color);
        }
    }

    bool button(Rectangle r, const std::string& label, bool enabled = true, bool primary = false, float fontSize = 18.0f) const {
        Vector2 m = GetMousePosition();
        bool hover = enabled && CheckCollisionPointRec(m, r);
        Color fill = primary ? (hover ? Color{176, 104, 58, 250} : Color{148, 86, 48, 245}) : (hover ? kPanel2 : Color{24, 22, 19, 232});
        Color border = primary ? Color{210, 166, 92, 200} : (hover ? Color{190, 164, 120, 140} : kBorder);
        Color textColor = primary ? Color{236, 226, 208, 255} : (enabled ? kText : kMuted);
        DrawRectangleRounded(r, 0.10f, 5, fill);
        DrawRectangleRoundedLinesEx(r, 0.10f, 5, 1.0f, border);
        float tw = textWidth(label, fontSize);
        text(label, r.x + (r.width - tw) / 2.0f, r.y + (r.height - fontSize) / 2.0f - 1.0f, fontSize, textColor);
        return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    }
};
