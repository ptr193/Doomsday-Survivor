package com.doomsdaysurvivor.core

data class ModInfo(
    var id: String = "",
    var name: String = "",
    var version: String = "1.0.0",
    var author: String = "",
    var description: String = "",
    var data: Map<String, Any?> = emptyMap(),
    var enabled: Boolean = true,
    var official: Boolean = true,
    var sourcePath: String = "",
)

class ModManager {
    val mods = ArrayList<ModInfo>()

    fun loadFrom(files: Map<String, String>) {
        mods.clear()
        val indexText = files["mods/index.json"] ?: return
        val index = Json.asMap(Json.parse(indexText))
        for (rel in Json.strList(index, "mods")) {
            val text = files["mods/$rel"] ?: continue
            try {
                addMod(Json.asMap(Json.parse(text)), "mods/$rel", true)
            } catch (e: Exception) {
                // 忽略损坏的 MOD
            }
        }
    }

    fun addMod(j: Map<String, Any?>, source: String = "", official: Boolean = false): Boolean {
        if (!j.containsKey("id") || !j.containsKey("name")) return false
        val m = ModInfo(
            id = Json.str(j, "id"),
            name = Json.str(j, "name"),
            version = Json.str(j, "version", "1.0.0"),
            author = Json.str(j, "author", "未知"),
            description = Json.str(j, "description"),
            data = j, official = official, sourcePath = source,
        )
        val idx = mods.indexOfFirst { it.id == m.id }
        if (idx >= 0) mods[idx] = m else mods.add(m)
        return true
    }

    fun importFromText(text: String): Boolean {
        return try {
            addMod(Json.asMap(Json.parse(text)), "", false)
        } catch (e: Exception) {
            false
        }
    }

    fun toggle(id: String) {
        mods.firstOrNull { it.id == id }?.let { it.enabled = !it.enabled }
    }

    fun isEnabled(id: String): Boolean = mods.firstOrNull { it.id == id }?.enabled ?: false

    fun apply(data: GameData) {
        for (m in mods) {
            if (!m.enabled) continue
            val j = m.data
            val itemsMap = Json.asMap(j["items"])
            for ((id, raw) in itemsMap) {
                val v = Json.asMap(raw)
                data.items[id] = ItemDef(
                    id = id, name = Json.str(v, "name", id), type = Json.str(v, "type", "special"),
                    description = Json.str(v, "description", Json.str(v, "desc")),
                    equipSlot = Json.str(v, "equip_slot"),
                    weight = Json.double(v, "weight", 0.2), value = Json.double(v, "value", 1.0),
                    damage = Json.int(v, "damage"), defense = Json.int(v, "defense"),
                    healthRestore = Json.int(v, "health_restore"), staminaRestore = Json.int(v, "stamina_restore"),
                    mentalRestore = Json.int(v, "mental_restore"),
                    stackable = Json.bool(v, "stackable", true),
                    maxStack = Json.int(v, "max_stack", if (Json.bool(v, "stackable", true)) 20 else 1),
                )
            }
            for (raw in Json.asList(j["recipes"])) {
                val r = Json.asMap(raw)
                val id = Json.str(r, "id"); if (id.isEmpty()) continue
                val materials = LinkedHashMap<String, Int>()
                for ((k, v) in Json.asMap(r["inputs"])) if (v is Number) materials[k] = v.toInt()
                for ((k, v) in Json.intMap(r, "materials")) materials[k] = v
                val products = LinkedHashMap<String, Int>()
                val out = Json.str(r, "output")
                if (out.isNotEmpty()) products[out] = Json.int(r, "count", 1)
                for ((k, v) in Json.intMap(r, "products")) products[k] = v
                if (products.isEmpty()) continue
                data.recipes[id] = RecipeDef(
                    id = id, name = Json.str(r, "name", id), category = Json.str(r, "category", "mod"),
                    description = Json.str(r, "description", Json.str(r, "desc")),
                    exp = Json.int(r, "exp", 20), materials = materials, products = products,
                )
            }
            for (raw in Json.asList(j["stories"])) {
                val s = Json.asMap(raw)
                val id = Json.str(s, "id"); if (id.isEmpty()) continue
                val st = StoryDef(
                    id = id, title = Json.str(s, "title", id), author = Json.str(s, "author", m.author),
                    category = Json.str(s, "category", "MOD故事"), summary = Json.str(s, "summary"),
                    official = false, sourceMod = m.id,
                )
                val contentList = Json.asList(s["content"])
                if (contentList.isNotEmpty()) {
                    for (p in contentList) if (p is String) {
                        st.paragraphs.add(p)
                        st.content += "$p\n\n"
                    }
                } else {
                    st.content = Json.str(s, "content")
                    st.paragraphs.add(st.content)
                }
                if (st.summary.isEmpty()) st.summary = st.content.take(40).replace("\n", " ")
                data.stories[id] = st
            }
            for (raw in Json.asList(j["quests"])) {
                val q = Json.asMap(raw)
                val id = Json.str(q, "id"); if (id.isEmpty()) continue
                val targetMap = Json.asMap(q["target"])
                val obj = ObjectiveDef(
                    id = "mod_obj", description = Json.str(q, "description", Json.str(q, "desc")),
                    type = Json.str(q, "event", "craft_item"), target = Json.str(targetMap, "item", "any"),
                    required = Json.int(q, "need", 1),
                )
                val rw = Json.asMap(q["reward"])
                data.quests[id] = QuestDef(
                    id = id, name = Json.str(q, "name", id), category = Json.str(q, "category", "mod"),
                    description = obj.description, objectives = mutableListOf(obj),
                    rewardExp = Json.int(rw, "xp", 50), rewardMoney = 20,
                    rewardItems = Json.intMap(rw, "items"),
                )
            }
        }
    }

    fun serialize(): List<Map<String, Any?>> = mods.map {
        Json.obj(
            "id" to it.id, "name" to it.name, "version" to it.version, "author" to it.author,
            "description" to it.description, "enabled" to it.enabled, "official" to it.official,
        )
    }
}
