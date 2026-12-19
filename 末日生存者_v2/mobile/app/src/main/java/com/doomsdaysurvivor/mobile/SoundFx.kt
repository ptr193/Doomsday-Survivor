package com.doomsdaysurvivor.mobile

import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTrack
import android.os.Handler
import android.os.Looper
import kotlin.math.exp
import kotlin.math.sin

/** 手游资源层：程序化音效（AudioTrack 合成，不依赖音频文件） */
class SoundFx {
    private val cache = HashMap<String, ShortArray>()

    fun play(name: String, volume: Float) {
        if (volume <= 0.01f) return
        try {
            val samples = cache.getOrPut(name) { synth(name) }
            val track = AudioTrack.Builder()
                .setAudioAttributes(
                    AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_GAME)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                        .build()
                )
                .setAudioFormat(
                    AudioFormat.Builder()
                        .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                        .setSampleRate(SAMPLE_RATE)
                        .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                        .build()
                )
                .setBufferSizeInBytes(samples.size * 2)
                .setTransferMode(AudioTrack.MODE_STATIC)
                .build()
            track.write(samples, 0, samples.size)
            track.setVolume(volume.coerceIn(0f, 1f))
            track.play()
            val ms = (samples.size * 1000L / SAMPLE_RATE) + 180L
            Handler(Looper.getMainLooper()).postDelayed({
                try { track.stop(); track.release() } catch (e: Exception) {}
            }, ms)
        } catch (e: Exception) {
            // 音频设备不可用时静默
        }
    }

    private fun synth(name: String): ShortArray {
        val (freq, dur, amp, noiseMix) = when (name) {
            "click" -> Tone(620.0, 0.05, 0.32, 0.0)
            "swing" -> Tone(220.0, 0.10, 0.32, 0.6)
            "shoot" -> Tone(150.0, 0.14, 0.45, 0.9)
            "hit" -> Tone(95.0, 0.09, 0.50, 0.75)
            "hurt" -> Tone(130.0, 0.18, 0.55, 0.5)
            "pickup" -> Tone(780.0, 0.09, 0.32, 0.1)
            "craft" -> Tone(440.0, 0.16, 0.38, 0.25)
            "dodge" -> Tone(300.0, 0.12, 0.28, 0.8)
            "levelup" -> Tone(660.0, 0.32, 0.42, 0.0)
            "open" -> Tone(520.0, 0.06, 0.28, 0.0)
            "close" -> Tone(380.0, 0.06, 0.28, 0.0)
            else -> Tone(440.0, 0.06, 0.25, 0.0)
        }
        val count = (SAMPLE_RATE * dur).toInt()
        val out = ShortArray(count)
        var rng = (22222 + (freq * 17).toInt()).toLong() and 0xFFFFFFFFL
        for (i in 0 until count) {
            val t = i.toDouble() / SAMPLE_RATE
            val env = exp(-t / (dur * 0.35))
            val tone = sin(2.0 * Math.PI * freq * t) * (1.0 - noiseMix)
            rng = (rng * 1664525L + 1013904223L) and 0xFFFFFFFFL
            val noise = ((rng shr 8).toDouble() / 16777216.0 * 2.0 - 1.0) * noiseMix
            var v = (tone + noise) * env * amp
            if (name == "levelup" && (t * 10.0) % 1.0 >= 0.5) v *= 1.3
            out[i] = (v.coerceIn(-1.0, 1.0) * 32767.0).toInt().toShort()
        }
        return out
    }

    private data class Tone(val freq: Double, val dur: Double, val amp: Double, val noiseMix: Double)

    companion object {
        private const val SAMPLE_RATE = 22050
    }
}
