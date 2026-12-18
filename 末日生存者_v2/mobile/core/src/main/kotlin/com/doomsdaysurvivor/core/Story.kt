package com.doomsdaysurvivor.core

import kotlin.math.max

data class StoryParams(
    var mode: String = "pre",
    var goodness: Int = 50,
    var brightness: Int = 50,
    var richness: Int = 50,
    var horror: String = "none",
    var coherence: Int = 50,
) {
    fun toJson(): LinkedHashMap<String, Any?> = Json.obj(
        "mode" to mode, "goodness" to goodness, "brightness" to brightness,
        "richness" to richness, "horror" to horror, "coherence" to coherence,
    )

    companion object {
        fun fromJson(j: Map<String, Any?>): StoryParams = StoryParams(
            mode = Json.str(j, "mode", "pre"),
            goodness = Json.int(j, "goodness", 50),
            brightness = Json.int(j, "brightness", 50),
            richness = Json.int(j, "richness", 50),
            horror = Json.str(j, "horror", "none"),
            coherence = Json.int(j, "coherence", 50),
        )
    }
}

object StoryGenerator {
    private fun pick(state: UIntArray, arr: List<String>): String {
        if (arr.isEmpty()) return ""
        return arr[(NoiseUtil.rand01(state) * arr.size).toInt() % arr.size]
    }

    fun randomParams(seed: Int): StoryParams {
        val st = uintArrayOf((if (seed == 0) 1 else seed).toUInt())
        val p = StoryParams()
        p.mode = if (NoiseUtil.rand01(st) < 0.5) "pre" else "live"
        p.goodness = (NoiseUtil.rand01(st) * 101).toInt()
        p.brightness = (NoiseUtil.rand01(st) * 101).toInt()
        p.richness = (NoiseUtil.rand01(st) * 101).toInt()
        p.coherence = (NoiseUtil.rand01(st) * 101).toInt()
        val hr = NoiseUtil.rand01(st)
        p.horror = if (hr < 0.3) "none" else if (hr < 0.75) "partial" else "full"
        return p
    }

    fun generate(p: StoryParams, seedText: String): StoryDef {
        val key = seedText + "|" + Json.stringify(p.toJson())
        val seed = NoiseUtil.hashString(key)
        val st = uintArrayOf(seed.toUInt())
        val pre = listOf("残阳", "锈蚀", "灰烬", "寒潮", "寂静", "血色", "荒原", "长夜", "裂隙", "余烬")
        val suf = listOf("之下", "回声", "来客", "之门", "的灯", "纪事", "尽头", "余温", "契约", "微光")
        val s = StoryDef()
        s.id = "gen_${Integer.toHexString(seed)}"
        s.title = pick(st, pre) + pick(st, suf)
        s.author = "剧情生成器"
        s.category = "生成剧情"
        s.official = false
        s.generated = true
        s.params = p.toJson()
        s.finished = p.mode == "pre"

        val tone = when { p.brightness >= 60 -> "bright"; p.brightness <= 35 -> "dark"; else -> "neutral" }
        val openBright = listOf(
            "灾难后的第一天，阳光穿过灰云落在营地帐篷上。幸存者们相信，只要火堆不灭，日子总能继续。",
            "清晨的空气里带着草木味。你醒来时，营地外传来久违的鸟鸣，仿佛旧世界只是做了一场很长的梦。")
        val openNeutral = listOf(
            "灾难后的第一天，风里混着铁锈和尘土的味道。你整理好背包，准备继续向外探索。",
            "营地外的荒原一望无际。你听见远处有金属摩擦的声音，说不清是风，还是别的什么。")
        val openDark = listOf(
            "天空像一块凝固的血。你在潮湿的帐篷里醒来，昨夜又有东西绕着营地转了一整圈。",
            "净水只剩半瓶，火堆几乎熄灭。你握着武器，听见自己的心跳。")
        val developments = listOf(
            "你在废墟里找到一张被雨水泡烂的地图，上面用红笔圈出了研究所的位置。",
            "一名流浪商人告诉你，最近变异兽的活动范围正在扩大。",
            "夜里，营地的警报器突然响了两声，又归于沉寂。",
            "你发现了一串不属于营地的脚印，它们一直延伸到河边。",
            "一段断断续续的广播从旧收音机里传出，提到了「黎明守卫」。")
        val climaxHigh = listOf(
            "你顺着线索找到了研究所入口。门后传来低沉的咆哮，红色的应急灯一闪一灭。",
            "灰烬高地上，辐射结晶在暮色里泛着冷光。你意识到，真相就埋在那片发光的土地下面。")
        val climaxMid = listOf(
            "你在研究所外遭遇了一群变异兽。它们围成半圈，眼睛在黑暗里发亮。",
            "风暴来临时，你终于看清了地图背面的字迹：不要相信任何人。")
        val climaxLow = listOf(
            "你追着一只变异兽跑了三条街，最后发现它只是想偷你的罐头。",
            "地图上的研究所变成了一家还亮着灯的便利店，店员是一只会说话的鹅。你决定先买瓶水。")
        val endingBright = listOf(
            "你把找到的资料带回营地。篝火旁，人们第一次露出了笑容。",
            "虽然末日没有结束，但营地的灯又亮了一整夜。你相信明天会更好。")
        val endingNeutral = listOf(
            "你带着满身尘土回到营地，把今天的事记在日记本上。生存，就是不断重复这一切。",
            "风停了。你坐在营地门口，望着远处的废墟，等待下一个黎明。")
        val endingDark = listOf(
            "你回到营地时，火堆已经熄灭。帐篷里空无一人，只剩地上拖拽的痕迹。",
            "你逃回了营地，却不敢把看到的东西告诉任何人。夜色像水一样漫过帐篷。")
        val horrorLines = listOf(
            "墙壁的缝隙里传来指甲刮擦的声音，一下，又一下。",
            "你总觉得有什么东西在暗处注视着你，可每次回头，只有自己的影子。",
            "镜子里的人比你慢了半拍才抬起头。",
            "远处有人在叫你的名字，用你已经死去亲人的声音。")
        val absurdLines = listOf(
            "一只戴着防毒面具的浣熊从垃圾桶里探出头，向你推销它的二手车。",
            "天空突然下起了罐头，你接住了其中三罐，标签上写着「灾前特供」。",
            "你遇到一位自称时间旅行者的老人，他坚持认为灾难其实还没开始。",
            "广播里开始播放一段欢快的儿歌，所有变异兽都跟着跳起了舞。")

        val openings = if (tone == "bright") openBright else if (tone == "dark") openDark else openNeutral
        val endings = if (p.goodness >= 60) endingBright else if (p.goodness <= 35) endingDark else endingNeutral
        val climaxes = if (p.coherence >= 60) climaxHigh else if (p.coherence >= 35) climaxMid else climaxLow

        fun addChapter(title: String, text: String) {
            s.paragraphs.add(text)
            s.chapterTitles.add(title)
        }
        addChapter("开端", pick(st, openings))
        addChapter("发展", pick(st, developments))
        if (p.richness >= 55) addChapter("支线", pick(st, developments))
        if (p.horror != "none") addChapter("异响", pick(st, horrorLines))
        if (p.coherence < 35) addChapter("荒诞", pick(st, absurdLines))
        addChapter("高潮", pick(st, climaxes))
        if (p.mode == "pre") {
            addChapter("结局", pick(st, endings))
            s.finished = true
        } else {
            s.finished = false
        }
        rebuildContent(s)
        return s
    }

    fun rebuildContent(s: StoryDef) {
        val sb = StringBuilder()
        for (i in s.paragraphs.indices) {
            val title = s.chapterTitles.getOrElse(i) { "章节" }
            sb.append("【").append(title).append("】\n").append(s.paragraphs[i]).append("\n\n")
        }
        s.content = sb.toString()
        s.summary = s.paragraphs.firstOrNull()?.take(40) ?: ""
    }

    fun continueStory(s: StoryDef): Boolean {
        if (!s.generated || s.finished) return false
        val seed = NoiseUtil.hashString(s.id) + s.paragraphs.size * 7919
        val st = uintArrayOf(seed.toUInt())
        val p = StoryParams.fromJson(s.params)
        val developments = listOf(
            "你在废墟里找到一张被雨水泡烂的地图，上面用红笔圈出了研究所的位置。",
            "一名流浪商人告诉你，最近变异兽的活动范围正在扩大。",
            "夜里，营地的警报器突然响了两声，又归于沉寂。",
            "你发现了一串不属于营地的脚印，它们一直延伸到河边。")
        val endingsBright = listOf(
            "你把找到的资料带回营地。篝火旁，人们第一次露出了笑容。",
            "虽然末日没有结束，但营地的灯又亮了一整夜。你相信明天会更好。")
        val endingsNeutral = listOf(
            "你带着满身尘土回到营地，把今天的事记在日记本上。生存，就是不断重复这一切。",
            "风停了。你坐在营地门口，望着远处的废墟，等待下一个黎明。")
        val endingsDark = listOf(
            "你回到营地时，火堆已经熄灭。帐篷里空无一人，只剩地上拖拽的痕迹。",
            "你逃回了营地，却不敢把看到的东西告诉任何人。夜色像水一样漫过帐篷。")
        if (s.paragraphs.size >= 6) {
            val endings = if (p.goodness >= 60) endingsBright else if (p.goodness <= 35) endingsDark else endingsNeutral
            s.paragraphs.add(pick(st, endings))
            s.chapterTitles.add("结局")
            s.finished = true
        } else {
            s.paragraphs.add(pick(st, developments))
            s.chapterTitles.add(if (s.paragraphs.size % 2 == 0) "转折" else "追逐")
        }
        rebuildContent(s)
        return true
    }
}

class StorySystem {
    val official = ArrayList<StoryDef>()
    val modStories = ArrayList<StoryDef>()
    val generated = ArrayList<StoryDef>()
    val submissions = ArrayList<StoryDef>()
    val unlocked = LinkedHashSet<String>()
    val read = LinkedHashSet<String>()
    var activeStoryId: String = ""

    fun init(data: GameData) {
        official.clear()
        official.addAll(data.stories.values)
        unlocked.clear(); unlocked.addAll(data.defaultStories)
        read.clear()
        for (s in official) if (unlocked.contains(s.id)) read.add(s.id)
        if (official.isNotEmpty() && activeStoryId.isEmpty()) activeStoryId = official.first().id
    }

    fun find(id: String): StoryDef? =
        official.firstOrNull { it.id == id } ?: modStories.firstOrNull { it.id == id }
            ?: generated.firstOrNull { it.id == id } ?: submissions.firstOrNull { it.id == id }

    fun all(): List<StoryDef> = official + modStories + generated + submissions

    fun active(): StoryDef? = find(activeStoryId)

    fun addGenerated(s: StoryDef) {
        val idx = generated.indexOfFirst { it.id == s.id }
        if (idx >= 0) generated[idx] = s else generated.add(s)
    }

    fun generateNew(params: StoryParams, seedText: String): StoryDef {
        val s = StoryGenerator.generate(params, seedText)
        addGenerated(s)
        activeStoryId = s.id
        return s
    }

    fun continueActive(): Boolean {
        val g = generated.firstOrNull { it.id == activeStoryId } ?: return false
        return StoryGenerator.continueStory(g)
    }

    fun publishSubmission(title: String, author: String, content: String): StoryDef? {
        val t = title.trim()
        val c = content.trim()
        if (t.isEmpty() || c.length < 10) return null
        val s = StoryDef()
        s.id = "sub_${System.currentTimeMillis() / 1000}"
        s.title = t.take(40)
        s.author = author.ifBlank { "匿名幸存者" }
        s.category = "玩家投稿"
        s.official = false
        s.generated = false
        s.finished = true
        s.status = "已收录 · 创作基金 +1"
        s.content = c
        for (p in c.split(Regex("\\n+"))) if (p.isNotBlank()) s.paragraphs.add(p.trim())
        s.summary = c.take(40).replace("\n", " ")
        submissions.add(s)
        return s
    }

    fun checkUnlocks(discoveredLocations: Set<String>, completedQuests: Set<String>, dayCount: Int, farmlands: Int, currentLocation: String): List<String> {
        data class Rule(val locations: List<String> = emptyList(), val dayMin: Int = 0, val quests: List<String> = emptyList(), val farmMin: Int = 0)
        val rules = linkedMapOf(
            "guide_01" to Rule(farmMin = 1),
            "location_01" to Rule(locations = listOf("old_road", "trading_post", "survivor_camp")),
            "location_02" to Rule(locations = listOf("ancient_ruins")),
            "location_03" to Rule(locations = listOf("abandoned_farm", "farmhouse", "south_plains")),
            "character_01" to Rule(locations = listOf("survivor_camp")),
            "character_02" to Rule(locations = listOf("research_lab")),
            "origin_01" to Rule(locations = listOf("research_lab")),
            "origin_02" to Rule(locations = listOf("trading_post", "old_road")),
            "origin_03" to Rule(dayMin = 5),
            "mystery_01" to Rule(locations = listOf("deep_forest", "north_forest")),
            "red_dawn_01" to Rule(quests = listOf("epic_01")),
            "epic_whisper" to Rule(quests = listOf("epic_01"), dayMin = 8),
        )
        val newly = ArrayList<String>()
        for ((sid, r) in rules) {
            if (unlocked.contains(sid)) continue
            val s = find(sid) ?: continue
            var ok = true
            if (r.locations.isNotEmpty()) {
                ok = r.locations.any { it == currentLocation || discoveredLocations.contains(it) }
            }
            if (r.dayMin > 0) ok = ok && dayCount >= r.dayMin
            if (r.quests.isNotEmpty()) ok = ok && r.quests.all { completedQuests.contains(it) }
            if (r.farmMin > 0) ok = ok && farmlands >= r.farmMin
            if (ok) {
                unlocked.add(sid)
                newly.add(s.title)
            }
        }
        return newly
    }

    fun markRead(id: String) {
        unlocked.add(id)
        read.add(id)
    }

    fun serializeLibrary(): LinkedHashMap<String, Any?> {
        val gen = ArrayList<Map<String, Any?>>()
        for (g in generated) gen.add(Json.obj(
            "id" to g.id, "title" to g.title, "author" to g.author, "category" to g.category,
            "summary" to g.summary, "content" to g.content, "paragraphs" to g.paragraphs,
            "chapterTitles" to g.chapterTitles, "params" to g.params, "finished" to g.finished,
        ))
        val subs = ArrayList<Map<String, Any?>>()
        for (s in submissions) subs.add(Json.obj(
            "id" to s.id, "title" to s.title, "author" to s.author, "category" to s.category,
            "summary" to s.summary, "content" to s.content, "paragraphs" to s.paragraphs, "status" to s.status,
        ))
        return Json.obj("generated" to gen, "submissions" to subs)
    }

    fun loadLibrary(j: Map<String, Any?>) {
        generated.clear(); submissions.clear()
        fun parse(raw: Any?, gen: Boolean): StoryDef {
            val m = Json.asMap(raw)
            val s = StoryDef()
            s.id = Json.str(m, "id"); s.title = Json.str(m, "title"); s.author = Json.str(m, "author")
            s.category = Json.str(m, "category", if (gen) "生成剧情" else "玩家投稿")
            s.summary = Json.str(m, "summary"); s.content = Json.str(m, "content")
            s.official = false; s.generated = gen; s.finished = Json.bool(m, "finished", true)
            s.status = Json.str(m, "status")
            s.params = LinkedHashMap(Json.asMap(m["params"]))
            for (p in Json.strList(m, "paragraphs")) s.paragraphs.add(p)
            for (p in Json.strList(m, "chapterTitles")) s.chapterTitles.add(p)
            return s
        }
        for (raw in Json.asList(j["generated"])) generated.add(parse(raw, true))
        for (raw in Json.asList(j["submissions"])) submissions.add(parse(raw, false))
    }

    companion object {
        fun npcReply(npc: NpcDef, topic: String, memory: List<String>, isNight: Boolean, storyTone: String): String {
            var reply = npc.topics[topic] ?: when (topic) {
                "greet" -> npc.greeting.ifEmpty { "你好，幸存者。" }
                "farewell" -> npc.farewell.ifEmpty { "路上小心。" }
                else -> npc.greeting.ifEmpty { "……" }
            }
            if (isNight && topic != "night") reply += " 天黑了，外面不太平。"
            if (storyTone == "dark" && topic == "story") reply += "（他的声音低了下去。）"
            if (topic == "greet" && memory.isNotEmpty()) {
                val last = memory.last().take(16)
                reply += " 上次你提到「$last」。"
            }
            return reply
        }
    }
}
