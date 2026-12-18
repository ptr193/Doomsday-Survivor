package com.doomsdaysurvivor.core

import kotlin.math.floor
import kotlin.math.sin

/** 引擎层（手游）：时间系统 */
class GameClock(var dayLength: Double = 240.0, startHour: Int = 8) {
    var totalSeconds: Double = startHour * 3600.0

    fun update(dt: Double) {
        totalSeconds += dt * (86400.0 / dayLength)
    }

    val day: Int get() = floor(totalSeconds / 86400.0).toInt() + 1
    val hour: Double get() = (totalSeconds % 86400.0) / 3600.0
    val minute: Int get() = ((totalSeconds % 3600.0) / 60.0).toInt()
    val seasonIndex: Int get() = ((day - 1) / 3) % 4
    val season: String get() = SEASONS[seasonIndex]
    val isNight: Boolean get() = hour < 6.0 || hour >= 18.0

    val phase: String
        get() = when {
            hour < 5 -> "深夜"
            hour < 8 -> "清晨"
            hour < 12 -> "上午"
            hour < 14 -> "正午"
            hour < 18 -> "下午"
            hour < 22 -> "黄昏"
            else -> "夜晚"
        }

    val darkness: Double
        get() {
            val h = hour
            return when {
                h >= 20 || h < 4 -> 0.6
                h >= 18 -> 0.6 * (1.0 - (h - 18) / 2.0)
                h < 6 -> 0.6 * (1.0 - (6 - h) / 2.0)
                else -> 0.0
            }
        }

    fun format(): String = String.format("%02d:%02d", hour.toInt(), minute)

    fun serialize(): LinkedHashMap<String, Any?> = Json.obj("dayLength" to dayLength, "totalSeconds" to totalSeconds)

    fun load(j: Map<String, Any?>) {
        dayLength = Json.double(j, "dayLength", dayLength)
        totalSeconds = Json.double(j, "totalSeconds", totalSeconds)
    }

    companion object {
        val SEASONS = arrayOf("春", "夏", "秋", "冬")
    }
}
