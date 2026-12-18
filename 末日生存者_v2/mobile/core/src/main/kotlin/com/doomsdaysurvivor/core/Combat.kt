package com.doomsdaysurvivor.core

import kotlin.math.abs
import kotlin.math.atan2
import kotlin.math.cos
import kotlin.math.hypot
import kotlin.math.max
import kotlin.math.min
import kotlin.math.pow
import kotlin.math.roundToInt
import kotlin.math.sin

data class EnemyInstance(
    var uid: Int = 0,
    var type: String = "",
    var name: String = "",
    var description: String = "",
    var x: Double = 0.0,
    var y: Double = 0.0,
    var hp: Double = 20.0,
    var maxHp: Double = 20.0,
    var attack: Double = 5.0,
    var defense: Double = 2.0,
    var speed: Double = 100.0,
    var level: Int = 1,
    var xp: Int = 10,
    var radius: Double = 16.0,
    var dir: Double = 0.0,
    var attackCooldown: Double = 0.0,
    var hitFlash: Double = 0.0,
    var knockX: Double = 0.0,
    var knockY: Double = 0.0,
    var wanderAngle: Double = 0.0,
    var wanderTimer: Double = 1.0,
    var specialTimer: Double = 3.0,
    var phase: Int = 1,
    var aggro: Boolean = false,
    var dead: Boolean = false,
    var boss: Boolean = false,
)

interface CombatHooks {
    fun onPlayerHurt(dmg: Int) {}
    fun onEnemyKilled(e: EnemyInstance) {}
    fun giveItem(id: String, count: Int): Boolean = false
    fun toast(msg: String, kind: String = "info") {}
    fun addFloater(x: Double, y: Double, text: String, kind: String) {}
}

class EnemySystem {
    val enemies = ArrayList<EnemyInstance>()
    var spawnTimer: Double = 2.5
    val bossSpawned = HashSet<String>()
    val rng = uintArrayOf(12345u)
    var nextUid: Int = 1

    fun reset() {
        enemies.clear(); spawnTimer = 2.5; bossSpawned.clear()
    }

    fun spawn(type: String, x: Double, y: Double, data: GameData): EnemyInstance {
        val e = EnemyInstance()
        val d = data.enemies[type] ?: return e
        e.uid = nextUid++
        e.type = type; e.name = d.name; e.description = d.description
        e.x = x; e.y = y
        e.hp = d.health.toDouble(); e.maxHp = d.maxHealth.toDouble()
        e.attack = d.attack.toDouble(); e.defense = d.defense.toDouble()
        e.speed = d.speed * 13.0
        e.level = d.level; e.xp = d.expReward
        e.radius = if (d.boss) 28.0 else if (d.health >= 60) 20.0 else 15.0
        e.boss = d.boss
        e.wanderAngle = NoiseUtil.rand01(rng) * 6.2831853
        e.wanderTimer = 1.0 + NoiseUtil.rand01(rng) * 2.0
        return e
    }

    fun spawnNear(player: Player, world: World, data: GameData) {
        val angle = NoiseUtil.rand01(rng) * 6.2831853
        val dist = 380.0 + NoiseUtil.rand01(rng) * 220.0
        val x = (player.x + cos(angle) * dist).coerceIn(40.0, World.WORLD_W - 40.0)
        val y = (player.y + sin(angle) * dist).coerceIn(40.0, World.WORLD_H - 40.0)
        val terrain = world.terrainAt(x, y, data)
        val list = data.terrains[terrain]?.enemies ?: emptyList()
        var type = "mutant_rat"
        if (list.isNotEmpty()) {
            for (tries in 0 until 4) {
                val cand = list[(NoiseUtil.rand01(rng) * list.size).toInt() % list.size]
                val def = data.enemies[cand]
                if (def != null && !def.boss) { type = cand; break }
            }
        }
        if (!data.enemies.containsKey(type)) return
        enemies.add(spawn(type, x, y, data))
    }

    fun spawnBosses(player: Player, world: World, data: GameData, hooks: CombatHooks) {
        val spots = listOf(
            Triple("ash_wasteland", "mutant_behemoth", "灰烬荒原传来低沉的咆哮……变异巨兽出现了！"),
            Triple("research_lab", "rust_colossus", "研究所深处，锈蚀巨像睁开了眼睛……"),
            Triple("west_swamp", "spore_titan", "沼泽里传来孢子的爆裂声……孢子泰坦出现了！"),
            Triple("trading_post", "raider_commander", "掠夺者指挥官带着手下拦住了去路！"),
        )
        for ((locId, enemyId, label) in spots) {
            if (bossSpawned.contains(enemyId)) continue
            val loc = world.locations[locId] ?: continue
            val lx = loc.x * World.LOC_SCALE
            val ly = loc.y * World.LOC_SCALE
            if (hypot(player.x - lx, player.y - ly) < 260.0) {
                bossSpawned.add(enemyId)
                if (data.enemies.containsKey(enemyId)) {
                    enemies.add(spawn(enemyId, lx + 60.0, ly + 40.0, data))
                    hooks.toast(label, "danger")
                }
            }
        }
    }

    fun update(dt: Double, player: Player, world: World, data: GameData, hooks: CombatHooks) {
        spawnTimer -= dt
        if (spawnTimer <= 0.0) {
            spawnTimer = 3.8
            if (enemies.count { !it.boss } < 10) spawnNear(player, world, data)
        }
        spawnBosses(player, world, data, hooks)
        for (e in enemies) {
            e.attackCooldown = max(0.0, e.attackCooldown - dt)
            e.hitFlash = max(0.0, e.hitFlash - dt)
            var dx = player.x - e.x
            var dy = player.y - e.y
            var dist = hypot(dx, dy)
            if (dist < 1.0) dist = 1.0
            if (dist < 480.0 && player.alive) e.aggro = true
            if (dist > 900.0) e.aggro = false
            var speed = e.speed
            if (e.boss) {
                val ratio = e.hp / e.maxHp
                e.phase = if (ratio > 0.66) 1 else if (ratio > 0.33) 2 else 3
                if (e.phase == 2) speed *= 1.1
                if (e.phase == 3) speed *= 1.25
            }
            var vx = 0.0; var vy = 0.0
            if (e.aggro) {
                e.dir = atan2(dy, dx)
                if (dist > e.radius + 24.0) {
                    vx = dx / dist * speed
                    vy = dy / dist * speed
                } else if (e.attackCooldown <= 0.0) {
                    e.attackCooldown = 1.15
                    var dmg = e.attack * (0.85 + NoiseUtil.rand01(rng) * 0.3)
                    if (e.boss && e.phase == 3) dmg *= 1.2
                    val reduced = player.damage(dmg, data)
                    hooks.onPlayerHurt(reduced)
                }
                if (e.boss) {
                    e.specialTimer -= dt
                    if (e.specialTimer <= 0.0) {
                        e.specialTimer = 5.0
                        if (dist < 170.0 && e.phase >= 2) {
                            val reduced = player.damage(e.attack * 0.8, data)
                            hooks.onPlayerHurt(reduced)
                            hooks.toast("${e.name} 发动了范围冲击！", "danger")
                        }
                        if (e.phase == 3) e.hp = min(e.maxHp, e.hp + e.maxHp * 0.04)
                    }
                }
            } else {
                e.wanderTimer -= dt
                if (e.wanderTimer <= 0.0) {
                    e.wanderTimer = 1.5 + NoiseUtil.rand01(rng) * 2.5
                    e.wanderAngle = NoiseUtil.rand01(rng) * 6.2831853
                }
                vx = cos(e.wanderAngle) * speed * 0.28
                vy = sin(e.wanderAngle) * speed * 0.28
                e.dir = e.wanderAngle
            }
            vx += e.knockX; vy += e.knockY
            e.knockX *= 0.02.pow(dt); e.knockY *= 0.02.pow(dt)
            e.x = (e.x + vx * dt).coerceIn(20.0, World.WORLD_W - 20.0)
            e.y = (e.y + vy * dt).coerceIn(20.0, World.WORLD_H - 20.0)
            if (e.boss && e.phase == 3) e.hp = min(e.maxHp, e.hp + 1.5 * dt)
        }
        enemies.removeAll { !it.boss && hypot(it.x - player.x, it.y - player.y) > 1500.0 }
        enemies.removeAll { it.dead }
    }

    fun applyLoot(def: EnemyDef, data: GameData, hooks: CombatHooks, rngState: UIntArray) {
        if (NoiseUtil.rand01(rngState) * 100.0 > def.lootChance) return
        for ((key, arr) in def.lootTable) {
            if (arr.size < 2) continue
            val minC = (arr[0] as? Number)?.toInt() ?: continue
            val maxC = (arr[1] as? Number)?.toInt() ?: minC
            val chance = if (arr.size >= 3) (arr[2] as? Number)?.toInt() ?: 100 else 100
            if (NoiseUtil.rand01(rngState) * 100.0 > chance) continue
            var itemId = key
            if (!data.items.containsKey(itemId)) {
                itemId = when (key) {
                    "food", "materials", "medicine", "wood", "metal", "cloth" -> key
                    else -> continue
                }
            }
            val count = minC + (NoiseUtil.rand01(rngState) * (maxC - minC + 1)).toInt()
            if (count > 0) hooks.giveItem(itemId, count)
        }
    }

    fun playerAttack(player: Player, data: GameData, hooks: CombatHooks, angleRange: Double = 1.25, range: Double = 88.0): Boolean {
        if (player.attackCooldown > 0.0 || player.stamina < 5.0) return false
        player.attackCooldown = 0.44
        player.attackTimer = 0.22
        player.stamina = max(0.0, player.stamina - 5.0)
        var hitAny = false
        for (e in enemies) {
            val dx = e.x - player.x
            val dy = e.y - player.y
            val dist = hypot(dx, dy)
            if (dist > range + e.radius) continue
            var diff = atan2(dy, dx) - player.dir
            while (diff > 3.14159265) diff -= 6.2831853
            while (diff < -3.14159265) diff += 6.2831853
            if (abs(diff) > angleRange) continue
            hitAny = true
            val base = player.attackPower(data) * (0.85 + NoiseUtil.rand01(rng) * 0.3)
            val crit = NoiseUtil.rand01(rng) < player.attr("luck") * 0.008
            val dmg = max(1.0, base * (if (crit) 1.8 else 1.0) - e.defense * 0.4)
            damageEnemy(e, dmg, crit, player, data, hooks)
            val angle = atan2(dy, dx)
            e.knockX = cos(angle) * 170.0
            e.knockY = sin(angle) * 170.0
        }
        enemies.removeAll { it.dead }
        return hitAny
    }

    fun damageEnemy(e: EnemyInstance, dmg: Double, crit: Boolean, player: Player, data: GameData, hooks: CombatHooks) {
        e.hp -= dmg
        e.hitFlash = 0.18
        e.aggro = true
        hooks.addFloater(e.x, e.y - e.radius, "${dmg.roundToInt()}${if (crit) "!" else ""}", if (crit) "crit" else "dmg")
        if (e.hp <= 0.0) {
            e.dead = true
            player.stats["kills"] = (player.stats["kills"] ?: 0) + 1
            val levels = player.gainXp(e.xp)
            if (levels > 0) hooks.addFloater(player.x, player.y - 34, "升级！Lv.${player.level}", "levelup")
            data.enemies[e.type]?.let { def ->
                val local = uintArrayOf((rng[0].toInt() + e.uid * 7919).toUInt())
                applyLoot(def, data, hooks, local)
            }
            hooks.onEnemyKilled(e)
        }
    }
}
