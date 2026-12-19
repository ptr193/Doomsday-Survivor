package com.doomsdaysurvivor.core

import kotlin.math.max

data class FarmPlot(
    var id: Int = 0,
    var locationId: String = "",
    var cropId: String = "",
    var stage: Int = 0,
    var daysInStage: Int = 0,
    var watered: Boolean = false,
    var weeds: Int = 0,
)

data class HarvestResult(
    var ok: Boolean = false,
    var cropId: String = "",
    var exp: Int = 0,
    val items: LinkedHashMap<String, Int> = LinkedHashMap(),
)

class FarmingSystem {
    val plots = ArrayList<FarmPlot>()
    var nextId: Int = 1
    val rng = uintArrayOf(4242u)

    fun reset() {
        plots.clear(); nextId = 1
    }

    fun seedEmptyPlots(locationIds: List<String>) {
        for (loc in locationIds) {
            repeat(3) {
                val p = FarmPlot(id = nextId++, locationId = loc, cropId = "", stage = 0, daysInStage = 0, watered = false, weeds = 0)
                plots.add(p)
            }
        }
    }

    fun plantAtPlot(plotId: Int, cropId: String, data: GameData): Boolean {
        if (!data.crops.containsKey(cropId)) return false
        val p = plots.firstOrNull { it.id == plotId } ?: return false
        if (p.cropId.isNotEmpty()) return false
        p.cropId = cropId; p.stage = 0; p.daysInStage = 0; p.watered = true; p.weeds = 0
        return true
    }

    fun plant(cropId: String, locationId: String, data: GameData): FarmPlot? {
        if (!data.crops.containsKey(cropId)) return null
        val p = FarmPlot(id = nextId++, locationId = locationId, cropId = cropId, stage = 0, daysInStage = 0, watered = true, weeds = 0)
        plots.add(p)
        return p
    }

    fun water(plotId: Int): Boolean {
        val p = plots.firstOrNull { it.id == plotId } ?: return false
        p.watered = true
        return true
    }

    fun removeWeeds(plotId: Int): Boolean {
        val p = plots.firstOrNull { it.id == plotId } ?: return false
        if (p.weeds <= 0) return false
        p.weeds--
        return true
    }

    fun advanceDay(data: GameData) {
        for (p in plots) {
            if (p.cropId.isEmpty()) continue
            if (!p.watered) continue
            p.daysInStage++
            val need = max(1, data.crops[p.cropId]?.growthDaysPerStage ?: 10)
            if (p.daysInStage >= need) {
                p.daysInStage = 0
                p.stage++
            }
            p.watered = false
            if (NoiseUtil.rand01(rng) < 0.25) p.weeds++
        }
    }

    fun canHarvest(plotId: Int, data: GameData): Boolean {
        val p = plots.firstOrNull { it.id == plotId } ?: return false
        if (p.cropId.isEmpty()) return false
        val c = data.crops[p.cropId] ?: return false
        return p.stage >= c.growthStages
    }

    fun harvest(plotId: Int, data: GameData): HarvestResult {
        val res = HarvestResult()
        val idx = plots.indexOfFirst { it.id == plotId }
        if (idx < 0) return res
        val p = plots[idx]
        if (p.cropId.isEmpty()) return res
        val c = data.crops[p.cropId] ?: return res
        if (p.stage < c.growthStages) return res
        res.ok = true
        res.cropId = c.id
        res.exp = c.expReward
        val yMin = c.yieldAmount.getOrElse(0) { 1 }
        val yMax = c.yieldAmount.getOrElse(1) { yMin }
        val y = yMin + (NoiseUtil.rand01(rng) * (yMax - yMin + 1)).toInt()
        res.items[c.harvestProduct] = (res.items[c.harvestProduct] ?: 0) + max(1, y)
        for ((prod, range) in c.specialProducts) {
            val mn = range.getOrNull(0) ?: 0
            val mx = range.getOrNull(1) ?: mn
            val cnt = mn + (NoiseUtil.rand01(rng) * (mx - mn + 1)).toInt()
            if (cnt > 0) res.items[prod] = (res.items[prod] ?: 0) + cnt
        }
        plots.removeAt(idx)
        return res
    }

    fun serialize(): List<Map<String, Any?>> = plots.map {
        Json.obj(
            "id" to it.id, "locationId" to it.locationId, "cropId" to it.cropId,
            "stage" to it.stage, "daysInStage" to it.daysInStage, "watered" to it.watered, "weeds" to it.weeds,
        )
    }

    fun load(j: List<Any?>) {
        plots.clear()
        for (raw in j) {
            val m = Json.asMap(raw)
            val p = FarmPlot(
                id = Json.int(m, "id", nextId),
                locationId = Json.str(m, "locationId"),
                cropId = Json.str(m, "cropId"),
                stage = Json.int(m, "stage"),
                daysInStage = Json.int(m, "daysInStage"),
                watered = Json.bool(m, "watered"),
                weeds = Json.int(m, "weeds"),
            )
            plots.add(p)
            nextId = max(nextId, p.id + 1)
        }
    }
}
