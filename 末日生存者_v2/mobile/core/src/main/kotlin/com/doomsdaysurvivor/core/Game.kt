package com.doomsdaysurvivor.core

import kotlin.math.abs
import kotlin.math.atan2
import kotlin.math.cos
import kotlin.math.exp
import kotlin.math.hypot
import kotlin.math.max
import kotlin.math.min
import kotlin.math.pow
import kotlin.math.sin
import kotlin.math.sqrt

enum class GameState { TITLE, PLAYING, DEAD }

data class ToastMsg(var message: String, var kind: String = "info", var life: Double = 3.2)
data class FloaterMsg(var x: Double, var y: Double, var text: String, var kind: String, var life: Double = 0.8, var maxLife: Double = 0.8)
data class DialogueState(var active: Boolean = false, var npcId: String = "", var topic: String = "", var reply: String = "")

data class ParticleMsg(
    var x: Double, var y: Double, var vx: Double, var vy: Double,
    var life: Double = 0.5, var maxLife: Double = 0.5, var size: Double = 3.0, var kind: String = "spark",
)

data class ContainerMsg(
    var id: Int, var locationId: String, var x: Double, var y: Double, var searched: Boolean = false,
)

data class PickupMsg(
    var id: Int, var kind: String, var targetId: String, var count: Int, var x: Double, var y: Double,
)

data class TracerMsg(
    var x1: Double, var y1: Double, var x2: Double, var y2: Double,
    var life: Double = 0.12, var maxLife: Double = 0.12, var kind: String = "bullet",
)

data class Interactable(
    var type: Int = NONE,
    var id: String = "",
    var label: String = "",
    var x: Double = 0.0,
    var y: Double = 0.0,
    var dist: Double = 0.0,
    var tx: Int = 0,
    var ty: Int = 0,
) {
    companion object {
        const val NONE = 0
        const val NPC = 1
        const val NODE = 2
        const val LOCATION = 3
        const val REST = 4
        const val FARM = 5
        const val STATION = 6
        const val CONTAINER = 7
    }
}

data class ShopEntry(val itemId: String, val price: Int)

/** 行为层：手游端游戏总控（不依赖 Android UI，可在 JVM 单元测试中直接驱动） */
class Game {
    var baseData = GameData()
    var data = GameData()
    val mods = ModManager()
    lateinit var saves: SaveManager
    val world = World()
    var player = Player()
    val enemies = EnemySystem()
    val wildlife = WildlifeSystem()
    val farm = FarmingSystem()
    val quests = QuestSystem()
    val story = StorySystem()
    var clock = GameClock(240.0, 8)

    var state: GameState = GameState.TITLE
    var panel: String = ""
    var saveName: String = "幸存者"
    var weather: String = "clear"
    var temperature: Int = 18
    var day: Int = 1
    var lastWeatherHour: Int = -1
    var autosaveTimer: Double = 25.0
    var playTime: Double = 0.0
    var labLooted: Boolean = false
    var initialized: Boolean = false
    var lastStoryToast: String = ""
    val npcMemory = LinkedHashMap<String, MutableList<String>>()
    val metNpcs = LinkedHashSet<String>()
    var dialogue = DialogueState()
    val toasts = ArrayList<ToastMsg>()
    val floaters = ArrayList<FloaterMsg>()
    val particles = ArrayList<ParticleMsg>()
    val tracers = ArrayList<TracerMsg>()
    var screenShake: Double = 0.0
    var selectedCrop: String = "rice"
    val pickups = ArrayList<PickupMsg>()
    var nextPickupId: Int = 1
    var stepTimer: Double = 0.0
    val containers = ArrayList<ContainerMsg>()
    var nextContainerId: Int = 1
    var lastMoveX: Double = 1.0
    var lastMoveY: Double = 0.0
    var config = GameSettings()
    var soundHook: ((String) -> Unit)? = null
    val rng = uintArrayOf(1234567u)
    var assetRoot: String = "assets"
    var libraryDirty: Boolean = false

    fun init(files: Map<String, String>, saveDir: String, storage: SaveStorage) {
        saves = SaveManager(storage, saveDir)
        loadSettings()
        baseData = GameData.load(files)
        mods.loadFrom(files)
        reloadDataWithMods()
        story.init(data)
        loadGlobalLibrary()
        quests.init(data)
        world.init("preview", data)
        player = Player()
        state = GameState.TITLE
        initialized = true
    }

    fun playSound(name: String) { soundHook?.invoke(name) }

    fun loadSettings() {
        val raw = saves.loadSettings() ?: return
        try { config.load(Json.asMap(Json.parse(raw))) } catch (e: Exception) {}
    }

    fun saveSettings() {
        saves.saveSettings(Json.stringify(config.toJson(), true))
    }

    fun reloadDataWithMods() {
        data = baseData.copy()
        mods.apply(data)
        data.ensureSyntheticItems()
        story.modStories.clear()
        for (s in data.stories.values) if (!s.official) story.modStories.add(s)
    }

    fun applyModsAtTitle() {
        reloadDataWithMods()
        story.official.clear()
        for (s in data.stories.values) if (s.official) story.official.add(s)
        story.init(data)
        quests.init(data)
    }

    fun loadGlobalLibrary() {
        val lib = saves.loadLibrary() ?: return
        story.loadLibrary(lib)
    }

    fun saveGlobalLibrary() {
        saves.saveLibrary(story.serializeLibrary())
        libraryDirty = false
    }

    fun toast(message: String, kind: String = "info") {
        toasts.add(ToastMsg(message, kind))
        if (toasts.size > 6) toasts.removeAt(0)
    }

    fun addFloater(x: Double, y: Double, text: String, kind: String) {
        if (!config.damageNumbers && kind in setOf("dmg", "crit", "hurt")) return
        floaters.add(FloaterMsg(x, y, text, kind))
    }

    fun newGame(name: String, seed: String, storyMode: String, params: StoryParams, storyId: String = "") {
        reloadDataWithMods()
        world.init(seed, data)
        player = Player()
        player.name = name.ifBlank { "幸存者" }
        saveName = player.name
        val start = world.locations["starting_area"]
        if (start != null) {
            player.x = start.x * World.LOC_SCALE
            player.y = start.y * World.LOC_SCALE
        }
        player.discoveredLocations.addAll(world.discovered)
        player.currentLocation = "starting_area"
        for ((id, n) in listOf("food" to 2, "water" to 2, "materials" to 2, "cloth" to 1, "bandage" to 1, "wood" to 1, "knife" to 1)) {
            player.addItem(id, n, data)
        }
        player.equipItem("knife", data)
        player.money = 20

        clock = GameClock(240.0, 8)
        quests.init(data)
        farm.reset()
        farm.seedEmptyPlots(listOf("starting_area", "abandoned_farm", "farmhouse"))
        enemies.reset()
        wildlife.reset()
        particles.clear(); tracers.clear(); pickups.clear(); nextPickupId = 1; stepTimer = 0.0
        lastMoveX = 1.0; lastMoveY = 0.0
        initContainers()
        screenShake = 0.0; selectedCrop = "rice"
        metNpcs.clear()
        npcMemory.clear()
        labLooted = false
        dialogue = DialogueState()
        day = 1
        weather = world.weatherAt(1, 8)
        temperature = world.temperatureAt(1, 8, weather)
        lastWeatherHour = 8
        autosaveTimer = config.autosaveInterval.toDouble()
        playTime = 0.0
        lastStoryToast = ""

        if (storyMode == "generate") {
            story.generateNew(params, world.seedText + "|" + System.currentTimeMillis())
        } else {
            val pool = story.official.map { it.id } + story.modStories.map { it.id }
            if (storyId.isNotEmpty() && story.find(storyId) != null) story.activeStoryId = storyId
            else if (pool.isNotEmpty()) story.activeStoryId = pool[(NoiseUtil.rand01(rng) * pool.size).toInt() % pool.size]
        }
        state = GameState.PLAYING
        panel = ""
        quests.handleEvent("explore_location", "starting_area")
        discoverLocation("starting_area")
        save("auto")
        saveGlobalLibrary()
        val active = story.active()
        toast("你从营地醒来。故事《${active?.title ?: "无题"}》已经开始。", "good")
    }

    fun update(dt: Double, axisX: Float, axisY: Float, sprint: Boolean) {
        val it = toasts.iterator()
        while (it.hasNext()) { val t = it.next(); t.life -= dt; if (t.life <= 0) it.remove() }
        val fit = floaters.iterator()
        while (fit.hasNext()) { val f = fit.next(); f.life -= dt; f.y -= 30.0 * dt; if (f.life <= 0) fit.remove() }
        val pit = particles.iterator()
        while (pit.hasNext()) {
            val pt = pit.next()
            pt.life -= dt
            pt.x += pt.vx * dt; pt.y += pt.vy * dt
            pt.vx *= 0.15.pow(dt); pt.vy *= 0.15.pow(dt)
            if (pt.life <= 0) pit.remove()
        }
        val trit = tracers.iterator()
        while (trit.hasNext()) { val tr = trit.next(); tr.life -= dt; if (tr.life <= 0) trit.remove() }
        screenShake = max(0.0, screenShake - dt * 1.8)
        if (state != GameState.PLAYING || panel.isNotEmpty() || dialogue.active) return
        playTime += dt

        var speed = 168.0 + player.attr("agility") * 2.0
        var vx = axisX.toDouble()
        var vy = axisY.toDouble()
        var moving = false
        val dodging = player.dodgeTimer > 0.0
        if (dodging) {
            vx = player.dodgeDirX; vy = player.dodgeDirY
            speed = 430.0
            moving = true
            player.hasTarget = false
            stepTimer -= dt
            if (stepTimer <= 0.0) { stepTimer = 0.05; addParticle(player.x, player.y + 8.0, "dust") }
        } else if (abs(axisX) > 0.01f || abs(axisY) > 0.01f) {
            player.hasTarget = false
            val mag = hypot(vx, vy)
            if (mag > 1.0) { vx /= mag; vy /= mag }
            moving = true
        } else if (player.hasTarget) {
            val dx = player.targetX - player.x
            val dy = player.targetY - player.y
            val dist = hypot(dx, dy)
            if (dist < 6.0) player.hasTarget = false
            else { vx = dx / dist; vy = dy / dist; moving = true }
        }
        if (moving) {
            if (sprint && !dodging && player.stamina > 1.0) {
                speed *= 1.5
                player.stamina = max(0.0, player.stamina - 18.0 * dt)
            }
            if (!dodging) {
                val mag = hypot(vx, vy)
                if (mag > 0.01) { lastMoveX = vx / mag; lastMoveY = vy / mag }
            }
            player.x = (player.x + vx * speed * dt).coerceIn(20.0, World.WORLD_W - 20.0)
            player.y = (player.y + vy * speed * dt).coerceIn(20.0, World.WORLD_H - 20.0)
            player.dir = atan2(vy, vx)
            player.moving = true
            player.walkPhase += dt * 12.0
            if (!dodging) {
                stepTimer -= dt
                if (stepTimer <= 0.0) {
                    stepTimer = 0.22
                    addParticle(player.x, player.y + 10.0, "dust")
                }
            }
        } else {
            player.moving = false
        }

        val hour = clock.hour.toInt()
        if (hour != lastWeatherHour) {
            lastWeatherHour = hour
            weather = world.weatherAt(clock.day, hour)
            temperature = world.temperatureAt(clock.day, hour, weather)
        }
        val terrain = world.terrainAt(player.x, player.y, data)
        player.update(dt, weather, terrain, clock.isNight)
        if (!player.alive) {
            gameOver()
            return
        }

        val nearLoc = world.nearestLocation(player.x, player.y, 110.0)
        if (nearLoc != null && nearLoc.id != player.currentLocation) {
            player.currentLocation = nearLoc.id
            if (!world.discovered.contains(nearLoc.id)) discoverLocation(nearLoc.id)
        }

        enemies.update(dt, player, world, data, hooks(), config.damageMul())
        wildlife.update(dt, player, world, data)
        updatePickups()
        if (clock.day != day) onNewDay()

        autosaveTimer -= dt
        if (autosaveTimer <= 0.0) {
            autosaveTimer = config.autosaveInterval.toDouble()
            save("auto")
            saveGlobalLibrary()
        }
        checkStoryUnlocks()
    }

    fun setMoveTarget(wx: Double, wy: Double) {
        player.targetX = wx; player.targetY = wy; player.hasTarget = true
    }

    fun onNewDay() {
        day = clock.day
        world.resetHarvested()
        for (c in containers) c.searched = false
        farm.advanceDay(data)
        toast("第 $day 天开始了（${clock.season}）", "info")
        if (story.continueActive()) {
            saveGlobalLibrary()
            val active = story.active()
            val last = active?.paragraphs?.lastOrNull()
            if (last != null) toast("剧情续写：${last.take(24)}…", "story")
        }
        checkStoryUnlocks()
        save("auto")
    }

    fun discoverLocation(id: String) {
        if (!world.discovered.contains(id)) {
            world.discovered.add(id)
            player.discoveredLocations.add(id)
            val loc = world.locations[id]
            if (loc != null) {
                toast("发现新地点：${loc.name}", "good")
                notifyReady(quests.handleEvent("discover_locations", id, 1, loc.safetyLevel))
            }
        }
    }

    fun notifyReady(readyIds: List<String>) {
        for (qid in readyIds) data.quests[qid]?.let { toast("任务可领取：${it.name}", "good") }
    }

    // ===== 动作玩法辅助：武器、NPC/农田世界坐标、特效 =====
    data class WeaponSpec(
        var ranged: Boolean = false,
        var range: Double = 88.0,
        var arc: Double = 1.25,
        var cooldown: Double = 0.44,
        var maxTargets: Int = 999,
        var ammoItem: String = "",
        var kind: String = "melee",
        var name: String = "空手",
    )

    fun weaponSpec(): WeaponSpec {
        val spec = WeaponSpec()
        val wid = player.equipment["weapon"] ?: ""
        if (wid.isEmpty()) return spec
        val w = data.items[wid] ?: return spec
        spec.name = w.name
        spec.cooldown = when (w.id) {
            "knife", "hunting_knife", "bone_knife" -> 0.32
            "baseball_bat" -> 0.55
            else -> 0.44
        }
        if (w.id == "bow" || w.ammoType.isNotEmpty()) {
            spec.ranged = true
            spec.kind = if (w.id == "bow") "arrow" else "bullet"
            spec.ammoItem = when {
                w.id == "bow" -> "arrow"
                w.ammoType == "9mm" -> "ammo_9mm"
                w.ammoType == "shells" -> "ammo_shells"
                else -> "ammo_556"
            }
            when (w.id) {
                "pistol" -> { spec.range = 420.0; spec.arc = 0.45; spec.cooldown = 0.34; spec.maxTargets = 1 }
                "shotgun" -> { spec.range = 270.0; spec.arc = 0.55; spec.cooldown = 0.78; spec.maxTargets = 3; spec.kind = "shell" }
                "assault_rifle" -> { spec.range = 520.0; spec.arc = 0.4; spec.cooldown = 0.17; spec.maxTargets = 1 }
                "bow" -> { spec.range = 400.0; spec.arc = 0.4; spec.cooldown = 0.55; spec.maxTargets = 1 }
            }
        }
        return spec
    }

    fun weaponInfo(): String {
        val spec = weaponSpec()
        if (!spec.ranged) return spec.name
        val ammo = player.countItem(spec.ammoItem)
        val an = data.items[spec.ammoItem]?.name ?: spec.ammoItem
        return "${spec.name} · $an $ammo"
    }

    fun npcWorldPos(npcId: String): Pair<Double, Double> {
        val npc = data.npcs[npcId] ?: return player.x to player.y
        val loc = world.locations[npc.location] ?: return player.x to player.y
        var idx = 0
        for ((id, n) in data.npcs) {
            if (id == npcId) break
            if (n.location == npc.location) idx++
        }
        val bx = loc.x * World.LOC_SCALE
        val by = loc.y * World.LOC_SCALE
        val angle = -0.7 + idx * 1.05
        return (bx + cos(angle) * 54.0) to (by + sin(angle) * 54.0)
    }

    fun plotWorldPos(plotIndex: Int): Pair<Double, Double> {
        val plot = farm.plots.getOrNull(plotIndex) ?: return player.x to player.y
        val loc = world.locations[plot.locationId] ?: return player.x to player.y
        var idx = 0
        for (i in 0 until plotIndex) if (farm.plots[i].locationId == plot.locationId) idx++
        val ox = doubleArrayOf(-64.0, 0.0, 64.0, -64.0, 0.0, 64.0)
        val oy = doubleArrayOf(52.0, 52.0, 52.0, 114.0, 114.0, 114.0)
        val k = idx % 6
        return (loc.x * World.LOC_SCALE + ox[k]) to (loc.y * World.LOC_SCALE + oy[k])
    }

    fun addParticle(x: Double, y: Double, kind: String) {
        val f = config.particleFactor()
        if (f < 0.99 && NoiseUtil.rand01(rng) > f) return
        val a = NoiseUtil.rand01(rng) * 6.2831853
        val sp = 30.0 + NoiseUtil.rand01(rng) * 90.0
        particles.add(ParticleMsg(x, y, cos(a) * sp, sin(a) * sp, 0.35 + NoiseUtil.rand01(rng) * 0.3, 0.0, 2.0 + NoiseUtil.rand01(rng) * 3.0, kind))
        particles.last().maxLife = particles.last().life
    }

    fun addParticleBurst(x: Double, y: Double, count: Int, kind: String) {
        val n = max(1, (count * config.particleFactor()).toInt())
        repeat(count) { addParticle(x, y, kind) }
    }

    fun addTracer(x1: Double, y1: Double, x2: Double, y2: Double, kind: String) {
        tracers.add(TracerMsg(x1, y1, x2, y2, 0.12, 0.12, kind))
    }

    // ===== 世界拾取物 / 营地设施 / 任务指引 / 快捷物品栏 =====
    fun initContainers() {
        containers.clear()
        nextContainerId = 1
        for ((id, loc) in world.locations) {
            val bx = loc.x * World.LOC_SCALE
            val by = loc.y * World.LOC_SCALE
            val offs = arrayOf(doubleArrayOf(-104.0, 42.0), doubleArrayOf(100.0, -18.0))
            for (k in 0 until 2) {
                containers.add(ContainerMsg(nextContainerId++, id,
                    (bx + offs[k][0]).coerceIn(30.0, World.WORLD_W - 30.0),
                    (by + offs[k][1]).coerceIn(30.0, World.WORLD_H - 30.0)))
            }
        }
    }

    fun cycleWeapon() {
        if (state != GameState.PLAYING || panel.isNotEmpty() || dialogue.active) return
        val current = player.equipment["weapon"] ?: ""
        val candidates = ArrayList<String>()
        for (e in player.inventory) {
            val def = data.items[e.id] ?: continue
            if ((def.type == "weapon" || def.equipSlot == "weapon") && !candidates.contains(e.id)) candidates.add(e.id)
        }
        if (candidates.isNotEmpty()) {
            val next = candidates.firstOrNull { it != current } ?: candidates.first()
            val msg = player.equipItem(next, data)
            toast("切换武器：$msg", "good")
        } else if (current.isNotEmpty()) {
            if (player.addItem(current, 1, data)) {
                player.equipment["weapon"] = ""
                toast("收起武器：空手", "info")
            } else toast("背包已满，无法收起武器", "danger")
        } else toast("没有可切换的武器", "info")
    }

    fun dodge() {
        if (state != GameState.PLAYING || panel.isNotEmpty() || dialogue.active) return
        if (player.dodgeCooldown > 0.0) return
        if (player.stamina < 18.0) { toast("体力不足，无法闪避", "info"); return }
        var dx = lastMoveX; var dy = lastMoveY
        val mag = hypot(dx, dy)
        if (mag < 0.01) { dx = cos(player.dir); dy = sin(player.dir) } else { dx /= mag; dy /= mag }
        player.dodgeDirX = dx; player.dodgeDirY = dy
        player.dodgeTimer = 0.28
        player.dodgeCooldown = 0.95
        player.stamina = max(0.0, player.stamina - 18.0)
        player.invuln = max(player.invuln, 0.42)
        player.hasTarget = false
        addParticleBurst(player.x, player.y + 6.0, 6, "dust")
        screenShake = max(screenShake, 0.06)
        playSound("dodge")
    }

    fun interactShortLabel(): String = when (nearestInteractable().type) {
        Interactable.NPC -> "交谈"
        Interactable.NODE -> "采集"
        Interactable.LOCATION -> "探索"
        Interactable.REST -> "休息"
        Interactable.FARM -> "农田"
        Interactable.STATION -> "设施"
        Interactable.CONTAINER -> "搜索"
        else -> "互动"
    }

    fun nearestEnemyInRange(extra: Double = 24.0): EnemyInstance? {
        val spec = weaponSpec()
        var bestD = spec.range + extra
        var best: EnemyInstance? = null
        for (e in enemies.enemies) {
            val d = hypot(e.x - player.x, e.y - player.y) - e.radius
            if (d < bestD) { bestD = d; best = e }
        }
        return best
    }

    fun spawnPickup(kind: String, targetId: String, count: Int, x: Double, y: Double) {
        pickups.add(PickupMsg(nextPickupId++, kind, targetId, count,
            x.coerceIn(20.0, World.WORLD_W - 20.0), y.coerceIn(20.0, World.WORLD_H - 20.0)))
    }

    fun updatePickups() {
        val it = pickups.iterator()
        while (it.hasNext()) {
            val pk = it.next()
            if (hypot(pk.x - player.x, pk.y - player.y) > 46.0) continue
            if (pk.kind == "story") {
                val s = story.find(pk.targetId)
                val first = !story.read.contains(pk.targetId)
                story.markRead(pk.targetId)
                if (first) {
                    player.stats["storiesRead"] = (player.stats["storiesRead"] ?: 0) + 1
                    notifyReady(quests.handleEvent("read_document", pk.targetId))
                }
                toast("发现故事残页：《${s?.title ?: pk.targetId}》", "story")
                addParticleBurst(pk.x, pk.y, 8, "blink")
                it.remove()
            } else {
                if (!player.addItem(pk.targetId, pk.count, data)) continue
                val name = data.items[pk.targetId]?.name ?: pk.targetId
                toast("拾取 $name ×${pk.count}")
                notifyReady(quests.handleEvent("collect_items", pk.targetId, pk.count))
                addParticleBurst(pk.x, pk.y, 5, "warn")
                it.remove()
            }
        }
    }

    fun stationPos(locId: String, station: String): Pair<Double, Double> {
        val loc = world.locations[locId] ?: return player.x to player.y
        val bx = loc.x * World.LOC_SCALE
        val by = loc.y * World.LOC_SCALE
        return when (station) {
            "workbench" -> (bx - 74.0) to (by - 46.0)
            "questboard" -> bx to (by - 86.0)
            else -> bx to by
        }
    }

    data class CompassTarget(var valid: Boolean = false, var x: Double = 0.0, var y: Double = 0.0, var label: String = "")

    fun questCompass(): CompassTarget {
        val best = CompassTarget()
        var bestD = 1e18
        fun consider(x: Double, y: Double, label: String) {
            val d = hypot(x - player.x, y - player.y)
            if (d < bestD) { bestD = d; best.valid = true; best.x = x; best.y = y; best.label = label }
        }
        for ((qid, q) in data.quests) {
            val st = quests.states[qid] ?: continue
            if (st.status != "active" && st.status != "ready") continue
            if (st.status == "ready") {
                if (q.giverNpc.isNotEmpty() && data.npcs.containsKey(q.giverNpc)) {
                    val pos = npcWorldPos(q.giverNpc)
                    consider(pos.first, pos.second, "交付：${q.name}")
                } else world.locations["starting_area"]?.let { consider(it.x * World.LOC_SCALE, it.y * World.LOC_SCALE, "领取：${q.name}") }
                continue
            }
            for (o in q.objectives) {
                if (quests.progress(qid, o.id) >= o.required) continue
                when {
                    (o.type == "explore_location" || o.type == "discover_locations") && o.target != "any" && o.target != "safe" && world.locations.containsKey(o.target) -> {
                        val loc = world.locations[o.target]!!
                        consider(loc.x * World.LOC_SCALE, loc.y * World.LOC_SCALE, "${q.name} · ${loc.name}")
                    }
                    o.type == "talk_npc" || o.type == "meet_npcs" || o.type == "deliver_items" -> {
                        val nid = if (o.type == "deliver_items") "doctor_li" else if (o.target != "any") o.target else q.giverNpc
                        if (nid.isNotEmpty() && data.npcs.containsKey(nid)) {
                            val pos = npcWorldPos(nid)
                            consider(pos.first, pos.second, "${q.name} · ${data.npcs[nid]?.name}")
                        }
                    }
                    o.type == "read_document" && world.locations.containsKey("research_lab") -> {
                        val loc = world.locations["research_lab"]!!
                        consider(loc.x * World.LOC_SCALE, loc.y * World.LOC_SCALE, "${q.name} · 研究所")
                    }
                    o.type in setOf("craft_item", "plant_crops", "farm_action", "harvest_crops", "collect_items") && world.locations.containsKey("starting_area") -> {
                        val loc = world.locations["starting_area"]!!
                        consider(loc.x * World.LOC_SCALE, loc.y * World.LOC_SCALE, "${q.name} · 营地")
                    }
                }
            }
        }
        return best
    }

    fun quickSlotItem(slot: Int): String {
        val groups = listOf(
            listOf("first_aid_kit", "medkit", "medicine", "bandage", "rare_herbs"),
            listOf("cooked_food", "canned_food", "food", "energy_bar", "jerky", "berry"),
            listOf("clean_water", "water"),
            listOf("radiation_pills", "antirad", "medicine"),
        )
        if (slot !in 0..3) return ""
        return groups[slot].firstOrNull { player.countItem(it) > 0 } ?: ""
    }

    fun quickSlotLabel(slot: Int): String {
        val names = listOf("药", "食", "水", "抗")
        val id = quickSlotItem(slot)
        val cnt = if (id.isEmpty()) 0 else player.countItem(id)
        return "${names[slot]} $cnt"
    }

    fun quickUse(slot: Int): Boolean {
        val id = quickSlotItem(slot)
        if (id.isEmpty()) { toast("快捷栏没有可用物品", "info"); return false }
        useItem(id)
        return true
    }

    fun nearestInteractable(): Interactable {
        val best = Interactable()
        best.dist = 1e9
        fun consider(type: Int, id: String, label: String, x: Double, y: Double, radius: Double) {
            val d = hypot(x - player.x, y - player.y)
            if (d <= radius && d < best.dist) {
                best.type = type; best.id = id; best.label = label; best.x = x; best.y = y; best.dist = d
            }
        }
        for ((id, npc) in data.npcs) {
            val pos = npcWorldPos(id)
            consider(Interactable.NPC, id, "交谈：${npc.name}", pos.first, pos.second, 82.0)
        }
        for (c in containers) {
            consider(Interactable.CONTAINER, c.id.toString(), if (c.searched) "已搜索的补给箱" else "搜索：补给箱", c.x, c.y, 68.0)
        }
        for (i in farm.plots.indices) {
            val plot = farm.plots[i]
            val pos = plotWorldPos(i)
            val cname = data.crops[plot.cropId]?.name ?: "作物"
            val label = when {
                plot.cropId.isEmpty() -> "种植：" + (data.crops[selectedCrop]?.name ?: selectedCrop)
                farm.canHarvest(plot.id, data) -> "收获：$cname"
                plot.weeds > 0 -> "除草：$cname"
                !plot.watered -> "浇水：$cname"
                else -> "查看农田：$cname"
            }
            consider(Interactable.FARM, plot.id.toString(), label, pos.first, pos.second, 76.0)
        }
        for (campId in listOf("starting_area", "survivor_camp")) {
            if (!world.locations.containsKey(campId)) continue
            val wb = stationPos(campId, "workbench")
            consider(Interactable.STATION, "workbench", "工作台：制作", wb.first, wb.second, 66.0)
            val qb = stationPos(campId, "questboard")
            consider(Interactable.STATION, "questboard", "告示板：任务", qb.first, qb.second, 66.0)
        }
        for ((id, loc) in world.locations) {
            val lx = loc.x * World.LOC_SCALE
            val ly = loc.y * World.LOC_SCALE
            val rest = id in setOf("starting_area", "survivor_camp", "trading_post")
            consider(if (rest) Interactable.REST else Interactable.LOCATION, id, (if (rest) "休息：" else "探索：") + loc.name, lx, ly, 110.0)
        }
        val ptx = (player.x / World.TILE).toInt()
        val pty = (player.y / World.TILE).toInt()
        for (dy in -1..1) for (dx in -1..1) {
            val node = world.nodeAt(ptx + dx, pty + dy, data)
            if (!node.exists) continue
            val name = data.items[node.itemId]?.name ?: node.itemId
            val d = hypot(node.x - player.x, node.y - player.y)
            if (d <= 86.0 && d < best.dist) {
                best.type = Interactable.NODE; best.id = node.itemId; best.label = "采集：$name"
                best.x = node.x; best.y = node.y; best.tx = node.tx; best.ty = node.ty; best.dist = d
            }
        }
        return best
    }

    fun interact() {
        if (state != GameState.PLAYING || panel.isNotEmpty() || dialogue.active) return
        val target = nearestInteractable()
        when (target.type) {
            Interactable.NONE -> toast("附近没有可互动的东西")
            Interactable.NPC -> openDialogue(target.id)
            Interactable.NODE -> {
                val node = world.harvestAt(target.tx, target.ty, data)
                if (node.exists && giveItem(node.itemId, node.count)) {
                    player.stats["gathered"] = (player.stats["gathered"] ?: 0) + node.count
                }
            }
            Interactable.REST -> restAt(target.id)
            Interactable.LOCATION -> exploreLocation(target.id)
            Interactable.STATION -> {
                if (target.id == "workbench") panel = "crafting"
                else if (target.id == "questboard") panel = "quests"
            }
            Interactable.CONTAINER -> {
                val cid = target.id.toIntOrNull() ?: return
                val cont = containers.firstOrNull { it.id == cid } ?: return
                if (cont.searched) { toast("这个补给箱已经搜过了", "info"); return }
                cont.searched = true
                val pool = listOf("food", "water", "bandage", "cloth", "metal", "wood", "materials",
                    "ammo_9mm", "arrow", "rare_herbs", "medicine", "electronic")
                val drops = 2 + if (NoiseUtil.rand01(rng) < 0.45) 1 else 0
                repeat(drops) {
                    val itemId = pool[(NoiseUtil.rand01(rng) * pool.size).toInt() % pool.size]
                    if (data.items.containsKey(itemId)) {
                        val cnt = if (itemId == "ammo_9mm" || itemId == "arrow") 4 + (NoiseUtil.rand01(rng) * 5).toInt()
                                  else 1 + (NoiseUtil.rand01(rng) * 2).toInt()
                        spawnPickup("item", itemId, cnt, cont.x + (NoiseUtil.rand01(rng) - 0.5) * 46.0, cont.y + (NoiseUtil.rand01(rng) - 0.5) * 46.0)
                    }
                }
                if (NoiseUtil.rand01(rng) < 0.3) {
                    val st = story.official.firstOrNull { !story.read.contains(it.id) }
                    if (st != null) spawnPickup("story", st.id, 1, cont.x + 20.0, cont.y - 16.0)
                }
                addParticleBurst(cont.x, cont.y, 8, "warn")
                toast("搜索补给箱，发现物资（靠近拾取）", "good")
            }
            Interactable.FARM -> {
                val plotId = target.id.toIntOrNull() ?: return
                val plot = farm.plots.firstOrNull { it.id == plotId } ?: return
                when {
                    plot.cropId.isEmpty() -> plantSelectedAtPlot(plotId)
                    farm.canHarvest(plotId, data) -> harvestPlot(plotId)
                    plot.weeds > 0 -> removeWeedsAt(plotId)
                    !plot.watered -> waterPlot(plotId)
                    else -> {
                        val stages = data.crops[plot.cropId]?.growthStages ?: 4
                        toast("作物正在生长（阶段 ${plot.stage}/$stages）", "info")
                    }
                }
            }
        }
    }

    fun exploreLocation(id: String) {
        val loc = world.locations[id] ?: return
        discoverLocation(id)
        if (world.explored.contains(id)) {
            toast("${loc.name}：${loc.description}")
            return
        }
        world.explored.add(id)
        notifyReady(quests.handleEvent("explore_location", id))
        val lx = loc.x * World.LOC_SCALE
        val ly = loc.y * World.LOC_SCALE
        val storyId = story.official.firstOrNull { !story.read.contains(it.id) }?.id
        if (storyId != null) spawnPickup("story", storyId, 1, lx + 46.0, ly - 24.0)
        var spawned = 0
        for ((res, n) in loc.resources) {
            if (spawned >= 2) break
            if (n > 0 && data.items.containsKey(res)) {
                val ox = if (spawned == 0) -50.0 else 32.0
                val oy = if (spawned == 0) -28.0 else 48.0
                spawnPickup("item", res, min(n, 3), lx + ox, ly + oy)
                spawned++
            }
        }
        if (loc.safetyLevel <= 6) {
            val terrain = world.terrainAt(lx, ly, data)
            val list = data.terrains[terrain]?.enemies ?: emptyList()
            if (list.isNotEmpty()) {
                val ambush = 2 + if (NoiseUtil.rand01(rng) < 0.4) 1 else 0
                var spawnedEnemies = 0
                repeat(ambush) {
                    val et = list[(NoiseUtil.rand01(rng) * list.size).toInt() % list.size]
                    val def = data.enemies[et]
                    if (def != null && !def.boss) {
                        val a = NoiseUtil.rand01(rng) * 6.2831853
                        enemies.enemies.add(enemies.spawn(et, lx + cos(a) * 130.0, ly + sin(a) * 130.0, data))
                        spawnedEnemies++
                    }
                }
                if (spawnedEnemies > 0) {
                    toast("探索时惊动了附近的敌人！", "danger")
                    screenShake = max(screenShake, 0.15)
                }
            }
        }
        clock.totalSeconds += 3600.0
        player.gainXp(8)
        toast("探索了 ${loc.name}，发现补给与故事残页（靠近拾取）。", "good")
        save("auto")
    }

    fun restAt(id: String) {
        val loc = world.locations[id] ?: return
        clock.totalSeconds += 2 * 3600.0
        player.hp = min(player.maxHp, player.hp + 30.0)
        player.stamina = player.maxStamina
        player.fatigue = max(0.0, player.fatigue - 25.0)
        player.mental = min(player.maxMental, player.mental + 10.0)
        toast("你在${loc.name}休息了两小时，恢复了体力。", "good")
        save("auto")
    }

    fun giveItem(id: String, count: Int): Boolean {
        if (!player.addItem(id, count, data)) {
            toast("背包已满或负重超限", "danger")
            return false
        }
        val name = data.items[id]?.name ?: id
        playSound("pickup")
        toast("获得 $name ×$count")
        notifyReady(quests.handleEvent("collect_items", id, count))
        return true
    }

    fun useItem(id: String) {
        val msg = player.useItem(id, data)
        toast(msg, "good")
    }

    fun equipItem(id: String) {
        val msg = player.equipItem(id, data)
        toast(msg, "good")
    }

    fun quickHeal() {
        fun tryUse(id: String): Boolean {
            if (player.countItem(id) > 0) { useItem(id); return true }
            return false
        }
        if (player.radiation > 40.0 && tryUse("radiation_pills")) return
        if (player.hp < player.maxHp * 0.65) {
            for (id in listOf("first_aid_kit", "medkit", "medicine", "bandage", "rare_herbs")) if (tryUse(id)) return
        }
        if (player.stamina < 40.0) for (id in listOf("energy_drink", "clean_water", "water")) if (tryUse(id)) return
        for (id in listOf("canned_food", "food", "energy_bar", "jerky")) if (tryUse(id)) return
        toast("当前不需要使用恢复物品")
    }

    fun craft(recipeId: String): Boolean {
        val r = data.recipes[recipeId] ?: return false
        for ((mat, need) in r.materials) {
            if (player.countItem(mat) < need) {
                toast("材料不足：${data.items[mat]?.name ?: mat}", "danger")
                return false
            }
        }
        for ((mat, need) in r.materials) player.removeItem(mat, need)
        val added = ArrayList<Pair<String, Int>>()
        var allAdded = true
        for ((prod, cnt) in r.products) {
            if (!player.addItem(prod, cnt, data)) {
                allAdded = false
                break
            }
            added.add(prod to cnt)
        }
        if (!allAdded) {
            for ((p, c) in added) player.removeItem(p, c)
            for ((m, n) in r.materials) player.addItem(m, n, data)
            toast("背包已满，无法制作", "danger")
            return false
        }
        player.stats["crafted"] = (player.stats["crafted"] ?: 0) + 1
        player.gainXp(r.exp)
        for ((prod, cnt) in r.products) {
            notifyReady(quests.handleEvent("craft_item", prod, cnt))
            notifyReady(quests.handleEvent("collect_items", prod, cnt))
        }
        playSound("craft")
        toast("制作了 ${r.name}", "good")
        return true
    }

    fun attack(aimX: Double, aimY: Double, hasAim: Boolean) {
        if (state != GameState.PLAYING || panel.isNotEmpty() || dialogue.active) return
        if (player.attackCooldown > 0.0 || player.stamina < 5.0) return
        val spec = weaponSpec()
        var ax = aimX
        var ay = aimY
        var aim = hasAim
        if (spec.ranged) {
            if (spec.ammoItem.isNotEmpty()) {
                if (player.countItem(spec.ammoItem) <= 0) {
                    toast("弹药不足：${data.items[spec.ammoItem]?.name ?: spec.ammoItem}", "danger")
                    return
                }
                player.removeItem(spec.ammoItem, 1)
            }
            if (!aim) {
                var bestD = spec.range
                for (e in enemies.enemies) {
                    val d = hypot(e.x - player.x, e.y - player.y)
                    if (d < bestD) { bestD = d; ax = e.x; ay = e.y; aim = true }
                }
            }
        }
        if (aim) player.dir = atan2(ay - player.y, ax - player.x)
        player.attackCooldown = spec.cooldown
        player.attackTimer = 0.22
        player.stamina = max(0.0, player.stamina - 5.0)
        val h = hooks()
        val res = enemies.playerAttack(player, data, h, spec.arc, spec.range, if (spec.ranged) spec.maxTargets else 999)
        wildlife.playerAttack(player, data, h, spec.arc, spec.range)
        if (spec.ranged) {
            val mx = player.x + cos(player.dir) * 20.0
            val my = player.y + sin(player.dir) * 20.0
            val ex = if (res.hit) res.hitX else player.x + cos(player.dir) * spec.range
            val ey = if (res.hit) res.hitY else player.y + sin(player.dir) * spec.range
            addTracer(mx, my, ex, ey, spec.kind)
            addParticleBurst(mx, my, 5, "muzzle")
            screenShake = max(screenShake, if (spec.kind == "shell") 0.22 else 0.1)
        } else if (res.hit) {
            screenShake = max(screenShake, 0.08)
        }
    }

    fun attackAutoAim() {
        if (state != GameState.PLAYING || panel.isNotEmpty() || dialogue.active) return
        val spec = weaponSpec()
        var bestD = spec.range + 20.0
        var tx = player.x + cos(player.dir) * 60.0
        var ty = player.y + sin(player.dir) * 60.0
        var found = false
        for (e in enemies.enemies) {
            val d = hypot(e.x - player.x, e.y - player.y)
            if (d < bestD) { bestD = d; tx = e.x; ty = e.y; found = true }
        }
        if (!found) {
            var bestA = 120.0
            for (a in wildlife.animals) {
                val d = hypot(a.x - player.x, a.y - player.y)
                if (d < bestA) { bestA = d; tx = a.x; ty = a.y; found = true }
            }
        }
        attack(tx, ty, found)
    }

    fun hooks(): CombatHooks = object : CombatHooks {
        override fun onPlayerHurt(dmg: Int) {
            playSound("hurt")
            addFloater(player.x, player.y - 30, "-$dmg", "hurt")
            addParticleBurst(player.x, player.y, 5, "blood")
            screenShake = max(screenShake, 0.18)
            if (!player.alive) gameOver()
        }
        override fun onEnemyKilled(e: EnemyInstance) {
            notifyReady(quests.handleEvent("defeat_enemies", e.type))
            if (e.boss) { toast("你击败了 ${e.name}！", "good"); screenShake = max(screenShake, 0.4) }
        }
        override fun giveItem(id: String, count: Int): Boolean = this@Game.giveItem(id, count)
        override fun toast(msg: String, kind: String) = this@Game.toast(msg, kind)
        override fun addFloater(x: Double, y: Double, text: String, kind: String) = this@Game.addFloater(x, y, text, kind)
        override fun addParticle(x: Double, y: Double, kind: String) = this@Game.addParticle(x, y, kind)
        override fun addParticleBurst(x: Double, y: Double, count: Int, kind: String) = this@Game.addParticleBurst(x, y, count, kind)
        override fun addTracer(x1: Double, y1: Double, x2: Double, y2: Double, kind: String) = this@Game.addTracer(x1, y1, x2, y2, kind)
        override fun shake(amount: Double) { screenShake = max(screenShake, amount) }
        override fun dropLoot(x: Double, y: Double, itemId: String, count: Int): Boolean {
            spawnPickup("item", itemId, count, x, y)
            return true
        }
    }

        fun openDialogue(npcId: String) {
        val npc = data.npcs[npcId] ?: return
        dialogue = DialogueState(active = true, npcId = npcId, topic = "greet")
        dialogue.reply = StorySystem.npcReply(npc, "greet", npcMemory[npcId] ?: emptyList(), clock.isNight, storyTone())
        if (!metNpcs.contains(npcId)) {
            metNpcs.add(npcId)
            notifyReady(quests.handleEvent("meet_npcs", npcId))
        }
        notifyReady(quests.handleEvent("talk_npc", npcId))
    }

    fun dialogueTopic(topic: String) {
        if (!dialogue.active) return
        val npc = data.npcs[dialogue.npcId] ?: return
        dialogue.topic = topic
        val mem = npcMemory.getOrPut(dialogue.npcId) { ArrayList() }
        dialogue.reply = StorySystem.npcReply(npc, topic, mem, clock.isNight, storyTone())
        mem.add("$topic: ${dialogue.reply}")
        if (mem.size > 6) mem.removeAt(0)
    }

    fun closeDialogue() {
        dialogue = DialogueState()
    }

    fun storyTone(): String {
        val s = story.active() ?: return "neutral"
        val b = Json.int(s.params, "brightness", 50)
        return if (b >= 60) "bright" else if (b <= 35) "dark" else "neutral"
    }

    fun npcService(service: String) {
        if (!dialogue.active) return
        val npc = data.npcs[dialogue.npcId] ?: return
        when (service) {
            "healing", "radiation_treatment" -> {
                val cost = if (service == "healing") 20 else 35
                if (player.money < cost) { toast("金币不足（需要 $cost）", "danger"); return }
                player.money -= cost
                if (service == "healing") {
                    player.hp = player.maxHp; player.stamina = player.maxStamina; player.fatigue = 0.0
                    toast("接受了治疗，生命与体力已恢复。", "good")
                } else {
                    player.radiation = 0.0
                    toast("辐射已被清除。", "good")
                }
            }
            "quests" -> {
                if (npc.quests.isNotEmpty()) {
                    val names = npc.quests.mapNotNull { data.quests[it]?.name }.joinToString(" ")
                    toast("任务已记录：$names", "info")
                } else toast("目前没有新的委托。", "info")
            }
            "trade" -> {}
            else -> {
                notifyReady(quests.handleEvent("special_action", service))
                if (service == "meditation") player.mental = min(player.maxMental, player.mental + 20.0)
                if (service == "weapon_training") player.gainXp(15)
                toast("完成服务：$service", "good")
            }
        }
    }

    fun shopStock(shopId: String): List<ShopEntry> {
        val ids = when (shopId) {
            "medical_shop" -> listOf("bandage", "medicine", "first_aid_kit", "antidote", "radiation_pills", "painkiller")
            "weapon_shop" -> listOf("knife", "baseball_bat", "cloth_armor", "leather_armor", "pistol", "ammo_9mm", "shotgun", "ammo_shells", "assault_rifle", "ammo_556", "bow", "arrow")
            "crafting_shop" -> listOf("wood", "metal", "cloth", "rope", "trap", "electronic")
            "tech_shop" -> listOf("electronic", "battery", "research_data", "solar_panel", "glow_lantern")
            else -> listOf("food", "water", "bandage", "cloth", "materials", "knife", "ammo_9mm", "arrow")
        }
        return ids.mapNotNull { id ->
            val def = data.items[id] ?: return@mapNotNull null
            ShopEntry(id, max(1, kotlin.math.ceil(def.value * 1.5).toInt()))
        }
    }

    fun buyItem(itemId: String, price: Int) {
        if (player.money < price) { toast("金币不足", "danger"); return }
        if (player.weight(data) + (data.items[itemId]?.weight ?: 0.2) > player.capacity(data)) { toast("背包已满", "danger"); return }
        player.money -= price
        giveItem(itemId, 1)
        player.stats["trades"] = (player.stats["trades"] ?: 0) + 1
        notifyReady(quests.handleEvent("trade", itemId))
        toast("购买了 ${data.items[itemId]?.name ?: itemId}", "good")
    }

    fun sellItem(itemId: String) {
        if (player.countItem(itemId) <= 0) return
        val def = data.items[itemId]
        val price = if (def != null) max(1, kotlin.math.floor(def.value * 0.6).toInt()) else 1
        player.removeItem(itemId, 1)
        player.money += price
        player.stats["trades"] = (player.stats["trades"] ?: 0) + 1
        notifyReady(quests.handleEvent("trade", itemId))
        toast("出售了 ${def?.name ?: itemId}，获得 $price 金币", "good")
    }

    fun deliverClinic() {
        if (player.countItem("medicine") >= 5 && player.countItem("rare_herbs") >= 3) {
            player.removeItem("medicine", 5)
            player.removeItem("rare_herbs", 3)
            notifyReady(quests.handleEvent("deliver_items", "clinic"))
            toast("已将物资送到诊所。", "good")
        } else toast("需要 药品×5 与 稀有草药×3", "danger")
    }

    fun claimQuest(id: String) {
        val q = data.quests[id] ?: return
        val st = quests.states[id] ?: return
        if (st.status != "ready") return
        player.gainXp(q.rewardExp)
        player.money += q.rewardMoney
        for ((item, cnt) in q.rewardItems) {
            if (!player.addItem(item, cnt, data)) player.inventory.add(InvEntry(item, cnt))
        }
        quests.claim(id)
        if (q.category == "side") notifyReady(quests.handleEvent("complete_quests", "side"))
        checkStoryUnlocks()
        toast("领取任务奖励：${q.name}", "good")
    }

    fun selectCrop(cropId: String) {
        if (data.crops.containsKey(cropId)) selectedCrop = cropId
    }

    fun plantSelectedAtPlot(plotId: Int): Boolean {
        val c = data.crops[selectedCrop] ?: return false
        if (player.money < c.seedCost) { toast("金币不足（种子需要 ${c.seedCost}）", "danger"); return false }
        if (!farm.plantAtPlot(plotId, selectedCrop, data)) return false
        player.money -= c.seedCost
        notifyReady(quests.handleEvent("plant_crops", selectedCrop))
        addParticleBurst(player.x, player.y, 6, "leaf")
        toast("种下了 ${c.name}", "good")
        return true
    }

    fun plantCrop(cropId: String, locationId: String) {
        val c = data.crops[cropId] ?: return
        if (player.money < c.seedCost) { toast("金币不足（种子需要 ${c.seedCost}）", "danger"); return }
        player.money -= c.seedCost
        farm.plant(cropId, locationId, data)
        notifyReady(quests.handleEvent("plant_crops", cropId))
        toast("种下了 ${c.name}", "good")
    }

    fun waterPlot(plotId: Int) {
        if (farm.water(plotId)) toast("已浇水")
    }

    fun removeWeedsAt(plotId: Int) {
        if (farm.removeWeeds(plotId)) {
            notifyReady(quests.handleEvent("farm_action", "remove_weeds"))
            toast("清除了杂草")
        } else toast("这块地没有杂草")
    }

    fun harvestPlot(plotId: Int) {
        if (!farm.canHarvest(plotId, data)) { toast("作物尚未成熟", "info"); return }
        val res = farm.harvest(plotId, data)
        if (!res.ok) return
        for ((item, cnt) in res.items) {
            if (player.addItem(item, cnt, data)) notifyReady(quests.handleEvent("collect_items", item, cnt))
        }
        player.gainXp(res.exp)
        notifyReady(quests.handleEvent("harvest_crops", res.cropId))
        toast("收获作物：${data.crops[res.cropId]?.name ?: res.cropId}", "good")
    }

    fun readStory(id: String) {
        val s = story.find(id) ?: return
        val first = !story.read.contains(id)
        story.markRead(id)
        if (first) {
            player.stats["storiesRead"] = (player.stats["storiesRead"] ?: 0) + 1
            notifyReady(quests.handleEvent("read_document", id))
        }
    }

    fun generateNewStory(params: StoryParams) {
        story.generateNew(params, world.seedText + "|" + System.currentTimeMillis() + "|" + NoiseUtil.rand01(rng))
        saveGlobalLibrary()
        toast("剧情生成器写出了新故事。", "story")
    }

    fun continueStory(): Boolean {
        val ok = story.continueActive()
        if (ok) saveGlobalLibrary()
        return ok
    }

    fun submitStory(title: String, author: String, content: String): StoryDef? {
        val s = story.publishSubmission(title, author, content) ?: return null
        saveGlobalLibrary()
        return s
    }

    fun checkStoryUnlocks() {
        if (state != GameState.PLAYING) return
        val newly = story.checkUnlocks(world.discovered, quests.completedIds(), clock.day, farm.plots.size, player.currentLocation)
        for (title in newly) toast("故事书解锁：$title", "story")
    }

    fun gameOver() {
        if (state == GameState.DEAD) return
        state = GameState.DEAD
        player.alive = false
        panel = ""
        dialogue = DialogueState()
    }

    fun revive() {
        player.alive = true
        player.hp = kotlin.math.round(player.maxHp * 0.6)
        player.stamina = 60.0
        player.radiation = max(0.0, player.radiation - 30.0)
        val start = world.locations["starting_area"]
        if (start != null) {
            player.x = start.x * World.LOC_SCALE
            player.y = start.y * World.LOC_SCALE
        }
        player.hasTarget = false
        state = GameState.PLAYING
        panel = ""
        dialogue = DialogueState()
        toast("你在营地的帐篷里醒来。", "info")
        save("auto")
    }

    fun buildSavePayload(): LinkedHashMap<String, Any?> {
        val active = story.active()
        val sj = story.serializeLibrary()
        sj["activeStoryId"] = story.activeStoryId
        sj["unlocked"] = story.unlocked.toList()
        sj["read"] = story.read.toList()
        return Json.obj(
            "meta" to Json.obj(
                "name" to saveName, "seed" to world.seedText, "day" to clock.day,
                "level" to player.level, "storyTitle" to (active?.title ?: ""),
            ),
            "clock" to clock.serialize(),
            "world" to world.serialize(),
            "player" to player.serialize(),
            "quests" to quests.serialize(),
            "farm" to farm.serialize(),
            "story" to sj,
            "settings" to config.toJson(),
            "selectedCrop" to selectedCrop,
            "searchedContainers" to containers.filter { it.searched }.map { it.id },
            "flags" to Json.obj(
                "labLooted" to labLooted, "metNpcs" to metNpcs.toList(),
                "day" to day, "weather" to weather,
            ),
            "npcMemory" to LinkedHashMap(npcMemory),
        )
    }

    fun save(slot: String): Boolean {
        if (state == GameState.TITLE) return false
        val ok = saves.save(slot, buildSavePayload())
        if (ok && slot != "auto") toast("游戏已保存", "good")
        return ok
    }

    fun load(slot: String): Boolean {
        val j = saves.load(slot)
        if (j == null) {
            toast("没有可读取的存档", "danger")
            return false
        }
        return applySave(j)
    }

    fun applySave(j: Map<String, Any?>): Boolean {
        reloadDataWithMods()
        val storyMap = Json.asMap(j["story"])
        story.loadLibrary(storyMap)
        story.activeStoryId = Json.str(storyMap, "activeStoryId", story.activeStoryId)
        story.unlocked.clear()
        for (u in Json.strList(storyMap, "unlocked")) story.unlocked.add(u)
        if (story.unlocked.isEmpty()) story.unlocked.addAll(baseData.defaultStories)
        story.read.clear()
        for (r in Json.strList(storyMap, "read")) story.read.add(r)
        if (j.containsKey("world")) world.load(Json.asMap(j["world"]), data)
        player = Player()
        if (j.containsKey("player")) player.load(Json.asMap(j["player"]), data)
        if (j.containsKey("clock")) clock.load(Json.asMap(j["clock"]))
        quests.init(data)
        if (j.containsKey("quests")) quests.load(Json.asMap(j["quests"]))
        farm.reset()
        if (j.containsKey("farm")) farm.load(Json.asList(j["farm"]))
        if (farm.plots.isEmpty()) farm.seedEmptyPlots(listOf("starting_area", "abandoned_farm", "farmhouse"))
        selectedCrop = Json.str(j, "selectedCrop", "rice")
        if (!data.crops.containsKey(selectedCrop)) selectedCrop = "rice"
        particles.clear(); tracers.clear(); screenShake = 0.0
        pickups.clear(); nextPickupId = 1; stepTimer = 0.0
        initContainers()
        for (v in Json.asList(j["searchedContainers"])) {
            val cid = (v as? Number)?.toInt() ?: continue
            containers.firstOrNull { it.id == cid }?.searched = true
        }
        enemies.reset()
        wildlife.reset()
        metNpcs.clear()
        val flags = Json.asMap(j["flags"])
        labLooted = Json.bool(flags, "labLooted", false)
        for (n in Json.strList(flags, "metNpcs")) metNpcs.add(n)
        day = Json.int(flags, "day", clock.day)
        weather = Json.str(flags, "weather", "clear")
        temperature = world.temperatureAt(day, clock.hour.toInt(), weather)
        lastWeatherHour = clock.hour.toInt()
        npcMemory.clear()
        for ((k, v) in Json.asMap(j["npcMemory"])) {
            val list = ArrayList<String>()
            for (item in Json.asList(v)) if (item is String) list.add(item)
            npcMemory[k] = list
        }
        if (j.containsKey("settings")) config.load(Json.asMap(j["settings"]))
        saveSettings()
        saveName = Json.str(Json.asMap(j["meta"]), "name", player.name)
        if (story.activeStoryId.isEmpty() || story.find(story.activeStoryId) == null) {
            if (story.official.isNotEmpty()) story.activeStoryId = story.official.first().id
        }
        state = GameState.PLAYING
        panel = ""
        dialogue = DialogueState()
        autosaveTimer = config.autosaveInterval.toDouble()
        discoverLocation(if (player.currentLocation.isEmpty()) "starting_area" else player.currentLocation)
        toast("读取存档：$saveName", "good")
        return true
    }

    fun returnToTitle() {
        if (state == GameState.PLAYING && player.alive) save("auto")
        saveGlobalLibrary()
        saveSettings()
        state = GameState.TITLE
        panel = ""
        dialogue = DialogueState()
    }
}
