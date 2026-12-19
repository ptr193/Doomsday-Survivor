#pragma once
#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Data.hpp"
#include "Perlin.hpp"

// 行为层：农业系统（11 种作物 / 农田地块）
struct FarmPlot {
    int id = 0;
    std::string locationId;
    std::string cropId;
    int stage = 0;
    int daysInStage = 0;
    bool watered = false;
    int weeds = 0;
};

class FarmingSystem {
public:
    std::vector<FarmPlot> plots;
    int nextId = 1;
    uint32_t rng = 4242;

    void reset() {
        plots.clear();
        nextId = 1;
    }

    // 在世界中的农田地点预置空地块，玩家可直接走到地块旁按互动种植
    void seedEmptyPlots(const std::vector<std::string>& locationIds) {
        for (const auto& loc : locationIds) {
            for (int i = 0; i < 3; ++i) {
                FarmPlot p;
                p.id = nextId++;
                p.locationId = loc;
                p.cropId.clear();
                p.watered = false;
                plots.push_back(p);
            }
        }
    }

    bool plantAtPlot(int plotId, const std::string& cropId, const GameData& data) {
        if (!data.crops.count(cropId)) return false;
        for (auto& p : plots) {
            if (p.id != plotId) continue;
            if (!p.cropId.empty()) return false;
            p.cropId = cropId;
            p.stage = 0;
            p.daysInStage = 0;
            p.watered = true;
            p.weeds = 0;
            return true;
        }
        return false;
    }

    FarmPlot* plant(const std::string& cropId, const std::string& locationId, const GameData& data) {
        if (!data.crops.count(cropId)) return nullptr;
        FarmPlot p;
        p.id = nextId++;
        p.locationId = locationId;
        p.cropId = cropId;
        p.stage = 0;
        p.daysInStage = 0;
        p.watered = true;
        p.weeds = 0;
        plots.push_back(p);
        return &plots.back();
    }

    bool water(int plotId) {
        for (auto& p : plots) {
            if (p.id == plotId) {
                p.watered = true;
                return true;
            }
        }
        return false;
    }

    bool removeWeeds(int plotId) {
        for (auto& p : plots) {
            if (p.id == plotId && p.weeds > 0) {
                p.weeds--;
                return true;
            }
        }
        return false;
    }

    void advanceDay(const GameData& data) {
        for (auto& p : plots) {
            if (p.cropId.empty()) continue;
            if (!p.watered) {
                p.watered = false;
                continue;
            }
            p.daysInStage++;
            auto it = data.crops.find(p.cropId);
            int need = it != data.crops.end() ? std::max(1, it->second.growth_days_per_stage) : 10;
            if (p.daysInStage >= need) {
                p.daysInStage = 0;
                p.stage++;
            }
            p.watered = false;
            if (noise::rand01(rng) < 0.25) p.weeds++;
        }
    }

    bool canHarvest(int plotId, const GameData& data) const {
        for (const auto& p : plots) {
            if (p.id != plotId) continue;
            if (p.cropId.empty()) return false;
            auto it = data.crops.find(p.cropId);
            if (it == data.crops.end()) return false;
            return p.stage >= it->second.growth_stages;
        }
        return false;
    }

    struct HarvestResult {
        bool ok = false;
        std::string cropId;
        int exp = 0;
        std::map<std::string, int> items;
    };

    HarvestResult harvest(int plotId, const GameData& data) {
        HarvestResult res;
        for (size_t i = 0; i < plots.size(); ++i) {
            if (plots[i].id != plotId) continue;
            if (plots[i].cropId.empty()) return res;
            auto it = data.crops.find(plots[i].cropId);
            if (it == data.crops.end()) return res;
            const CropDef& c = it->second;
            if (plots[i].stage < c.growth_stages) return res;
            res.ok = true;
            res.cropId = c.id;
            res.exp = c.exp_reward;
            int yMin = c.yield_amount.size() > 0 ? c.yield_amount[0] : 1;
            int yMax = c.yield_amount.size() > 1 ? c.yield_amount[1] : yMin;
            int y = yMin + static_cast<int>(noise::rand01(rng) * (yMax - yMin + 1));
            res.items[c.harvest_product] += std::max(1, y);
            for (const auto& [prod, range] : c.special_products) {
                int mn = range.size() > 0 ? range[0] : 0;
                int mx = range.size() > 1 ? range[1] : mn;
                int cnt = mn + static_cast<int>(noise::rand01(rng) * (mx - mn + 1));
                if (cnt > 0) res.items[prod] += cnt;
            }
            plots.erase(plots.begin() + static_cast<long>(i));
            return res;
        }
        return res;
    }

    nlohmann::json serialize() const {
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& p : plots) {
            arr.push_back({{"id", p.id}, {"locationId", p.locationId}, {"cropId", p.cropId}, {"stage", p.stage},
                           {"daysInStage", p.daysInStage}, {"watered", p.watered}, {"weeds", p.weeds}});
        }
        return arr;
    }

    void load(const nlohmann::json& j) {
        plots.clear();
        if (!j.is_array()) return;
        for (const auto& p : j) {
            FarmPlot plot;
            plot.id = p.value("id", nextId++);
            plot.locationId = p.value("locationId", "");
            plot.cropId = p.value("cropId", "");
            plot.stage = p.value("stage", 0);
            plot.daysInStage = p.value("daysInStage", 0);
            plot.watered = p.value("watered", false);
            plot.weeds = p.value("weeds", 0);
            plots.push_back(plot);
            nextId = std::max(nextId, plot.id + 1);
        }
    }
};
