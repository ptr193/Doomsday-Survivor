#pragma once
#include <algorithm>
#include <ctime>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Data.hpp"
#include "Perlin.hpp"

// 行为层：故事书系统 + 剧情生成器 + 对话机（本地算法，按设定笔记实现）
struct StoryParams {
    std::string mode = "pre";        // pre 事前生成型 / live 实时续写型
    int goodness = 50;               // 好坏程度
    int brightness = 50;             // 明暗程度
    int richness = 50;               // 内容丰富度
    std::string horror = "none";     // none / partial / full
    int coherence = 50;              // 适应走向

    nlohmann::json toJson() const {
        return nlohmann::json{{"mode", mode}, {"goodness", goodness}, {"brightness", brightness},
                              {"richness", richness}, {"horror", horror}, {"coherence", coherence}};
    }
    static StoryParams fromJson(const nlohmann::json& j) {
        StoryParams p;
        if (!j.is_object()) return p;
        p.mode = j.value("mode", p.mode);
        p.goodness = j.value("goodness", p.goodness);
        p.brightness = j.value("brightness", p.brightness);
        p.richness = j.value("richness", p.richness);
        p.horror = j.value("horror", p.horror);
        p.coherence = j.value("coherence", p.coherence);
        return p;
    }
};

class StoryGenerator {
public:
    static StoryParams randomParams(uint32_t seed) {
        uint32_t st = seed ? seed : 1;
        StoryParams p;
        p.mode = noise::rand01(st) < 0.5 ? "pre" : "live";
        p.goodness = static_cast<int>(noise::rand01(st) * 101);
        p.brightness = static_cast<int>(noise::rand01(st) * 101);
        p.richness = static_cast<int>(noise::rand01(st) * 101);
        p.coherence = static_cast<int>(noise::rand01(st) * 101);
        double hr = noise::rand01(st);
        p.horror = hr < 0.3 ? "none" : (hr < 0.75 ? "partial" : "full");
        return p;
    }

    static std::string pick(uint32_t& st, const std::vector<std::string>& arr) {
        if (arr.empty()) return "";
        return arr[static_cast<size_t>(noise::rand01(st) * arr.size()) % arr.size()];
    }

    static std::string toneOf(int brightness) {
        if (brightness >= 60) return "bright";
        if (brightness <= 35) return "dark";
        return "neutral";
    }

    static StoryDef generate(const StoryParams& p, const std::string& seedText) {
        std::string key = seedText + "|" + p.toJson().dump();
        uint32_t seed = noise::hashString(key);
        uint32_t st = seed;
        std::vector<std::string> pre = {"残阳", "锈蚀", "灰烬", "寒潮", "寂静", "血色", "荒原", "长夜", "裂隙", "余烬"};
        std::vector<std::string> suf = {"之下", "回声", "来客", "之门", "的灯", "纪事", "尽头", "余温", "契约", "微光"};
        StoryDef s;
        s.id = "gen_" + std::to_string(seed);
        s.title = pick(st, pre) + pick(st, suf);
        s.author = "剧情生成器";
        s.category = "生成剧情";
        s.official = false;
        s.generated = true;
        s.params = p.toJson();
        s.finished = (p.mode == "pre");

        std::string tone = toneOf(p.brightness);
        std::vector<std::string> openBright = {
            "灾难后的第一天，阳光穿过灰云落在营地帐篷上。幸存者们相信，只要火堆不灭，日子总能继续。",
            "清晨的空气里带着草木味。你醒来时，营地外传来久违的鸟鸣，仿佛旧世界只是做了一场很长的梦。"};
        std::vector<std::string> openNeutral = {
            "灾难后的第一天，风里混着铁锈和尘土的味道。你整理好背包，准备继续向外探索。",
            "营地外的荒原一望无际。你听见远处有金属摩擦的声音，说不清是风，还是别的什么。"};
        std::vector<std::string> openDark = {
            "天空像一块凝固的血。你在潮湿的帐篷里醒来，昨夜又有东西绕着营地转了一整圈。",
            "净水只剩半瓶，火堆几乎熄灭。你握着武器，听见自己的心跳。"};
        std::vector<std::string> developments = {
            "你在废墟里找到一张被雨水泡烂的地图，上面用红笔圈出了研究所的位置。",
            "一名流浪商人告诉你，最近变异兽的活动范围正在扩大。",
            "夜里，营地的警报器突然响了两声，又归于沉寂。",
            "你发现了一串不属于营地的脚印，它们一直延伸到河边。",
            "一段断断续续的广播从旧收音机里传出，提到了「黎明守卫」。"};
        std::vector<std::string> climaxHigh = {
            "你顺着线索找到了研究所入口。门后传来低沉的咆哮，红色的应急灯一闪一灭。",
            "灰烬高地上，辐射结晶在暮色里泛着冷光。你意识到，真相就埋在那片发光的土地下面。"};
        std::vector<std::string> climaxMid = {
            "你在研究所外遭遇了一群变异兽。它们围成半圈，眼睛在黑暗里发亮。",
            "风暴来临时，你终于看清了地图背面的字迹：不要相信任何人。"};
        std::vector<std::string> climaxLow = {
            "你追着一只变异兽跑了三条街，最后发现它只是想偷你的罐头。",
            "地图上的研究所变成了一家还亮着灯的便利店，店员是一只会说话的鹅。你决定先买瓶水。"};
        std::vector<std::string> endingBright = {
            "你把找到的资料带回营地。篝火旁，人们第一次露出了笑容。",
            "虽然末日没有结束，但营地的灯又亮了一整夜。你相信明天会更好。"};
        std::vector<std::string> endingNeutral = {
            "你带着满身尘土回到营地，把今天的事记在日记本上。生存，就是不断重复这一切。",
            "风停了。你坐在营地门口，望着远处的废墟，等待下一个黎明。"};
        std::vector<std::string> endingDark = {
            "你回到营地时，火堆已经熄灭。帐篷里空无一人的，只剩地上拖拽的痕迹。",
            "你逃回了营地，却不敢把看到的东西告诉任何人。夜色像水一样漫过帐篷。"};
        std::vector<std::string> horrorLines = {
            "墙壁的缝隙里传来指甲刮擦的声音，一下，又一下。",
            "你总觉得有什么东西在暗处注视着你，可每次回头，只有自己的影子。",
            "镜子里的人比你慢了半拍才抬起头。",
            "远处有人在叫你的名字，用你已经死去亲人的声音。"};
        std::vector<std::string> absurdLines = {
            "一只戴着防毒面具的浣熊从垃圾桶里探出头，向你推销它的二手车。",
            "天空突然下起了罐头，你接住了其中三罐，标签上写着「灾前特供」。",
            "你遇到一位自称时间旅行者的老人，他坚持认为灾难其实还没开始。",
            "广播里开始播放一段欢快的儿歌，所有变异兽都跟着跳起了舞。"};

        std::vector<std::string> openings = tone == "bright" ? openBright : (tone == "dark" ? openDark : openNeutral);
        std::vector<std::string> endings = p.goodness >= 60 ? endingBright : (p.goodness <= 35 ? endingDark : endingNeutral);
        std::vector<std::string> climaxes = p.coherence >= 60 ? climaxHigh : (p.coherence >= 35 ? climaxMid : climaxLow);

        auto addChapter = [&](const std::string& title, const std::string& text) {
            s.paragraphs.push_back(text);
            s.chapterTitles.push_back(title);
        };
        addChapter("开端", pick(st, openings));
        addChapter("发展", pick(st, developments));
        if (p.richness >= 55) addChapter("支线", pick(st, developments));
        if (p.horror != "none") addChapter("异响", pick(st, horrorLines));
        if (p.coherence < 35) addChapter("荒诞", pick(st, absurdLines));
        addChapter("高潮", pick(st, climaxes));
        if (p.mode == "pre") {
            addChapter("结局", pick(st, endings));
            s.finished = true;
        } else {
            s.finished = false;
        }
        rebuildContent(s);
        return s;
    }

    static void rebuildContent(StoryDef& s) {
        s.content.clear();
        for (size_t i = 0; i < s.paragraphs.size(); ++i) {
            std::string title = i < s.chapterTitles.size() ? s.chapterTitles[i] : "章节";
            s.content += "【" + title + "】\n" + s.paragraphs[i] + "\n\n";
        }
        s.summary = s.paragraphs.empty() ? "" : noise::utf8Truncate(s.paragraphs[0], 40);
    }

    static bool continueStory(StoryDef& s) {
        if (!s.generated || s.finished) return false;
        uint32_t st = static_cast<uint32_t>(noise::hashString(s.id)) + static_cast<uint32_t>(s.paragraphs.size() * 7919);
        StoryParams p = StoryParams::fromJson(s.params);
        std::vector<std::string> developments = {
            "你在废墟里找到一张被雨水泡烂的地图，上面用红笔圈出了研究所的位置。",
            "一名流浪商人告诉你，最近变异兽的活动范围正在扩大。",
            "夜里，营地的警报器突然响了两声，又归于沉寂。",
            "你发现了一串不属于营地的脚印，它们一直延伸到河边。"};
        std::vector<std::string> endingsBright = {
            "你把找到的资料带回营地。篝火旁，人们第一次露出了笑容。",
            "虽然末日没有结束，但营地的灯又亮了一整夜。你相信明天会更好。"};
        std::vector<std::string> endingsNeutral = {
            "你带着满身尘土回到营地，把今天的事记在日记本上。生存，就是不断重复这一切。",
            "风停了。你坐在营地门口，望着远处的废墟，等待下一个黎明。"};
        std::vector<std::string> endingsDark = {
            "你回到营地时，火堆已经熄灭。帐篷里空无一人的，只剩地上拖拽的痕迹。",
            "你逃回了营地，却不敢把看到的东西告诉任何人。夜色像水一样漫过帐篷。"};
        if (s.paragraphs.size() >= 6) {
            auto endings = p.goodness >= 60 ? endingsBright : (p.goodness <= 35 ? endingsDark : endingsNeutral);
            s.paragraphs.push_back(pick(st, endings));
            s.chapterTitles.push_back("结局");
            s.finished = true;
        } else {
            s.paragraphs.push_back(pick(st, developments));
            s.chapterTitles.push_back(s.paragraphs.size() % 2 == 0 ? "转折" : "追逐");
        }
        rebuildContent(s);
        return true;
    }
};

class StorySystem {
public:
    std::vector<StoryDef> official;
    std::vector<StoryDef> modStories;
    std::vector<StoryDef> generated;
    std::vector<StoryDef> submissions;
    std::set<std::string> unlocked;
    std::set<std::string> read;
    std::string activeStoryId;

    void init(const GameData& data) {
        official.clear();
        for (const auto& [id, s] : data.stories) official.push_back(s);
        unlocked = data.defaultStories;
        if (!official.empty() && activeStoryId.empty()) activeStoryId = official.front().id;
        for (const auto& s : official) {
            if (unlocked.count(s.id)) read.insert(s.id);
        }
    }

    const StoryDef* find(const std::string& id) const {
        for (const auto& s : official) if (s.id == id) return &s;
        for (const auto& s : modStories) if (s.id == id) return &s;
        for (const auto& s : generated) if (s.id == id) return &s;
        for (const auto& s : submissions) if (s.id == id) return &s;
        return nullptr;
    }

    std::vector<const StoryDef*> all() const {
        std::vector<const StoryDef*> out;
        for (const auto& s : official) out.push_back(&s);
        for (const auto& s : modStories) out.push_back(&s);
        for (const auto& s : generated) out.push_back(&s);
        for (const auto& s : submissions) out.push_back(&s);
        return out;
    }

    StoryDef* active() {
        for (auto& s : official) if (s.id == activeStoryId) return &s;
        for (auto& s : modStories) if (s.id == activeStoryId) return &s;
        for (auto& s : generated) if (s.id == activeStoryId) return &s;
        for (auto& s : submissions) if (s.id == activeStoryId) return &s;
        return nullptr;
    }

    void addGenerated(const StoryDef& s) {
        for (auto& g : generated) {
            if (g.id == s.id) { g = s; return; }
        }
        generated.push_back(s);
    }

    StoryDef* generateNew(const StoryParams& params, const std::string& seedText) {
        StoryDef s = StoryGenerator::generate(params, seedText);
        addGenerated(s);
        activeStoryId = s.id;
        return &generated.back();
    }

    bool continueActive() {
        for (auto& g : generated) {
            if (g.id == activeStoryId) return StoryGenerator::continueStory(g);
        }
        return false;
    }

    bool publishSubmission(const std::string& title, const std::string& author, const std::string& content, StoryDef* out = nullptr) {
        std::string t = title, c = content;
        // 去除首尾空白
        auto trim = [](std::string& v) {
            while (!v.empty() && (v.front() == ' ' || v.front() == '\n' || v.front() == '\r')) v.erase(v.begin());
            while (!v.empty() && (v.back() == ' ' || v.back() == '\n' || v.back() == '\r')) v.pop_back();
        };
        trim(t);
        trim(c);
        if (t.empty() || c.size() < 10) return false;
        StoryDef s;
        s.id = "sub_" + std::to_string(static_cast<long long>(time(nullptr)));
        s.title = noise::utf8Truncate(t, 40);
        s.author = author.empty() ? "匿名幸存者" : author;
        s.category = "玩家投稿";
        s.official = false;
        s.generated = false;
        s.finished = true;
        s.status = "已收录 · 创作基金 +1";
        s.content = c;
        // 按换行分段
        std::string cur;
        for (char ch : c) {
            if (ch == '\n') {
                if (!cur.empty()) { s.paragraphs.push_back(cur); cur.clear(); }
            } else cur += ch;
        }
        if (!cur.empty()) s.paragraphs.push_back(cur);
        s.summary = noise::utf8Truncate(c, 40);
        submissions.push_back(s);
        if (out) *out = s;
        return true;
    }

    // 解锁规则（来自 v1 story_reader.py）
    std::vector<std::string> checkUnlocks(const std::set<std::string>& discoveredLocations,
                                          const std::set<std::string>& completedQuests,
                                          int dayCount, int farmlands, const std::string& currentLocation) {
        struct Rule { std::vector<std::string> locations; int dayMin = 0; std::vector<std::string> quests; int farmMin = 0; };
        std::map<std::string, Rule> rules;
        rules["guide_01"] = {{}, 0, {}, 1};
        rules["location_01"] = {{"old_road", "trading_post", "survivor_camp"}, 0, {}, 0};
        rules["location_02"] = {{"ancient_ruins"}, 0, {}, 0};
        rules["location_03"] = {{"abandoned_farm", "farmhouse", "south_plains"}, 0, {}, 0};
        rules["character_01"] = {{"survivor_camp"}, 0, {}, 0};
        rules["character_02"] = {{"research_lab"}, 0, {}, 0};
        rules["origin_01"] = {{"research_lab"}, 0, {}, 0};
        rules["origin_02"] = {{"trading_post", "old_road"}, 0, {}, 0};
        rules["origin_03"] = {{}, 5, {}, 0};
        rules["mystery_01"] = {{"deep_forest", "north_forest"}, 0, {}, 0};
        rules["red_dawn_01"] = {{}, 0, {"epic_01"}, 0};
        rules["epic_whisper"] = {{}, 8, {"epic_01"}, 0};
        std::vector<std::string> newly;
        for (const auto& [sid, r] : rules) {
            if (unlocked.count(sid)) continue;
            const StoryDef* s = find(sid);
            if (!s) continue;
            bool ok = true;
            if (!r.locations.empty()) {
                bool hit = std::find(r.locations.begin(), r.locations.end(), currentLocation) != r.locations.end();
                for (const auto& l : r.locations) if (discoveredLocations.count(l)) hit = true;
                ok = ok && hit;
            }
            if (r.dayMin > 0) ok = ok && dayCount >= r.dayMin;
            if (!r.quests.empty()) {
                for (const auto& q : r.quests) if (!completedQuests.count(q)) ok = false;
            }
            if (r.farmMin > 0) ok = ok && farmlands >= r.farmMin;
            if (ok) {
                unlocked.insert(sid);
                newly.push_back(s->title);
            }
        }
        return newly;
    }

    void markRead(const std::string& id) {
        unlocked.insert(id);
        read.insert(id);
    }

    nlohmann::json serializeLibrary() const {
        nlohmann::json j;
        j["generated"] = nlohmann::json::array();
        for (const auto& g : generated) {
            nlohmann::json sj;
            sj["id"] = g.id; sj["title"] = g.title; sj["author"] = g.author; sj["category"] = g.category;
            sj["summary"] = g.summary; sj["content"] = g.content; sj["paragraphs"] = g.paragraphs;
            sj["chapterTitles"] = g.chapterTitles; sj["params"] = g.params; sj["finished"] = g.finished;
            j["generated"].push_back(sj);
        }
        j["submissions"] = nlohmann::json::array();
        for (const auto& s : submissions) {
            nlohmann::json sj;
            sj["id"] = s.id; sj["title"] = s.title; sj["author"] = s.author; sj["category"] = s.category;
            sj["summary"] = s.summary; sj["content"] = s.content; sj["paragraphs"] = s.paragraphs;
            sj["status"] = s.status;
            j["submissions"].push_back(sj);
        }
        return j;
    }

    void loadLibrary(const nlohmann::json& j) {
        generated.clear();
        submissions.clear();
        if (!j.is_object()) return;
        auto parse = [](const nlohmann::json& sj, bool gen) {
            StoryDef s;
            s.id = sj.value("id", ""); s.title = sj.value("title", ""); s.author = sj.value("author", "");
            s.category = sj.value("category", gen ? "生成剧情" : "玩家投稿");
            s.summary = sj.value("summary", ""); s.content = sj.value("content", "");
            s.official = false; s.generated = gen;
            s.finished = sj.value("finished", true);
            s.status = sj.value("status", "");
            if (sj.contains("params")) s.params = sj["params"];
            if (sj.contains("paragraphs")) for (const auto& p : sj["paragraphs"]) if (p.is_string()) s.paragraphs.push_back(p.get<std::string>());
            if (sj.contains("chapterTitles")) for (const auto& p : sj["chapterTitles"]) if (p.is_string()) s.chapterTitles.push_back(p.get<std::string>());
            return s;
        };
        if (j.contains("generated")) for (const auto& sj : j["generated"]) generated.push_back(parse(sj, true));
        if (j.contains("submissions")) for (const auto& sj : j["submissions"]) submissions.push_back(parse(sj, false));
    }

    // 对话机：本地规则，按 NPC 人设 + 记忆生成回应
    static std::string npcReply(const NpcDef& npc, const std::string& topic, const std::vector<std::string>& memory,
                                bool isNight, const std::string& storyTone) {
        std::string reply;
        auto it = npc.topics.find(topic);
        if (it != npc.topics.end()) reply = it->second;
        else if (topic == "greet") reply = npc.greeting.empty() ? "你好，幸存者。" : npc.greeting;
        else if (topic == "farewell") reply = npc.farewell.empty() ? "路上小心。" : npc.farewell;
        else reply = npc.greeting.empty() ? "……" : npc.greeting;
        if (isNight && topic != "night") reply += " 天黑了，外面不太平。";
        if (storyTone == "dark" && topic == "story") reply += "（他的声音低了下去。）";
        if (topic == "greet" && !memory.empty()) {
            std::string last = noise::utf8Truncate(memory.back(), 16);
            reply += " 上次你提到「" + last + "」。";
        }
        return reply;
    }
};
