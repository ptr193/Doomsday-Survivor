package com.doomsdaysurvivor.core

import kotlin.math.floor
import kotlin.math.sqrt

/** 行为层：随机数与柏林噪音（与 C++ 端算法一致） */
object NoiseUtil {
    fun hashString(s: String): Int {
        var h = 2166136261u
        for (c in s) {
            h = h xor c.code.toUInt()
            h *= 16777619u
        }
        return h.toInt()
    }

    fun rand01(state: UIntArray): Double {
        var a = state[0]
        a += 0x6D2B79F5u
        var t = a
        t = (t xor (t shr 15)) * (1u or t)
        t = t xor (t + (t xor (t shr 7)) * (61u or t))
        state[0] = a
        return ((t xor (t shr 14)) shr 0).toDouble() / 4294967296.0
    }

    fun hash2D(x: Int, y: Int, seed: Int = 0): Double {
        var h = x.toUInt() * 374761393u + y.toUInt() * 668265263u + seed.toUInt() * 144665u
        h = (h xor (h shr 13)) * 1274126177u
        return (h xor (h shr 16)).toDouble() / 4294967296.0
    }

    fun noise01(v: Double): Double = ((v * 0.5 + 0.5).coerceIn(0.0, 1.0))
}

class PerlinNoise2D(seed: Int = 1) {
    private val perm = IntArray(512)

    init {
        val p = IntArray(256) { it }
        val state = uintArrayOf((if (seed == 0) 1 else seed).toUInt())
        for (i in 255 downTo 1) {
            val j = (NoiseUtil.rand01(state) * (i + 1)).toInt()
            val tmp = p[i]; p[i] = p[j]; p[j] = tmp
        }
        for (i in 0 until 512) perm[i] = p[i and 255]
    }

    private fun fade(t: Double) = t * t * t * (t * (t * 6 - 15) + 10)
    private fun grad(hash: Int, x: Double, y: Double): Double {
        val h = hash and 7
        val u = if (h < 4) x else y
        val v = if (h < 4) y else x
        return (if ((h and 1) != 0) -u else u) + (if ((h and 2) != 0) -v else v)
    }

    fun noise(x: Double, y: Double): Double {
        val xi = floor(x).toInt() and 255
        val yi = floor(y).toInt() and 255
        val xf = x - floor(x)
        val yf = y - floor(y)
        val u = fade(xf)
        val v = fade(yf)
        val aa = perm[perm[xi] + yi]
        val ab = perm[perm[xi] + yi + 1]
        val ba = perm[perm[xi + 1] + yi]
        val bb = perm[perm[xi + 1] + yi + 1]
        val x1 = grad(aa, xf, yf) + u * (grad(ba, xf - 1, yf) - grad(aa, xf, yf))
        val x2 = grad(ab, xf, yf - 1) + u * (grad(bb, xf - 1, yf - 1) - grad(ab, xf, yf - 1))
        return (x1 + v * (x2 - x1)) * 0.7071
    }

    fun fbm(x: Double, y: Double, octaves: Int = 4, lacunarity: Double = 2.0, gain: Double = 0.5): Double {
        var amp = 0.5
        var freq = 1.0
        var sum = 0.0
        var norm = 0.0
        for (i in 0 until octaves) {
            sum += noise(x * freq, y * freq) * amp
            norm += amp
            amp *= gain
            freq *= lacunarity
        }
        return sum / norm
    }
}

fun String.truncateChars(max: Int): String = if (length <= max) this else substring(0, max)
