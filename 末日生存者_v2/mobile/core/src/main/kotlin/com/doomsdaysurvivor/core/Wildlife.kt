package com.doomsdaysurvivor.core

import kotlin.math.abs
import kotlin.math.atan2
import kotlin.math.cos
import kotlin.math.hypot
import kotlin.math.max
import kotlin.math.sin

data class AnimalInstance(
    var uid: Int = 0,
    var type: String = "",
    var name: String = "",
    var x: Double = 0.0,
    var y: Double = 0.0,
    var dir: Double = 0.0,
    var hp: Double = 18.0,
    var maxHp: Double = 18.0,
    var radius: Double = 12.0,
    var hitFlash: Double = 0.0,
    var wanderAngle: Double = 0.0,
    var wanderTimer: Double = 1.0,
    var dead: Boolean = false,
)

class WildlifeSystem {
    val animals = ArrayList<AnimalInstance>()
    var spawnTimer: Double = 3.0
    val rng = uintArrayOf(777u)
    var nextUid: Int = 1

    fun reset() {
        animals.clear(); spawnTimer = 3.0
    }

    fun spawnNear(player: Player, world: World, data: GameData) {
        val terrain = world.terrainAt(player.x, player.y, data)
        val pool = data.wildlife.values.filter { it.habitats.contains(terrain) }.map { it.id }
        if (pool.isEmpty()) return
        val angle = NoiseUtil.rand01(rng) * 6.2831853
        val dist = 260.0 + NoiseUtil.rand01(rng) * 260.0
        val a = AnimalInstance()
        a.uid = nextUid++
        a.type = pool[(NoiseUtil.rand01(rng) * pool.size).toInt() % pool.size]
        a.name = data.wildlife[a.type]?.name ?: a.type
        a.x = (player.x + cos(angle) * dist).coerceIn(40.0, World.WORLD_W - 40.0)
        a.y = (player.y + sin(angle) * dist).coerceIn(40.0, World.WORLD_H - 40.0)
        a.hp = 16.0 + NoiseUtil.rand01(rng) * 12.0
        a.maxHp = a.hp
        a.wanderAngle = NoiseUtil.rand01(rng) * 6.2831853
        a.wanderTimer = 1.0 + NoiseUtil.rand01(rng) * 2.0
        animals.add(a)
    }

    fun update(dt: Double, player: Player, world: World, data: GameData) {
        spawnTimer -= dt
        if (spawnTimer <= 0.0) {
            spawnTimer = 4.5
            if (animals.size < 8) spawnNear(player, world, data)
        }
        for (a in animals) {
            a.hitFlash = max(0.0, a.hitFlash - dt)
            val dx = a.x - player.x
            val dy = a.y - player.y
            val dist = hypot(dx, dy)
            if (dist < 150.0) {
                a.dir = atan2(dy, dx)
                a.x = (a.x + cos(a.dir) * 120.0 * dt).coerceIn(20.0, World.WORLD_W - 20.0)
                a.y = (a.y + sin(a.dir) * 120.0 * dt).coerceIn(20.0, World.WORLD_H - 20.0)
            } else {
                a.wanderTimer -= dt
                if (a.wanderTimer <= 0.0) {
                    a.wanderTimer = 1.5 + NoiseUtil.rand01(rng) * 2.5
                    a.wanderAngle = NoiseUtil.rand01(rng) * 6.2831853
                }
                a.dir = a.wanderAngle
                a.x = (a.x + cos(a.dir) * 28.0 * dt).coerceIn(20.0, World.WORLD_W - 20.0)
                a.y = (a.y + sin(a.dir) * 28.0 * dt).coerceIn(20.0, World.WORLD_H - 20.0)
            }
            if (dist > 1400.0) a.dead = true
        }
        animals.removeAll { it.dead }
    }

    fun playerAttack(player: Player, data: GameData, hooks: CombatHooks, angleRange: Double = 1.25, range: Double = 82.0): Boolean {
        var hitAny = false
        for (a in animals) {
            val dx = a.x - player.x
            val dy = a.y - player.y
            val dist = hypot(dx, dy)
            if (dist > range + a.radius) continue
            var diff = atan2(dy, dx) - player.dir
            while (diff > 3.14159265) diff -= 6.2831853
            while (diff < -3.14159265) diff += 6.2831853
            if (abs(diff) > angleRange) continue
            hitAny = true
            val dmg = player.attackPower(data) * (0.85 + NoiseUtil.rand01(rng) * 0.3)
            a.hp -= dmg
            a.hitFlash = 0.18
            hooks.addFloater(a.x, a.y - 16, dmg.toInt().toString(), "dmg")
            if (a.hp <= 0.0) {
                a.dead = true
                data.wildlife[a.type]?.let { w ->
                    for ((item, range) in w.loot) {
                        val mn = range.getOrNull(0) ?: 0
                        val mx = range.getOrNull(1) ?: mn
                        val cnt = mn + (NoiseUtil.rand01(rng) * (mx - mn + 1)).toInt()
                        if (cnt > 0 && data.items.containsKey(item)) hooks.dropLoot(a.x, a.y, item, cnt)
                    }
                }
                player.gainXp(6)
            }
        }
        animals.removeAll { it.dead }
        return hitAny
    }
}
