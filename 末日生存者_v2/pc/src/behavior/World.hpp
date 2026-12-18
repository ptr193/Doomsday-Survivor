#pragma once
#include <cmath>
#include <ctime>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Data.hpp"
#include "Perlin.hpp"

// 行为层：世界系统（种子、地形、地标、资源点、天气、季节）
struct ResourceNode {
    bool exists = false;
    std::string itemId;
    std::string visual;  // tree / rock / plant / crate / water / rubble
    int tx = 0, ty = 0;
    double x = 0.0, y = 0.0;
    int count = 1;
};

class World {
public:
    static constexpr double TILE = 64.0;
    static constexpr double WORLD_W = 2400.0;
    static constexpr double WORLD_H = 2400.0;
    static constexpr double LOC_SCALE = 3.0;
    static constexpr double INTERACT_RADIUS = 92.0;

    std::string seedText;
    uint32_t seed = 1;
    noise::PerlinNoise2D elevationNoise;
    noise::PerlinNoise2D moistureNoise;
    noise::PerlinNoise2D ruinNoise;
    noise::PerlinNoise2D weatherNoise;
    std::map<std::string, LocationDef> locations;
    std::set<std::string> discovered;
    std::set<std::string> explored;
    std::set<std::string> harvested;
    std::string weather = "clear";
    int temperature = 18;

    World() : elevationNoise(1), moistureNoise(2), ruinNoise(3), weatherNoise(4) {}

    void init(const std::string& seedInput, const GameData& data) {
        seedText = seedInput.empty() ? std::to_string(static_cast<long long>(time(nullptr)) % 1000000000LL) : seedInput;
        seed = noise::hashString(seedText);
        elevationNoise = noise::PerlinNoise2D(seed);
        moistureNoise = noise::PerlinNoise2D(seed ^ 0x9e3779b9u);
        ruinNoise = noise::PerlinNoise2D(seed ^ 0x85ebca6bu);
        weatherNoise = noise::PerlinNoise2D(seed ^ 0xc2b2ae35u);
        locations = data.locations;
        discovered.clear();
        explored.clear();
        harvested.clear();
        for (const auto& [id, loc] : locations) {
            if (loc.discovered) discovered.insert(id);
        }
        if (discovered.empty() && locations.count("starting_area")) discovered.insert("starting_area");
    }

    double elevation(int tx, int ty) const {
        return noise::noise01(elevationNoise.fbm(tx * 0.032, ty * 0.032, 4));
    }
    double moisture(int tx, int ty) const {
        return noise::noise01(moistureNoise.fbm(tx * 0.05, ty * 0.05, 3));
    }

    std::string terrainAt(double x, double y, const GameData& data) const {
        // 地标附近使用地标地形
        const LocationDef* near = nearestLocation(x, y, 130.0);
        if (near && data.terrains.count(near->terrain)) return near->terrain;
        int tx = static_cast<int>(std::floor(x / TILE));
        int ty = static_cast<int>(std::floor(y / TILE));
        double e = elevation(tx, ty);
        double m = moisture(tx, ty);
        double r = noise::noise01(ruinNoise.fbm(tx * 0.07, ty * 0.07, 2));
        std::string t = "plain";
        if (e < 0.30) t = "river";
        else if (e < 0.35) t = "coast";
        else if (e > 0.74) t = "mountain";
        else if (m > 0.66) t = "swamp";
        else if (m > 0.53) t = "forest";
        else if (r > 0.64) t = "urban";
        else if (r > 0.56 && e > 0.55) t = "wasteland";
        else if (ty < 12) t = "tundra";
        if (!data.terrains.count(t)) t = "plain";
        return t;
    }

    const LocationDef* nearestLocation(double x, double y, double maxDist = 1e9) const {
        const LocationDef* best = nullptr;
        double bestD = maxDist;
        for (const auto& [id, loc] : locations) {
            double lx = loc.x * LOC_SCALE;
            double ly = loc.y * LOC_SCALE;
            double d = std::hypot(lx - x, ly - y);
            if (d <= bestD) {
                bestD = d;
                best = &loc;
            }
        }
        return best;
    }

    LocationDef* locationMut(const std::string& id) {
        auto it = locations.find(id);
        return it == locations.end() ? nullptr : &it->second;
    }

    ResourceNode nodeAt(int tx, int ty, const GameData& data) const {
        ResourceNode node;
        if (tx < 0 || ty < 0 || tx * TILE >= WORLD_W || ty * TILE >= WORLD_H) return node;
        std::string key = std::to_string(tx) + "," + std::to_string(ty);
        if (harvested.count(key)) return node;
        double cx = tx * TILE + TILE / 2.0;
        double cy = ty * TILE + TILE / 2.0;
        std::string terrain = terrainAt(cx, cy, data);
        auto tit = data.terrains.find(terrain);
        if (tit == data.terrains.end() || tit->second.resources.empty()) return node;
        double roll = noise::hash2D(tx, ty, seed);
        if (roll > 0.22) return node;
        double sum = 0.0;
        for (const auto& [k, w] : tit->second.resources) sum += w;
        if (sum <= 0.0) return node;
        double pick = noise::hash2D(tx + 31, ty - 17, seed) * sum;
        std::string chosen;
        for (const auto& [k, w] : tit->second.resources) {
            chosen = k;
            if (pick < w) break;
            pick -= w;
        }
        if (!data.items.count(chosen)) return node;
        node.exists = true;
        node.itemId = chosen;
        node.tx = tx;
        node.ty = ty;
        node.x = cx;
        node.y = cy;
        node.count = 1 + static_cast<int>(noise::hash2D(tx + 7, ty + 13, seed) * 2.99);
        node.visual = visualFor(chosen);
        return node;
    }

    static std::string visualFor(const std::string& item) {
        if (item == "wood" || item == "frost_pelt" || item == "animal_hide") return "tree";
        if (item == "stone" || item == "metal" || item == "rare_minerals" || item == "charcoal" || item == "peat_brick") return "rock";
        if (item == "water" || item == "kelp_strip") return "water";
        if (item == "food" || item == "medicine" || item == "rare_herbs" || item == "seeds") return "plant";
        return "crate";
    }

    ResourceNode harvestAt(int tx, int ty, const GameData& data) {
        ResourceNode node = nodeAt(tx, ty, data);
        if (!node.exists) return node;
        harvested.insert(std::to_string(tx) + "," + std::to_string(ty));
        return node;
    }

    void resetHarvested() { harvested.clear(); }

    static const char* weatherName(const std::string& w) {
        if (w == "rain") return "酸雨";
        if (w == "snow") return "暴雪";
        if (w == "radstorm") return "辐射风暴";
        if (w == "fog") return "浓雾";
        return "晴朗";
    }

    std::string weatherAt(int day, int hour) const {
        double n = noise::noise01(weatherNoise.fbm(day * 0.37 + hour * 0.02, (seed % 97) * 0.01, 2));
        if (n > 0.78) return (hour < 6 || hour >= 20) ? "snow" : "radstorm";
        if (n > 0.62) return "rain";
        if (n > 0.52) return "fog";
        return "clear";
    }

    int temperatureAt(int day, int hour, const std::string& w) const {
        int season = ((day - 1) / 3) % 4;
        static const int base[4] = {18, 31, 13, -3};
        double daily = std::sin(((hour - 9) / 24.0) * 6.2831853) * 5.0;
        double mod = (w == "rain") ? -3 : (w == "snow") ? -8 : (w == "radstorm") ? 2 : (w == "fog") ? -2 : 0;
        return static_cast<int>(std::round(base[season] + daily + mod));
    }

    nlohmann::json serialize() const {
        nlohmann::json j;
        j["seed"] = seedText;
        j["harvested"] = nlohmann::json::array();
        for (const auto& h : harvested) j["harvested"].push_back(h);
        j["discovered"] = nlohmann::json::array();
        for (const auto& d : discovered) j["discovered"].push_back(d);
        j["explored"] = nlohmann::json::array();
        for (const auto& e : explored) j["explored"].push_back(e);
        return j;
    }

    void load(const nlohmann::json& j, const GameData& data) {
        init(j.value("seed", ""), data);
        if (j.contains("harvested")) for (const auto& h : j["harvested"]) if (h.is_string()) harvested.insert(h.get<std::string>());
        discovered.clear();
        if (j.contains("discovered")) for (const auto& d : j["discovered"]) if (d.is_string()) discovered.insert(d.get<std::string>());
        if (discovered.empty()) discovered.insert("starting_area");
        explored.clear();
        if (j.contains("explored")) for (const auto& e : j["explored"]) if (e.is_string()) explored.insert(e.get<std::string>());
    }
};
