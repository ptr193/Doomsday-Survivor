package com.doomsdaysurvivor.core

import kotlin.math.max

interface SaveStorage {
    fun readFile(path: String): String?
    fun writeFile(path: String, text: String)
    fun deleteFile(path: String)
}

data class SaveSlotInfo(
    var slot: String = "",
    var exists: Boolean = false,
    var meta: Map<String, Any?> = emptyMap(),
    var savedAt: Long = 0L,
)

/**
 * 手游存档系统：与 C++ 端共用同一 JSON 存档结构。
 * 写入裸 payload（format/version/savedAt + 数据），C++ 端与手机端均可直接读取；
 * 读取同时兼容 C++ 端带 signature/payload 信封的存档。
 */
class SaveManager(private val storage: SaveStorage, var dir: String = "saves") {
    private fun path(name: String): String = if (dir.isEmpty()) name else "$dir/$name"
    private fun slotPath(slot: String): String = path("slot_$slot.json")

    fun save(slot: String, payload: LinkedHashMap<String, Any?>): Boolean {
        return try {
            payload["format"] = "doomsday-survivor-save"
            payload["version"] = 2
            payload["savedAt"] = System.currentTimeMillis() / 1000
            storage.writeFile(slotPath(slot), Json.stringify(payload, true))
            true
        } catch (e: Exception) {
            false
        }
    }

    fun load(slot: String): LinkedHashMap<String, Any?>? {
        return try {
            val raw = storage.readFile(slotPath(slot)) ?: return null
            val parsed = Json.asMap(Json.parse(raw))
            // 兼容 C++ 端信封格式
            if (parsed.containsKey("payload") && parsed.containsKey("signature")) {
                val p = Json.asMap(parsed["payload"])
                if (!p.containsKey("format")) return null
                return migrate(p)
            }
            if (!parsed.containsKey("format")) return null
            migrate(parsed)
        } catch (e: Exception) {
            null
        }
    }

    private fun migrate(data: Map<String, Any?>): LinkedHashMap<String, Any?> {
        val out = LinkedHashMap<String, Any?>(data)
        if (!out.containsKey("version")) out["version"] = 1
        if (Json.int(out, "version") < 2) {
            if (!out.containsKey("story")) out["story"] = LinkedHashMap<String, Any?>()
            out["version"] = 2
        }
        return out
    }

    fun remove(slot: String) = storage.deleteFile(slotPath(slot))

    fun list(): List<SaveSlotInfo> = listOf("auto", "1", "2", "3").map { slot ->
        val data = load(slot)
        SaveSlotInfo(
            slot = slot,
            exists = data != null,
            meta = if (data != null) Json.asMap(data["meta"]) else emptyMap(),
            savedAt = if (data != null) Json.long(data, "savedAt") else 0L,
        )
    }

    fun saveSettings(text: String) {
        try { storage.writeFile(path("settings.json"), text) } catch (e: Exception) {}
    }

    fun loadSettings(): String? = try { storage.readFile(path("settings.json")) } catch (e: Exception) { null }

    fun saveLibrary(lib: Map<String, Any?>) {
        try {
            storage.writeFile(path("library.json"), Json.stringify(lib, true))
        } catch (e: Exception) {
        }
    }

    fun loadLibrary(): Map<String, Any?>? {
        return try {
            val raw = storage.readFile(path("library.json")) ?: return null
            Json.asMap(Json.parse(raw))
        } catch (e: Exception) {
            null
        }
    }
}
