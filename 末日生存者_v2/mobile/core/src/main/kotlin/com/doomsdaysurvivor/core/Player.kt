package com.doomsdaysurvivor.core

import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

data class InvEntry(var id: String = "", var count: Int = 0)

class Player {
    var name: String = "幸存者"
    var x: Double = 1200.0
    var y: Double = 1200.0
    var dir: Double = 0.0
    var moving: Boolean = false
    var walkPhase: Double = 0.0
    var attackCooldown: Double = 0.0
    var attackTimer: Double = 0.0
    var hitFlash: Double = 0.0
    var invuln: Double = 0.0
    var dodgeTimer: Double = 0.0
    var dodgeCooldown: Double = 0.0
    var dodgeDirX: Double = 0.0
    var dodgeDirY: Double = 0.0

    var hp: Double = 100.0
    var maxHp: Double = 100.0
    var stamina: Double = 100.0
    var maxStamina: Double = 100.0
    var mental: Double = 100.0
    var maxMental: Double = 100.0
    var fatigue: Double = 0.0
    var maxFatigue: Double = 100.0
    var radiation: Double = 0.0
    var maxRadiation: Double = 100.0

    var level: Int = 1
    var xp: Int = 0
    var xpNext: Int = 100
    var money: Int = 0
    val attributes = linkedMapOf(
        "strength" to 5, "agility" to 5, "intelligence" to 5, "endurance" to 5, "luck" to 5,
    )

    val inventory = ArrayList<InvEntry>()
    val equipment = linkedMapOf(
        "weapon" to "", "head" to "", "chest" to "", "legs" to "",
        "backpack" to "", "accessory1" to "", "accessory2" to "",
    )
    val discoveredLocations = LinkedHashSet<String>()
    var currentLocation: String = "starting_area"
    val stats = linkedMapOf("kills" to 0, "gathered" to 0, "crafted" to 0, "storiesRead" to 0, "trades" to 0, "distance" to 0)
    var alive: Boolean = true
    var hasTarget: Boolean = false
    var targetX: Double = 0.0
    var targetY: Double = 0.0

    fun attr(key: String): Int = attributes[key] ?: 5

    fun attackPower(data: GameData): Double {
        var power = 4.0 + attr("strength") * 0.8 + attr("agility") * 0.2
        val wid = equipment["weapon"] ?: ""
        if (wid.isNotEmpty()) data.items[wid]?.let { power += it.damage }
        return power
    }

    fun defense(data: GameData): Double {
        var def = 0.0
        for (id in equipment.values) if (id.isNotEmpty()) def += data.items[id]?.defense ?: 0
        return def + attr("endurance") * 0.2
    }

    fun capacity(data: GameData): Double {
        var cap = 40.0 + attr("strength") * 4.0
        val bid = equipment["backpack"] ?: ""
        if (bid.isNotEmpty()) data.items[bid]?.let { cap += if (it.capacityBonus > 0) it.capacityBonus else 20 }
        return cap
    }

    fun weight(data: GameData): Double {
        var w = 0.0
        for (e in inventory) w += (data.items[e.id]?.weight ?: 0.0) * e.count
        for (id in equipment.values) if (id.isNotEmpty()) w += data.items[id]?.weight ?: 0.0
        return w
    }

    fun countItem(id: String): Int = inventory.firstOrNull { it.id == id }?.count ?: 0

    fun addItem(id: String, count: Int, data: GameData): Boolean {
        val def = data.items[id] ?: return false
        if (weight(data) + def.weight * count > capacity(data) + 0.01) return false
        val maxStack = max(1, def.maxStack)
        var remaining = count
        if (def.stackable) {
            for (e in inventory) {
                if (e.id == id && e.count < maxStack) {
                    val add = min(remaining, maxStack - e.count)
                    e.count += add
                    remaining -= add
                    if (remaining <= 0) return true
                }
            }
        }
        while (remaining > 0) {
            val add = if (def.stackable) min(remaining, maxStack) else 1
            inventory.add(InvEntry(id, add))
            remaining -= add
        }
        return true
    }

    fun removeItem(id: String, count: Int = 1): Boolean {
        var remaining = count
        val it = inventory.iterator()
        while (it.hasNext() && remaining > 0) {
            val e = it.next()
            if (e.id == id) {
                val take = min(remaining, e.count)
                e.count -= take
                remaining -= take
                if (e.count <= 0) it.remove()
            }
        }
        return remaining == 0
    }

    fun equipItem(id: String, data: GameData): String {
        val def = data.items[id] ?: return "未知物品"
        var slot = def.equipSlot
        if (slot.isEmpty()) slot = when (def.type) {
            "weapon" -> "weapon"; "armor" -> "chest"; "helmet" -> "head"; "backpack" -> "backpack"
            else -> return "该物品无法装备"
        }
        if (!removeItem(id, 1)) return "背包中没有该物品"
        val old = equipment[slot] ?: ""
        equipment[slot] = id
        if (old.isNotEmpty()) addItem(old, 1, data)
        return "已装备 ${def.name}"
    }

    fun useItem(id: String, data: GameData): String {
        val def = data.items[id] ?: return "未知物品"
        if (def.equipSlot.isNotEmpty() || def.type in setOf("weapon", "armor", "helmet", "backpack")) return equipItem(id, data)
        if (def.type in setOf("seed", "material", "special", "ammo", "electronic")) return "${def.name} 无法直接使用"
        if (!removeItem(id, 1)) return "背包中没有该物品"
        if (def.healthRestore != 0) hp = min(maxHp, hp + def.healthRestore)
        if (def.staminaRestore != 0) stamina = min(maxStamina, stamina + def.staminaRestore)
        if (def.mentalRestore != 0) mental = min(maxMental, mental + def.mentalRestore)
        if (def.specialEffect == "reduce_radiation") radiation = max(0.0, radiation - 35.0)
        if (def.addictive) mental = max(0.0, mental - 2.0)
        return "使用了 ${def.name}"
    }

    fun gainXp(amount: Int): Int {
        xp += amount
        var levels = 0
        while (xp >= xpNext) {
            xp -= xpNext
            level++
            levels++
            xpNext = (xpNext * 1.35).toInt()
            maxHp += 12; hp = maxHp
            maxStamina += 6; stamina = maxStamina
            attributes["endurance"] = attr("endurance") + 1
            attributes["strength"] = attr("strength") + 1
        }
        return levels
    }

    fun damage(amount: Double, data: GameData): Int {
        if (invuln > 0.0) return 0
        val reduced = max(1.0, amount - defense(data) * 0.5)
        hp = max(0.0, hp - reduced)
        hitFlash = 0.25
        invuln = 0.45
        if (hp <= 0.0) alive = false
        return reduced.roundToInt()
    }

    fun update(dt: Double, weather: String, terrain: String, isNight: Boolean) {
        attackCooldown = max(0.0, attackCooldown - dt)
        attackTimer = max(0.0, attackTimer - dt)
        hitFlash = max(0.0, hitFlash - dt)
        invuln = max(0.0, invuln - dt)
        dodgeCooldown = max(0.0, dodgeCooldown - dt)
        dodgeTimer = max(0.0, dodgeTimer - dt)
        fatigue = min(maxFatigue, fatigue + (if (isNight) 0.25 else 0.12) * dt)
        var radRate = 0.0
        if (weather == "radstorm") radRate += 0.7
        if (terrain == "wasteland") radRate += 0.25
        radiation = min(maxRadiation, radiation + radRate * dt)
        if (fatigue > 80.0) stamina = max(0.0, stamina - 1.5 * dt)
        if (radiation > 60.0) hp = max(0.0, hp - 0.4 * dt)
        if (hp <= 0.0) alive = false
        if (stamina < maxStamina) stamina = min(maxStamina, stamina + 12.0 * dt)
        if (hp > 0.0 && fatigue < 60.0 && radiation < 40.0) hp = min(maxHp, hp + 0.3 * dt)
        if (mental < maxMental) mental = min(maxMental, mental + 0.15 * dt)
    }

    fun serialize(): LinkedHashMap<String, Any?> {
        val inv = ArrayList<Map<String, Any?>>()
        for (e in inventory) inv.add(Json.obj("id" to e.id, "count" to e.count))
        return Json.obj(
            "name" to name, "x" to x, "y" to y, "dir" to dir,
            "hp" to hp, "maxHp" to maxHp, "stamina" to stamina, "maxStamina" to maxStamina,
            "mental" to mental, "maxMental" to maxMental, "fatigue" to fatigue, "maxFatigue" to maxFatigue,
            "radiation" to radiation, "maxRadiation" to maxRadiation,
            "level" to level, "xp" to xp, "xpNext" to xpNext, "money" to money,
            "attributes" to LinkedHashMap(attributes), "inventory" to inv,
            "equipment" to LinkedHashMap(equipment), "discoveredLocations" to discoveredLocations.toList(),
            "currentLocation" to currentLocation, "stats" to LinkedHashMap(stats),
        )
    }

    fun load(j: Map<String, Any?>, data: GameData) {
        if (j.isEmpty()) return
        name = Json.str(j, "name", name)
        x = Json.double(j, "x", x); y = Json.double(j, "y", y); dir = Json.double(j, "dir", dir)
        hp = Json.double(j, "hp", hp); maxHp = Json.double(j, "maxHp", maxHp)
        stamina = Json.double(j, "stamina", stamina); maxStamina = Json.double(j, "maxStamina", maxStamina)
        mental = Json.double(j, "mental", mental); maxMental = Json.double(j, "maxMental", maxMental)
        fatigue = Json.double(j, "fatigue", fatigue); maxFatigue = Json.double(j, "maxFatigue", maxFatigue)
        radiation = Json.double(j, "radiation", radiation); maxRadiation = Json.double(j, "maxRadiation", maxRadiation)
        level = Json.int(j, "level", level); xp = Json.int(j, "xp", xp); xpNext = Json.int(j, "xpNext", xpNext)
        money = Json.int(j, "money", money)
        val attrs = Json.asMap(j["attributes"])
        for ((k, v) in attrs) if (v is Number) attributes[k] = v.toInt()
        inventory.clear()
        for (raw in Json.asList(j["inventory"])) {
            val m = Json.asMap(raw)
            val id = Json.str(m, "id"); val count = Json.int(m, "count")
            if (id.isNotEmpty() && count > 0) inventory.add(InvEntry(id, count))
        }
        val eq = Json.asMap(j["equipment"])
        for ((k, v) in eq) equipment[k] = (v as? String) ?: ""
        discoveredLocations.clear()
        for (d in Json.strList(j, "discoveredLocations")) discoveredLocations.add(d)
        currentLocation = Json.str(j, "currentLocation", currentLocation)
        val st = Json.asMap(j["stats"])
        for ((k, v) in st) if (v is Number) stats[k] = v.toInt()
        alive = hp > 0.0
    }
}
