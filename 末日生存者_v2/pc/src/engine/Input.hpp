#pragma once
#include <cmath>
#include "raylib.h"

// 引擎层：输入系统（PC 键鼠）
class InputSystem {
public:
    bool keyDown(int key) const { return IsKeyDown(key); }
    bool keyPressed(int key) const { return IsKeyPressed(key); }
    bool shift() const { return IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT); }

    Vector2 axis() const {
        float x = 0.0f;
        float y = 0.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) x -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) x += 1.0f;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) y -= 1.0f;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) y += 1.0f;
        if (x != 0.0f && y != 0.0f) {
            x *= 0.7071f;
            y *= 0.7071f;
        }
        return {x, y};
    }

    Vector2 mouse() const { return GetMousePosition(); }
    bool mouseLeftPressed() const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }
    bool mouseRightPressed() const { return IsMouseButtonPressed(MOUSE_BUTTON_RIGHT); }
    bool mouseLeftDown() const { return IsMouseButtonDown(MOUSE_BUTTON_LEFT); }
    float wheel() const { return GetMouseWheelMove(); }
};
