#pragma once
#include <map>
#include <string>
#include <vector>
#include "raylib.h"

// 资源层：素材管理接口
class AssetManager {
public:
    struct Entry {
        std::string path;
        bool loaded = false;
        Texture2D tex{};
    };

    std::string root = "assets/";
    std::map<std::string, Entry> entries;

    void registerImage(const std::string& key, const std::string& relPath) {
        entries[key] = Entry{root + relPath, false, {}};
    }

    void loadAll() {
        for (auto& [key, e] : entries) {
            if (FileExists(e.path.c_str())) {
                e.tex = LoadTexture(e.path.c_str());
                e.loaded = e.tex.id != 0;
                if (e.loaded) SetTextureFilter(e.tex, TEXTURE_FILTER_BILINEAR);
            }
        }
    }

    bool has(const std::string& key) const {
        auto it = entries.find(key);
        return it != entries.end() && it->second.loaded;
    }

    Texture2D* texture(const std::string& key) {
        auto it = entries.find(key);
        if (it == entries.end() || !it->second.loaded) return nullptr;
        return &it->second.tex;
    }

    void unloadAll() {
        for (auto& [key, e] : entries) {
            if (e.loaded) UnloadTexture(e.tex);
            e.loaded = false;
        }
    }

    void registerDefaults() {
        registerImage("title_bg", "images/title_bg.jpg");
        registerImage("title_bg_v2", "images/title_bg_v2.jpg");
        registerImage("ui_panel_tex", "images/ui_panel_tex.jpg");
        registerImage("terrain_grass", "images/terrain_grass.jpg");
        registerImage("terrain_ruins", "images/terrain_ruins.jpg");
        registerImage("terrain_water", "images/terrain_water.jpg");
        registerImage("player_portrait", "images/player_portrait.jpg");
        registerImage("enemy_mutant", "images/enemy_mutant.jpg");
        registerImage("npc_merchant", "images/npc_merchant.jpg");
        registerImage("camp_shelter", "images/camp_shelter.jpg");
        registerImage("storybook_cover", "images/storybook_cover.jpg");
    }
};
