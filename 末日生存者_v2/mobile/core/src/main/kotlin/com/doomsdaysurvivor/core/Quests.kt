package com.doomsdaysurvivor.core

data class QuestState(
    var status: String = "locked",
    val objectives: LinkedHashMap<String, Int> = LinkedHashMap(),
)

class QuestSystem {
    var data: GameData? = null
    val states = LinkedHashMap<String, QuestState>()
    val metNpcs = LinkedHashSet<String>()

    fun init(d: GameData) {
        data = d
        states.clear()
        for ((id, q) in d.quests) {
            val st = QuestState(status = if (q.prerequisites.isEmpty()) "active" else "locked")
            for (o in q.objectives) st.objectives[o.id] = 0
            states[id] = st
        }
        for ((id, q) in d.quests) if (q.category == "epic") states[id]!!.status = "locked"
    }

    fun matchesItem(obj: ObjectiveDef, itemId: String): Boolean {
        if (obj.target == "any" || obj.target == itemId) return true
        val def = data?.items?.get(itemId) ?: return false
        return when (obj.target) {
            "materials" -> itemId == "materials" || def.type == "material"
            "medicine" -> itemId == "medicine" || def.type == "medicine"
            "food_water" -> def.type == "food" || def.type == "drink"
            "weapon" -> def.type == "weapon"
            "shelter" -> itemId == "shelter"
            else -> false
        }
    }

    fun handleEvent(type: String, target: String = "", amount: Int = 1, meta: Int = 0): List<String> {
        val readyNow = ArrayList<String>()
        val d = data ?: return readyNow
        for ((qid, st) in states) {
            if (st.status != "active") continue
            val q = d.quests[qid] ?: continue
            var changed = false
            for (obj in q.objectives) {
                if (obj.type != type) continue
                val match = when (type) {
                    "collect_items", "craft_item" -> matchesItem(obj, target)
                    "discover_locations" -> obj.target == "any" || (obj.target == "safe" && meta >= 7)
                    "defeat_enemies", "talk_npc", "read_document", "farm_action", "special_action",
                    "deliver_items", "explore_location" -> obj.target == "any" || obj.target == target
                    else -> true
                }
                if (!match) continue
                val cur = st.objectives[obj.id] ?: 0
                if (cur < obj.required) {
                    st.objectives[obj.id] = kotlin.math.min(obj.required, cur + amount)
                    changed = true
                }
            }
            if (changed && q.objectives.all { (st.objectives[it.id] ?: 0) >= it.required }) {
                st.status = "ready"
                readyNow.add(qid)
            }
        }
        return readyNow
    }

    fun unlockAfterClaim(claimedId: String) {
        val d = data ?: return
        for ((id, q) in d.quests) {
            val st = states[id] ?: continue
            if (st.status != "locked") continue
            if (q.prerequisites.all { states[it]?.status == "claimed" }) st.status = "active"
        }
    }

    fun claim(id: String): Boolean {
        val st = states[id] ?: return false
        if (st.status != "ready") return false
        st.status = "claimed"
        unlockAfterClaim(id)
        return true
    }

    fun completedIds(): Set<String> = states.filterValues { it.status == "claimed" }.keys

    fun progress(qid: String, oid: String): Int = states[qid]?.objectives?.get(oid) ?: 0

    fun serialize(): LinkedHashMap<String, Any?> {
        val j = LinkedHashMap<String, Any?>()
        for ((id, st) in states) {
            j[id] = Json.obj("status" to st.status, "objectives" to LinkedHashMap(st.objectives))
        }
        return j
    }

    fun load(j: Map<String, Any?>) {
        for ((id, raw) in j) {
            val st = states[id] ?: continue
            val m = Json.asMap(raw)
            st.status = Json.str(m, "status", st.status)
            for ((k, v) in Json.asMap(m["objectives"])) if (v is Number) st.objectives[k] = v.toInt()
        }
    }
}
