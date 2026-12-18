package com.doomsdaysurvivor.core

/**
 * 轻量 JSON 解析/序列化（无外部依赖，保证 core 模块可独立测试与 Android 端复用）
 */
object Json {
    fun parse(text: String): Any? = Parser(text).parseValue()

    fun stringify(value: Any?, pretty: Boolean = false): String {
        val sb = StringBuilder()
        write(value, sb, pretty, 0)
        return sb.toString()
    }

    private fun write(v: Any?, sb: StringBuilder, pretty: Boolean, depth: Int) {
        when (v) {
            null -> sb.append("null")
            is Boolean -> sb.append(if (v) "true" else "false")
            is String -> writeString(v, sb)
            is Int, is Long, is Short, is Byte -> sb.append(v.toString())
            is Float, is Double -> {
                val d = (v as Number).toDouble()
                if (d.isNaN() || d.isInfinite()) sb.append("null")
                else if (d == Math.floor(d) && Math.abs(d) < 1e15) sb.append(d.toLong().toString())
                else sb.append(d.toString())
            }
            is Map<*, *> -> {
                sb.append('{')
                var first = true
                for ((k, value) in v) {
                    if (!first) sb.append(',')
                    first = false
                    if (pretty) { sb.append('\n'); indent(sb, depth + 1) }
                    writeString(k.toString(), sb)
                    sb.append(if (pretty) ": " else ":")
                    write(value, sb, pretty, depth + 1)
                }
                if (pretty && v.isNotEmpty()) { sb.append('\n'); indent(sb, depth) }
                sb.append('}')
            }
            is Iterable<*> -> {
                sb.append('[')
                var first = true
                for (item in v) {
                    if (!first) sb.append(',')
                    first = false
                    if (pretty) { sb.append('\n'); indent(sb, depth + 1) }
                    write(item, sb, pretty, depth + 1)
                }
                if (pretty && v.any()) { sb.append('\n'); indent(sb, depth) }
                sb.append(']')
            }
            else -> writeString(v.toString(), sb)
        }
    }

    private fun indent(sb: StringBuilder, n: Int) {
        repeat(n) { sb.append("  ") }
    }

    private fun writeString(s: String, sb: StringBuilder) {
        sb.append('"')
        for (c in s) {
            when (c) {
                '"' -> sb.append("\\\"")
                '\\' -> sb.append("\\\\")
                '\n' -> sb.append("\\n")
                '\r' -> sb.append("\\r")
                '\t' -> sb.append("\\t")
                '\b' -> sb.append("\\b")
                '\u000C' -> sb.append("\\f")
                else -> if (c < ' ') sb.append(String.format("\\u%04x", c.code)) else sb.append(c)
            }
        }
        sb.append('"')
    }

    private class Parser(val s: String) {
        var i = 0
        fun parseValue(): Any? {
            skipWs()
            if (i >= s.length) return null
            return when (s[i]) {
                '{' -> parseObject()
                '[' -> parseArray()
                '"' -> parseString()
                't' -> { expect("true"); true }
                'f' -> { expect("false"); false }
                'n' -> { expect("null"); null }
                else -> parseNumber()
            }
        }
        fun skipWs() { while (i < s.length && s[i].isWhitespace()) i++ }
        fun expect(word: String) {
            if (!s.startsWith(word, i)) throw IllegalArgumentException("JSON 解析错误：期望 $word 于 $i")
            i += word.length
        }
        fun parseObject(): LinkedHashMap<String, Any?> {
            val map = LinkedHashMap<String, Any?>()
            i++ // {
            skipWs()
            if (i < s.length && s[i] == '}') { i++; return map }
            while (i < s.length) {
                skipWs()
                if (s[i] != '"') throw IllegalArgumentException("JSON 解析错误：对象键需为字符串于 $i")
                val key = parseString()
                skipWs()
                if (i >= s.length || s[i] != ':') throw IllegalArgumentException("JSON 解析错误：缺少 : 于 $i")
                i++
                map[key] = parseValue()
                skipWs()
                if (i >= s.length) break
                if (s[i] == ',') { i++; continue }
                if (s[i] == '}') { i++; break }
                throw IllegalArgumentException("JSON 解析错误：对象分隔符于 $i")
            }
            return map
        }
        fun parseArray(): ArrayList<Any?> {
            val list = ArrayList<Any?>()
            i++ // [
            skipWs()
            if (i < s.length && s[i] == ']') { i++; return list }
            while (i < s.length) {
                list.add(parseValue())
                skipWs()
                if (i >= s.length) break
                if (s[i] == ',') { i++; continue }
                if (s[i] == ']') { i++; break }
                throw IllegalArgumentException("JSON 解析错误：数组分隔符于 $i")
            }
            return list
        }
        fun parseString(): String {
            i++ // "
            val sb = StringBuilder()
            while (i < s.length) {
                val c = s[i++]
                when (c) {
                    '"' -> return sb.toString()
                    '\\' -> {
                        if (i >= s.length) break
                        val e = s[i++]
                        when (e) {
                            '"' -> sb.append('"')
                            '\\' -> sb.append('\\')
                            '/' -> sb.append('/')
                            'b' -> sb.append('\b')
                            'f' -> sb.append('\u000C')
                            'n' -> sb.append('\n')
                            'r' -> sb.append('\r')
                            't' -> sb.append('\t')
                            'u' -> {
                                if (i + 4 <= s.length) {
                                    val hex = s.substring(i, i + 4)
                                    sb.append(hex.toInt(16).toChar())
                                    i += 4
                                }
                            }
                            else -> sb.append(e)
                        }
                    }
                    else -> sb.append(c)
                }
            }
            return sb.toString()
        }
        fun parseNumber(): Double {
            val start = i
            while (i < s.length && (s[i].isDigit() || s[i] in "+-.eE")) i++
            return s.substring(start, i).toDouble()
        }
    }

    // 便捷读取
    @Suppress("UNCHECKED_CAST")
    fun asMap(v: Any?): Map<String, Any?> = v as? Map<String, Any?> ?: emptyMap()
    fun asList(v: Any?): List<Any?> = v as? List<Any?> ?: emptyList()
    fun str(m: Map<String, Any?>, key: String, def: String = ""): String = (m[key] as? String) ?: def
    fun int(m: Map<String, Any?>, key: String, def: Int = 0): Int = when (val v = m[key]) {
        is Number -> v.toInt()
        is Boolean -> if (v) 1 else 0
        is String -> v.toIntOrNull() ?: def
        else -> def
    }
    fun long(m: Map<String, Any?>, key: String, def: Long = 0L): Long = when (val v = m[key]) {
        is Number -> v.toLong()
        is String -> v.toLongOrNull() ?: def
        else -> def
    }
    fun double(m: Map<String, Any?>, key: String, def: Double = 0.0): Double = when (val v = m[key]) {
        is Number -> v.toDouble()
        is String -> v.toDoubleOrNull() ?: def
        else -> def
    }
    fun bool(m: Map<String, Any?>, key: String, def: Boolean = false): Boolean = when (val v = m[key]) {
        is Boolean -> v
        is Number -> v.toInt() != 0
        is String -> v == "true"
        else -> def
    }
    fun intMap(m: Map<String, Any?>, key: String): LinkedHashMap<String, Int> {
        val out = LinkedHashMap<String, Int>()
        val sub = asMap(m[key])
        for ((k, v) in sub) if (v is Number) out[k] = v.toInt()
        return out
    }
    fun strList(m: Map<String, Any?>, key: String): ArrayList<String> {
        val out = ArrayList<String>()
        for (v in asList(m[key])) if (v is String) out.add(v)
        return out
    }
    fun obj(vararg pairs: Pair<String, Any?>): LinkedHashMap<String, Any?> {
        val m = LinkedHashMap<String, Any?>()
        for ((k, v) in pairs) m[k] = v
        return m
    }
}
