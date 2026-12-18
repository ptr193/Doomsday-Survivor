#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Data.hpp"

// 行为层：任务系统（完整支持 v1 的 15 种目标类型）
struct QuestState {
    std::string status = "locked";  // locked / active / ready / claimed
    std::map<std::string, int> objectives;
};

class QuestSystem {
public:
    const GameData* data = nullptr;
    std::map<std::string, QuestState> states;
    std::set<std::string> metNpcs;

    void init(const GameData& d) {
        data = &d;
        states.clear();
        for (const auto& [id, q] : d.quests) {
            QuestState st;
            st.status = q.prerequisites.empty() ? "active" : "locked";
            for (const auto& o : q.objectives) st.objectives[o.id] = 0;
            states[id] = st;
        }
        // 只默认激活主线/支线/日常/探索/制作等无前置任务；史诗需前置
        for (const auto& [id, q] : d.quests) {
            if (q.category == "epic") states[id].status = "locked";
        }
    }

    bool isActive(const std::string& id) const {
        auto it = states.find(id);
        return it != states.end() && (it->second.status == "active" || it->second.status == "ready");
    }

    bool matchesItem(const QuestObjectiveDef& obj, const std::string& itemId) const {
        if (obj.target == "any" || obj.target == itemId) return true;
        if (!data) return false;
        auto it = data->items.find(itemId);
        if (it == data->items.end()) return false;
        const std::string& type = it->second.type;
        if (obj.target == "materials") return itemId == "materials" || type == "material";
        if (obj.target == "medicine") return itemId == "medicine" || type == "medicine";
        if (obj.target == "food_water") return type == "food" || type == "drink";
        if (obj.target == "weapon") return type == "weapon";
        if (obj.target == "shelter") return itemId == "shelter";
        return false;
    }

    // 返回本次新变为 ready 的任务 id
    std::vector<std::string> handleEvent(const std::string& type, const std::string& target = "", int amount = 1, int meta = 0) {
        std::vector<std::string> readyNow;
        if (!data) return readyNow;
        for (auto& [qid, st] : states) {
            if (st.status != "active") continue;
            auto qit = data->quests.find(qid);
            if (qit == data->quests.end()) continue;
            const QuestDef& q = qit->second;
            bool changed = false;
            for (const auto& obj : q.objectives) {
                if (obj.type != type) continue;
                bool match = false;
                if (type == "collect_items" || type == "craft_item") match = matchesItem(obj, target);
                else if (type == "discover_locations") match = (obj.target == "any") || (obj.target == "safe" && meta >= 7);
                else if (type == "defeat_enemies" || type == "talk_npc" || type == "read_document" ||
                         type == "farm_action" || type == "special_action" || type == "deliver_items" ||
                         type == "explore_location") match = (obj.target == "any" || obj.target == target);
                else if (type == "meet_npcs" || type == "trade" || type == "plant_crops" || type == "harvest_crops" ||
                         type == "complete_quests") match = true;
                else match = (obj.target == "any" || obj.target == target);
                if (!match) continue;
                int& cur = st.objectives[obj.id];
                if (cur < obj.required) {
                    cur = std::min(obj.required, cur + amount);
                    changed = true;
                }
            }
            if (changed) {
                bool allDone = true;
                for (const auto& obj : q.objectives) {
                    if (st.objectives[obj.id] < obj.required) { allDone = false; break; }
                }
                if (allDone) {
                    st.status = "ready";
                    readyNow.push_back(qid);
                }
            }
        }
        return readyNow;
    }

    void unlockAfterClaim(const std::string& claimedId) {
        if (!data) return;
        for (const auto& [id, q] : data->quests) {
            auto& st = states[id];
            if (st.status != "locked") continue;
            bool all = true;
            for (const auto& pre : q.prerequisites) {
                auto pit = states.find(pre);
                if (pit == states.end() || pit->second.status != "claimed") { all = false; break; }
            }
            if (all) st.status = "active";
        }
    }

    bool claim(const std::string& id) {
        auto it = states.find(id);
        if (it == states.end() || it->second.status != "ready") return false;
        it->second.status = "claimed";
        unlockAfterClaim(id);
        return true;
    }

    std::set<std::string> completedIds() const {
        std::set<std::string> out;
        for (const auto& [id, st] : states) if (st.status == "claimed") out.insert(id);
        return out;
    }

    int progress(const std::string& qid, const std::string& oid) const {
        auto it = states.find(qid);
        if (it == states.end()) return 0;
        auto oit = it->second.objectives.find(oid);
        return oit == it->second.objectives.end() ? 0 : oit->second;
    }

    nlohmann::json serialize() const {
        nlohmann::json j = nlohmann::json::object();
        for (const auto& [id, st] : states) {
            nlohmann::json sj;
            sj["status"] = st.status;
            sj["objectives"] = st.objectives;
            j[id] = sj;
        }
        return j;
    }

    void load(const nlohmann::json& j) {
        if (!j.is_object()) return;
        for (auto it = j.begin(); it != j.end(); ++it) {
            if (!states.count(it.key())) continue;
            auto& st = states[it.key()];
            st.status = it.value().value("status", st.status);
            if (it.value().contains("objectives")) {
                for (auto oit = it.value()["objectives"].begin(); oit != it.value()["objectives"].end(); ++oit) {
                    st.objectives[oit.key()] = oit.value().get<int>();
                }
            }
        }
    }
};
