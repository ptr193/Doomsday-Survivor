package com.doomsdaysurvivor.core

import kotlin.math.floor
import kotlin.math.hypot
import kotlin.math.roundToInt
import kotlin.math.sin

data class ResourceNode(
    var exists: Boolean = false,
    var itemId: String = "",
    var visual: String = "",
    var tx: Int = 0,
    var ty: Int = 0,
    var x: Double = 0.0,
    var y: Double = 0.0,
    var count: Int = 1,
)

class World {
    var seedText: String = ""
    var seed: Int = 1
    var elevationNoise = PerlinNoise2D(1)
    var moistureNoise = PerlinNoise2D(2)
    var ruinNoise = PerlinNoise2D(3)
    var weatherNoise = PerlinNoise2D(4)
    var locations = LinkedHashMap<String, LocationDef>()
    val discovered = LinkedHashSet<String>()
    val explored = LinkedHashSet<String>()
    val harvested = HashSet<String>()
    var weather: String = "clear"
    var temperature: Int = 18

    fun init(seedInput: String, data: GameData) {
        seedText = seedInput.trim().ifEmpty { (System.currentTimeMillis() % 1000000000L).toString() }
        seed = NoiseUtil.hashString(seedText)
        elevationNoise = PerlinNoise2D(seed)
        moistureNoise = PerlinNoise2D(seed xor 0x9e3779b9.toInt())
        ruinNoise = PerlinNoise2D(seed xor 0x85ebca6b.toInt())
        weatherNoise = PerlinNoise2D(seed xor 0xc2b2ae35.toInt())
        locations = LinkedHashMap()
        for ((id, loc) in data.locations) {
            locations[id] = loc.copy(
                resources = LinkedHashMap(loc.resources),
                connectedLocations = ArrayList(loc.connectedLocations),
                specialEvents = ArrayList(loc.specialEvents),
            )
        }
        discovered.clear(); explored.clear(); harvested.clear()
        for ((id, loc) in locations) if (loc.discovered) discovered.add(id)
        if (discovered.isEmpty() && locations.containsKey("starting_area")) discovered.add("starting_area")
    }

    fun elevation(tx: Int, ty: Int): Double = NoiseUtil.noise01(elevationNoise.fbm(tx * 0.032, ty * 0.032, 4))
    fun moisture(tx: Int, ty: Int): Double = NoiseUtil.noise01(moistureNoise.fbm(tx * 0.05, ty * 0.05, 3))

    fun terrainAt(x: Double, y: Double, data: GameData): String {
        val near = nearestLocation(x, y, 130.0)
        if (near != null && data.terrains.containsKey(near.terrain)) return near.terrain
        val tx = floor(x / TILE).toInt()
        val ty = floor(y / TILE).toInt()
        val e = elevation(tx, ty)
        val m = moisture(tx, ty)
        val r = NoiseUtil.noise01(ruinNoise.fbm(tx * 0.07, ty * 0.07, 2))
        var t = "plain"
        if (e < 0.30) t = "river"
        else if (e < 0.35) t = "coast"
        else if (e > 0.74) t = "mountain"
        else if (m > 0.66) t = "swamp"
        else if (m > 0.53) t = "forest"
        else if (r > 0.64) t = "urban"
        else if (r > 0.56 && e > 0.55) t = "wasteland"
        else if (ty < 12) t = "tundra"
        if (!data.terrains.containsKey(t)) t = "plain"
        return t
    }

    fun nearestLocation(x: Double, y: Double, maxDist: Double = 1e9): LocationDef? {
        var best: LocationDef? = null
        var bestD = maxDist
        for (loc in locations.values) {
            val d = hypot(loc.x * LOC_SCALE - x, loc.y * LOC_SCALE - y)
            if (d <= bestD) {
                bestD = d
                best = loc
            }
        }
        return best
    }

    fun nodeAt(tx: Int, ty: Int, data: GameData): ResourceNode {
        val node = ResourceNode()
        if (tx < 0 || ty < 0 || tx * TILE >= WORLD_W || ty * TILE >= WORLD_H) return node
        val key = "$tx,$ty"
        if (harvested.contains(key)) return node
        val cx = tx * TILE + TILE / 2.0
        val cy = ty * TILE + TILE / 2.0
        val terrain = terrainAt(cx, cy, data)
        val tdef = data.terrains[terrain] ?: return node
        if (tdef.resources.isEmpty()) return node
        val roll = NoiseUtil.hash2D(tx, ty, seed)
        if (roll > 0.22) return node
        val sum = tdef.resources.values.sum()
        if (sum <= 0.0) return node
        var pick = NoiseUtil.hash2D(tx + 31, ty - 17, seed) * sum
        var chosen = ""
        for ((k, w) in tdef.resources) {
            chosen = k
            if (pick < w) break
            pick -= w
        }
        if (!data.items.containsKey(chosen)) return node
        node.exists = true
        node.itemId = chosen
        node.tx = tx; node.ty = ty; node.x = cx; node.y = cy
        node.count = 1 + (NoiseUtil.hash2D(tx + 7, ty + 13, seed) * 2.99).toInt()
        node.visual = visualFor(chosen)
        return node
    }

    fun harvestAt(tx: Int, ty: Int, data: GameData): ResourceNode {
        val node = nodeAt(tx, ty, data)
        if (!node.exists) return node
        harvested.add("$tx,$ty")
        return node
    }

    fun resetHarvested() = harvested.clear()

    fun weatherAt(day: Int, hour: Int): String {
        val n = NoiseUtil.noise01(weatherNoise.fbm(day * 0.37 + hour * 0.02, (seed % 97) * 0.01, 2))
        if (n > 0.78) return if (hour < 6 || hour >= 20) "snow" else "radstorm"
        if (n > 0.62) return "rain"
        if (n > 0.52) return "fog"
        return "clear"
    }

    fun temperatureAt(day: Int, hour: Int, w: String): Int {
        val season = ((day - 1) / 3) % 4
        val base = intArrayOf(18, 31, 13, -3)[season]
        val daily = sin(((hour - 9) / 24.0) * 6.2831853) * 5.0
        val mod = when (w) { "rain" -> -3; "snow" -> -8; "radstorm" -> 2; "fog" -> -2; else -> 0 }
        return (base + daily + mod).roundToInt()
    }

    fun serialize(): LinkedHashMap<String, Any?> = Json.obj(
        "seed" to seedText,
        "harvested" to harvested.toList(),
        "discovered" to discovered.toList(),
        "explored" to explored.toList(),
    )

    fun load(j: Map<String, Any?>, data: GameData) {
        init(Json.str(j, "seed", ""), data)
        harvested.clear()
        for (h in Json.strList(j, "harvested")) harvested.add(h)
        discovered.clear()
        for (d in Json.strList(j, "discovered")) discovered.add(d)
        if (discovered.isEmpty()) discovered.add("starting_area")
        explored.clear()
        for (e in Json.strList(j, "explored")) explored.add(e)
    }

    companion object {
        const val TILE = 64.0
        const val WORLD_W = 2400.0
        const val WORLD_H = 2400.0
        const val LOC_SCALE = 3.0
        const val INTERACT_RADIUS = 92.0

        fun weatherName(w: String): String = when (w) {
            "rain" -> "酸雨"; "snow" -> "暴雪"; "radstorm" -> "辐射风暴"; "fog" -> "浓雾"; else -> "晴朗"
        }

        fun visualFor(item: String): String = when (item) {
            "wood", "frost_pelt", "animal_hide" -> "tree"
            "stone", "metal", "rare_minerals", "charcoal", "peat_brick" -> "rock"
            "water", "kelp_strip" -> "water"
            "food", "medicine", "rare_herbs", "seeds" -> "plant"
            else -> "crate"
        }
    }
}
