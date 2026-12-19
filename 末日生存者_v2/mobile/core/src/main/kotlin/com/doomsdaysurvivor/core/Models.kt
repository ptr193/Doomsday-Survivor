package com.doomsdaysurvivor.core

import kotlin.math.min

data class ItemDef(
    var id: String = "",
    var name: String = "",
    var type: String = "",
    var description: String = "",
    var equipSlot: String = "",
    var specialEffect: String = "",
    var ammoType: String = "",
    var weight: Double = 0.0,
    var value: Double = 0.0,
    var damage: Int = 0,
    var defense: Int = 0,
    var durability: Int = 0,
    var capacityBonus: Int = 0,
    var healthRestore: Int = 0,
    var staminaRestore: Int = 0,
    var mentalRestore: Int = 0,
    var stackable: Boolean = false,
    var maxStack: Int = 1,
    var efficiency: Double = 1.0,
    var addictive: Boolean = false,
    var caffeine: Boolean = false,
)

data class EnemyDef(
    var id: String = "",
    var name: String = "",
    var description: String = "",
    var level: Int = 1,
    var health: Int = 20,
    var maxHealth: Int = 20,
    var attack: Int = 5,
    var defense: Int = 2,
    var speed: Int = 8,
    var expReward: Int = 10,
    var lootChance: Int = 50,
    var lootTable: Map<String, List<Any?>> = emptyMap(),
    var abilities: List<String> = emptyList(),
    var boss: Boolean = false,
)

data class ObjectiveDef(
    var id: String = "",
    var description: String = "",
    var type: String = "",
    var target: String = "",
    var required: Int = 1,
)

data class QuestDef(
    var id: String = "",
    var name: String = "",
    var category: String = "",
    var description: String = "",
    var difficulty: Int = 1,
    var objectives: MutableList<ObjectiveDef> = mutableListOf(),
    var prerequisites: MutableList<String> = mutableListOf(),
    var rewardExp: Int = 0,
    var rewardMoney: Int = 0,
    var rewardItems: LinkedHashMap<String, Int> = LinkedHashMap(),
    var unlocks: MutableList<String> = mutableListOf(),
    var giverNpc: String = "",
    var storyText: String = "",
    var repeatable: Boolean = false,
)

data class RecipeDef(
    var id: String = "",
    var name: String = "",
    var category: String = "",
    var description: String = "",
    var difficulty: Int = 1,
    var exp: Int = 0,
    var materials: LinkedHashMap<String, Int> = LinkedHashMap(),
    var products: LinkedHashMap<String, Int> = LinkedHashMap(),
)

data class NpcDef(
    var id: String = "",
    var name: String = "",
    var faction: String = "",
    var location: String = "",
    var type: String = "",
    var description: String = "",
    var greeting: String = "",
    var farewell: String = "",
    var topics: LinkedHashMap<String, String> = LinkedHashMap(),
    var services: MutableList<String> = mutableListOf(),
    var quests: MutableList<String> = mutableListOf(),
    var shop: String = "",
    var reputationRequired: Int = 0,
)

data class TerrainDef(
    var id: String = "",
    var name: String = "",
    var description: String = "",
    var color: String = "#555555",
    var resources: LinkedHashMap<String, Double> = LinkedHashMap(),
    var enemies: MutableList<String> = mutableListOf(),
    var safety: Int = 5,
)

data class CropDef(
    var id: String = "",
    var name: String = "",
    var type: String = "",
    var description: String = "",
    var growthStages: Int = 4,
    var growthDaysPerStage: Int = 10,
    var seedCost: Int = 2,
    var waterRequirement: Int = 2,
    var fertilityRequirement: Int = 2,
    var expReward: Int = 10,
    var harvestProduct: String = "food",
    var yieldAmount: List<Int> = listOf(1, 2),
    var seasonPreference: MutableList<String> = mutableListOf(),
    var specialProducts: LinkedHashMap<String, List<Int>> = LinkedHashMap(),
)

data class WildlifeDef(
    var id: String = "",
    var name: String = "",
    var description: String = "",
    var habitats: MutableList<String> = mutableListOf(),
    var loot: LinkedHashMap<String, List<Int>> = LinkedHashMap(),
)

data class LocationDef(
    var id: String = "",
    var name: String = "",
    var description: String = "",
    var terrain: String = "plain",
    var safetyLevel: Int = 5,
    var x: Double = 400.0,
    var y: Double = 400.0,
    var resources: LinkedHashMap<String, Int> = LinkedHashMap(),
    var connectedLocations: MutableList<String> = mutableListOf(),
    var specialEvents: MutableList<String> = mutableListOf(),
    var discovered: Boolean = false,
    var explored: Boolean = false,
)

data class StoryDef(
    var id: String = "",
    var title: String = "",
    var author: String = "",
    var category: String = "",
    var summary: String = "",
    var content: String = "",
    var paragraphs: MutableList<String> = mutableListOf(),
    var chapterTitles: MutableList<String> = mutableListOf(),
    var official: Boolean = true,
    var generated: Boolean = false,
    var finished: Boolean = true,
    var status: String = "",
    var sourceMod: String = "",
    var params: LinkedHashMap<String, Any?> = LinkedHashMap(),
)

data class ActionDef(
    var id: String = "",
    var name: String = "",
    var description: String = "",
    var skill: String = "",
    var staminaCost: Int = 0,
    var timeCost: Int = 0,
    var expReward: Int = 0,
    var staminaRecovery: Int = 0,
    var healthRecovery: Int = 0,
)

class GameData {
    var items = LinkedHashMap<String, ItemDef>()
    var enemies = LinkedHashMap<String, EnemyDef>()
    var quests = LinkedHashMap<String, QuestDef>()
    var recipes = LinkedHashMap<String, RecipeDef>()
    var npcs = LinkedHashMap<String, NpcDef>()
    var terrains = LinkedHashMap<String, TerrainDef>()
    var crops = LinkedHashMap<String, CropDef>()
    var wildlife = LinkedHashMap<String, WildlifeDef>()
    var locations = LinkedHashMap<String, LocationDef>()
    var stories = LinkedHashMap<String, StoryDef>()
    var actions = LinkedHashMap<String, ActionDef>()
    val defaultStories = setOf("core_whisper", "river_pulse", "word_gatherer", "core_echo")

    fun copy(): GameData {
        val d = GameData()
        d.items.putAll(items); d.enemies.putAll(enemies); d.quests.putAll(quests); d.recipes.putAll(recipes)
        d.npcs.putAll(npcs); d.terrains.putAll(terrains); d.crops.putAll(crops); d.wildlife.putAll(wildlife)
        d.locations.putAll(locations); d.stories.putAll(stories); d.actions.putAll(actions)
        return d
    }

    fun ensureSyntheticItems() {
        fun ensure(id: String, name: String, type: String = "special") {
            if (items.containsKey(id)) return
            items[id] = ItemDef(
                id = id, name = name, type = type, description = "特殊物品",
                weight = 0.2, value = 10.0, stackable = true, maxStack = 20,
            )
        }
        for (r in recipes.values) {
            for (pid in r.products.keys) ensure(pid, if (pid == "shelter") "简易庇护所" else pid)
            for (mid in r.materials.keys) ensure(mid, mid, "material")
        }
        for (q in quests.values) {
            for (iid in q.rewardItems.keys) {
                val name = when (iid) {
                    "advanced_map" -> "高级地图"
                    "advanced_tools" -> "高级工具"
                    else -> iid
                }
                ensure(iid, name)
            }
        }
        for (e in enemies.values) for (key in e.lootTable.keys) ensure(key, key, "material")
        fun ensureAmmo(id: String, name: String) {
            ensure(id, name, "ammo")
            items[id] = items[id]!!.copy(description = "枪械/弓使用的弹药", weight = 0.02, value = 1.0, stackable = true, maxStack = 99)
        }
        ensureAmmo("ammo_9mm", "9mm 子弹")
        ensureAmmo("ammo_shells", "霰弹")
        ensureAmmo("ammo_556", "5.56mm 子弹")
        fun addRecipe(id: String, name: String, mats: Map<String, Int>, prods: Map<String, Int>, exp: Int) {
            if (recipes.containsKey(id)) return
            recipes[id] = RecipeDef(id = id, name = name, category = "crafting", description = "制作弹药",
                exp = exp, materials = LinkedHashMap(mats), products = LinkedHashMap(prods))
        }
        addRecipe("r_ammo_9mm", "9mm 子弹 ×6", mapOf("metal" to 1, "materials" to 1), mapOf("ammo_9mm" to 6), 5)
        addRecipe("r_ammo_shells", "霰弹 ×4", mapOf("metal" to 1, "cloth" to 1), mapOf("ammo_shells" to 4), 5)
        addRecipe("r_ammo_556", "5.56mm 子弹 ×8", mapOf("metal" to 2, "materials" to 1), mapOf("ammo_556" to 8), 8)
        addRecipe("r_arrow", "箭矢 ×5", mapOf("wood" to 1, "stone" to 1), mapOf("arrow" to 5), 4)
    }

    companion object {
        fun load(files: Map<String, String>): GameData {
            val d = GameData()
            fun json(path: String): Map<String, Any?> = Json.asMap(Json.parse(files[path] ?: "{}"))

            val itemsRoot = json("data/items.json")
            val itemsMap = if (itemsRoot.containsKey("items")) Json.asMap(itemsRoot["items"]) else itemsRoot
            for ((id, raw) in itemsMap) {
                val j = Json.asMap(raw)
                d.items[id] = ItemDef(
                    id = id,
                    name = Json.str(j, "name", id),
                    type = Json.str(j, "type"),
                    description = Json.str(j, "description"),
                    equipSlot = Json.str(j, "equip_slot"),
                    specialEffect = Json.str(j, "special_effect"),
                    ammoType = Json.str(j, "ammo_type"),
                    weight = Json.double(j, "weight"),
                    value = Json.double(j, "value"),
                    damage = Json.int(j, "damage"),
                    defense = Json.int(j, "defense"),
                    durability = Json.int(j, "durability"),
                    capacityBonus = Json.int(j, "capacity_bonus"),
                    healthRestore = Json.int(j, "health_restore"),
                    staminaRestore = Json.int(j, "stamina_restore"),
                    mentalRestore = Json.int(j, "mental_restore"),
                    stackable = Json.bool(j, "stackable", false),
                    maxStack = Json.int(j, "max_stack", if (Json.bool(j, "stackable", false)) 20 else 1),
                    efficiency = Json.double(j, "efficiency", 1.0),
                    addictive = Json.bool(j, "addictive", false),
                    caffeine = Json.double(j, "caffeine", 0.0) > 0.0,
                )
            }

            for ((id, raw) in json("data/enemies.json")) {
                val j = Json.asMap(raw)
                val hp = Json.int(j, "health", 20)
                val level = Json.int(j, "level", 1)
                val loot = LinkedHashMap<String, List<Any?>>()
                for ((k, v) in Json.asMap(j["loot_table"])) loot[k] = Json.asList(v)
                d.enemies[id] = EnemyDef(
                    id = id, name = Json.str(j, "name", id), description = Json.str(j, "description"),
                    level = level, health = hp, maxHealth = Json.int(j, "max_health", hp),
                    attack = Json.int(j, "attack", 5), defense = Json.int(j, "defense", 2),
                    speed = Json.int(j, "speed", 8), expReward = Json.int(j, "exp_reward", 10),
                    lootChance = Json.int(j, "loot_chance", 50), lootTable = loot,
                    abilities = Json.strList(j, "abilities"),
                    boss = id in setOf("mutant_behemoth", "raider_commander", "rust_colossus", "spore_titan") || level >= 7,
                )
            }

            for ((id, raw) in json("data/quests.json")) {
                val j = Json.asMap(raw)
                val objs = ArrayList<ObjectiveDef>()
                for (o in Json.asList(j["objectives"])) {
                    val om = Json.asMap(o)
                    objs.add(ObjectiveDef(
                        id = Json.str(om, "id"), description = Json.str(om, "description"),
                        type = Json.str(om, "type"), target = Json.str(om, "target"),
                        required = Json.int(om, "required", 1),
                    ))
                }
                val rw = Json.asMap(j["rewards"])
                d.quests[id] = QuestDef(
                    id = id, name = Json.str(j, "name", id), category = Json.str(j, "category", "side"),
                    description = Json.str(j, "description"), difficulty = Json.int(j, "difficulty", 1),
                    objectives = objs, prerequisites = Json.strList(j, "prerequisites"),
                    rewardExp = Json.int(rw, "exp"), rewardMoney = Json.int(rw, "money"),
                    rewardItems = Json.intMap(rw, "items"), unlocks = Json.strList(rw, "unlocks"),
                    giverNpc = Json.str(j, "giver_npc"), storyText = Json.str(j, "story_text"),
                    repeatable = Json.bool(j, "repeatable", false),
                )
            }

            for ((id, raw) in json("data/recipes.json")) {
                val j = Json.asMap(raw)
                d.recipes[id] = RecipeDef(
                    id = id, name = Json.str(j, "name", id), category = Json.str(j, "category"),
                    description = Json.str(j, "description"), difficulty = Json.int(j, "difficulty", 1),
                    exp = Json.int(j, "exp"), materials = Json.intMap(j, "materials"),
                    products = Json.intMap(j, "products"),
                )
            }

            for ((id, raw) in json("data/npcs.json")) {
                val j = Json.asMap(raw)
                val dlg = Json.asMap(j["dialogue"])
                val topics = LinkedHashMap<String, String>()
                for ((k, v) in Json.asMap(dlg["topics"])) if (v is String) topics[k] = v
                d.npcs[id] = NpcDef(
                    id = id, name = Json.str(j, "name", id), faction = Json.str(j, "faction"),
                    location = Json.str(j, "location"), type = Json.str(j, "type"),
                    description = Json.str(j, "description"), greeting = Json.str(dlg, "greeting"),
                    farewell = Json.str(dlg, "farewell"), topics = topics,
                    services = Json.strList(j, "services"), quests = Json.strList(j, "quests"),
                    shop = Json.str(j, "shop"), reputationRequired = Json.int(j, "reputation_required"),
                )
            }

            for ((id, raw) in json("data/terrains.json")) {
                val j = Json.asMap(raw)
                val res = LinkedHashMap<String, Double>()
                for ((k, v) in Json.asMap(j["resources"])) if (v is Number) res[k] = v.toDouble()
                d.terrains[id] = TerrainDef(
                    id = id, name = Json.str(j, "name", id), description = Json.str(j, "description"),
                    color = Json.str(j, "color", "#555555"), resources = res,
                    enemies = Json.strList(j, "enemies"), safety = Json.int(j, "safety", 5),
                )
            }

            for ((id, raw) in json("data/crops.json")) {
                val j = Json.asMap(raw)
                val yield = Json.asList(j["yield_amount"]).mapNotNull { (it as? Number)?.toInt() }
                val special = LinkedHashMap<String, List<Int>>()
                for ((k, v) in Json.asMap(j["special_products"])) {
                    special[k] = Json.asList(v).mapNotNull { (it as? Number)?.toInt() }
                }
                d.crops[id] = CropDef(
                    id = id, name = Json.str(j, "name", id), type = Json.str(j, "type"),
                    description = Json.str(j, "description"), growthStages = Json.int(j, "growth_stages", 4),
                    growthDaysPerStage = Json.int(j, "growth_days_per_stage", 10),
                    seedCost = Json.int(j, "seed_cost", 2), waterRequirement = Json.int(j, "water_requirement", 2),
                    fertilityRequirement = Json.int(j, "fertility_requirement", 2), expReward = Json.int(j, "exp_reward", 10),
                    harvestProduct = Json.str(j, "harvest_product", "food"),
                    yieldAmount = if (yield.size >= 2) yield else listOf(1, 2),
                    seasonPreference = Json.strList(j, "season_preference"), specialProducts = special,
                )
            }

            for ((id, raw) in json("data/wildlife.json")) {
                val j = Json.asMap(raw)
                val loot = LinkedHashMap<String, List<Int>>()
                for ((k, v) in Json.asMap(j["loot"])) {
                    loot[k] = Json.asList(v).mapNotNull { (it as? Number)?.toInt() }
                }
                d.wildlife[id] = WildlifeDef(
                    id = id, name = Json.str(j, "name", id), description = Json.str(j, "description"),
                    habitats = Json.strList(j, "habitats"), loot = loot,
                )
            }

            for ((id, raw) in json("data/locations.json")) {
                val j = Json.asMap(raw)
                d.locations[id] = LocationDef(
                    id = id, name = Json.str(j, "name", id), description = Json.str(j, "description"),
                    terrain = Json.str(j, "terrain", "plain"), safetyLevel = Json.int(j, "safety_level", 5),
                    x = Json.double(j, "x", 400.0), y = Json.double(j, "y", 400.0),
                    resources = Json.intMap(j, "resources"),
                    connectedLocations = Json.strList(j, "connected_locations"),
                    specialEvents = Json.strList(j, "special_events"),
                    discovered = Json.bool(j, "discovered", false), explored = Json.bool(j, "explored", false),
                )
            }

            for ((id, raw) in json("data/actions.json")) {
                val j = Json.asMap(raw)
                d.actions[id] = ActionDef(
                    id = id, name = Json.str(j, "name", id), description = Json.str(j, "description"),
                    skill = Json.str(j, "skill"), staminaCost = Json.int(j, "stamina_cost"),
                    timeCost = Json.int(j, "time_cost"), expReward = Json.int(j, "exp_reward"),
                    staminaRecovery = Json.int(j, "stamina_recovery"), healthRecovery = Json.int(j, "health_recovery"),
                )
            }

            // 官方故事 txt
            for ((path, text) in files) {
                if (!path.startsWith("stories/") || !path.endsWith(".txt")) continue
                val id = path.removePrefix("stories/").removeSuffix(".txt")
                val s = StoryDef(id = id, official = true)
                val body = StringBuilder()
                var first = true
                for (line in text.lines()) {
                    if (first) {
                        first = false
                        if (line.startsWith("#")) {
                            s.title = line.removePrefix("#").trim()
                            continue
                        }
                    }
                    if (s.author.isEmpty() && (line.startsWith("作者") || line.startsWith("作者："))) {
                        val pos = line.indexOf('：').let { if (it < 0) line.indexOf(':') else it }
                        if (pos >= 0) s.author = line.substring(pos + 1).trim()
                        continue
                    }
                    body.append(line).append('\n')
                }
                if (s.title.isEmpty()) s.title = id
                if (s.author.isEmpty()) s.author = "官方"
                s.content = body.toString().trimStart('\n')
                s.summary = s.content.take(48).replace("\n", " ")
                s.category = when {
                    id.startsWith("origin") -> "灾难起源"
                    id.startsWith("character") -> "人物传记"
                    id.startsWith("location") -> "地区历史"
                    id.startsWith("red_dawn") -> "科研日志"
                    id.startsWith("core") -> "核心低语"
                    id.startsWith("mystery") || id.startsWith("epic") -> "神秘档案"
                    else -> "生存手记"
                }
                for (p in s.content.split(Regex("\\n+"))) if (p.isNotBlank()) s.paragraphs.add(p.trim())
                d.stories[id] = s
            }

            d.ensureSyntheticItems()
            return d
        }
    }
}
