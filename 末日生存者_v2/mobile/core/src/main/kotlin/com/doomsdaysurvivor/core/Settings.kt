package com.doomsdaysurvivor.core

/** 行为层：全局设置（字段与 C++ 端一致） */
data class GameSettings(
    var masterVolume: Int = 70,
    var sfxVolume: Int = 80,
    var musicVolume: Int = 50,
    var screenShake: Boolean = true,
    var damageNumbers: Boolean = true,
    var targetLock: Boolean = true,
    var showFps: Boolean = false,
    var minimap: Boolean = true,
    var fullscreen: Boolean = false,
    var vibration: Boolean = true,
    var particleDensity: String = "high",
    var difficulty: String = "normal",
    var brightness: Int = 100,
    var uiScale: Int = 100,
    var autosaveInterval: Int = 25,
) {
    fun damageMul(): Double = when (difficulty) {
        "easy" -> 0.75
        "hard" -> 1.3
        else -> 1.0
    }

    fun particleFactor(): Double = when (particleDensity) {
        "low" -> 0.35
        "medium" -> 0.65
        else -> 1.0
    }

    fun reset() {
        masterVolume = 70; sfxVolume = 80; musicVolume = 50
        screenShake = true; damageNumbers = true; targetLock = true; showFps = false
        minimap = true; fullscreen = false; vibration = true
        particleDensity = "high"; difficulty = "normal"; brightness = 100; uiScale = 100; autosaveInterval = 25
    }

    fun toJson(): LinkedHashMap<String, Any?> = Json.obj(
        "masterVolume" to masterVolume, "sfxVolume" to sfxVolume, "musicVolume" to musicVolume,
        "screenShake" to screenShake, "damageNumbers" to damageNumbers, "targetLock" to targetLock,
        "showFps" to showFps, "minimap" to minimap, "fullscreen" to fullscreen, "vibration" to vibration,
        "particleDensity" to particleDensity, "difficulty" to difficulty,
        "brightness" to brightness, "uiScale" to uiScale, "autosaveInterval" to autosaveInterval,
    )

    fun load(j: Map<String, Any?>) {
        if (j.isEmpty()) return
        masterVolume = Json.int(j, "masterVolume", masterVolume).coerceIn(0, 100)
        sfxVolume = Json.int(j, "sfxVolume", sfxVolume).coerceIn(0, 100)
        musicVolume = Json.int(j, "musicVolume", musicVolume).coerceIn(0, 100)
        screenShake = Json.bool(j, "screenShake", screenShake)
        damageNumbers = Json.bool(j, "damageNumbers", damageNumbers)
        targetLock = Json.bool(j, "targetLock", targetLock)
        showFps = Json.bool(j, "showFps", showFps)
        minimap = Json.bool(j, "minimap", minimap)
        fullscreen = Json.bool(j, "fullscreen", fullscreen)
        vibration = Json.bool(j, "vibration", vibration)
        particleDensity = Json.str(j, "particleDensity", particleDensity).let { if (it in setOf("low", "medium", "high")) it else "high" }
        difficulty = Json.str(j, "difficulty", difficulty).let { if (it in setOf("easy", "normal", "hard")) it else "normal" }
        brightness = Json.int(j, "brightness", brightness).coerceIn(70, 130)
        uiScale = Json.int(j, "uiScale", uiScale).coerceIn(85, 120)
        autosaveInterval = Json.int(j, "autosaveInterval", autosaveInterval).coerceIn(10, 120)
    }
}
