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
    var specialTimer: Double = 2.5,
    var windupTimer: Double = 0.0,
    var staggerTimer: Double = 0.0,
    var chargeTimer: Double = 0.0,
    var chargeAngle: Double = 0.0,
    var buffTimer: Double = 0.0,
    var phase: Int = 1,
    var aggro: Boolean = false,
    var dead: Boolean = false,
    var boss: Boolean = false,
)

data class Telegraph(
    var x: Double = 0.0,
    var y: Double = 0.0,
    var radius: Double = 70.0,
    var timer: Double = 0.7,
    var maxTimer: Double = 0.7,
    var damage: Double = 5.0,
)

data class AttackResult(
    var hit: Boolean = false,
    var hitX: Double = 0.0,
    var hitY: Double = 0.0,
    var targets: Int = 0,
)

interface CombatHooks {
    fun onPlayerHurt(dmg: Int) {}
    fun onEnemyKilled(e: EnemyInstance) {}
    fun giveItem(id: String, count: Int): Boolean = false
    fun toast(msg: String, kind: String = "info") {}
    fun addFloater(x: Double, y: Double, text: String, kind: String) {}
    fun addParticle(x: Double, y: Double, kind: String) {}
    fun addParticleBurst(x: Double, y: Double, count: Int, kind: String) {}
    fun addTracer(x1: Double, y1: Double, x2: Double, y2: Double, kind: String) {}
    fun shake(amount: Double) {}
    fun dropLoot(x: Double, y: Double, itemId: String, count: Int): Boolean = giveItem(itemId, count)
}

class EnemySystem {
    val enemies = ArrayList<EnemyInstance>()
    val telegraphs = ArrayList<Telegraph>()
    var spawnTimer: Double = 2.5
    val bossSpawned = HashSet<String>()
    val rng = uintArrayOf(12345u)
    var nextUid: Int = 1

    fun reset() {
        enemies.clear(); telegraphs.clear(); spawnTimer = 2.5; bossSpawned.clear()
    }

    companion object {
        fun hasAbility(d: EnemyDef, a: String): Boolean = d.abilities.contains(a)
        fun isChargeAbility(d: EnemyDef): Boolean = hasAbility(d, "pounce") || hasAbility(d, "ferocious_charge") || hasAbility(d, "pack_rush")
        fun isRangedAbility(d: EnemyDef): Boolean = listOf(
            "web_shot", "acid_spray", "precision_shot", "energy_blast", "spore_burst",
            "grenade_throw", "earth_shatter", "tail_sting", "irradiate",
        ).any { hasAbility(d, it) }
        fun isBlinkAbility(d: EnemyDef): Boolean = listOf("burrow", "ambush", "phase_shift", "teleport").any { hasAbility(d, it) }
        fun isRoarAbility(d: EnemyDef): Boolean = hasAbility(d, "howl") || hasAbility(d, "roar")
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
        e.specialTimer = 2.0 + NoiseUtil.rand01(rng) * 2.5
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
                    hooks.shake(0.4)
                }
            }
        }
    }

    fun update(dt: Double, player: Player, world: World, data: GameData, hooks: CombatHooks, damageMul: Double = 1.0) {
        spawnTimer -= dt
        if (spawnTimer <= 0.0) {
            spawnTimer = 3.8
            if (enemies.count { !it.boss } < 10) spawnNear(player, world, data)
        }
        spawnBosses(player, world, data, hooks)
        for (e in enemies) {
            val def = data.enemies[e.type]
            e.attackCooldown = max(0.0, e.attackCooldown - dt)
            e.hitFlash = max(0.0, e.hitFlash - dt)
            e.staggerTimer = max(0.0, e.staggerTimer - dt)
            e.buffTimer = max(0.0, e.buffTimer - dt)
            val dx = player.x - e.x
            val dy = player.y - e.y
            var dist = hypot(dx, dy)
            if (dist < 1.0) dist = 1.0
            if (dist < 480.0 && player.alive) e.aggro = true
            if (dist > 900.0) e.aggro = false
            var speed = e.speed
            if (e.buffTimer > 0.0) speed *= 1.2
            if (e.boss) {
                val ratio = e.hp / e.maxHp
                e.phase = if (ratio > 0.66) 1 else if (ratio > 0.33) 2 else 3
                if (e.phase == 2) speed *= 1.1
                if (e.phase == 3) speed *= 1.25
            }
            if (def != null && hasAbility(def, "regenerate") && e.hitFlash <= 0.0 && e.hp < e.maxHp) {
                e.hp = min(e.maxHp, e.hp + e.maxHp * 0.012 * dt)
            }
            // 击退
            val kx = e.knockX; val ky = e.knockY
            e.knockX *= 0.02.pow(dt); e.knockY *= 0.02.pow(dt)
            e.x = (e.x + kx * dt).coerceIn(20.0, World.WORLD_W - 20.0)
            e.y = (e.y + ky * dt).coerceIn(20.0, World.WORLD_H - 20.0)
            if (e.staggerTimer > 0.0) continue

            if (e.windupTimer > 0.0) {
                e.windupTimer -= dt
                if (e.windupTimer <= 0.0 && player.alive) {
                    if (dist <= e.radius + 40.0) {
                        var dmg = e.attack * (if (e.buffTimer > 0.0) 1.1 else 1.0)
                        if (e.boss && e.phase == 3) dmg *= 1.2
                        val reduced = player.damage(dmg, data)
                        if (reduced > 0) hooks.onPlayerHurt(reduced)
                    }
                    e.attackCooldown = 1.15
                }
                continue
            }
            if (e.chargeTimer > 0.0) {
                e.chargeTimer -= dt
                e.dir = e.chargeAngle
                e.x = (e.x + cos(e.chargeAngle) * speed * 2.6 * dt).coerceIn(20.0, World.WORLD_W - 20.0)
                e.y = (e.y + sin(e.chargeAngle) * speed * 2.6 * dt).coerceIn(20.0, World.WORLD_H - 20.0)
                if (dist < e.radius + 34.0 && e.attackCooldown <= 0.0 && player.alive) {
                    val reduced = player.damage(e.attack * 1.1, data)
                    if (reduced > 0) hooks.onPlayerHurt(reduced)
                    e.attackCooldown = 1.0
                }
                continue
            }
            var vx = 0.0; var vy = 0.0
            if (e.aggro) {
                e.dir = atan2(dy, dx)
                if (def != null && e.specialTimer <= 0.0) {
                    if (isChargeAbility(def) && dist > 140.0 && dist < 460.0) {
                        e.chargeTimer = 0.5
                        e.chargeAngle = atan2(dy, dx)
                        e.specialTimer = 4.5
                        hooks.addFloater(e.x, e.y - e.radius - 8, "冲锋！", "warn")
                        continue
                    } else if (isRangedAbility(def) && dist < 380.0) {
                        val t = Telegraph(player.x, player.y, if (e.boss) 115.0 else 78.0, 0.75, 0.75, e.attack * 0.9)
                        telegraphs.add(t)
                        e.specialTimer = 5.5
                        hooks.addFloater(e.x, e.y - e.radius - 8, "范围攻击！", "warn")
                        hooks.addParticleBurst(player.x, player.y, 6, "warn")
                    } else if (isBlinkAbility(def) && dist > 200.0) {
                        val a = NoiseUtil.rand01(rng) * 6.2831853
                        e.x = (player.x + cos(a) * 110.0).coerceIn(30.0, World.WORLD_W - 30.0)
                        e.y = (player.y + sin(a) * 110.0).coerceIn(30.0, World.WORLD_H - 30.0)
                        e.specialTimer = 6.0
                        hooks.addParticleBurst(e.x, e.y, 8, "blink")
                    } else if (isRoarAbility(def)) {
                        e.buffTimer = 3.5
                        e.specialTimer = 9.0
                        for (other in enemies) if (hypot(other.x - e.x, other.y - e.y) < 260.0) other.buffTimer = 3.5
                        hooks.addFloater(e.x, e.y - e.radius - 8, "咆哮！", "warn")
                        hooks.shake(0.15)
                    } else if (e.boss) {
                        e.specialTimer = 4.5
                        if (dist < 170.0 && e.phase >= 2) {
                            telegraphs.add(Telegraph(e.x, e.y, 150.0, 0.7, 0.7, e.attack * 0.8))
                            hooks.addFloater(e.x, e.y - e.radius - 8, "范围冲击！", "warn")
                        }
                    }
                }
                if (e.attackCooldown <= 0.0) {
                    if (dist > e.radius + 26.0) {
                        vx = dx / dist * speed; vy = dy / dist * speed
                    } else {
                        e.windupTimer = 0.32
                        hooks.addFloater(e.x, e.y - e.radius - 8, "!", "warn")
                        continue
                    }
                } else if (dist > e.radius + 20.0) {
                    vx = dx / dist * speed * 0.85; vy = dy / dist * speed * 0.85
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
            for (other in enemies) {
                if (other === e) continue
                val ox = e.x - other.x; val oy = e.y - other.y
                val od = hypot(ox, oy)
                val minD = e.radius + other.radius
                if (od > 0.01 && od < minD) { vx += ox / od * 60.0; vy += oy / od * 60.0 }
            }
            e.x = (e.x + vx * dt).coerceIn(20.0, World.WORLD_W - 20.0)
            e.y = (e.y + vy * dt).coerceIn(20.0, World.WORLD_H - 20.0)
        }
        // 范围预警结算
        val tit = telegraphs.iterator()
        while (tit.hasNext()) {
            val t = tit.next()
            t.timer -= dt
            if (t.timer <= 0.0) {
                if (player.alive && hypot(player.x - t.x, player.y - t.y) <= t.radius + 14.0) {
                    val reduced = player.damage(t.damage, data)
                    if (reduced > 0) hooks.onPlayerHurt(reduced)
                }
                hooks.addParticleBurst(t.x, t.y, 14, "blast")
                hooks.shake(0.18)
                tit.remove()
            }
        }
        enemies.removeAll { !it.boss && hypot(it.x - player.x, it.y - player.y) > 1500.0 }
        enemies.removeAll { it.dead }
    }

    fun applyLoot(def: EnemyDef, data: GameData, hooks: CombatHooks, rngState: UIntArray, dropX: Double, dropY: Double) {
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
            if (count > 0) hooks.dropLoot(dropX + (NoiseUtil.rand01(rngState) - 0.5) * 30.0, dropY + (NoiseUtil.rand01(rngState) - 0.5) * 30.0, itemId, count)
        }
        if (def.id in setOf("scavenger", "raider_elite", "raider_commander") && NoiseUtil.rand01(rngState) < 0.45) {
            val ammo = if (def.id == "raider_commander") "ammo_556" else "ammo_9mm"
            if (data.items.containsKey(ammo)) hooks.dropLoot(dropX + 14.0, dropY - 8.0, ammo, 3)
        }
    }

    fun playerAttack(player: Player, data: GameData, hooks: CombatHooks, angleRange: Double = 1.25, range: Double = 88.0, maxTargets: Int = 999): AttackResult {
        val result = AttackResult()
        val candidates = ArrayList<EnemyInstance>()
        for (e in enemies) {
            val dx = e.x - player.x
            val dy = e.y - player.y
            val dist = hypot(dx, dy)
            if (dist > range + e.radius) continue
            var diff = atan2(dy, dx) - player.dir
            while (diff > 3.14159265) diff -= 6.2831853
            while (diff < -3.14159265) diff += 6.2831853
            if (abs(diff) > angleRange) continue
            candidates.add(e)
        }
        if (candidates.size > maxTargets) {
            candidates.sortBy { hypot(it.x - player.x, it.y - player.y) }
            while (candidates.size > maxTargets) candidates.removeAt(candidates.size - 1)
        }
        for (e in candidates) {
            val dx = e.x - player.x
            val dy = e.y - player.y
            val base = player.attackPower(data) * (0.85 + NoiseUtil.rand01(rng) * 0.3)
            val crit = NoiseUtil.rand01(rng) < player.attr("luck") * 0.008
            val dmg = max(1.0, base * (if (crit) 1.8 else 1.0) - e.defense * 0.4)
            if (!result.hit) { result.hit = true; result.hitX = e.x; result.hitY = e.y }
            result.targets++
            damageEnemy(e, dmg, crit, player, data, hooks)
            val angle = atan2(dy, dx)
            e.knockX = cos(angle) * 190.0
            e.knockY = sin(angle) * 190.0
        }
        enemies.removeAll { it.dead }
        return result
    }

    fun damageEnemy(e: EnemyInstance, dmg: Double, crit: Boolean, player: Player, data: GameData, hooks: CombatHooks) {
        val def = data.enemies[e.type]
        if (def != null && hasAbility(def, "dodge") && NoiseUtil.rand01(rng) < 0.25) {
            hooks.addFloater(e.x, e.y - e.radius, "闪避", "warn")
            return
        }
        e.hp -= dmg
        e.hitFlash = 0.18
        e.aggro = true
        if (!e.boss && (crit || dmg > e.maxHp * 0.12)) e.staggerTimer = 0.22
        else if (e.boss && crit) e.staggerTimer = 0.08
        hooks.addFloater(e.x, e.y - e.radius, "${dmg.roundToInt()}${if (crit) "!" else ""}", if (crit) "crit" else "dmg")
        hooks.addParticleBurst(e.x, e.y, 4, "blood")
        hooks.shake(0.05)
        if (e.hp <= 0.0) {
            e.dead = true
            player.stats["kills"] = (player.stats["kills"] ?: 0) + 1
            val levels = player.gainXp(e.xp)
            if (levels > 0) hooks.addFloater(player.x, player.y - 34, "升级！Lv.${player.level}", "levelup")
            data.enemies[e.type]?.let { d ->
                val local = uintArrayOf((rng[0].toInt() + e.uid * 7919).toUInt())
                applyLoot(d, data, hooks, local, e.x, e.y)
            }
            hooks.addParticleBurst(e.x, e.y, 10, "death")
            hooks.onEnemyKilled(e)
        }
    }
}
