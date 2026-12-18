package com.doomsdaysurvivor.mobile

import android.content.res.AssetManager
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import com.doomsdaysurvivor.core.SaveStorage
import java.io.File

/** 手游资源层：从 Android assets 读取游戏数据、故事、MOD */
object AndroidAssets {
    fun loadGameFiles(am: AssetManager): Map<String, String> {
        val out = LinkedHashMap<String, String>()
        fun walk(path: String) {
            val list = try { am.list(path) } catch (e: Exception) { null } ?: return
            for (name in list) {
                val p = if (path.isEmpty()) name else "$path/$name"
                val children = try { am.list(p) } catch (e: Exception) { null }
                if (!children.isNullOrEmpty()) {
                    walk(p)
                } else if (p.endsWith(".json") || p.endsWith(".txt")) {
                    try {
                        out[p] = am.open(p).bufferedReader(Charsets.UTF_8).use { it.readText() }
                    } catch (e: Exception) {
                    }
                }
            }
        }
        walk("data")
        walk("stories")
        walk("mods")
        return out
    }
}

/** 手游资源层：图片素材管理 */
class BitmapStore(private val am: AssetManager) {
    private val cache = HashMap<String, Bitmap?>()

    fun get(name: String): Bitmap? = cache.getOrPut(name) {
        try {
            am.open("images/$name.jpg").use { BitmapFactory.decodeStream(it) }
        } catch (e: Exception) {
            null
        }
    }
}

/** 手游存储：应用私有目录，存档格式与 C++ 端一致 */
class FileSaveStorage(private val baseDir: File) : SaveStorage {
    override fun readFile(path: String): String? {
        val f = File(baseDir, path)
        return if (f.exists()) f.readText(Charsets.UTF_8) else null
    }

    override fun writeFile(path: String, text: String) {
        val f = File(baseDir, path)
        f.parentFile?.mkdirs()
        f.writeText(text, Charsets.UTF_8)
    }

    override fun deleteFile(path: String) {
        val f = File(baseDir, path)
        if (f.exists()) f.delete()
    }
}
