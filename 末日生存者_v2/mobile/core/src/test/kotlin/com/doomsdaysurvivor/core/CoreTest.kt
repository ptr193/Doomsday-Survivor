package com.doomsdaysurvivor.core

import java.io.File
import kotlin.math.abs
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertTrue

class MemoryStorage : SaveStorage {
    val files = LinkedHashMap<String, String>()
    override fun readFile(path: String): String? = files[path]
    override fun writeFile(path: String, text: String) { files[path] = text }
    override fun deleteFile(path: String) { files.remove(path) }
}

class CoreTest {
    private fun sharedDir(): File {
        val candidates = listOf(File("../../shared"), File("../shared"), File("shared"))
        return candidates.first { File(it, "data/items.json").exists() }
    }

    private fun loadAssetFiles(): Map<String, String> {
        val root = sharedDir()
        val out = LinkedHashMap<String, String>()
        for (f in File(root, "data").listFiles() ?: emptyArray()) {
            if (f.isFile && f.extension == "json") out["data/${f.name}"] = f.readText()
        }
        for (f in File(root, "data/stories").listFiles() ?: emptyArray()) {
            if (f.isFile && f.extension == "txt") out["stories/${f.name}"] = f.readText()
        }
        val modsDir = File(root, "mods")
        if (modsDir.exists()) {
            for (f in modsDir.walkTopDown()) {
                if (f.isFile && f.extension == "json") {
                    out["mods/${f.relativeTo(modsDir).path.replace('\\', '/')}"] = f.readText()
                }
            }
        }
        return out
    }

    @Test
    fun testDataLoadsOriginalContent() {
        val data = GameData.load(loadAssetFiles())
        assertTrue(data.items.size >= 90, "items=${data.items.size}")
        assertEquals(22, data.enemies.size)
        assertEquals(13, data.quests.size)
        assertTrue(data.recipes.size >= 30, "recipes=${data.recipes.size}")
        assertEquals(15, data.npcs.size)
        assertEquals(9, data.terrains.size)
        assertEquals(11, data.crops.size)
        assertEquals(11, data.wildlife.size)
        assertEquals(19, data.locations.size)
        assertEquals(16, data.stories.size)
        assertEquals(8, data.items["knife"]!!.damage)
        assertTrue(data.enemies["mutant_behemoth"]!!.boss)
        assertEquals(3, data.quests["main_01"]!!.objectives.size)
        assertEquals(2, data.recipes["make_knife"]!!.materials["metal"])
    }

    @Test
    fun testPerlinAndWorld() {
        val data = GameData.load(loadAssetFiles())
        val p1 = PerlinNoise2D(42)
        val p2 = PerlinNoise2D(42)
        for (i in 0 until 20) {
            assertTrue(abs(p1.fbm(i * 0.13, i * 0.29, 4) - p2.fbm(i * 0.13, i * 0.29, 4)) < 1e-12)
        }
        val w1 = World(); val w2 = World()
        w1.init("kt-seed", data); w2.init("kt-seed", data)
        for (i in 0 until 30) assertEquals(w1.terrainAt(i * 50.0, i * 37.0, data), w2.terrainAt(i * 50.0, i * 37.0, data))
        assertTrue(w1.discovered.contains("starting_area"))
        var foundNode = false
        outer@ for (ty in 0 until 25) for (tx in 0 until 25) {
            val n = w1.nodeAt(tx, ty, data)
            if (n.exists) {
                foundNode = true
                assertTrue(data.items.containsKey(n.itemId))
                assertTrue(w1.harvestAt(tx, ty, data).exists)
                assertFalse(w1.nodeAt(tx, ty, data).exists)
                break@outer
            }
        }
        assertTrue(foundNode)
    }

    @Test
    fun testPlayer() {
        val data = GameData.load(loadAssetFiles())
        val p = Player()
        p.name = "测试员"
        assertTrue(p.addItem("wood", 3, data))
        assertEquals(3, p.countItem("wood"))
        assertTrue(p.addItem("knife", 1, data))
        assertTrue(p.equipItem("knife", data).contains("已装备"))
        assertEquals("knife", p.equipment["weapon"])
        assertTrue(p.attackPower(data) > 8.0)
        p.hp = 50.0
        p.addItem("bandage", 1, data)
        p.useItem("bandage", data)
        assertTrue(p.hp > 50.0)
        val lv = p.level
        p.gainXp(150)
        assertTrue(p.level > lv)
        val p2 = Player()
        p2.load(p.serialize(), data)
        assertEquals("测试员", p2.name)
        assertEquals(3, p2.countItem("wood"))
        assertEquals("knife", p2.equipment["weapon"])
    }

    @Test
    fun testQuests() {
        val data = GameData.load(loadAssetFiles())
        val qs = QuestSystem()
        qs.init(data)
        assertEquals("active", qs.states["main_01"]!!.status)
        assertEquals("locked", qs.states["main_02"]!!.status)
        qs.handleEvent("explore_location", "starting_area")
        repeat(5) { qs.handleEvent("collect_items", "materials", 1) }
        qs.handleEvent("craft_item", "bandage", 1)
        assertEquals("ready", qs.states["main_01"]!!.status)
        assertTrue(qs.claim("main_01"))
        assertEquals("claimed", qs.states["main_01"]!!.status)
        assertEquals("active", qs.states["main_02"]!!.status)
    }

    @Test
    fun testStory() {
        val data = GameData.load(loadAssetFiles())
        val params = StoryParams(mode = "pre", goodness = 80, brightness = 80, richness = 80, coherence = 90, horror = "partial")
        val s1 = StoryGenerator.generate(params, "seed-x")
        val s2 = StoryGenerator.generate(params, "seed-x")
        assertEquals(s1.title, s2.title)
        assertTrue(s1.finished)
        assertTrue(s1.chapterTitles.size >= 4)
        val live = StoryGenerator.generate(params.copy(mode = "live"), "seed-y")
        assertFalse(live.finished)
        var guard = 0
        while (!live.finished && guard++ < 20) StoryGenerator.continueStory(live)
        assertTrue(live.finished)

        val ss = StorySystem()
        ss.init(data)
        assertEquals(16, ss.official.size)
        assertTrue(ss.unlocked.contains("core_whisper"))
        assertEquals(null, ss.publishSubmission("", "a", "short"))
        val sub = ss.publishSubmission("我的废土", "阿明", "这是一段足够长的废土故事正文。")
        assertNotNull(sub)
        assertTrue(sub.status.contains("创作基金"))
        ss.modStories.add(s1); ss.generated.add(s1)
        assertTrue(ss.all().size >= 18)
        val reply = StorySystem.npcReply(data.npcs["wandering_merchant"]!!, "greet", listOf("上次买了绷带"), true, "dark")
        assertTrue(reply.isNotEmpty())
        ss.checkUnlocks(setOf("research_lab"), emptySet(), 1, 0, "research_lab")
        assertTrue(ss.unlocked.contains("origin_01"))
    }

    @Test
    fun testMods() {
        val files = loadAssetFiles()
        val data = GameData.load(files)
        val mm = ModManager()
        mm.loadFrom(files)
        assertTrue(mm.mods.isNotEmpty())
        mm.apply(data)
        assertTrue(data.items.containsKey("official_beacon"))
        assertTrue(data.stories.containsKey("s_lighthouse"))
        assertTrue(data.quests.containsKey("q_mod_beacon"))
        assertTrue(mm.importFromText("""{"id":"x","name":"X","version":"1.0.0","items":{"charm":{"name":"护符","type":"special"}}}"""))
        mm.apply(data)
        assertTrue(data.items.containsKey("charm"))
        mm.toggle("x")
        assertFalse(mm.isEnabled("x"))
    }

    @Test
    fun testCombatAndFarm() {
        val data = GameData.load(loadAssetFiles())
        val es = EnemySystem()
        val p = Player()
        p.x = 1200.0; p.y = 1200.0; p.dir = 0.0
        p.addItem("knife", 1, data); p.equipItem("knife", data)
        val e = es.spawn("mutant_wolf", 1230.0, 1200.0, data)
        e.hp = 1.0
        es.enemies.add(e)
        val before = p.stats["kills"] ?: 0
        es.playerAttack(p, data, object : CombatHooks {})
        assertEquals(before + 1, p.stats["kills"])

        val fs = FarmingSystem()
        val plot = fs.plant("rice", "abandoned_farm", data)!!
        assertFalse(fs.canHarvest(plot.id, data))
        val days = data.crops["rice"]!!.growthStages * data.crops["rice"]!!.growthDaysPerStage + 2
        repeat(days) { fs.water(plot.id); fs.advanceDay(data) }
        assertTrue(fs.canHarvest(plot.id, data))
        val hr = fs.harvest(plot.id, data)
        assertTrue(hr.ok)
        assertTrue(hr.items.containsKey(data.crops["rice"]!!.harvestProduct))
    }

    @Test
    fun testSaveAndTamper() {
        val storage = MemoryStorage()
        val sm = SaveManager(storage, "saves")
        assertTrue(sm.save("1", Json.obj("meta" to Json.obj("name" to "A"), "value" to 1)))
        val loaded = sm.load("1")
        assertNotNull(loaded)
        assertEquals(1, Json.int(loaded, "value"))
        // 篡改格式（缺 format）应被拒绝
        storage.writeFile("saves/slot_1.json", """{"value":999}""")
        assertEquals(null, sm.load("1"))
        // 兼容 C++ 端信封格式（忽略签名校验，仅取 payload）
        val payload = Json.stringify(Json.obj("format" to "doomsday-survivor-save", "version" to 2, "value" to 7))
        storage.writeFile("saves/slot_2.json", """{"signature":"deadbeef","payload":$payload}""")
        val fromCpp = sm.load("2")
        assertNotNull(fromCpp)
        assertEquals(7, Json.int(fromCpp, "value"))
    }

    @Test
    fun testGameIntegration() {
        val files = loadAssetFiles()
        val storage = MemoryStorage()
        val game = Game()
        game.init(files, "saves", storage)
        assertEquals(GameState.TITLE, game.state)
        assertTrue(game.data.items.size >= 90)
        val params = StoryParams(mode = "pre", goodness = 70, brightness = 70, richness = 60, coherence = 80, horror = "none")
        game.newGame("阿兔", "kt-integration", "generate", params)
        assertEquals(GameState.PLAYING, game.state)
        assertEquals("阿兔", game.player.name)
        assertEquals("kt-integration", game.world.seedText)
        assertEquals(1, game.story.generated.size)
        assertNotNull(game.story.active())
        assertTrue(game.player.discoveredLocations.contains("starting_area"))
        assertEquals("active", game.quests.states["main_01"]!!.status)
        assertTrue((game.quests.states["main_01"]!!.objectives["explore_start"] ?: 0) >= 1)

        game.player.addItem("cloth", 4, game.data)
        assertTrue(game.craft("make_bandage"))
        assertTrue(game.player.countItem("bandage") >= 2)

        game.player.addItem("metal", 4, game.data)
        val moneyBefore = game.player.money
        game.buyItem("food", 10)
        assertEquals(moneyBefore - 10, game.player.money)

        // 采集
        var harvested = false
        loop@ for (r in 0 until 12) {
            for (dy in -r..r) for (dx in -r..r) {
                val tx = (game.player.x / World.TILE).toInt() + dx
                val ty = (game.player.y / World.TILE).toInt() + dy
                val node = game.world.nodeAt(tx, ty, game.data)
                if (!node.exists) continue
                game.player.x = node.x; game.player.y = node.y
                val before = game.player.stats["gathered"] ?: 0
                game.interact()
                assertTrue((game.player.stats["gathered"] ?: 0) > before)
                harvested = true
                break@loop
            }
        }
        assertTrue(harvested)

        val loc = game.world.locations["north_forest"]!!
        game.player.x = loc.x * World.LOC_SCALE
        game.player.y = loc.y * World.LOC_SCALE
        game.exploreLocation("north_forest")
        assertTrue(game.world.explored.contains("north_forest"))
        assertTrue(game.world.discovered.contains("north_forest"))

        assertTrue(game.save("2"))
        game.player.hp = 1.0
        assertTrue(game.load("2"))
        assertEquals("阿兔", game.player.name)
        assertTrue(game.player.hp > 1.0)
        assertEquals("kt-integration", game.world.seedText)
        assertNotNull(game.story.active())

        val npcLoc = game.world.locations["starting_area"]!!
        game.player.x = npcLoc.x * World.LOC_SCALE + 46
        game.player.y = npcLoc.y * World.LOC_SCALE + 34
        game.openDialogue("wandering_merchant")
        assertTrue(game.dialogue.active)
        game.dialogueTopic("world")
        assertTrue(game.dialogue.reply.isNotEmpty())
        game.closeDialogue()

        game.gameOver()
        assertEquals(GameState.DEAD, game.state)
        game.revive()
        assertEquals(GameState.PLAYING, game.state)
        assertTrue(game.player.alive)
    }

    @Test
    fun testCrossPlatformSaveInterop() {
        val files = loadAssetFiles()
        val shared = sharedDir()
        val fixtures = File(shared, "fixtures")
        fixtures.mkdirs()

        // 1. 读取 C++ 端生成的存档（信封格式）
        val cppFixture = File(fixtures, "save_from_cpp.json")
        if (cppFixture.exists()) {
            val storage = MemoryStorage()
            storage.writeFile("saves/slot_1.json", cppFixture.readText())
            val game = Game()
            game.init(files, "saves", storage)
            assertTrue(game.load("1"), "Kotlin 应能读取 C++ 存档")
            assertEquals(GameState.PLAYING, game.state)
            assertEquals("阿兔", game.player.name)
            assertEquals("cpp-integration", game.world.seedText)
            assertNotNull(game.story.active())
            assertTrue(game.data.items.size >= 90)
        }

        // 2. 生成 Kotlin 端存档供 C++ 测试读取
        val storage = MemoryStorage()
        val game = Game()
        game.init(files, "saves", storage)
        val params = StoryParams(mode = "pre", goodness = 70, brightness = 70, richness = 60, coherence = 80, horror = "none")
        game.newGame("阿兔", "kt-integration", "generate", params)
        game.player.addItem("wood", 2, game.data)
        game.save("2")
        val text = storage.readFile("saves/slot_2.json")
        assertNotNull(text)
        File(fixtures, "save_from_kotlin.json").writeText(text!!)
        // 自检：同一存档重新加载
        val game2 = Game()
        game2.init(files, "saves", storage)
        assertTrue(game2.load("2"))
        assertEquals("阿兔", game2.player.name)
        assertEquals("kt-integration", game2.world.seedText)
        assertEquals(3, game2.player.countItem("wood"))
    }

    @Test
    fun testActionCombatWorldFarmAndTelegraph() {
        val files = loadAssetFiles()
        val storage = MemoryStorage()
        val game = Game()
        game.init(files, "saves", storage)
        val params = StoryParams(mode = "pre", goodness = 70, brightness = 70, richness = 60, coherence = 80, horror = "none")
        game.newGame("阿兔", "action-test", "generate", params)
        // 世界农田空地块可直接互动种植
        assertTrue(game.farm.plots.isNotEmpty())
        val pos = game.plotWorldPos(0)
        game.player.x = pos.first
        game.player.y = pos.second
        val near = game.nearestInteractable()
        assertEquals(Interactable.FARM, near.type)
        game.interact()
        assertTrue(game.farm.plots[0].cropId.isNotEmpty())

        // 远程武器：消耗弹药、命中敌人
        game.player.addItem("pistol", 1, game.data)
        game.player.addItem("ammo_9mm", 5, game.data)
        game.equipItem("pistol")
        assertEquals("pistol", game.player.equipment["weapon"])
        val e = game.enemies.spawn("mutant_rat", game.player.x + 120, game.player.y, game.data)
        e.hp = 100.0; e.maxHp = 100.0
        game.enemies.enemies.add(e)
        game.player.attackCooldown = 0.0
        game.attackAutoAim()
        assertTrue(game.player.countItem("ammo_9mm") <= 5)
        assertTrue(e.hp < 100.0 || e.dead)

        // 玩家受击无敌帧
        val hpBefore = game.player.hp
        game.player.invuln = 0.0
        val d1 = game.player.damage(10.0, game.data)
        val d2 = game.player.damage(10.0, game.data)
        assertTrue(d1 > 0 && d2 == 0)
        assertTrue(game.player.hp < hpBefore)

        // 敌人技能范围预警
        val es = EnemySystem()
        val p = Player(); p.x = 1200.0; p.y = 1200.0
        val spider = es.spawn("giant_spider", 1280.0, 1200.0, game.data)
        spider.specialTimer = 0.0
        es.enemies.add(spider)
        val hooks = object : CombatHooks {}
        es.update(0.016, p, game.world, game.data, hooks)
        assertTrue(es.telegraphs.isNotEmpty())
    }

    @Test
    fun testWorldPickupsStationsCompassAndQuickSlots() {
        val files = loadAssetFiles()
        val storage = MemoryStorage()
        val game = Game()
        game.init(files, "saves", storage)
        game.newGame("阿兔", "world-test", "generate", StoryParams(mode = "pre"))
        // 世界拾取物自动拾取
        val woodBefore = game.player.countItem("wood")
        game.spawnPickup("item", "wood", 2, game.player.x, game.player.y)
        game.updatePickups()
        assertEquals(woodBefore + 2, game.player.countItem("wood"))
        val storyBefore = game.story.read.size
        val unread = game.story.official.first { !game.story.read.contains(it.id) }
        game.spawnPickup("story", unread.id, 1, game.player.x, game.player.y)
        game.updatePickups()
        assertTrue(game.story.read.size > storyBefore)

        // 营地设施互动打开对应面板
        val wb = game.stationPos("starting_area", "workbench")
        game.player.x = wb.first; game.player.y = wb.second
        val near = game.nearestInteractable()
        assertEquals(Interactable.STATION, near.type)
        game.interact()
        assertEquals("crafting", game.panel)
        game.panel = ""

        // 任务指引
        val compass = game.questCompass()
        assertTrue(compass.valid)

        // 快捷物品栏
        game.player.addItem("bandage", 2, game.data)
        assertEquals("bandage", game.quickSlotItem(0))
        assertTrue(game.quickUse(0))
        assertEquals(2, game.player.countItem("bandage"))

        // 补给箱搜索 / 换武器 / 翻滚闪避
        assertTrue(game.containers.isNotEmpty())
        game.player.x = game.containers[0].x
        game.player.y = game.containers[0].y
        val nearCont = game.nearestInteractable()
        assertEquals(Interactable.CONTAINER, nearCont.type)
        game.interact()
        assertTrue(game.containers[0].searched)
        assertTrue(game.pickups.isNotEmpty())
        game.player.addItem("baseball_bat", 1, game.data)
        val wBefore = game.player.equipment["weapon"]
        game.cycleWeapon()
        assertTrue(game.player.equipment["weapon"] != wBefore)
        game.player.stamina = 100.0
        game.dodge()
        assertTrue(game.player.dodgeTimer > 0.0 && game.player.invuln > 0.0)
        assertTrue(game.interactShortLabel().isNotEmpty())
    }
}
