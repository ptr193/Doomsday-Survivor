package com.doomsdaysurvivor.mobile

import android.content.Context
import android.graphics.*
import android.view.Choreographer
import android.view.MotionEvent
import android.view.View
import com.doomsdaysurvivor.core.*
import kotlin.math.*

/**
 * 手游表现层：横屏俯视角 2D（参考《阿瑞斯病毒》的触屏布局）
 * 左虚拟摇杆 / 右攻击·互动·恢复按钮 / 底部功能栏 / 顶部 HUD / 抽屉面板
 */
class GameView(
    context: Context,
    files: Map<String, String>,
    storage: SaveStorage,
    private val host: GameHost,
) : View(context) {

    val game = Game()
    private val bitmaps = BitmapStore(context.assets)
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val stroke = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val hitList = ArrayList<Pair<RectF, () -> Unit>>()

    private var vw = 1280
    private var vh = 720
    private var s = 1f
    private var camX = 1200.0
    private var camY = 1200.0
    private var timeSec = 0.0
    private var lastNs = 0L
    private var lastDt = 0.016
    private var running = false

    // 触控
    private var joyPointer = -1
    private var joyCx = 0f
    private var joyCy = 0f
    private var joyR = 72f
    private var axisX = 0f
    private var axisY = 0f
    private var tapPointer = -1
    private var tapX = 0f
    private var tapY = 0f
    private var tapTime = 0L
    private var attackHeld = false
    private var attackPointer = -1

    // 界面状态
    private var panelPage = 0
    private var storyFilter = "all"
    private var readingStoryId = ""
    private var farmTab = 0
    private var shopMode = ""
    private var shopPage = 0
    private var ngName = "幸存者"
    private var ngSeed = ""
    private var ngStoryMode = 0
    private var ngStoryIndex = 0
    private var ngParams = StoryParams()

    private val tileCache = HashMap<String, Bitmap>()

    companion object {
        val COL_TEXT = 0xFFDED6C6.toInt()
        val COL_MUTED = 0xFF968D7C.toInt()
        val COL_ACCENT = 0xFF9C5A32.toInt()
        val COL_ACCENT2 = 0xFFC99A4A.toInt()
        val COL_GOOD = 0xFF869E64.toInt()
        val COL_DANGER = 0xFFB04636.toInt()
        val COL_INFO = 0xFF74929C.toInt()
        val COL_STORY = 0xFF9886AA.toInt()
        val COL_BG = 0xFF11100E.toInt()
    }

    private val frameCallback: Choreographer.FrameCallback = object : Choreographer.FrameCallback {
        override fun doFrame(frameTimeNanos: Long) {
            if (!running) return
            val dt = if (lastNs == 0L) 0.016 else ((frameTimeNanos - lastNs) / 1e9).coerceIn(0.0, 0.05)
            lastDt = dt
            lastNs = frameTimeNanos
            tick(dt)
            invalidate()
            Choreographer.getInstance().postFrameCallback(this)
        }
    }

    private val soundFx = SoundFx()

    init {
        game.init(files, "saves", storage)
        game.soundHook = { name ->
            val vol = (game.config.masterVolume / 100f) * (game.config.sfxVolume / 100f)
            soundFx.play(name, vol)
            if (game.config.vibration && name == "hurt") {
                performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY)
            }
        }
        camX = game.player.x
        camY = game.player.y
        isFocusable = true
    }

    fun resume() {
        if (running) return
        running = true
        lastNs = 0L
        Choreographer.getInstance().postFrameCallback(frameCallback)
    }

    fun pause() {
        running = false
        Choreographer.getInstance().removeFrameCallback(frameCallback)
    }

    private fun tick(dt: Double) {
        timeSec += dt
        if (game.state == GameState.PLAYING) {
            val blocked = game.panel.isNotEmpty() || game.dialogue.active
            if (!blocked) game.clock.update(dt)
            game.update(dt, axisX, axisY, hypot(axisX.toDouble(), axisY.toDouble()) > 0.92)
            if (attackHeld && !blocked && game.state == GameState.PLAYING) game.attackAutoAim()
            if (game.state == GameState.PLAYING) {
                val dx = game.player.x - camX
                val dy = game.player.y - camY
                if (hypot(dx, dy) > 900.0) {
                    camX = game.player.x
                    camY = game.player.y
                } else {
                    val k = 1.0 - exp(-dt * 6.0)
                    camX += dx * k
                    camY += dy * k
                }
            }
        } else if (game.state == GameState.DEAD) {
            game.update(dt, 0f, 0f, false)
        }
    }

    // ===== 触控 =====
    override fun onTouchEvent(event: MotionEvent): Boolean {
        val idx = event.actionIndex
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                val x = event.x
                val y = event.y
                val canJoy = game.state == GameState.PLAYING && game.panel.isEmpty() && !game.dialogue.active
                val adx = x - (vw - 96f * s)
                val ady = y - (vh - 122f * s)
                if (canJoy && hypot(adx, ady) <= 64f * s) {
                    attackPointer = event.getPointerId(0)
                    attackHeld = true
                    game.attackAutoAim()
                } else if (canJoy && x < vw * 0.36f && y > vh * 0.42f) {
                    joyPointer = event.getPointerId(0)
                    joyCx = 132f * s
                    joyCy = vh - 150f * s
                    joyR = 72f * s
                    updateJoy(x, y)
                } else {
                    tapPointer = event.getPointerId(0)
                    tapX = x
                    tapY = y
                    tapTime = System.currentTimeMillis()
                }
            }
            MotionEvent.ACTION_MOVE -> {
                if (joyPointer >= 0) {
                    val pi = event.findPointerIndex(joyPointer)
                    if (pi >= 0) updateJoy(event.getX(pi), event.getY(pi))
                }
            }
            MotionEvent.ACTION_UP -> {
                val id = event.getPointerId(idx)
                if (id == attackPointer) {
                    attackPointer = -1
                    attackHeld = false
                } else if (id == joyPointer) {
                    joyPointer = -1
                    axisX = 0f
                    axisY = 0f
                } else if (id == tapPointer) {
                    val dx = event.x - tapX
                    val dy = event.y - tapY
                    val dt = System.currentTimeMillis() - tapTime
                    tapPointer = -1
                    if (hypot(dx, dy) < 40f * s && dt < 700) handleTap(event.x, event.y)
                }
            }
            MotionEvent.ACTION_CANCEL -> {
                joyPointer = -1
                tapPointer = -1
                attackPointer = -1
                attackHeld = false
                axisX = 0f
                axisY = 0f
            }
        }
        return true
    }

    private fun updateJoy(x: Float, y: Float) {
        var dx = x - joyCx
        var dy = y - joyCy
        val dist = hypot(dx, dy)
        if (dist > joyR) {
            dx = dx / dist * joyR
            dy = dy / dist * joyR
        }
        val nx = dx / joyR
        val ny = dy / joyR
        if (hypot(nx, ny) < 0.18f) {
            axisX = 0f
            axisY = 0f
        } else {
            axisX = nx
            axisY = ny
        }
    }

    private fun handleTap(x: Float, y: Float) {
        for (i in hitList.indices.reversed()) {
            val (r, action) = hitList[i]
            if (r.contains(x, y)) {
                action()
                return
            }
        }
        if (game.state == GameState.PLAYING && game.panel.isEmpty() && !game.dialogue.active) {
            val wx = x - vw / 2.0 + camX
            val wy = y - vh / 2.0 + camY
            game.setMoveTarget(wx, wy)
        }
    }

    // ===== 绘制入口 =====
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        vw = width
        vh = height
        if (vw <= 0 || vh <= 0) return
        s = min(vw / 1280f, vh / 720f).coerceIn(0.7f, 1.6f)
        hitList.clear()

        if (game.state == GameState.TITLE) {
            drawTitle(canvas)
        } else {
            drawWorld(canvas)
            val b = game.config.brightness
            if (b < 100) {
                paint.style = Paint.Style.FILL
                paint.color = Color.argb(min(180, ((100 - b) * 2.2f).toInt()), 0, 0, 0)
                canvas.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
            } else if (b > 100) {
                paint.style = Paint.Style.FILL
                paint.color = Color.argb(min(60, ((b - 100) * 1.2f).toInt()), 255, 248, 235)
                canvas.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
            }
            drawHud(canvas)
        }
        if (game.dialogue.active) drawDialogue(canvas)
        if (game.panel.isNotEmpty()) drawPanel(canvas)
        drawToasts(canvas)
        if (game.state == GameState.DEAD) drawDeath(canvas)
    }

    // ===== 基础绘制工具 =====
    private fun setText(size: Float, color: Int, bold: Boolean = false) {
        textPaint.textSize = size
        textPaint.color = color
        textPaint.typeface = if (bold) Typeface.DEFAULT_BOLD else Typeface.DEFAULT
    }

    private fun textWidth(str: String, size: Float): Float {
        textPaint.textSize = size
        return textPaint.measureText(str)
    }

    private fun drawText(c: Canvas, str: String, x: Float, y: Float, size: Float, color: Int, bold: Boolean = false) {
        setText(size, color, bold)
        c.drawText(str, x, y + size * 0.82f, textPaint)
    }

    private fun drawTextCenter(c: Canvas, str: String, cx: Float, y: Float, size: Float, color: Int, bold: Boolean = false) {
        setText(size, color, bold)
        c.drawText(str, cx - textPaint.measureText(str) / 2f, y + size * 0.82f, textPaint)
    }

    private fun drawTextRight(c: Canvas, str: String, rightX: Float, y: Float, size: Float, color: Int, bold: Boolean = false) {
        setText(size, color, bold)
        c.drawText(str, rightX - textPaint.measureText(str), y + size * 0.82f, textPaint)
    }

    private fun wrap(str: String, maxWidth: Float, size: Float): List<String> {
        textPaint.textSize = size
        val lines = ArrayList<String>()
        for (para in str.split("\n")) {
            if (para.isEmpty()) { lines.add(""); continue }
            var cur = StringBuilder()
            for (ch in para) {
                val test = cur.toString() + ch
                if (textPaint.measureText(test) > maxWidth && cur.isNotEmpty()) {
                    lines.add(cur.toString())
                    cur = StringBuilder().append(ch)
                } else {
                    cur.append(ch)
                }
            }
            if (cur.isNotEmpty()) lines.add(cur.toString())
        }
        return lines
    }

    private fun drawWrapped(c: Canvas, str: String, x: Float, y: Float, maxW: Float, size: Float, color: Int, lineH: Float = size * 1.55f, maxLines: Int = 999): Float {
        val lines = wrap(str, maxW, size)
        var yy = y
        for (i in 0 until min(lines.size, maxLines)) {
            drawText(c, lines[i], x, yy, size, color)
            yy += lineH
        }
        return yy
    }

    private fun fillRound(c: Canvas, r: RectF, radius: Float, color: Int) {
        paint.style = Paint.Style.FILL
        paint.color = color
        c.drawRoundRect(r, radius, radius, paint)
    }

    private fun strokeRound(c: Canvas, r: RectF, radius: Float, color: Int, width: Float = 1.2f) {
        stroke.color = color
        stroke.strokeWidth = width
        c.drawRoundRect(r, radius, radius, stroke)
    }

    private fun panelBox(c: Canvas, r: RectF, fill: Int = 0xEE18130E.toInt(), border: Int = 0x60968D7C.toInt(), radius: Float = 10f * s) {
        fillRound(c, r, radius, fill)
        val tex = bitmaps.get("ui_panel_tex")
        if (tex != null && r.width() > 12f * s && r.height() > 12f * s) {
            paint.style = Paint.Style.FILL
            paint.alpha = 42
            c.drawBitmap(tex, null, RectF(r.left + 2f * s, r.top + 2f * s, r.right - 2f * s, r.bottom - 2f * s), paint)
            paint.alpha = 255
        }
        strokeRound(c, r, radius, border, 1.1f * s)
    }

    private fun hit(r: RectF, action: () -> Unit) {
        hitList.add(r to action)
    }

    private fun button(c: Canvas, r: RectF, label: String, enabled: Boolean = true, primary: Boolean = false, fontSize: Float = 16f * s, onClick: (() -> Unit)? = null) {
        fillRound(c, r, 7f * s, if (primary) 0xFF94562F.toInt() else 0xE8181613.toInt())
        strokeRound(c, r, 7f * s, if (primary) 0xC8D2A65C.toInt() else 0x70968D7C.toInt(), 1.1f * s)
        drawTextCenter(c, label, r.centerX(), r.top + (r.height() - fontSize) / 2f - 1f * s, fontSize, if (primary) 0xFFECE2D0.toInt() else if (enabled) COL_TEXT else COL_MUTED, primary)
        if (enabled && onClick != null) hit(r, onClick)
    }

    private fun circleButton(c: Canvas, cx: Float, cy: Float, radius: Float, label: String, fontSize: Float, fill: Int, border: Int, textColor: Int, onClick: () -> Unit) {
        paint.style = Paint.Style.FILL
        paint.color = fill
        c.drawCircle(cx, cy, radius, paint)
        stroke.color = border
        stroke.strokeWidth = 2f * s
        c.drawCircle(cx, cy, radius, stroke)
        drawTextCenter(c, label, cx, cy - fontSize * 0.52f, fontSize, textColor, true)
        hit(RectF(cx - radius, cy - radius, cx + radius, cy + radius), onClick)
    }

    private fun drawBar(c: Canvas, r: RectF, ratio: Float, color: Int) {
        val rr = ratio.coerceIn(0f, 1f)
        fillRound(c, r, r.height() / 2f, 0x80000000.toInt())
        if (rr > 0f) {
            val w = max(r.height(), r.width() * rr)
            fillRound(c, RectF(r.left, r.top, r.left + w, r.bottom), r.height() / 2f, color)
        }
    }

    private fun drawCover(c: Canvas, bmp: Bitmap?, dst: RectF, alpha: Int = 255) {
        if (bmp == null) return
        val scale = max(dst.width() / bmp.width, dst.height() / bmp.height)
        val sw = dst.width() / scale
        val sh = dst.height() / scale
        val src = Rect(((bmp.width - sw) / 2f).toInt(), ((bmp.height - sh) / 2f).toInt(), ((bmp.width + sw) / 2f).toInt(), ((bmp.height + sh) / 2f).toInt())
        paint.style = Paint.Style.FILL
        paint.alpha = alpha
        c.drawBitmap(bmp, src, dst, paint)
        paint.alpha = 255
    }

    private fun parseColor(hex: String, fallback: Int = 0xFF6E785A.toInt()): Int {
        if (hex.length < 7 || hex[0] != '#') return fallback
        return try {
            (0xFF000000.toInt()) or hex.substring(1, 7).toInt(16)
        } catch (e: Exception) {
            fallback
        }
    }

    private fun tileFor(terrain: String): Bitmap {
        tileCache[terrain]?.let { return it }
        val def = game.data.terrains[terrain]
        val base = parseColor(def?.color ?: "#6e785a")
        val bmp = Bitmap.createBitmap(64, 64, Bitmap.Config.ARGB_8888)
        val c = Canvas(bmp)
        c.drawColor(base)
        val texKey = when (terrain) {
            "river", "coast", "swamp" -> "terrain_water"
            "urban", "wasteland", "mountain" -> "terrain_ruins"
            else -> "terrain_grass"
        }
        val tex = bitmaps.get(texKey)
        if (tex != null) {
            paint.style = Paint.Style.FILL
            paint.alpha = 130
            c.drawBitmap(tex, null, Rect(0, 0, 64, 64), paint)
            paint.alpha = 255
        }
        tileCache[terrain] = bmp
        return bmp
    }

    // ===== 世界渲染 =====
    private fun drawWorld(c: Canvas) {
        c.drawColor(COL_BG)
        c.save()
        val shake = if (game.config.screenShake) game.screenShake.toFloat() else 0f
        val shx = if (shake > 0.001f) sin(timeSec * 97.0).toFloat() * shake * 16f * s else 0f
        val shy = if (shake > 0.001f) cos(timeSec * 83.0).toFloat() * shake * 16f * s else 0f
        c.translate(vw / 2f - camX.toFloat() + shx, vh / 2f - camY.toFloat() + shy)

        val T = World.TILE
        val tx0 = floor((camX - vw / 2.0 - T) / T).toInt()
        val tx1 = floor((camX + vw / 2.0 + T) / T).toInt()
        val ty0 = floor((camY - vh / 2.0 - T) / T).toInt()
        val ty1 = floor((camY + vh / 2.0 + T) / T).toInt()

        for (ty in ty0..ty1) {
            for (tx in tx0..tx1) {
                val wx = tx * T
                val wy = ty * T
                if (wx < 0 || wy < 0 || wx >= World.WORLD_W || wy >= World.WORLD_H) {
                    paint.style = Paint.Style.FILL
                    paint.color = 0xFF0E0C0A.toInt()
                    c.drawRect(wx.toFloat(), wy.toFloat(), (wx + T).toFloat(), (wy + T).toFloat(), paint)
                    continue
                }
                val terrain = game.world.terrainAt(wx + T / 2, wy + T / 2, game.data)
                val tile = tileFor(terrain)
                paint.style = Paint.Style.FILL
                paint.alpha = 255
                c.drawBitmap(tile, wx.toFloat(), wy.toFloat(), paint)
                if (terrain == "river" || terrain == "swamp") {
                    val wave = sin(timeSec * 1.3 + tx * 0.7 + ty * 0.5) * 0.05
                    paint.color = Color.argb((16 + wave * 120).toInt().coerceIn(0, 255), 140, 220, 220)
                    c.drawRect(wx.toFloat(), wy.toFloat(), (wx + T).toFloat(), (wy + T).toFloat(), paint)
                }
            }
        }

        // 地点
        val campTex = bitmaps.get("camp_shelter")
        for ((id, loc) in game.world.locations) {
            val lx = (loc.x * World.LOC_SCALE).toFloat()
            val ly = (loc.y * World.LOC_SCALE).toFloat()
            if (lx < camX - vw / 2 - 160 || lx > camX + vw / 2 + 160 || ly < camY - vh / 2 - 160 || ly > camY + vh / 2 + 160) continue
            val known = game.world.discovered.contains(id)
            val safe = id in setOf("starting_area", "survivor_camp", "abandoned_farm", "farmhouse", "trading_post")
            if (known) {
                if (safe && campTex != null) {
                    drawCover(c, campTex, RectF(lx - 78, ly - 86, lx + 78, ly + 70))
                } else {
                    val col = parseColor(game.data.terrains[loc.terrain]?.color ?: "#786e64")
                    fillRound(c, RectF(lx - 34, ly - 30, lx + 34, ly + 30), 6f * s, Color.rgb(Color.red(col) / 2, Color.green(col) / 2, Color.blue(col) / 2))
                    strokeRound(c, RectF(lx - 34, ly - 30, lx + 34, ly + 30), 6f * s, 0xB4C8B48C.toInt(), 2f * s)
                    paint.style = Paint.Style.FILL
                    paint.color = 0xDCC8AA5A.toInt()
                    c.drawRect(lx - 14, ly - 12, lx - 2, ly + 6, paint)
                    c.drawRect(lx + 4, ly - 12, lx + 16, ly + 6, paint)
                }
            } else {
                paint.style = Paint.Style.FILL
                paint.color = 0xB43C3730.toInt()
                c.drawCircle(lx, ly, 16f * s, paint)
                drawTextCenter(c, "?", lx, ly - 12f * s, 20f * s, 0xC8C8BEA8.toInt(), true)
            }
            val label = if (known) loc.name else "未知区域"
            val lw = textWidth(label, 14f * s) + 12f * s
            fillRound(c, RectF(lx - lw / 2, ly + 64f * s, lx + lw / 2, ly + 86f * s), 6f * s, 0x8C000000.toInt())
            drawTextCenter(c, label, lx, ly + 67f * s, 14f * s, if (known) COL_TEXT else COL_MUTED)
        }

        // 农田地块
        for (i in game.farm.plots.indices) {
            val plot = game.farm.plots[i]
            val pos = game.plotWorldPos(i)
            val px = pos.first.toFloat(); val py = pos.second.toFloat()
            if (abs(px - camX) > vw / 2 + 80 || abs(py - camY) > vh / 2 + 80) continue
            paint.style = Paint.Style.FILL
            paint.color = 0xFF302216.toInt()
            c.drawOval(RectF(px - 30f * s, py - 6f * s, px + 30f * s, py + 24f * s), paint)
            paint.color = 0xFF563C24.toInt()
            c.drawOval(RectF(px - 26f * s, py - 8f * s, px + 26f * s, py + 18f * s), paint)
            stroke.color = 0xCC3C2A1A.toInt(); stroke.strokeWidth = 2f * s
            c.drawLine(px - 18f * s, py + 2f * s, px + 18f * s, py + 2f * s, stroke)
            c.drawLine(px - 18f * s, py + 8f * s, px + 18f * s, py + 8f * s, stroke)
            if (plot.cropId.isNotEmpty()) {
                val crop = game.data.crops[plot.cropId]
                val stages = crop?.growthStages ?: 4
                val ratio = (plot.stage.toFloat() / max(1, stages)).coerceIn(0f, 1f)
                val leaf = entityColor(plot.cropId)
                for (k in 0 until 3) {
                    val sx = px - 14f * s + k * 14f * s
                    val sy = py + 2f * s
                    if (plot.stage == 0) {
                        stroke.color = 0xFF6EAA5A.toInt(); stroke.strokeWidth = 2f * s
                        c.drawLine(sx, sy + 4f * s, sx, sy - 2f * s, stroke)
                        paint.color = 0xFF78B464.toInt()
                        c.drawCircle(sx - 2f * s, sy - 2f * s, 3f * s, paint)
                    } else {
                        val h = (8f + ratio * 16f) * s
                        stroke.color = 0xFF46783C.toInt(); stroke.strokeWidth = 2.5f * s
                        c.drawLine(sx, sy + 4f * s, sx, sy - h, stroke)
                        paint.color = leaf
                        c.drawCircle(sx, sy - h, (4f + ratio * 3f) * s, paint)
                        if (plot.stage >= stages) {
                            paint.color = 0xFFF0C850.toInt()
                            c.drawCircle(sx + 3f * s, sy - h + 2f * s, 2.5f * s, paint)
                        }
                    }
                }
            }
            if (!plot.watered && plot.cropId.isNotEmpty()) {
                paint.color = 0xB464B4DC.toInt()
                c.drawCircle(px + 18f * s, py - 12f * s, 2.5f * s, paint)
            }
            repeat(plot.weeds) { w ->
                val wx = px - 16f * s + w * 12f * s
                stroke.color = 0xDC5A8240.toInt(); stroke.strokeWidth = 1.5f * s
                c.drawLine(wx, py + 12f * s, wx + 3f * s, py + 2f * s, stroke)
            }
        }

        // 世界补给箱
        for (cont in game.containers) {
            val cx = cont.x.toFloat(); val cy = cont.y.toFloat()
            if (abs(cx - camX) > vw / 2 + 70 || abs(cy - camY) > vh / 2 + 70) continue
            paint.style = Paint.Style.FILL
            if (!cont.searched) {
                val pulse = 0.5f + sin(timeSec * 3.5 + cont.id).toFloat() * 0.25f
                paint.color = Color.argb((28 + pulse * 28).toInt(), 255, 210, 94)
                c.drawCircle(cx, cy, (24f + pulse * 5f) * s, paint)
            }
            paint.color = 0x46000000
            c.drawOval(RectF(cx - 20f * s, cy + 4f * s, cx + 20f * s, cy + 20f * s), paint)
            fillRound(c, RectF(cx - 17f * s, cy - 12f * s, cx + 17f * s, cy + 14f * s), 4f * s, if (cont.searched) 0xFF564838.toInt() else 0xFF846036.toInt())
            strokeRound(c, RectF(cx - 17f * s, cy - 12f * s, cx + 17f * s, cy + 14f * s), 4f * s, 0xFF3A2A1A.toInt(), 2f * s)
            stroke.color = 0xDC3A2A1A.toInt(); stroke.strokeWidth = 2f * s
            c.drawLine(cx - 17f * s, cy - 2f * s, cx + 17f * s, cy - 2f * s, stroke)
            paint.color = if (cont.searched) 0xFF5A5046.toInt() else 0xFFDCB45A.toInt()
            c.drawRect(cx - 5f * s, cy - 6f * s, cx + 5f * s, cy + 2f * s, paint)
            if (cont.searched) {
                stroke.color = 0xDC968C78.toInt(); stroke.strokeWidth = 2.5f * s
                c.drawLine(cx - 7f * s, cy + 4f * s, cx - 1f * s, cy + 10f * s, stroke)
                c.drawLine(cx - 1f * s, cy + 10f * s, cx + 9f * s, cy - 2f * s, stroke)
            }
        }

        // 世界拾取物（战利品 / 故事残页）
        for (pk in game.pickups) {
            val px = pk.x.toFloat(); val py = pk.y.toFloat()
            if (abs(px - camX) > vw / 2 + 60 || abs(py - camY) > vh / 2 + 60) continue
            val pulse = 0.5f + sin(timeSec * 5.0 + pk.id).toFloat() * 0.25f
            paint.style = Paint.Style.FILL
            if (pk.kind == "story") {
                paint.color = Color.argb((50 + pulse * 50).toInt(), 217, 179, 255)
                c.drawCircle(px, py, (16f + pulse * 6f) * s, paint)
                paint.color = 0xFFF0E6D2.toInt()
                c.drawRect(px - 8f * s, py - 10f * s, px + 8f * s, py + 10f * s, paint)
                stroke.color = 0xFF786450.toInt(); stroke.strokeWidth = 1.5f * s
                c.drawRect(px - 8f * s, py - 10f * s, px + 8f * s, py + 10f * s, stroke)
            } else {
                paint.color = Color.argb((40 + pulse * 45).toInt(), 255, 210, 94)
                c.drawCircle(px, py, (13f + pulse * 5f) * s, paint)
                fillRound(c, RectF(px - 9f * s, py - 9f * s, px + 9f * s, py + 9f * s), 4f * s, 0xFF8C6432.toInt())
                strokeRound(c, RectF(px - 9f * s, py - 9f * s, px + 9f * s, py + 9f * s), 4f * s, 0xDCFFDC8C.toInt(), 1.5f * s)
                paint.color = 0xFFFFE696.toInt()
                c.drawCircle(px, py, 3f * s, paint)
            }
        }

        // 营地设施：工作台 / 告示板
        for (campId in listOf("starting_area", "survivor_camp")) {
            if (!game.world.locations.containsKey(campId)) continue
            val wb = game.stationPos(campId, "workbench")
            val wx = wb.first.toFloat(); val wy = wb.second.toFloat()
            if (abs(wx - camX) < vw / 2 + 80 && abs(wy - camY) < vh / 2 + 80) {
                fillRound(c, RectF(wx - 26f * s, wy - 10f * s, wx + 26f * s, wy + 10f * s), 5f * s, 0xFF684A2C.toInt())
                strokeRound(c, RectF(wx - 26f * s, wy - 10f * s, wx + 26f * s, wy + 10f * s), 5f * s, 0xFF3C2A1A.toInt(), 1.5f * s)
                stroke.color = 0xFFB4B4BE.toInt(); stroke.strokeWidth = 3f * s
                c.drawLine(wx - 14f * s, wy - 10f * s, wx - 8f * s, wy - 26f * s, stroke)
                stroke.color = 0xFFC8A05A.toInt()
                c.drawLine(wx + 8f * s, wy - 10f * s, wx + 14f * s, wy - 24f * s, stroke)
                drawTextCenter(c, "工作台", wx, wy + 14f * s, 11f * s, 0xDCFFDCA0.toInt())
            }
            val qb = game.stationPos(campId, "questboard")
            val qx = qb.first.toFloat(); val qy = qb.second.toFloat()
            if (abs(qx - camX) < vw / 2 + 80 && abs(qy - camY) < vh / 2 + 80) {
                paint.color = 0xFF503A24.toInt()
                c.drawRect(qx - 4f * s, qy - 4f * s, qx + 4f * s, qy + 22f * s, paint)
                fillRound(c, RectF(qx - 22f * s, qy - 28f * s, qx + 22f * s, qy - 2f * s), 3f * s, 0xFF7A5A34.toInt())
                paint.color = 0xFFEBE1C8.toInt()
                c.drawRect(qx - 16f * s, qy - 23f * s, qx - 2f * s, qy - 7f * s, paint)
                c.drawRect(qx + 2f * s, qy - 23f * s, qx + 16f * s, qy - 7f * s, paint)
                drawTextCenter(c, "告示板", qx, qy + 24f * s, 11f * s, 0xDCFFDCA0.toInt())
            }
        }

        // 任务指引信标与箭头
        val compass = game.questCompass()
        if (compass.valid) {
            val tx = compass.x.toFloat(); val ty = compass.y.toFloat()
            if (abs(tx - camX) < vw / 2 + 60 && abs(ty - camY) < vh / 2 + 60) {
                val pulse = 0.5f + sin(timeSec * 4.0).toFloat() * 0.3f
                paint.style = Paint.Style.FILL
                paint.color = Color.argb((35 + pulse * 35).toInt(), 255, 210, 94)
                c.drawCircle(tx, ty, (28f + pulse * 10f) * s, paint)
                stroke.color = Color.argb(190, 255, 210, 94); stroke.strokeWidth = 2f * s
                c.drawCircle(tx, ty, 24f * s, stroke)
                c.drawLine(tx, ty - 30f * s, tx, ty - 96f * s, stroke)
            }
            val ang = atan2(compass.y - game.player.y, compass.x - game.player.x)
            val ax = (game.player.x + cos(ang) * 46.0).toFloat()
            val ay = (game.player.y + sin(ang) * 46.0).toFloat()
            val tipX = ax + cos(ang).toFloat() * 12f * s
            val tipY = ay + sin(ang).toFloat() * 12f * s
            val path = Path()
            path.moveTo(tipX, tipY)
            path.lineTo(ax + cos(ang + 2.4).toFloat() * 8f * s, ay + sin(ang + 2.4).toFloat() * 8f * s)
            path.lineTo(ax + cos(ang - 2.4).toFloat() * 8f * s, ay + sin(ang - 2.4).toFloat() * 8f * s)
            path.close()
            paint.color = Color.argb(220, 255, 210, 94)
            c.drawPath(path, paint)
        }

        // 资源点
        for (ty in ty0 - 1..ty1 + 1) {
            for (tx in tx0 - 1..tx1 + 1) {
                val node = game.world.nodeAt(tx, ty, game.data)
                if (node.exists) drawNode(c, node)
            }
        }

        // 野生动物
        for (a in game.wildlife.animals) {
            if (abs(a.x - camX) > vw / 2 + 100 || abs(a.y - camY) > vh / 2 + 100) continue
            val x = a.x.toFloat()
            val y = a.y.toFloat()
            paint.style = Paint.Style.FILL
            paint.color = 0x46000000
            c.drawOval(RectF(x - 12, y + 4, x + 12, y + 16), paint)
            paint.color = if (a.hitFlash > 0) Color.WHITE else 0xFFAA966E.toInt()
            c.drawCircle(x, y, 10f * s, paint)
            paint.color = 0xFF96825F.toInt()
            c.drawCircle(x + cos(a.dir).toFloat() * 8f * s, y + sin(a.dir).toFloat() * 8f * s, 6f * s, paint)
            drawTextCenter(c, a.name, x, y - 28f * s, 11f * s, 0xCCDCD2BE.toInt())
        }

        // 敌人
        for (e in game.enemies.enemies) {
            if (abs(e.x - camX) > vw / 2 + 120 || abs(e.y - camY) > vh / 2 + 120) continue
            drawEnemy(c, e)
        }

        // 自动瞄准目标标记
        val target = if (game.config.targetLock) game.nearestEnemyInRange(24.0) else null
        if (target != null) {
            val tx = target.x.toFloat(); val ty = target.y.toFloat()
            val rr = (target.radius + 12.0).toFloat() * s
            val rot = timeSec.toFloat() * 1.8f
            stroke.color = Color.argb(220, 255, 120, 70); stroke.strokeWidth = 3f * s
            for (k in 0 until 4) {
                val a0 = rot + k * 1.5707963f
                c.drawArc(RectF(tx - rr, ty - rr, tx + rr, ty + rr), Math.toDegrees(a0.toDouble()).toFloat(), 40f, false, stroke)
            }
            stroke.strokeWidth = 2f * s
            c.drawLine(tx - rr - 8f * s, ty, tx - rr - 2f * s, ty, stroke)
            c.drawLine(tx + rr + 2f * s, ty, tx + rr + 8f * s, ty, stroke)
        }

        // NPC（按地点分散站位 + 任务标记）
        for ((id, npc) in game.data.npcs) {
            val pos = game.npcWorldPos(id)
            val nx = pos.first.toFloat()
            val ny = pos.second.toFloat()
            if (abs(nx - camX) > vw / 2 + 100 || abs(ny - camY) > vh / 2 + 100) continue
            paint.style = Paint.Style.FILL
            paint.color = 0x50000000
            c.drawOval(RectF(nx - 13, ny + 6, nx + 13, ny + 18), paint)
            paint.color = 0xFFB48A4A.toInt()
            c.drawCircle(nx, ny, 12f * s, paint)
            paint.color = 0xFF5F4526.toInt()
            c.drawCircle(nx, ny - 9f * s, 9f * s, paint)
            val glow = RadialGradient(nx + 13f * s, ny + 5f * s, 28f * s,
                intArrayOf(0x88FFC85A.toInt(), 0x00FFC85A), null, Shader.TileMode.CLAMP)
            paint.shader = glow
            c.drawCircle(nx + 13f * s, ny + 5f * s, 28f * s, paint)
            paint.shader = null
            paint.color = 0xFFFFD27A.toInt()
            c.drawCircle(nx + 13f * s, ny + 5f * s, 4f * s, paint)
            drawTextCenter(c, npc.name, nx, ny + 20f * s, 12f * s, COL_ACCENT2)
            var ready = false; var active = false
            for (qid in npc.quests) {
                when (game.quests.states[qid]?.status) {
                    "ready" -> ready = true
                    "active" -> active = true
                }
            }
            if (ready || active) {
                paint.color = if (ready) COL_GOOD else 0xFFFFD25E.toInt()
                c.drawCircle(nx, ny - 36f * s, 10f * s, paint)
                drawTextCenter(c, if (ready) "?" else "!", nx, ny - 45f * s, 16f * s, 0xFF1A1109.toInt(), true)
            }
        }

        // 玩家
        drawPlayer(c)

        // 敌人范围预警
        for (tg in game.enemies.telegraphs) {
            val tx = tg.x.toFloat(); val ty = tg.y.toFloat()
            val ratio = (1.0 - tg.timer / max(0.01, tg.maxTimer)).toFloat().coerceIn(0f, 1f)
            paint.style = Paint.Style.FILL
            paint.color = Color.argb(38, 255, 60, 40)
            c.drawCircle(tx, ty, tg.radius.toFloat(), paint)
            paint.color = Color.argb(80, 255, 60, 40)
            c.drawCircle(tx, ty, tg.radius.toFloat() * ratio, paint)
            stroke.color = Color.argb(200, 255, 90, 70); stroke.strokeWidth = 2f * s
            c.drawCircle(tx, ty, tg.radius.toFloat(), stroke)
        }
        // 粒子与弹道
        for (pt in game.particles) {
            val alpha = (pt.life / max(0.01, pt.maxLife)).coerceIn(0.0, 1.0)
            val col = when (pt.kind) {
                "blood" -> Color.rgb(190, 40, 32)
                "muzzle" -> Color.rgb(255, 220, 120)
                "leaf" -> Color.rgb(110, 190, 90)
                "blast" -> Color.rgb(255, 140, 50)
                "death" -> Color.rgb(120, 30, 30)
                "blink" -> Color.rgb(180, 140, 255)
                "warn" -> Color.rgb(255, 210, 94)
                "dust" -> Color.rgb(190, 170, 140)
                else -> Color.rgb(255, 220, 160)
            }
            paint.color = Color.argb((alpha * 255).toInt(), Color.red(col), Color.green(col), Color.blue(col))
            c.drawCircle(pt.x.toFloat(), pt.y.toFloat(), pt.size.toFloat() * s, paint)
        }
        for (tr in game.tracers) {
            val alpha = (tr.life / max(0.01, tr.maxLife)).coerceIn(0.0, 1.0)
            val col = when (tr.kind) {
                "shell" -> Color.rgb(255, 170, 80)
                "arrow" -> Color.rgb(230, 210, 160)
                else -> Color.rgb(255, 236, 150)
            }
            stroke.color = Color.argb((alpha * 255).toInt(), Color.red(col), Color.green(col), Color.blue(col))
            stroke.strokeWidth = 2.5f * s
            c.drawLine(tr.x1.toFloat(), tr.y1.toFloat(), tr.x2.toFloat(), tr.y2.toFloat(), stroke)
            paint.color = stroke.color
            c.drawCircle(tr.x2.toFloat(), tr.y2.toFloat(), 3f * s, paint)
        }

        // 飘字
        for (f in game.floaters) {
            val alpha = (f.life / f.maxLife).coerceIn(0.0, 1.0)
            val col = when (f.kind) {
                "dmg" -> Color.argb((alpha * 255).toInt(), 255, 208, 160)
                "crit" -> Color.argb((alpha * 255).toInt(), 255, 230, 109)
                "hurt" -> Color.argb((alpha * 255).toInt(), 255, 107, 107)
                "levelup" -> Color.argb((alpha * 255).toInt(), 125, 255, 176)
                else -> Color.argb((alpha * 255).toInt(), 232, 223, 208)
            }
            drawTextCenter(c, f.text, f.x.toFloat(), f.y.toFloat(), 16f * s, col, true)
        }

        // 互动提示
        val near = game.nearestInteractable()
        if (near.type != Interactable.NONE && game.state == GameState.PLAYING && game.panel.isEmpty() && !game.dialogue.active) {
            val label = "互动：${near.label}"
            val w = textWidth(label, 14f * s) + 18f * s
            val rr = RectF(near.x.toFloat() - w / 2, near.y.toFloat() - 50f * s, near.x.toFloat() + w / 2, near.y.toFloat() - 24f * s)
            fillRound(c, rr, 7f * s, 0xD2140F0A.toInt())
            strokeRound(c, rr, 7f * s, 0x96FFD28C.toInt(), 1f * s)
            drawTextCenter(c, label, near.x.toFloat(), near.y.toFloat() - 46f * s, 14f * s, 0xFFFFE6B8.toInt())
        }

        c.restore()

        drawWeather(c)
        val darkness = game.clock.darkness
        if (darkness > 0.0) {
            paint.style = Paint.Style.FILL
            paint.color = Color.argb((darkness * 255).toInt(), 8, 10, 28)
            c.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
            val px = (game.player.x - camX + vw / 2.0).toFloat()
            val py = (game.player.y - camY + vh / 2.0).toFloat()
            val shader = RadialGradient(px, py, 300f * s,
                intArrayOf(0x00080A1C, Color.argb((darkness * 220).toInt(), 8, 10, 28)), floatArrayOf(0f, 1f), Shader.TileMode.CLAMP)
            paint.shader = shader
            c.drawCircle(px, py, 300f * s, paint)
            paint.shader = null
        }
        if (game.player.hitFlash > 0.0) {
            paint.color = Color.argb((game.player.hitFlash * 140).toInt(), 190, 30, 20)
            c.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
        }
        if (game.player.hp < game.player.maxHp * 0.3 && game.state == GameState.PLAYING) {
            val a = 0.18f + sin(timeSec * 4.0).toFloat() * 0.06f
            paint.color = Color.argb((a * 255).toInt(), 160, 20, 20)
            c.drawRect(0f, 0f, vw * 0.08f, vh.toFloat(), paint)
            c.drawRect(vw * 0.92f, 0f, vw.toFloat(), vh.toFloat(), paint)
        }
    }

    private fun drawNode(c: Canvas, node: ResourceNode) {
        val x = node.x.toFloat()
        val y = node.y.toFloat()
        paint.style = Paint.Style.FILL
        when (node.visual) {
            "tree" -> {
                paint.color = 0x3C000000
                c.drawOval(RectF(x - 17, y + 4, x + 27, y + 22), paint)
                paint.color = 0xFF4A3524.toInt()
                c.drawRect(x - 4, y - 4, x + 4, y + 14, paint)
                paint.color = 0xFF2F4A2B.toInt()
                c.drawCircle(x - 9, y - 14, 14f * s, paint)
                paint.color = 0xFF3C5E35.toInt()
                c.drawCircle(x + 10, y - 12, 13f * s, paint)
                paint.color = 0xFF4A7040.toInt()
                c.drawCircle(x, y - 24, 15f * s, paint)
            }
            "rock" -> {
                paint.color = 0x3C000000
                c.drawOval(RectF(x - 12, y + 2, x + 18, y + 16), paint)
                val path = Path()
                path.moveTo(x - 14, y + 7); path.lineTo(x - 8, y - 10); path.lineTo(x + 5, y - 15)
                path.lineTo(x + 15, y - 3); path.lineTo(x + 10, y + 9); path.close()
                paint.color = 0xFF7C766C.toInt()
                c.drawPath(path, paint)
            }
            "plant" -> {
                paint.color = 0x32000000
                c.drawOval(RectF(x - 13, y, x + 17, y + 14), paint)
                paint.color = 0xFF37522F.toInt()
                c.drawCircle(x, y - 2, 13f * s, paint)
                paint.color = 0xFF48683C.toInt()
                c.drawCircle(x - 6, y - 8, 8f * s, paint)
                paint.color = 0xFFD2453F.toInt()
                for (i in 0 until 4) {
                    val a = i * 1.7 + node.tx
                    c.drawCircle(x + cos(a).toFloat() * 8f * s, y - 2 + sin(a).toFloat() * 6f * s, 2.4f * s, paint)
                }
            }
            "water" -> {
                paint.color = 0x96327882.toInt()
                c.drawCircle(x, y, 13f * s, paint)
                paint.color = 0x786EC8D2.toInt()
                c.drawCircle(x, y, 7f * s, paint)
            }
            "rubble" -> {
                paint.color = 0xFF6F675C.toInt(); c.drawRect(x - 14, y - 3, x - 2, y + 7, paint)
                paint.color = 0xFF857B6D.toInt(); c.drawRect(x + 2, y - 9, x + 16, y + 3, paint)
                paint.color = 0xFF5A534A.toInt(); c.drawRect(x - 4, y - 14, x + 5, y - 5, paint)
            }
            else -> {
                paint.color = 0xFF7A5A34.toInt(); c.drawRect(x - 12, y - 12, x + 12, y + 10, paint)
                paint.color = 0xFFC8A15E.toInt(); c.drawRect(x - 3, y - 3, x + 3, y + 2, paint)
            }
        }
    }

    private fun entityColor(id: String): Int {
        val h = NoiseUtil.hashString(id)
        val r = 90 + (h and 0x7F)
        val g = 70 + ((h shr 8) and 0x7F)
        val b = 55 + ((h shr 16) and 0x7F)
        return Color.rgb(r, g, b)
    }

    private fun drawEnemy(c: Canvas, e: EnemyInstance) {
        val x = e.x.toFloat()
        val y = e.y.toFloat()
        val rad = e.radius.toFloat()
        if (e.boss) {
            val pulse = 0.5f + sin(timeSec * 3.0).toFloat() * 0.15f
            paint.style = Paint.Style.FILL
            paint.color = Color.argb((pulse * 80).toInt(), 200, 60, 50)
            c.drawCircle(x, y, rad + 16f * s, paint)
        }
        paint.color = 0x50000000
        c.drawOval(RectF(x - rad * 1.05f, y + rad * 0.2f, x + rad * 1.05f, y + rad * 1.2f), paint)
        paint.color = if (e.hitFlash > 0) 0xFFFFF0E0.toInt() else entityColor(e.type)
        c.drawCircle(x, y, rad, paint)
        stroke.color = 0xB4140C0A.toInt(); stroke.strokeWidth = 2f * s
        c.drawCircle(x, y, rad, stroke)
        stroke.color = entityColor(e.type); stroke.strokeWidth = 3f * s
        for (i in 0 until 7) {
            val a = i / 7.0 * 6.2831853 + e.uid
            c.drawLine(x + cos(a).toFloat() * (rad - 2), y + sin(a).toFloat() * (rad - 2),
                x + cos(a).toFloat() * (rad + 6f * s), y + sin(a).toFloat() * (rad + 6f * s), stroke)
        }
        val ex = cos(e.dir).toFloat() * rad * 0.45f
        val ey = sin(e.dir).toFloat() * rad * 0.45f
        paint.color = if (e.boss) 0xFFFF4B3A.toInt() else 0xFFFFE66D.toInt()
        c.drawCircle(x + ex - sin(e.dir).toFloat() * 5f * s, y + ey + cos(e.dir).toFloat() * 5f * s, 2.5f * s, paint)
        c.drawCircle(x + ex + sin(e.dir).toFloat() * 5f * s, y + ey - cos(e.dir).toFloat() * 5f * s, 2.5f * s, paint)
        if (e.windupTimer > 0.0) {
            val tt = (e.windupTimer / 0.32).toFloat().coerceIn(0f, 1f)
            stroke.color = Color.argb((120 + 120 * (1f - tt)).toInt().coerceIn(0, 255), 255, 80, 60)
            stroke.strokeWidth = 3f * s
            c.drawCircle(x, y, rad + 14f * s, stroke)
            stroke.strokeWidth = 5f * s
            c.drawArc(RectF(x - rad - 12f * s, y - rad - 12f * s, x + rad + 12f * s, y + rad + 12f * s), -90f, 360f * (1f - tt), false, stroke)
            drawTextCenter(c, "!", x, y - rad - 44f * s, 20f * s, 0xFFFF5A46.toInt(), true)
        }
        if (e.staggerTimer > 0.0) {
            stroke.color = 0xA0FFFFC8.toInt(); stroke.strokeWidth = 2f * s
            c.drawCircle(x, y, rad + 6f * s, stroke)
        }
        if (e.hp < e.maxHp || e.aggro) {
            val w = (if (e.boss) 64f else 34f) * s
            paint.color = 0x8C000000.toInt()
            c.drawRect(x - w / 2, y - rad - 14f * s, x + w / 2, y - rad - 14f * s + 5f * s, paint)
            paint.color = if (e.boss) 0xFFFF6B35.toInt() else 0xFFE05A47.toInt()
            c.drawRect(x - w / 2, y - rad - 14f * s, x - w / 2 + w * (e.hp / e.maxHp).toFloat().coerceIn(0f, 1f), y - rad - 14f * s + 5f * s, paint)
            if (e.boss || e.level >= 4) {
                drawTextCenter(c, "${e.name} Lv.${e.level}", x, y - rad - 30f * s, 12f * s, 0xFFFFE6C8.toInt())
            }
        }
    }

    private fun drawPlayer(c: Canvas) {
        val p = game.player
        val x = p.x.toFloat()
        val y = p.y.toFloat()
        val bob = if (p.moving) sin(p.walkPhase).toFloat() * 2f * s else 0f
        paint.style = Paint.Style.FILL
        paint.color = 0x5A000000
        c.drawOval(RectF(x - 16f * s, y + 6f * s, x + 16f * s, y + 22f * s), paint)
        if (p.attackTimer > 0.0) {
            val alpha = (p.attackTimer / 0.22 * 200).toInt().coerceIn(0, 255)
            val deg = Math.toDegrees(p.dir).toFloat()
            paint.color = Color.argb((alpha * 0.55).toInt(), 255, 226, 160)
            c.drawArc(RectF(x - 62f * s, y - 62f * s, x + 62f * s, y + 62f * s), deg - 60f, 120f, true, paint)
            stroke.color = Color.argb(alpha, 255, 226, 160)
            stroke.strokeWidth = 5f * s
            c.drawArc(RectF(x - 62f * s, y - 62f * s, x + 62f * s, y + 62f * s), deg - 60f, 120f, false, stroke)
        }
        val bx = x - cos(p.dir).toFloat() * 12f * s
        val by = y - sin(p.dir).toFloat() * 12f * s + 2f * s
        paint.color = 0xFF4E3B2A.toInt()
        c.drawCircle(bx, by, 10f * s, paint)
        paint.color = if (p.hitFlash > 0) 0xFFB2543F.toInt() else 0xFF6D5038.toInt()
        c.drawCircle(x, y + bob, 15f * s, paint)
        stroke.color = 0xFF3A2A1D.toInt(); stroke.strokeWidth = 2f * s
        c.drawCircle(x, y + bob, 15f * s, stroke)
        val hx = x + cos(p.dir).toFloat() * 6f * s
        val hy = y + sin(p.dir).toFloat() * 6f * s + bob
        paint.color = 0xFF3C2C20.toInt()
        c.drawCircle(hx, hy, 9f * s, paint)
        paint.color = 0xFFD8B08C.toInt()
        c.drawCircle(hx + cos(p.dir).toFloat() * 3f * s, hy + sin(p.dir).toFloat() * 3f * s, 4.5f * s, paint)
        // 手持武器
        val wid = p.equipment["weapon"] ?: ""
        val wdef = game.data.items[wid]
        if (wdef != null) {
            val ranged = wid == "bow" || wdef.ammoType.isNotEmpty()
            var swing = p.dir
            if (!ranged && p.attackTimer > 0.0) swing += 0.9 - (p.attackTimer / 0.22) * 1.8
            val whx = x + cos(swing).toFloat() * 14f * s
            val why = y + sin(swing).toFloat() * 14f * s
            if (ranged) {
                stroke.color = 0xFF3C3732.toInt(); stroke.strokeWidth = 4f * s
                c.drawLine(whx, why, whx + cos(swing).toFloat() * 24f * s, why + sin(swing).toFloat() * 24f * s, stroke)
                paint.color = 0xFFA08C6E.toInt()
                c.drawCircle(whx, why, 4f * s, paint)
            } else {
                stroke.color = 0xFFD2D2DC.toInt(); stroke.strokeWidth = 3.5f * s
                c.drawLine(whx, why, whx + cos(swing).toFloat() * 28f * s, why + sin(swing).toFloat() * 28f * s, stroke)
            }
        }
        stroke.color = 0xA6FFE6AA.toInt(); stroke.strokeWidth = 2f * s
        c.drawLine(x + cos(p.dir).toFloat() * 17f * s, y + sin(p.dir).toFloat() * 17f * s,
            x + cos(p.dir).toFloat() * 24f * s, y + sin(p.dir).toFloat() * 24f * s, stroke)
        drawTextCenter(c, p.name, x, y - 36f * s, 12f * s, 0xDCE8DFD0.toInt())
    }

    private fun drawWeather(c: Canvas) {
        val t = timeSec.toFloat()
        when (game.weather) {
            "rain" -> {
                stroke.color = 0x5AAAD2DC.toInt(); stroke.strokeWidth = 1.5f * s
                for (i in 0 until 110) {
                    val x = (i * 173f + t * 420f) % (vw + 60f) - 30f
                    val y = (i * 97f + t * 760f) % (vh + 60f) - 30f
                    c.drawLine(x, y, x - 6f * s, y + 18f * s, stroke)
                }
            }
            "snow" -> {
                paint.style = Paint.Style.FILL
                paint.color = 0xBEEBF2FF.toInt()
                for (i in 0 until 90) {
                    val x = (i * 211f + sin(t + i).toFloat() * 26f + t * 36f) % vw
                    val y = (i * 137f + t * 80f) % vh
                    c.drawCircle(x, y, (1.6f + (i % 3) * 0.5f) * s, paint)
                }
            }
            "radstorm" -> {
                paint.color = 0x1278B43C
                c.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
                paint.color = 0x8CA0E65A.toInt()
                for (i in 0 until 60) {
                    val x = (i * 197f + t * 110f) % vw
                    val y = (i * 89f + sin(t * 2 + i).toFloat() * 26f + t * 140f) % vh
                    c.drawCircle(x, y, 1.8f * s, paint)
                }
            }
            "fog" -> {
                for (i in 0 until 4) {
                    val x = (i * 180f + t * 16f) % (vw + 200f) - 100f
                    val y = (i * 230f + t * 8f) % (vh + 200f) - 100f
                    val shader = RadialGradient(x, y, 200f * s, intArrayOf(0x28C8CDC3, 0x00C8CDC3), floatArrayOf(0f, 1f), Shader.TileMode.CLAMP)
                    paint.shader = shader
                    paint.color = Color.WHITE
                    c.drawCircle(x, y, 200f * s, paint)
                    paint.shader = null
                }
            }
        }
    }

    // ===== HUD =====
    private fun drawItemIcon(c: Canvas, id: String, q: RectF) {
        val def = game.data.items[id] ?: return
        val cx = q.centerX(); val cy = q.centerY()
        val sz = min(q.width(), q.height()) * 0.30f
        paint.style = Paint.Style.FILL
        val gun = id.contains("gun") || id.contains("pistol") || id.contains("rifle") || id.contains("shotgun") || id.contains("bow")
        when {
            def.type == "weapon" || def.equipSlot == "weapon" -> {
                if (gun) {
                    fillRound(c, RectF(cx - sz * 1.3f, cy - sz * 0.35f, cx + sz * 0.7f, cy + sz * 0.2f), sz * 0.2f, 0xFFC4BEB0.toInt())
                    fillRound(c, RectF(cx - sz * 0.45f, cy + sz * 0.1f, cx, cy + sz), sz * 0.2f, 0xFF745E42.toInt())
                    stroke.color = 0xFFC4BEB0.toInt(); stroke.strokeWidth = 2.2f * s
                    c.drawLine(cx + sz * 0.5f, cy - sz * 0.35f, cx + sz * 1.35f, cy - sz * 0.35f, stroke)
                } else {
                    stroke.color = 0xFFCEC8BA.toInt(); stroke.strokeWidth = 3f * s
                    c.drawLine(cx - sz, cy + sz, cx + sz, cy - sz, stroke)
                    stroke.color = 0xFF805C36.toInt(); stroke.strokeWidth = 4f * s
                    c.drawLine(cx - sz * 1.1f, cy + sz * 0.55f, cx - sz * 0.55f, cy + sz * 1.1f, stroke)
                }
            }
            def.type == "armor" || def.type == "helmet" || def.equipSlot == "head" || def.equipSlot == "chest" -> {
                fillRound(c, RectF(cx - sz * 0.9f, cy - sz, cx + sz * 0.9f, cy + sz), sz * 0.25f, 0xFF707664.toInt())
                stroke.color = 0xB4C4BEAA.toInt(); stroke.strokeWidth = 1.5f * s
                c.drawLine(cx, cy - sz * 0.7f, cx, cy + sz * 0.7f, stroke)
            }
            def.type == "food" -> {
                paint.color = 0xFF9E5834.toInt(); c.drawCircle(cx, cy, sz * 0.85f, paint)
                stroke.color = 0xFF708C50.toInt(); stroke.strokeWidth = 2f * s
                c.drawLine(cx, cy - sz * 0.8f, cx + sz * 0.25f, cy - sz * 1.25f, stroke)
            }
            def.type == "medicine" -> {
                fillRound(c, RectF(cx - sz * 0.65f, cy - sz * 0.8f, cx + sz * 0.65f, cy + sz), sz * 0.2f, 0xFFC4BEAE.toInt())
                paint.color = 0xFFA44032.toInt()
                c.drawRect(cx - sz * 0.15f, cy - sz * 0.2f, cx + sz * 0.15f, cy + sz * 0.6f, paint)
                c.drawRect(cx - sz * 0.45f, cy + sz * 0.05f, cx + sz * 0.45f, cy + sz * 0.35f, paint)
            }
            def.type == "drink" || id.contains("water") -> {
                fillRound(c, RectF(cx - sz * 0.55f, cy - sz * 0.85f, cx + sz * 0.55f, cy + sz * 0.95f), sz * 0.25f, 0xFF608894.toInt())
                paint.color = 0xFFB0AA96.toInt()
                c.drawRect(cx - sz * 0.3f, cy - sz * 1.1f, cx + sz * 0.3f, cy - sz * 0.8f, paint)
            }
            def.type == "seed" -> {
                stroke.color = 0xFF708C50.toInt(); stroke.strokeWidth = 2.2f * s
                c.drawLine(cx, cy + sz * 0.8f, cx, cy - sz * 0.3f, stroke)
                paint.color = 0xFF809C5A.toInt()
                c.drawCircle(cx - sz * 0.5f, cy - sz * 0.4f, sz * 0.45f, paint)
                c.drawCircle(cx + sz * 0.5f, cy - sz * 0.4f, sz * 0.45f, paint)
            }
            def.type == "ammo" -> {
                paint.color = 0xFFC49A4A.toInt()
                for (i in -1..1) fillRound(c, RectF(cx + i * sz * 0.55f - sz * 0.2f, cy - sz * 0.8f, cx + i * sz * 0.55f + sz * 0.2f, cy + sz * 0.7f), sz * 0.2f, paint.color)
            }
            else -> {
                fillRound(c, RectF(cx - sz * 0.85f, cy - sz * 0.75f, cx + sz * 0.85f, cy + sz * 0.75f), sz * 0.15f, 0xFF846844.toInt())
                stroke.color = 0xC83C2E1E.toInt(); stroke.strokeWidth = 1.5f * s
                c.drawRect(cx - sz * 0.85f, cy - sz * 0.75f, cx + sz * 0.85f, cy + sz * 0.75f, stroke)
            }
        }
    }

    private fun drawMinimap(c: Canvas, x: Float, y: Float, size: Float) {
        panelBox(c, RectF(x, y, x + size, y + size), 0xE112110E.toInt(), 0x70968D7C.toInt(), 8f * s)
        val tiles = (World.WORLD_W / World.TILE).toInt()
        val step = 4
        val cols = (tiles + step - 1) / step
        val inner = size - 8f * s
        val cell = inner / cols
        var row = 0
        var ty = 0
        while (ty < tiles) {
            var col = 0
            var tx = 0
            while (tx < tiles) {
                val cx = tx * World.TILE + World.TILE * step / 2.0
                val cy = ty * World.TILE + World.TILE * step / 2.0
                val tid = game.world.terrainAt(cx, cy, game.data)
                val colr = parseColor(game.data.terrains[tid]?.color ?: "#555555")
                paint.style = Paint.Style.FILL
                paint.color = Color.argb(175, Color.red(colr), Color.green(colr), Color.blue(colr))
                c.drawRect(x + 4f * s + col * cell, y + 4f * s + row * cell, x + 4f * s + (col + 1) * cell + 1, y + 4f * s + (row + 1) * cell + 1, paint)
                tx += step; col++
            }
            ty += step; row++
        }
        for ((id, loc) in game.world.locations) {
            if (!game.world.discovered.contains(id)) continue
            val lx = x + 4f * s + (loc.x * World.LOC_SCALE / World.WORLD_W * inner).toFloat()
            val ly = y + 4f * s + (loc.y * World.LOC_SCALE / World.WORLD_H * inner).toFloat()
            paint.color = if (id == "starting_area") COL_GOOD else if (id == "research_lab") COL_DANGER else COL_ACCENT2
            c.drawCircle(lx, ly, 2.2f * s, paint)
        }
        for (e in game.enemies.enemies) {
            if (!e.aggro) continue
            val ex = x + 4f * s + (e.x / World.WORLD_W * inner).toFloat()
            val ey = y + 4f * s + (e.y / World.WORLD_H * inner).toFloat()
            paint.color = COL_DANGER
            c.drawCircle(ex, ey, 1.7f * s, paint)
        }
        val px = x + 4f * s + (game.player.x / World.WORLD_W * inner).toFloat()
        val py = y + 4f * s + (game.player.y / World.WORLD_H * inner).toFloat()
        paint.color = 0xFFF0E8D6.toInt()
        c.drawCircle(px, py, 3f * s, paint)
        stroke.color = COL_ACCENT2; stroke.strokeWidth = 1.5f * s
        c.drawCircle(px, py, 4.8f * s, stroke)
        val comp = game.questCompass()
        if (comp.valid) {
            val qx = x + 4f * s + (comp.x / World.WORLD_W * inner).toFloat()
            val qy = y + 4f * s + (comp.y / World.WORLD_H * inner).toFloat()
            stroke.color = COL_ACCENT2; stroke.strokeWidth = 1.5f * s
            c.drawCircle(qx, qy, 4f * s, stroke)
        }
        drawTextCenter(c, "N", x + size / 2f, y + 5f * s, 9f * s, COL_MUTED)
    }

    private fun drawHud(c: Canvas) {
        val p = game.player
        // 顶部信息条
        val terrainId = game.world.terrainAt(p.x, p.y, game.data)
        val terrainName = game.data.terrains[terrainId]?.name ?: terrainId
        val info = "第 ${game.clock.day} 天 · ${game.clock.season} · ${game.clock.format()} ${game.clock.phase}   |   ${World.weatherName(game.weather)} ${game.temperature}°C   |   $terrainName"
        val infoW = textWidth(info, 13f * s) + 34f * s
        fillRound(c, RectF(vw / 2f - infoW / 2f, 8f * s, vw / 2f + infoW / 2f, 36f * s), 6f * s, 0xAF11100E.toInt())
        drawTextCenter(c, info, vw / 2f, 15f * s, 13f * s, COL_TEXT)
        if (game.config.showFps) drawText(c, "FPS ${GetFps()}", 14f * s, 14f * s, 10f * s, COL_MUTED)

        // 左上状态卡
        val card = RectF(12f * s, 46f * s, 322f * s, 196f * s)
        panelBox(c, card, 0xEE14120F.toInt(), 0x50968D7C.toInt(), 8f * s)
        val portrait = bitmaps.get("player_portrait")
        val pr = RectF(card.left + 10f * s, card.top + 10f * s, card.left + 74f * s, card.top + 74f * s)
        if (portrait != null) drawCover(c, portrait, pr) else { paint.color = 0xFF32281E.toInt(); c.drawRect(pr, paint) }
        strokeRound(c, pr, 6f * s, 0x70968D7C.toInt(), 1f * s)
        val vx = pr.right + 10f * s
        drawText(c, p.name, vx, card.top + 10f * s, 15f * s, COL_TEXT, true)
        drawTextRight(c, "Lv.${p.level}", card.right - 12f * s, card.top + 10f * s, 14f * s, COL_ACCENT2)
        val barX = card.left + 92f * s
        val barW = card.width() - 92f * s - 56f * s
        val rows = listOf(
            Triple("生命", p.hp / p.maxHp, 0xFFB05240.toInt()),
            Triple("体力", p.stamina / p.maxStamina, 0xFFC9A24A.toInt()),
            Triple("精神", p.mental / p.maxMental, 0xFF7494A0.toInt()),
            Triple("疲劳", p.fatigue / p.maxFatigue, 0xFFA47646.toInt()),
            Triple("辐射", p.radiation / p.maxRadiation, 0xFF869A5C.toInt()),
        )
        for (i in rows.indices) {
            val y = card.top + 36f * s + i * 19f * s
            drawText(c, rows[i].first, barX, y - 2f * s, 11f * s, COL_MUTED)
            drawBar(c, RectF(barX + 34f * s, y + 4f * s, barX + 34f * s + barW, y + 11f * s), rows[i].second.toFloat(), rows[i].third)
            val maxV = when (i) { 0 -> p.maxHp; 1 -> p.maxStamina; 2 -> p.maxMental; 3 -> p.maxFatigue; else -> p.maxRadiation }
            drawTextRight(c, (rows[i].second * maxV).toInt().toString(), card.right - 12f * s, y - 2f * s, 10f * s, COL_MUTED)
        }
        val exY = card.bottom - 26f * s
        drawText(c, "经验", card.left + 12f * s, exY, 11f * s, COL_MUTED)
        drawBar(c, RectF(card.left + 46f * s, exY + 4f * s, card.left + 166f * s, exY + 10f * s), (p.xp.toFloat() / max(1, p.xpNext)), 0xFF9284A6.toInt())
        drawText(c, "${p.xp}/${p.xpNext}", card.left + 172f * s, exY, 10f * s, COL_MUTED)
        drawTextRight(c, "金币 ${p.money}", card.right - 12f * s, exY, 11f * s, COL_ACCENT2)

        // 右上小地图 + 任务追踪
        val rightX = vw - 12f * s
        var nextY = 46f * s
        if (game.config.minimap) {
            val mapSize = 142f * s
            drawMinimap(c, rightX - mapSize, nextY, mapSize)
            nextY += mapSize + 8f * s
        }
        val qcard = RectF(rightX - 236f * s, nextY, rightX, nextY + 118f * s)
        panelBox(c, qcard, 0xE614120F.toInt(), 0x48968D7C.toInt(), 8f * s)
        drawText(c, "任务", qcard.left + 12f * s, qcard.top + 8f * s, 12f * s, COL_ACCENT2, true)
        var qy = qcard.top + 28f * s
        var shown = 0
        for ((id, q) in game.data.quests) {
            val st = game.quests.states[id] ?: continue
            if (st.status == "locked" || st.status == "claimed") continue
            drawText(c, q.name + if (st.status == "ready") " · 可领取" else "", qcard.left + 12f * s, qy, 12f * s, if (st.status == "ready") COL_GOOD else COL_TEXT, true)
            qy += 17f * s
            for (o in q.objectives) {
                val cur = game.quests.progress(id, o.id)
                val lines = wrap("· ${o.description} ($cur/${o.required})", qcard.width() - 30f * s, 11f * s)
                for (line in lines) {
                    drawText(c, line, qcard.left + 18f * s, qy, 11f * s, COL_MUTED)
                    qy += 14f * s
                    if (qy > qcard.bottom - 10f * s) break
                }
            }
            qy += 3f * s
            if (++shown >= 2 || qy > qcard.bottom - 12f * s) break
        }

        // 任务指引文字
        val comp = game.questCompass()
        if (comp.valid) {
            val dist = hypot(comp.x - game.player.x, comp.y - game.player.y) / World.TILE
            val txt = "目标：${comp.label} · 距离 ${dist.toInt()} 格"
            val cw = textWidth(txt, 12f * s) + 22f * s
            fillRound(c, RectF(vw / 2f - cw / 2f, 82f * s, vw / 2f + cw / 2f, 106f * s), 5f * s, 0xC814120F.toInt())
            drawTextCenter(c, txt, vw / 2f, 87f * s, 12f * s, 0xFFD6BA80.toInt())
        }
        // 首领血条
        val boss = game.enemies.enemies.firstOrNull { it.boss && it.aggro && !it.dead }
        if (boss != null) {
            val bw2 = 360f * s
            val bx2 = vw / 2f - bw2 / 2f
            val by2 = 44f * s
            fillRound(c, RectF(bx2 - 10f * s, by2 - 4f * s, bx2 + bw2 + 10f * s, by2 + 30f * s), 6f * s, 0xE6110C0A.toInt())
            drawTextCenter(c, "${boss.name}  Lv.${boss.level}  阶段 ${boss.phase}", vw / 2f, by2 - 1f * s, 13f * s, 0xFFE6C4AA.toInt(), true)
            drawBar(c, RectF(bx2, by2 + 19f * s, bx2 + bw2, by2 + 25f * s), (boss.hp / max(1.0, boss.maxHp)).toFloat(), 0xFFAA4230.toInt())
        }

        // 武器与快捷物品栏（方格 + 图标）
        drawTextCenter(c, game.weaponInfo(), vw / 2f, vh - 126f * s, 12f * s, COL_MUTED)
        val slotSize = 42f * s; val slotGap = 6f * s
        val qsTotal = (slotSize + slotGap) * 4f - slotGap
        val qsX = vw / 2f - qsTotal / 2f
        val qsY = vh - 100f * s
        for (i in 0 until 4) {
            val slot = RectF(qsX + i * (slotSize + slotGap), qsY, qsX + i * (slotSize + slotGap) + slotSize, qsY + slotSize)
            val itemId = game.quickSlotItem(i)
            fillRound(c, slot, 5f * s, 0xE614120F.toInt())
            strokeRound(c, slot, 5f * s, if (itemId.isEmpty()) 0x60968D7C.toInt() else 0x82C99A4A.toInt(), 1f * s)
            drawText(c, "${i + 1}", slot.left + 4f * s, slot.top + 2f * s, 9f * s, COL_MUTED)
            if (itemId.isNotEmpty()) {
                drawItemIcon(c, itemId, slot)
                val cnt = p.countItem(itemId)
                if (cnt > 1) drawTextRight(c, "$cnt", slot.right - 4f * s, slot.bottom - 13f * s, 10f * s, COL_TEXT)
            }
            hit(slot) { game.quickUse(i) }
        }

        // 底部功能栏（含设置）
        val navLabels = listOf("背包" to "inventory", "制作" to "crafting", "任务" to "quests", "故事" to "storybook",
            "地图" to "map", "农田" to "farm", "设置" to "settings", "菜单" to "menu")
        val bw = 74f * s
        val bh = 28f * s
        val gap = 6f * s
        val totalW = (bw + gap) * navLabels.size - gap
        var bx = (vw - totalW) / 2f
        val by = vh - 42f * s
        for ((label, panel) in navLabels) {
            button(c, RectF(bx, by, bx + bw, by + bh), label, true, false, 12f * s) {
                openPanel(panel)
            }
            bx += bw + gap
        }
        drawTextCenter(c, "左下摇杆移动 · 点击地面行走 · 右下按钮操作", vw / 2f, vh - 64f * s, 10.5f * s, 0xA0968D7C.toInt())

        // 虚拟摇杆
        joyCx = 128f * s
        joyCy = vh - 146f * s
        joyR = 68f * s
        paint.style = Paint.Style.FILL
        paint.color = 0xA8161411.toInt()
        c.drawCircle(joyCx, joyCy, joyR, paint)
        stroke.color = 0x70968D7C.toInt(); stroke.strokeWidth = 2f * s
        c.drawCircle(joyCx, joyCy, joyR, stroke)
        stroke.color = 0x48968D7C.toInt(); stroke.strokeWidth = 1f * s
        c.drawCircle(joyCx, joyCy, joyR * 0.62f, stroke)
        val kx = joyCx + axisX * joyR
        val ky = joyCy + axisY * joyR
        paint.color = 0xFF8E5A36.toInt()
        c.drawCircle(kx, ky, 24f * s, paint)
        stroke.color = 0x9CD2A65C.toInt(); stroke.strokeWidth = 2f * s
        c.drawCircle(kx, ky, 24f * s, stroke)

        // 动作按钮（低饱和生存风）
        val attackX = vw - 92f * s
        val attackY = vh - 118f * s
        circleButton(c, attackX, attackY, 48f * s, "攻击", 17f * s, 0xFF8E4B2A.toInt(), 0xFFC99A4A.toInt(), 0xFFF0E6D2.toInt()) {
            game.attackAutoAim()
        }
        val darkFill = 0xF2201C17.toInt(); val darkBorder = 0x8C968D7C.toInt()
        circleButton(c, vw - 184f * s, vh - 76f * s, 33f * s, game.interactShortLabel(), 13f * s, darkFill, darkBorder, COL_TEXT) {
            game.interact()
        }
        circleButton(c, vw - 90f * s, vh - 226f * s, 31f * s, "恢复", 12f * s, darkFill, darkBorder, COL_TEXT) {
            game.quickHeal()
        }
        circleButton(c, vw - 186f * s, vh - 226f * s, 29f * s, "换武器", 11f * s, darkFill, darkBorder, COL_TEXT) {
            game.cycleWeapon()
        }
        circleButton(c, vw - 186f * s, vh - 160f * s, 29f * s, "闪避", 12f * s, darkFill, darkBorder, COL_TEXT) {
            game.dodge()
        }
    }

    private fun GetFps(): Int = (1.0 / max(0.001, lastDt)).toInt()

    private fun drawToasts(c: Canvas) {
        var y = 216f * s
        for (t in game.toasts) {
            val alpha = (t.life / 0.6).coerceIn(0.0, 1.0).toFloat()
            val w = textWidth(t.message, 14f * s) + 26f * s
            val x = vw / 2f - w / 2f
            fillRound(c, RectF(x, y, x + w, y + 30f * s), 9f * s, Color.argb((230 * alpha).toInt(), 20, 16, 12))
            val border = when (t.kind) {
                "good" -> COL_GOOD; "danger" -> COL_DANGER; "story" -> COL_STORY; "info" -> COL_INFO; else -> COL_ACCENT
            }
            paint.color = Color.argb((255 * alpha).toInt(), Color.red(border), Color.green(border), Color.blue(border))
            c.drawRect(x, y, x + 3f * s, y + 30f * s, paint)
            drawText(c, t.message, x + 14f * s, y + 7f * s, 14f * s, Color.argb((255 * alpha).toInt(), 232, 223, 208))
            y += 36f * s
        }
    }

    // ===== 标题 =====
    private fun drawTitle(c: Canvas) {
        val bg = bitmaps.get("title_bg_v2") ?: bitmaps.get("title_bg")
        drawCover(c, bg, RectF(0f, 0f, vw.toFloat(), vh.toFloat()))
        val shade = LinearGradient(0f, 0f, 0f, vh.toFloat(), intArrayOf(0x300A0907, 0xC00A0907.toInt()), floatArrayOf(0f, 1f), Shader.TileMode.CLAMP)
        paint.shader = shade
        paint.style = Paint.Style.FILL
        paint.color = Color.WHITE
        c.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
        paint.shader = null
        val side = LinearGradient(0f, 0f, vw * 0.62f, 0f, intArrayOf(0xB40A0907.toInt(), 0x000A0907), floatArrayOf(0f, 1f), Shader.TileMode.CLAMP)
        paint.shader = side
        c.drawRect(0f, 0f, vw * 0.62f, vh.toFloat(), paint)
        paint.shader = null

        val left = vw * 0.075f
        val top = vh * 0.18f
        drawText(c, "末日生存者", left + 3f * s, top + 3f * s, 70f * s, 0x90000000.toInt(), true)
        drawText(c, "末日生存者", left, top, 70f * s, 0xFFE8DECC.toInt(), true)
        drawText(c, "红色黎明之后，活下去。", left + 3f * s, top + 88f * s, 18f * s, 0xE6C6BAA4.toInt())
        paint.color = 0xC8C99A4A.toInt()
        c.drawRect(left, top + 122f * s, left + 88f * s, top + 124.5f * s, paint)

        val bw = 250f * s
        val bh = 38f * s
        val gap = 8f * s
        var by = top + 146f * s
        val hasAuto = game.saves.list().any { it.slot == "auto" && it.exists }
        val hasAny = game.saves.list().any { it.exists }
        button(c, RectF(left, by, left + bw, by + bh), "新游戏", true, true, 17f * s) { openPanel("newgame") }
        by += bh + gap
        button(c, RectF(left, by, left + bw, by + bh), "继续游戏", hasAuto, false, 16f * s) { game.load("auto") }
        by += bh + gap
        button(c, RectF(left, by, left + bw, by + bh), "读取存档", hasAny, false, 16f * s) { openPanel("saves") }
        by += bh + gap
        button(c, RectF(left, by, left + bw, by + bh), "故事书", true, false, 16f * s) { openPanel("storybook") }
        by += bh + gap
        button(c, RectF(left, by, left + bw, by + bh), "MOD 管理", true, false, 16f * s) { openPanel("mods") }
        by += bh + gap
        button(c, RectF(left, by, left + bw, by + bh), "设置", true, false, 16f * s) { openPanel("settings") }
        by += bh + gap
        button(c, RectF(left, by, left + bw, by + bh), "操作说明", true, false, 16f * s) { openPanel("help") }
        drawText(c, "v2.0.0", left, vh - 28f * s, 11f * s, 0x96DCD2BE.toInt())
    }

    // ===== 面板 =====
    private fun openPanel(name: String) {
        game.playSound("open")
        game.panel = name
        panelPage = 0
        farmTab = 0
        shopMode = ""
        shopPage = 0
        if (name == "storybook") {
            storyFilter = "all"
            readingStoryId = ""
        }
        if (name == "newgame") {
            ngName = "幸存者"
            ngSeed = ""
            ngStoryMode = 0
            ngStoryIndex = 0
            ngParams = StoryParams()
        }
    }

    private fun closePanel() {
        game.playSound("close")
        game.panel = ""
        panelPage = 0
    }

    private fun panelTitle(id: String): String = when (id) {
        "newgame" -> "新游戏"
        "saves" -> "存档"
        "inventory" -> "背包"
        "crafting" -> "制作"
        "quests" -> "任务"
        "storybook" -> "故事书"
        "map" -> "世界地图"
        "mods" -> "MOD 管理"
        "farm" -> "农田管理"
        "menu" -> "游戏菜单"
        "help" -> "操作说明"
        "settings" -> "设置"
        else -> id
    }

    private fun drawPanel(c: Canvas) {
        hit(RectF(0f, 0f, vw.toFloat(), vh.toFloat())) {}
        paint.style = Paint.Style.FILL
        paint.color = 0xB8060504.toInt()
        c.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
        val mw = min(1020f * s, vw - 40f * s)
        val mh = min(680f * s, vh - 24f * s)
        val modal = RectF((vw - mw) / 2f, (vh - mh) / 2f, (vw + mw) / 2f, (vh + mh) / 2f)
        panelBox(c, modal, 0xFC201811.toInt(), 0x66C49A62.toInt(), 16f * s)
        drawText(c, panelTitle(game.panel), modal.left + 22f * s, modal.top + 14f * s, 22f * s, COL_ACCENT2, true)
        val closeR = RectF(modal.right - 50f * s, modal.top + 10f * s, modal.right - 14f * s, modal.top + 46f * s)
        button(c, closeR, "×", fontSize = 24f * s) { closePanel() }
        paint.color = 0x60C49A62.toInt()
        c.drawRect(modal.left + 20f * s, modal.top + 54f * s, modal.right - 20f * s, modal.top + 55f * s, paint)
        val body = RectF(modal.left + 22f * s, modal.top + 64f * s, modal.right - 22f * s, modal.bottom - 14f * s)
        when (game.panel) {
            "newgame" -> panelNewGame(c, body)
            "saves" -> panelSaves(c, body)
            "inventory" -> panelInventory(c, body)
            "crafting" -> panelCrafting(c, body)
            "quests" -> panelQuests(c, body)
            "storybook" -> panelStorybook(c, body)
            "map" -> panelMap(c, body)
            "mods" -> panelMods(c, body)
            "farm" -> panelFarm(c, body)
            "menu" -> panelMenu(c, body)
            "help" -> panelHelp(c, body)
            "settings" -> panelSettings(c, body)
        }
    }

    private fun panelNewGame(c: Canvas, body: RectF) {
        var x = body.left
        var y = body.top + 4f * s
        val w = body.width()
        val rowH = 34f * s
        drawText(c, "幸存者名字", x, y + 8f * s, 13f * s, COL_MUTED)
        panelBox(c, RectF(x + 110f * s, y, x + 360f * s, y + rowH), 0xDC0C0A08.toInt(), 0x60C49A62.toInt(), 8f * s)
        drawText(c, ngName, x + 120f * s, y + 7f * s, 15f * s, COL_TEXT)
        button(c, RectF(x + 370f * s, y, x + 450f * s, y + rowH), "改名", fontSize = 13f * s) {
            host.requestText("幸存者名字", ngName, false) { ngName = it.ifBlank { "幸存者" } }
        }
        y += rowH + 12f * s
        drawText(c, "世界种子（留空随机）", x, y + 8f * s, 13f * s, COL_MUTED)
        panelBox(c, RectF(x + 150f * s, y, x + 400f * s, y + rowH), 0xDC0C0A08.toInt(), 0x60C49A62.toInt(), 8f * s)
        drawText(c, ngSeed.ifEmpty { "随机生成" }, x + 160f * s, y + 7f * s, 15f * s, if (ngSeed.isEmpty()) COL_MUTED else COL_TEXT)
        button(c, RectF(x + 410f * s, y, x + 500f * s, y + rowH), "改种子", fontSize = 13f * s) {
            host.requestText("世界种子", ngSeed, false) { ngSeed = it.trim() }
        }
        button(c, RectF(x + 510f * s, y, x + 610f * s, y + rowH), "随机种子", fontSize = 13f * s) {
            ngSeed = (System.currentTimeMillis() % 1000000000L).toString()
        }
        y += rowH + 16f * s

        drawText(c, "剧情来源", x, y + 8f * s, 13f * s, COL_MUTED)
        button(c, RectF(x + 100f * s, y, x + 280f * s, y + rowH), "从已有剧情集抽取", ngStoryMode == 0, ngStoryMode == 0, 13f * s) { ngStoryMode = 0 }
        button(c, RectF(x + 290f * s, y, x + 470f * s, y + rowH), "使用剧情生成器", ngStoryMode == 1, ngStoryMode == 1, 13f * s) { ngStoryMode = 1 }
        y += rowH + 14f * s

        if (ngStoryMode == 0) {
            val pool = game.story.official + game.story.modStories
            if (ngStoryIndex >= pool.size) ngStoryIndex = 0
            val sel = pool.getOrNull(ngStoryIndex)
            drawText(c, "选择已有剧情", x, y + 8f * s, 13f * s, COL_MUTED)
            button(c, RectF(x + 110f * s, y, x + 144f * s, y + rowH), "<", ngStoryIndex > 0) { ngStoryIndex = max(0, ngStoryIndex - 1) }
            panelBox(c, RectF(x + 152f * s, y, x + 520f * s, y + rowH), 0xDC0C0A08.toInt(), 0x60C49A62.toInt(), 8f * s)
            drawTextCenter(c, sel?.let { "${it.title}（${it.category}）" } ?: "暂无", x + 336f * s, y + 8f * s, 13f * s, COL_TEXT)
            button(c, RectF(x + 528f * s, y, x + 562f * s, y + rowH), ">", ngStoryIndex + 1 < pool.size) { ngStoryIndex = min(pool.size - 1, ngStoryIndex + 1) }
            y += rowH + 12f * s
            if (sel != null) {
                y = drawWrapped(c, sel.summary, x, y, w - 20f * s, 12f * s, COL_MUTED, 18f * s, 2) + 10f * s
            }
        } else {
            drawText(c, "写作模式", x, y + 8f * s, 13f * s, COL_MUTED)
            button(c, RectF(x + 100f * s, y, x + 260f * s, y + rowH), "事前生成型", ngParams.mode == "pre", ngParams.mode == "pre", 13f * s) { ngParams.mode = "pre" }
            button(c, RectF(x + 270f * s, y, x + 430f * s, y + rowH), "实时续写型", ngParams.mode == "live", ngParams.mode == "live", 13f * s) { ngParams.mode = "live" }
            y += rowH + 8f * s
            drawText(c, "恐怖元素", x, y + 8f * s, 13f * s, COL_MUTED)
            val hLabels = listOf("无" to "none", "局部" to "partial", "贯穿全文" to "full")
            for (i in hLabels.indices) {
                val bx = x + 100f * s + i * 116f * s
                button(c, RectF(bx, y, bx + 106f * s, y + rowH), hLabels[i].first, ngParams.horror == hLabels[i].second, ngParams.horror == hLabels[i].second, 13f * s) { ngParams.horror = hLabels[i].second }
            }
            y += rowH + 10f * s
            y = stepper(c, x, y, "好坏程度", ngParams.goodness) { ngParams.goodness = it }
            y = stepper(c, x, y, "明暗程度", ngParams.brightness) { ngParams.brightness = it }
            y = stepper(c, x, y, "内容丰富度", ngParams.richness) { ngParams.richness = it }
            y = stepper(c, x, y, "适应走向", ngParams.coherence) { ngParams.coherence = it }
            button(c, RectF(x, y, x + 140f * s, y + rowH), "随机参数", fontSize = 13f * s) {
                ngParams = StoryGenerator.randomParams((System.currentTimeMillis() % 100000).toInt())
            }
            y += rowH + 12f * s
        }
        val btnY = min(y, body.bottom - 46f * s)
        button(c, RectF(body.right - 300f * s, btnY, body.right - 160f * s, btnY + 40f * s), "取消", fontSize = 15f * s) { closePanel() }
        button(c, RectF(body.right - 148f * s, btnY, body.right, btnY + 40f * s), "进入废土", true, true, 15f * s) {
            var storyId = ""
            if (ngStoryMode == 0) {
                val pool = game.story.official + game.story.modStories
                if (pool.isNotEmpty()) storyId = pool[ngStoryIndex % pool.size].id
            }
            closePanel()
            game.newGame(ngName, ngSeed, if (ngStoryMode == 1) "generate" else "existing", ngParams, storyId)
            camX = game.player.x
            camY = game.player.y
        }
    }

    private fun stepper(c: Canvas, x: Float, y: Float, label: String, value: Int, onChange: (Int) -> Unit): Float {
        val rowH = 32f * s
        drawText(c, label, x, y + 7f * s, 13f * s, COL_MUTED)
        val minus = RectF(x + 110f * s, y, x + 140f * s, y + rowH)
        val plus = RectF(x + 420f * s, y, x + 450f * s, y + rowH)
        button(c, minus, "-", value > 0, fontSize = 16f * s) { onChange(max(0, value - 5)) }
        button(c, plus, "+", value < 100, fontSize = 16f * s) { onChange(min(100, value + 5)) }
        drawBar(c, RectF(minus.right + 6f * s, y + 12f * s, plus.left - 36f * s, y + 20f * s), value / 100f, COL_ACCENT)
        drawTextRight(c, value.toString(), plus.left - 8f * s, y + 7f * s, 14f * s, COL_ACCENT2)
        return y + rowH + 6f * s
    }

    private fun panelSaves(c: Canvas, body: RectF) {
        var y = body.top + 4f * s
        val inGame = game.state == GameState.PLAYING || game.state == GameState.DEAD
        for (slot in game.saves.list()) {
            val card = RectF(body.left, y, body.right, y + 76f * s)
            panelBox(c, card, 0xA014100C.toInt(), 0x60C49A62.toInt(), 10f * s)
            if (slot.exists) {
                val name = Json.str(slot.meta, "name", "幸存者")
                val lv = Json.int(slot.meta, "level", 1)
                val day = Json.int(slot.meta, "day", 1)
                val story = Json.str(slot.meta, "storyTitle")
                val seed = Json.str(slot.meta, "seed")
                drawText(c, "$name · Lv.$lv · 第 $day 天", body.left + 14f * s, y + 10f * s, 15f * s, COL_TEXT)
                drawText(c, "《$story》 · 种子 $seed", body.left + 14f * s, y + 36f * s, 12f * s, COL_MUTED)
            } else {
                drawText(c, if (slot.slot == "auto") "自动存档" else "存档槽位 ${slot.slot}", body.left + 14f * s, y + 10f * s, 15f * s, COL_TEXT)
                drawText(c, "空存档", body.left + 14f * s, y + 36f * s, 12f * s, COL_MUTED)
            }
            var bx = body.right - 300f * s
            if (slot.exists) {
                button(c, RectF(bx, y + 20f * s, bx + 88f * s, y + 54f * s), "读取", fontSize = 13f * s) {
                    closePanel()
                    if (game.load(slot.slot)) {
                        camX = game.player.x
                        camY = game.player.y
                    }
                }
            }
            bx += 96f * s
            if (inGame && slot.slot != "auto") {
                button(c, RectF(bx, y + 20f * s, bx + 88f * s, y + 54f * s), "保存", fontSize = 13f * s) { game.save(slot.slot) }
            }
            bx += 96f * s
            if (slot.exists) {
                button(c, RectF(bx, y + 20f * s, bx + 88f * s, y + 54f * s), "删除", fontSize = 13f * s) { game.saves.remove(slot.slot) }
            }
            y += 86f * s
        }
        drawWrapped(c, "存档采用与 C++ 端相同的 JSON 格式（saves/slot_*.json），可直接在电脑与手机之间复制读取。", body.left, y + 6f * s, body.width() - 20f * s, 12f * s, COL_MUTED, 18f * s, 2)
    }

    private fun panelInventory(c: Canvas, body: RectF) {
        val p = game.player
        val leftW = body.width() * 0.62f
        val rx = body.left + leftW + 18f * s
        val rw = body.width() - leftW - 18f * s
        // 右侧状态
        panelBox(c, RectF(rx, body.top, body.right, body.bottom), 0x9614100C.toInt(), 0x60C49A62.toInt(), 10f * s)
        var ry = body.top + 10f * s
        drawText(c, "角色状态", rx + 12f * s, ry, 14f * s, COL_ACCENT2, true)
        ry += 24f * s
        fun kv(k: String, v: String) {
            drawText(c, k, rx + 12f * s, ry, 12f * s, COL_MUTED)
            drawTextRight(c, v, rx + rw - 12f * s, ry, 12f * s, COL_TEXT)
            ry += 21f * s
        }
        kv("等级 / 经验", "Lv.${p.level}  ${p.xp}/${p.xpNext}")
        kv("金币", p.money.toString())
        kv("负重", "${p.weight(game.data).toInt()} / ${p.capacity(game.data).toInt()}")
        kv("攻击力", p.attackPower(game.data).toInt().toString())
        kv("防御力", p.defense(game.data).toInt().toString())
        kv("力量 / 敏捷", "${p.attr("strength")} / ${p.attr("agility")}")
        kv("智力 / 耐力 / 幸运", "${p.attr("intelligence")} / ${p.attr("endurance")} / ${p.attr("luck")}")
        kv("击败 / 采集 / 制作", "${p.stats["kills"] ?: 0} / ${p.stats["gathered"] ?: 0} / ${p.stats["crafted"] ?: 0}")
        ry += 4f * s
        drawText(c, "装备", rx + 12f * s, ry, 13f * s, COL_ACCENT2, true)
        ry += 20f * s
        val slots = listOf("weapon" to "武器", "head" to "头部", "chest" to "胸甲", "legs" to "腿部", "backpack" to "背包", "accessory1" to "饰品1", "accessory2" to "饰品2")
        for ((slot, label) in slots) {
            val id = p.equipment[slot] ?: ""
            val name = if (id.isNotEmpty()) game.data.items[id]?.name ?: id else "空"
            kv(label, name)
        }

        // 左侧物品分页
        val pageSize = 7
        val pages = max(1, (p.inventory.size + pageSize - 1) / pageSize)
        panelPage = panelPage.coerceIn(0, pages - 1)
        drawText(c, "背包物品 ${p.inventory.sumOf { it.count }} 件  (${panelPage + 1}/$pages)", body.left, body.top, 14f * s, COL_ACCENT2, true)
        var y = body.top + 28f * s
        val start = panelPage * pageSize
        for (i in start until min(start + pageSize, p.inventory.size)) {
            val e = p.inventory[i]
            val item = game.data.items[e.id] ?: continue
            val card = RectF(body.left, y, body.left + leftW, y + 66f * s)
            panelBox(c, card, 0x9614100C.toInt(), 0x60C49A62.toInt(), 9f * s)
            val glyph = RectF(body.left + 8f * s, y + 10f * s, body.left + 50f * s, y + 52f * s)
            fillRound(c, glyph, 7f * s, 0xFF24201B.toInt())
            drawItemIcon(c, e.id, glyph)
            drawText(c, "${item.name} ×${e.count}", body.left + 60f * s, y + 7f * s, 14f * s, COL_TEXT, true)
            drawText(c, "${item.type} · 重量 ${(item.weight * 10).toInt() / 10.0} · ${item.description.take(18)}", body.left + 60f * s, y + 30f * s, 11f * s, COL_MUTED)
            val equippable = item.equipSlot.isNotEmpty() || item.type in setOf("weapon", "armor", "helmet", "backpack")
            val usable = !equippable && (item.healthRestore > 0 || item.staminaRestore > 0 || item.mentalRestore > 0 || item.specialEffect == "reduce_radiation")
            val ax = body.left + leftW - 152f * s
            if (usable) button(c, RectF(ax, y + 16f * s, ax + 66f * s, y + 50f * s), "使用", fontSize = 12f * s) { game.useItem(e.id) }
            if (equippable) button(c, RectF(ax + 74f * s, y + 16f * s, ax + 140f * s, y + 50f * s), "装备", fontSize = 12f * s) { game.equipItem(e.id) }
            y += 72f * s
        }
        if (p.inventory.isEmpty()) drawText(c, "背包是空的", body.left, y, 14f * s, COL_MUTED)
        if (pages > 1) {
            button(c, RectF(body.left, body.bottom - 36f * s, body.left + 90f * s, body.bottom), "上一页", panelPage > 0, fontSize = 13f * s) { panelPage-- }
            button(c, RectF(body.left + 100f * s, body.bottom - 36f * s, body.left + 190f * s, body.bottom), "下一页", panelPage + 1 < pages, fontSize = 13f * s) { panelPage++ }
        }
    }

    private fun panelCrafting(c: Canvas, body: RectF) {
        val p = game.player
        val recipes = game.data.recipes.values.toList()
        val pageSize = 6
        val pages = max(1, (recipes.size + pageSize - 1) / pageSize)
        panelPage = panelPage.coerceIn(0, pages - 1)
        var y = body.top + 2f * s
        val start = panelPage * pageSize
        for (i in start until min(start + pageSize, recipes.size)) {
            val r = recipes[i]
            val card = RectF(body.left, y, body.right, y + 82f * s)
            panelBox(c, card, 0x9614100C.toInt(), 0x60C49A62.toInt(), 9f * s)
            drawText(c, r.name, body.left + 12f * s, y + 8f * s, 15f * s, COL_TEXT, true)
            drawText(c, r.description, body.left + 150f * s, y + 10f * s, 12f * s, COL_MUTED)
            var mx = body.left + 12f * s
            var can = true
            for ((mat, need) in r.materials) {
                val have = p.countItem(mat)
                if (have < need) can = false
                val mname = game.data.items[mat]?.name ?: mat
                val tag = "$mname $have/$need"
                val tw = textWidth(tag, 11f * s) + 16f * s
                val tr = RectF(mx, y + 40f * s, mx + tw, y + 64f * s)
                fillRound(c, tr, 12f * s, 0xC814100C.toInt())
                strokeRound(c, tr, 12f * s, if (have >= need) 0x707DFFB0 else 0x70FF6B5C, 1f * s)
                drawText(c, tag, mx + 8f * s, y + 45f * s, 11f * s, if (have >= need) COL_GOOD else COL_DANGER)
                mx += tw + 6f * s
            }
            button(c, RectF(body.right - 96f * s, y + 22f * s, body.right - 12f * s, y + 58f * s), "制作", can, can, 13f * s) { game.craft(r.id) }
            y += 90f * s
        }
        if (pages > 1) {
            button(c, RectF(body.left, body.bottom - 36f * s, body.left + 90f * s, body.bottom), "上一页", panelPage > 0, fontSize = 13f * s) { panelPage-- }
            button(c, RectF(body.left + 100f * s, body.bottom - 36f * s, body.left + 190f * s, body.bottom), "下一页", panelPage + 1 < pages, fontSize = 13f * s) { panelPage++ }
        }
    }

    private fun panelQuests(c: Canvas, body: RectF) {
        val quests = game.data.quests.values.filter { (game.quests.states[it.id]?.status ?: "locked") != "locked" }
        val pageSize = 4
        val pages = max(1, (quests.size + pageSize - 1) / pageSize)
        panelPage = panelPage.coerceIn(0, pages - 1)
        var y = body.top + 2f * s
        val start = panelPage * pageSize
        for (i in start until min(start + pageSize, quests.size)) {
            val q = quests[i]
            val st = game.quests.states[q.id] ?: continue
            val card = RectF(body.left, y, body.right, y + 96f * s)
            panelBox(c, card, 0x9614100C.toInt(), 0x60C49A62.toInt(), 9f * s)
            val titleColor = when (st.status) { "ready" -> COL_GOOD; "claimed" -> COL_MUTED; else -> COL_TEXT }
            drawText(c, "${q.name}  [${q.category}]", body.left + 12f * s, y + 8f * s, 15f * s, titleColor, true)
            drawText(c, q.description, body.left + 12f * s, y + 30f * s, 11f * s, COL_MUTED)
            var ox = body.left + 12f * s
            for (o in q.objectives) {
                val cur = game.quests.progress(q.id, o.id)
                val t = "${o.description} $cur/${o.required}"
                drawText(c, t, ox, y + 52f * s, 11f * s, if (cur >= o.required) COL_GOOD else COL_ACCENT2)
                ox += textWidth(t, 11f * s) + 14f * s
            }
            drawText(c, "奖励：经验 ${q.rewardExp} · 金币 ${q.rewardMoney}", body.left + 12f * s, y + 72f * s, 11f * s, COL_MUTED)
            if (st.status == "ready") {
                button(c, RectF(body.right - 100f * s, y + 28f * s, body.right - 12f * s, y + 64f * s), "领取", true, true, 13f * s) { game.claimQuest(q.id) }
            } else if (st.status == "claimed") {
                drawTextRight(c, "已完成", body.right - 14f * s, y + 36f * s, 13f * s, COL_MUTED)
            }
            y += 104f * s
        }
        if (pages > 1) {
            button(c, RectF(body.left, body.bottom - 36f * s, body.left + 90f * s, body.bottom), "上一页", panelPage > 0, fontSize = 13f * s) { panelPage-- }
            button(c, RectF(body.left + 100f * s, body.bottom - 36f * s, body.left + 190f * s, body.bottom), "下一页", panelPage + 1 < pages, fontSize = 13f * s) { panelPage++ }
        }
    }

    private fun storyKind(s: StoryDef): String = when {
        s.sourceMod.isNotEmpty() || s.category == "MOD故事" -> "mod"
        s.generated || s.id.startsWith("gen_") -> "generated"
        s.id.startsWith("sub_") -> "submission"
        else -> "official"
    }

    private fun panelStorybook(c: Canvas, body: RectF) {
        val leftW = body.width() * 0.44f
        val rx = body.left + leftW + 16f * s
        val rw = body.width() - leftW - 16f * s
        val tabs = listOf("all" to "全部", "official" to "官方", "generated" to "生成", "submission" to "投稿", "mod" to "MOD")
        var tx = body.left
        for ((key, label) in tabs) {
            button(c, RectF(tx, body.top, tx + 88f * s, body.top + 30f * s), label, true, storyFilter == key, 12f * s) {
                storyFilter = key; panelPage = 0; readingStoryId = ""
            }
            tx += 94f * s
        }
        val all = game.story.all().filter { storyFilter == "all" || storyKind(it) == storyFilter }
        val pageSize = 5
        val pages = max(1, (all.size + pageSize - 1) / pageSize)
        panelPage = panelPage.coerceIn(0, pages - 1)
        var ly = body.top + 40f * s
        val start = panelPage * pageSize
        for (i in start until min(start + pageSize, all.size)) {
            val st = all[i]
            val active = readingStoryId == st.id
            val card = RectF(body.left, ly, body.left + leftW, ly + 66f * s)
            panelBox(c, card, if (active) 0xBE36281A.toInt() else 0x9614100C.toInt(), if (active) COL_ACCENT else 0x60C49A62.toInt(), 9f * s)
            drawText(c, st.title, body.left + 10f * s, ly + 6f * s, 14f * s, COL_TEXT, true)
            drawText(c, "${st.category} · ${st.author}", body.left + 10f * s, ly + 27f * s, 11f * s, COL_MUTED)
            drawText(c, st.summary.take(28), body.left + 10f * s, ly + 45f * s, 11f * s, COL_MUTED)
            hit(card) {
                readingStoryId = st.id
                if (game.state == GameState.PLAYING) game.readStory(st.id)
            }
            ly += 72f * s
        }
        if (pages > 1) {
            button(c, RectF(body.left, body.top + 40f * s + 5 * 72f * s, body.left + 80f * s, body.top + 40f * s + 5 * 72f * s + 28f * s), "上页", panelPage > 0, fontSize = 12f * s) { panelPage-- }
            button(c, RectF(body.left + 88f * s, body.top + 40f * s + 5 * 72f * s, body.left + 168f * s, body.top + 40f * s + 5 * 72f * s + 28f * s), "下页", panelPage + 1 < pages, fontSize = 12f * s) { panelPage++ }
        }
        // 阅读器
        val reader = RectF(rx, body.top + 40f * s, body.right, body.bottom - 44f * s)
        panelBox(c, reader, 0xB414100C.toInt(), 0x60C49A62.toInt(), 10f * s)
        val story = if (readingStoryId.isEmpty()) null else game.story.find(readingStoryId)
        if (story != null) {
            drawCover(c, bitmaps.get("storybook_cover"), RectF(reader.left + 10f * s, reader.top + 10f * s, reader.right - 10f * s, reader.top + 90f * s), 220)
            var ry = reader.top + 102f * s
            drawText(c, story.title, reader.left + 12f * s, ry, 18f * s, COL_TEXT, true)
            ry += 26f * s
            drawText(c, "${story.category} · ${story.author} · ${if (story.finished) "已完结" else "连载中"}", reader.left + 12f * s, ry, 11f * s, COL_MUTED)
            ry += 22f * s
            val maxLines = ((reader.bottom - ry - 44f * s) / (18f * s)).toInt().coerceAtLeast(1)
            drawWrapped(c, story.content, reader.left + 12f * s, ry, rw - 24f * s, 12f * s, COL_TEXT, 18f * s, maxLines)
            if (story.id == game.story.activeStoryId && !story.finished && story.generated) {
                button(c, RectF(reader.left + 12f * s, reader.bottom - 38f * s, reader.left + 140f * s, reader.bottom - 8f * s), "续写下一章", true, true, 12f * s) {
                    if (game.continueStory()) {
                        game.toast("剧情已续写新章节", "story")
                    }
                }
            }
        } else {
            var ry = reader.top + 12f * s
            drawText(c, "废土书馆", reader.left + 12f * s, ry, 18f * s, COL_TEXT, true)
            ry += 30f * s
            drawWrapped(c, "游戏内独立书馆：收录官方世界观小说、剧情生成器产出的存档剧情、玩家投稿的二创作品与 MOD 故事。点击左侧任意故事开始阅读。", reader.left + 12f * s, ry, rw - 24f * s, 12f * s, COL_MUTED, 20f * s, 5)
        }
        // 投稿按钮
        button(c, RectF(body.left, body.bottom - 38f * s, body.left + 190f * s, body.bottom), "投稿二创小说", true, false, 13f * s) {
            host.requestText("投稿标题", "", false) { title ->
                host.requestText("作者署名", "匿名幸存者", false) { author ->
                    host.requestText("正文（至少 10 个字，可换行）", "", true) { content ->
                        val res = game.submitStory(title, author, content)
                        if (res != null) {
                            storyFilter = "submission"
                            readingStoryId = res.id
                            panelPage = 0
                            game.toast("投稿已收录，创作基金 +1", "good")
                        } else {
                            game.toast("标题不能为空且正文至少 10 个字", "danger")
                        }
                    }
                }
            }
        }
    }

    private fun panelMap(c: Canvas, body: RectF) {
        val mapSize = min(body.height() - 20f * s, body.width() * 0.6f)
        val mapRect = RectF(body.left, body.top + 4f * s, body.left + mapSize, body.top + 4f * s + mapSize)
        fillRound(c, mapRect, 8f * s, 0xFF120E0A.toInt())
        strokeRound(c, mapRect, 8f * s, 0x60C49A62.toInt(), 1f * s)
        val scale = mapSize / World.WORLD_W.toFloat()
        val step = 4
        var ty = 0
        while (ty < (World.WORLD_H / World.TILE).toInt()) {
            var tx = 0
            while (tx < (World.WORLD_W / World.TILE).toInt()) {
                val cx = tx * World.TILE + World.TILE / 2
                val cy = ty * World.TILE + World.TILE / 2
                val terrain = game.world.terrainAt(cx, cy, game.data)
                val col = parseColor(game.data.terrains[terrain]?.color ?: "#555555")
                paint.color = col
                paint.style = Paint.Style.FILL
                c.drawRect(mapRect.left + (cx * scale).toFloat(), mapRect.top + (cy * scale).toFloat(),
                    mapRect.left + ((cx + World.TILE * step) * scale).toFloat(), mapRect.top + ((cy + World.TILE * step) * scale).toFloat(), paint)
                tx += step
            }
            ty += step
        }
        for ((id, loc) in game.world.locations) {
            val lx = mapRect.left + (loc.x * World.LOC_SCALE * scale).toFloat()
            val ly = mapRect.top + (loc.y * World.LOC_SCALE * scale).toFloat()
            val known = game.world.discovered.contains(id)
            paint.color = if (known) (if (id == "starting_area") COL_GOOD else if (id == "research_lab") COL_DANGER else COL_ACCENT2) else 0xB4786E64.toInt()
            c.drawCircle(lx, ly, if (known) 5f * s else 3f * s, paint)
            if (known) drawTextCenter(c, loc.name, lx, ly - 18f * s, 9.5f * s, COL_TEXT)
        }
        val px = mapRect.left + (game.player.x * scale).toFloat()
        val py = mapRect.top + (game.player.y * scale).toFloat()
        paint.color = Color.WHITE
        c.drawCircle(px, py, 5f * s, paint)
        stroke.color = COL_ACCENT; stroke.strokeWidth = 2f * s
        c.drawCircle(px, py, 6f * s, stroke)

        val rx = mapRect.right + 18f * s
        val rw = body.right - rx
        panelBox(c, RectF(rx, body.top + 4f * s, body.right, body.top + 300f * s), 0x9614100C.toInt(), 0x60C49A62.toInt(), 10f * s)
        var ry = body.top + 16f * s
        drawText(c, "位置信息", rx + 12f * s, ry, 14f * s, COL_ACCENT2, true)
        ry += 24f * s
        fun kv(k: String, v: String) {
            drawText(c, k, rx + 12f * s, ry, 12f * s, COL_MUTED)
            drawTextRight(c, v, rx + rw - 12f * s, ry, 12f * s, COL_TEXT)
            ry += 21f * s
        }
        val ptx = (game.player.x / World.TILE).toInt()
        val pty = (game.player.y / World.TILE).toInt()
        kv("坐标", "($ptx, $pty)")
        val tid = game.world.terrainAt(game.player.x, game.player.y, game.data)
        kv("当前地形", game.data.terrains[tid]?.name ?: tid)
        kv("世界种子", game.world.seedText)
        kv("季节 / 天气", "${game.clock.season} · ${World.weatherName(game.weather)}")
        kv("已发现地点", "${game.world.discovered.size} / ${game.world.locations.size}")
        ry += 6f * s
        drawText(c, "地标距离", rx + 12f * s, ry, 13f * s, COL_ACCENT2, true)
        ry += 20f * s
        for ((id, loc) in game.world.locations) {
            if (!game.world.discovered.contains(id)) continue
            val d = hypot(loc.x * World.LOC_SCALE - game.player.x, loc.y * World.LOC_SCALE - game.player.y) / World.TILE
            drawText(c, loc.name, rx + 12f * s, ry, 11f * s, COL_MUTED)
            drawTextRight(c, "${d.toInt()} 格", rx + rw - 12f * s, ry, 11f * s, COL_TEXT)
            ry += 18f * s
            if (ry > body.top + 290f * s) break
        }
        var lx = body.left
        var ly = mapRect.bottom + 12f * s
        for ((id, t) in game.data.terrains) {
            paint.color = parseColor(t.color)
            c.drawRect(lx, ly + 3f * s, lx + 12f * s, ly + 15f * s, paint)
            drawText(c, t.name, lx + 18f * s, ly, 11f * s, COL_MUTED)
            lx += textWidth(t.name, 11f * s) + 30f * s
            if (lx > body.right - 100f * s) { lx = body.left; ly += 22f * s }
        }
    }

    private fun panelMods(c: Canvas, body: RectF) {
        var y = body.top + 2f * s
        y = drawWrapped(c, "MOD 为 JSON 数据包，放在 assets/mods/ 并在 index.json 登记即可加载；支持追加物品、配方、故事、任务。", body.left, y, body.width() - 20f * s, 12f * s, COL_MUTED, 18f * s, 2) + 10f * s
        val mods = game.mods.mods
        val pageSize = 4
        val pages = max(1, (mods.size + pageSize - 1) / pageSize)
        panelPage = panelPage.coerceIn(0, pages - 1)
        val start = panelPage * pageSize
        for (i in start until min(start + pageSize, mods.size)) {
            val m = mods[i]
            val card = RectF(body.left, y, body.right, y + 80f * s)
            panelBox(c, card, 0x9614100C.toInt(), 0x60C49A62.toInt(), 9f * s)
            drawText(c, "${m.name}  v${m.version} · ${m.author} · ${if (m.official) "官方" else "玩家导入"}", body.left + 12f * s, y + 8f * s, 14f * s, COL_TEXT, true)
            drawText(c, m.description, body.left + 12f * s, y + 32f * s, 12f * s, COL_MUTED)
            drawText(c, "ID: ${m.id}", body.left + 12f * s, y + 54f * s, 11f * s, COL_ACCENT2)
            button(c, RectF(body.right - 110f * s, y + 22f * s, body.right - 14f * s, y + 58f * s), if (m.enabled) "停用" else "启用", true, !m.enabled, 13f * s) {
                game.mods.toggle(m.id)
                game.applyModsAtTitle()
            }
            y += 88f * s
        }
        if (mods.isEmpty()) drawText(c, "暂无已加载的 MOD", body.left, y, 14f * s, COL_MUTED)
        if (pages > 1) {
            button(c, RectF(body.left, body.bottom - 40f * s, body.left + 90f * s, body.bottom - 6f * s), "上一页", panelPage > 0, fontSize = 13f * s) { panelPage-- }
            button(c, RectF(body.left + 100f * s, body.bottom - 40f * s, body.left + 190f * s, body.bottom - 6f * s), "下一页", panelPage + 1 < pages, fontSize = 13f * s) { panelPage++ }
        }
        button(c, RectF(body.right - 190f * s, body.bottom - 40f * s, body.right, body.bottom - 6f * s), "导入 MOD JSON", true, false, 13f * s) {
            host.requestText("粘贴 MOD JSON", "", true) { text ->
                if (game.mods.importFromText(text)) {
                    game.applyModsAtTitle()
                    game.toast("MOD 导入成功", "good")
                } else {
                    game.toast("导入失败：JSON 格式错误或缺少 id/name", "danger")
                }
            }
        }
    }

    private fun panelFarm(c: Canvas, body: RectF) {
        button(c, RectF(body.left, body.top, body.left + 100f * s, body.top + 32f * s), "地块", farmTab == 0, farmTab == 0, 13f * s) { farmTab = 0; panelPage = 0 }
        button(c, RectF(body.left + 108f * s, body.top, body.left + 208f * s, body.top + 32f * s), "种植", farmTab == 1, farmTab == 1, 13f * s) { farmTab = 1; panelPage = 0 }
        var y = body.top + 44f * s
        if (farmTab == 0) {
            val plots = game.farm.plots
            val pageSize = 4
            val pages = max(1, (plots.size + pageSize - 1) / pageSize)
            panelPage = panelPage.coerceIn(0, pages - 1)
            if (plots.isEmpty()) drawText(c, "还没有开垦农田，切换到「种植」选择作物。", body.left, y, 13f * s, COL_MUTED)
            val start = panelPage * pageSize
            for (i in start until min(start + pageSize, plots.size)) {
                val p = plots[i]
                val crop = game.data.crops[p.cropId]
                val card = RectF(body.left, y, body.right, y + 68f * s)
                panelBox(c, card, 0x9614100C.toInt(), 0x60C49A62.toInt(), 9f * s)
                val line = if (p.cropId.isEmpty()) "空地块 · 可直接种植 ${game.data.crops[game.selectedCrop]?.name ?: game.selectedCrop}"
                    else "${crop?.name ?: p.cropId}  阶段 ${p.stage}/${crop?.growthStages ?: 4} ${if (p.watered) "· 已浇水" else "· 缺水"}${if (p.weeds > 0) " · 杂草 ${p.weeds}" else ""}"
                drawText(c, line, body.left + 12f * s, y + 8f * s, 13f * s, COL_TEXT, true)
                drawText(c, "地块 #${p.id} · ${p.locationId}", body.left + 12f * s, y + 32f * s, 11f * s, COL_MUTED)
                if (p.cropId.isEmpty()) {
                    button(c, RectF(body.right - 100f * s, y + 16f * s, body.right - 14f * s, y + 52f * s), "种植", true, true, 12f * s) { game.plantSelectedAtPlot(p.id) }
                } else {
                    val bx = body.right - 310f * s
                    button(c, RectF(bx, y + 16f * s, bx + 78f * s, y + 52f * s), "浇水", !p.watered, fontSize = 12f * s) { game.waterPlot(p.id) }
                    button(c, RectF(bx + 86f * s, y + 16f * s, bx + 164f * s, y + 52f * s), "除草", p.weeds > 0, fontSize = 12f * s) { game.removeWeedsAt(p.id) }
                    val can = game.farm.canHarvest(p.id, game.data)
                    button(c, RectF(bx + 172f * s, y + 16f * s, bx + 250f * s, y + 52f * s), "收获", can, can, 12f * s) { game.harvestPlot(p.id) }
                }
                y += 76f * s
            }
            if (pages > 1) {
                button(c, RectF(body.left, body.bottom - 36f * s, body.left + 90f * s, body.bottom), "上一页", panelPage > 0, fontSize = 13f * s) { panelPage-- }
                button(c, RectF(body.left + 100f * s, body.bottom - 36f * s, body.left + 190f * s, body.bottom), "下一页", panelPage + 1 < pages, fontSize = 13f * s) { panelPage++ }
            }
        } else {
            val crops = game.data.crops.values.toList()
            val pageSize = 5
            val pages = max(1, (crops.size + pageSize - 1) / pageSize)
            panelPage = panelPage.coerceIn(0, pages - 1)
            val start = panelPage * pageSize
            for (i in start until min(start + pageSize, crops.size)) {
                val crop = crops[i]
                val sel = game.selectedCrop == crop.id
                val card = RectF(body.left, y, body.right, y + 68f * s)
                panelBox(c, card, if (sel) 0xBE36281A.toInt() else 0x9614100C.toInt(), if (sel) COL_ACCENT else 0x60C49A62.toInt(), 9f * s)
                drawText(c, "${crop.name} · ${crop.type}${if (sel) " · 已选择" else ""}", body.left + 12f * s, y + 8f * s, 13f * s, COL_TEXT, true)
                drawText(c, "${crop.description} · 种子 ${crop.seedCost} 金 · 每阶段 ${crop.growthDaysPerStage} 天", body.left + 12f * s, y + 32f * s, 11f * s, COL_MUTED)
                button(c, RectF(body.right - 190f * s, y + 16f * s, body.right - 110f * s, y + 52f * s), if (sel) "已选择" else "选择", !sel, false, 12f * s) { game.selectCrop(crop.id) }
                button(c, RectF(body.right - 100f * s, y + 16f * s, body.right - 14f * s, y + 52f * s), "种植", game.player.money >= crop.seedCost, false, 12f * s) {
                    game.plantCrop(crop.id, game.player.currentLocation)
                }
                y += 76f * s
            }
            if (pages > 1) {
                button(c, RectF(body.left, body.bottom - 36f * s, body.left + 90f * s, body.bottom), "上一页", panelPage > 0, fontSize = 13f * s) { panelPage-- }
                button(c, RectF(body.left + 100f * s, body.bottom - 36f * s, body.left + 190f * s, body.bottom), "下一页", panelPage + 1 < pages, fontSize = 13f * s) { panelPage++ }
            }
        }
    }

    private fun toggleSettingRow(c: Canvas, x: Float, y: Float, w: Float, label: String, value: Boolean, onChange: () -> Unit) {
        drawText(c, label, x, y + 7f * s, 13f * s, COL_TEXT)
        button(c, RectF(x + w - 68f * s, y, x + w, y + 28f * s), if (value) "开启" else "关闭", true, value, 12f * s) { onChange() }
    }

    private fun stepperSettingRow(c: Canvas, x: Float, y: Float, w: Float, label: String, value: Int, minV: Int, maxV: Int, step: Int, suffix: String, onChange: (Int) -> Unit): Float {
        val rowH = 30f * s
        drawText(c, label, x, y + 7f * s, 13f * s, COL_TEXT)
        button(c, RectF(x + w - 150f * s, y, x + w - 122f * s, y + rowH), "-", value > minV, false, 15f * s) { onChange(max(minV, value - step)) }
        button(c, RectF(x + w - 30f * s, y, x + w, y + rowH), "+", value < maxV, false, 15f * s) { onChange(min(maxV, value + step)) }
        drawTextRight(c, "$value$suffix", x + w - 38f * s, y + 7f * s, 13f * s, COL_ACCENT2)
        return y + rowH + 6f * s
    }

    private fun panelSettings(c: Canvas, body: RectF) {
        val colW = (body.width() - 34f * s) / 2f
        val lx = body.left
        val rx = body.left + colW + 34f * s
        var ly = body.top + 2f * s
        var ry = body.top + 2f * s
        val cfg = game.config

        drawText(c, "游戏", lx, ly, 14f * s, COL_ACCENT2, true)
        drawText(c, "画面与音频", rx, ry, 14f * s, COL_ACCENT2, true)
        ly += 28f * s; ry += 28f * s

        drawText(c, "难度", lx, ly + 7f * s, 13f * s, COL_TEXT)
        val dLabels = listOf("轻松" to "easy", "标准" to "normal", "硬核" to "hard")
        for (i in dLabels.indices) {
            val active = cfg.difficulty == dLabels[i].second
            button(c, RectF(lx + colW - 210f * s + i * 72f * s, ly, lx + colW - 144f * s + i * 72f * s, ly + 28f * s), dLabels[i].first, true, active, 12f * s) {
                cfg.difficulty = dLabels[i].second; game.saveSettings()
            }
        }
        ly += 38f * s
        ly = stepperSettingRow(c, lx, ly, colW, "自动存档", cfg.autosaveInterval, 10, 120, 5, "秒") { cfg.autosaveInterval = it; game.saveSettings() }
        toggleSettingRow(c, lx, ly, colW, "屏幕震动", cfg.screenShake) { cfg.screenShake = !cfg.screenShake; game.saveSettings() }; ly += 34f * s
        toggleSettingRow(c, lx, ly, colW, "伤害数字", cfg.damageNumbers) { cfg.damageNumbers = !cfg.damageNumbers; game.saveSettings() }; ly += 34f * s
        toggleSettingRow(c, lx, ly, colW, "目标锁定", cfg.targetLock) { cfg.targetLock = !cfg.targetLock; game.saveSettings() }; ly += 34f * s
        toggleSettingRow(c, lx, ly, colW, "小地图", cfg.minimap) { cfg.minimap = !cfg.minimap; game.saveSettings() }; ly += 34f * s
        toggleSettingRow(c, lx, ly, colW, "显示帧率", cfg.showFps) { cfg.showFps = !cfg.showFps; game.saveSettings() }; ly += 34f * s
        toggleSettingRow(c, lx, ly, colW, "震动反馈", cfg.vibration) { cfg.vibration = !cfg.vibration; game.saveSettings() }; ly += 34f * s

        ry = stepperSettingRow(c, rx, ry, colW, "亮度", cfg.brightness, 70, 130, 5, "") { cfg.brightness = it; game.saveSettings() }
        ry = stepperSettingRow(c, rx, ry, colW, "界面缩放", cfg.uiScale, 85, 120, 5, "%") { cfg.uiScale = it; game.saveSettings() }
        drawText(c, "粒子密度", rx, ry + 7f * s, 13f * s, COL_TEXT)
        val pLabels = listOf("低" to "low", "中" to "medium", "高" to "high")
        for (i in pLabels.indices) {
            val active = cfg.particleDensity == pLabels[i].second
            button(c, RectF(rx + colW - 210f * s + i * 72f * s, ry, rx + colW - 144f * s + i * 72f * s, ry + 28f * s), pLabels[i].first, true, active, 12f * s) {
                cfg.particleDensity = pLabels[i].second; game.saveSettings()
            }
        }
        ry += 38f * s
        toggleSettingRow(c, rx, ry, colW, "全屏", cfg.fullscreen) { cfg.fullscreen = !cfg.fullscreen; game.saveSettings() }; ry += 34f * s
        ry = stepperSettingRow(c, rx, ry, colW, "主音量", cfg.masterVolume, 0, 100, 5, "") { cfg.masterVolume = it; game.saveSettings(); game.playSound("click") }
        ry = stepperSettingRow(c, rx, ry, colW, "音效音量", cfg.sfxVolume, 0, 100, 5, "") { cfg.sfxVolume = it; game.saveSettings(); game.playSound("click") }
        ry = stepperSettingRow(c, rx, ry, colW, "音乐音量", cfg.musicVolume, 0, 100, 5, "") { cfg.musicVolume = it; game.saveSettings() }

        val bottom = max(ly, ry) + 8f * s
        button(c, RectF(lx, bottom, lx + 150f * s, bottom + 36f * s), "恢复默认", fontSize = 13f * s) {
            cfg.reset(); game.saveSettings()
        }
        button(c, RectF(body.right - 170f * s, bottom, body.right, bottom + 36f * s), "保存并返回", true, true, 14f * s) {
            game.saveSettings(); closePanel()
        }
    }

    private fun panelMenu(c: Canvas, body: RectF) {
        val half = body.width() * 0.44f
        panelBox(c, RectF(body.left, body.top, body.left + half, body.top + 280f * s), 0xC812110E.toInt(), 0x50968D7C.toInt(), 8f * s)
        var ly = body.top + 12f * s
        drawText(c, "当前进度", body.left + 12f * s, ly, 14f * s, COL_ACCENT2, true)
        ly += 26f * s
        fun kv(k: String, v: String) {
            drawText(c, k, body.left + 12f * s, ly, 12f * s, COL_MUTED)
            drawTextRight(c, v, body.left + half - 12f * s, ly, 12f * s, COL_TEXT)
            ly += 21f * s
        }
        kv("幸存者", "${game.player.name} · Lv.${game.player.level}")
        kv("时间", "第 ${game.clock.day} 天 · ${game.clock.format()} · ${game.clock.season}")
        kv("天气", "${World.weatherName(game.weather)} · ${game.temperature}°C")
        kv("世界种子", game.world.seedText)
        kv("当前剧情", game.story.active()?.title ?: "无")
        kv("难度", when (game.config.difficulty) { "easy" -> "轻松"; "hard" -> "硬核"; else -> "标准" })
        kv("击败敌人", (game.player.stats["kills"] ?: 0).toString())
        val bx = body.left + half + 18f * s
        val bw = body.width() - half - 18f * s
        var by = body.top
        val bh = 34f * s
        val gap = 7f * s
        button(c, RectF(bx, by, bx + bw, by + bh), "继续游戏", true, true, 14f * s) { closePanel() }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "保存到槽位 1", fontSize = 13f * s) { game.save("1") }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "保存到槽位 2", fontSize = 13f * s) { game.save("2") }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "保存到槽位 3", fontSize = 13f * s) { game.save("3") }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "读取存档", fontSize = 13f * s) { openPanel("saves") }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "故事书", fontSize = 13f * s) { openPanel("storybook") }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "MOD 管理", fontSize = 13f * s) { openPanel("mods") }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "设置", fontSize = 13f * s) { openPanel("settings") }
        by += bh + gap
        button(c, RectF(bx, by, bx + bw, by + bh), "保存并返回标题", fontSize = 13f * s) {
            closePanel()
            game.returnToTitle()
        }
    }

    private fun panelHelp(c: Canvas, body: RectF) {
        val text = "操作：左下虚拟摇杆移动（推到底自动冲刺）；点击地面自动行走；右下「攻击」按住可连续攻击并自动朝向最近敌人，「互动」根据附近目标变为交谈/采集/探索/休息/农田/设施/搜索，「恢复」快捷使用物品，「换武器」切换背包武器，「闪避」翻滚躲避并短暂无敌；1-4 快捷物品可点击；底部栏打开背包/制作/任务/故事/地图/农田/设置/菜单。\n\n" +
            "战斗：近战武器弧形攻击；远程武器消耗弹药；敌人攻击前有前摇与范围预警圈；击败敌人掉落地面拾取物，靠近自动拾取；BOSS 分三阶段并显示顶部血条。\n\n" +
            "生存：探索地点、搜索补给箱、采集资源、制作装备与药品、在营地工作台制作、告示板查看任务、世界农田种植作物、在营地休息保存。\n\n" +
            "设置：可在标题或游戏内「设置」调整难度、自动存档间隔、屏幕震动、伤害数字、目标锁定、小地图、帧率、亮度、界面缩放、粒子密度、全屏与音量。\n\n" +
            "存档：自动存档 + 3 个手动槽位；存档为 JSON 格式，与电脑端互通。"
        drawWrapped(c, text, body.left, body.top + 4f * s, body.width() - 20f * s, 13f * s, COL_TEXT, 22f * s)
    }

    // ===== 对话 =====
    private fun drawDialogue(c: Canvas) {
        val npc = game.data.npcs[game.dialogue.npcId] ?: return
        hit(RectF(0f, 0f, vw.toFloat(), vh.toFloat())) {}
        paint.color = 0x66060504
        paint.style = Paint.Style.FILL
        c.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
        val w = min(900f * s, vw - 60f * s)
        val h = min(380f * s, vh - 40f * s)
        val card = RectF(vw / 2f - w / 2f, vh - h - 16f * s, vw / 2f + w / 2f, vh - 16f * s)
        panelBox(c, card, 0xFA241B13.toInt(), 0x66C49A62.toInt(), 16f * s)
        val portrait = bitmaps.get("npc_merchant")
        val pr = RectF(card.left + 16f * s, card.top + 16f * s, card.left + 116f * s, card.top + 116f * s)
        if (portrait != null) drawCover(c, portrait, pr) else { paint.color = 0xFF3C2D1E.toInt(); c.drawRect(pr, paint) }
        strokeRound(c, pr, 8f * s, 0x60C49A62.toInt(), 1f * s)
        drawText(c, "${npc.name} · ${npc.type}", pr.right + 14f * s, card.top + 14f * s, 16f * s, COL_ACCENT2, true)
        drawWrapped(c, game.dialogue.reply, pr.right + 14f * s, card.top + 42f * s, w - 190f * s, 13.5f * s, COL_TEXT, 21f * s, 3)
        button(c, RectF(card.right - 44f * s, card.top + 10f * s, card.right - 12f * s, card.top + 42f * s), "×", fontSize = 22f * s) { game.closeDialogue() }

        var ty = card.top + 132f * s
        var tx = card.left + 16f * s
        val topics = ArrayList<Pair<String, String>>()
        topics.add("greet" to "问候")
        topics.add("farewell" to "告别")
        for (key in npc.topics.keys) topics.add(key to key)
        for ((key, label) in topics) {
            button(c, RectF(tx, ty, tx + 96f * s, ty + 30f * s), label, true, game.dialogue.topic == key, 12f * s) {
                if (key == "farewell") game.closeDialogue() else game.dialogueTopic(key)
            }
            tx += 102f * s
            if (tx > card.right - 110f * s) { tx = card.left + 16f * s; ty += 36f * s }
        }
        ty += 42f * s
        val serviceLabels = mapOf(
            "healing" to "治疗(20金)", "radiation_treatment" to "治疗辐射(35金)", "quests" to "任务",
            "trade" to "交易", "broadcast" to "广播", "fishing_tips" to "钓鱼指导", "farming_tips" to "耕作建议",
            "weapon_training" to "武器训练", "meditation" to "冥想", "crafting" to "制作服务", "repair" to "修理",
            "map_info" to "地图信息", "information" to "情报", "survival_tips" to "生存技巧", "security_tips" to "安全提示",
            "location_tips" to "地点提示", "cooking" to "烹饪", "research" to "研究", "tech_items" to "科技物品", "training" to "训练",
        )
        for (service in npc.services) {
            val label = serviceLabels[service] ?: service
            button(c, RectF(tx, ty, tx + 112f * s, ty + 30f * s), label, true, false, 11.5f * s) {
                if (service == "trade") { shopMode = if (shopMode == "buy") "" else "buy"; shopPage = 0 } else game.npcService(service)
            }
            tx += 118f * s
            if (tx > card.right - 120f * s) { tx = card.left + 16f * s; ty += 36f * s }
        }
        if (npc.id == "doctor_li" && game.player.countItem("medicine") >= 5 && game.player.countItem("rare_herbs") >= 3) {
            button(c, RectF(tx, ty, tx + 150f * s, ty + 30f * s), "交付诊所物资", true, true, 11.5f * s) { game.deliverClinic() }
            tx += 156f * s
        }
        // 商店
        if (npc.shop.isNotEmpty()) {
            ty += 40f * s
            button(c, RectF(card.left + 16f * s, ty, card.left + 90f * s, ty + 28f * s), "购买", shopMode == "buy", shopMode == "buy", 12f * s) { shopMode = "buy"; shopPage = 0 }
            button(c, RectF(card.left + 98f * s, ty, card.left + 172f * s, ty + 28f * s), "出售", shopMode == "sell", shopMode == "sell", 12f * s) { shopMode = "sell"; shopPage = 0 }
            drawText(c, "金币 ${game.player.money}", card.left + 190f * s, ty + 6f * s, 12f * s, COL_ACCENT2)
            ty += 34f * s
            if (shopMode == "buy") {
                val stock = game.shopStock(npc.shop)
                val pageSize = 5
                val pages = max(1, (stock.size + pageSize - 1) / pageSize)
                shopPage = shopPage.coerceIn(0, pages - 1)
                var sx = card.left + 16f * s
                val start = shopPage * pageSize
                for (i in start until min(start + pageSize, stock.size)) {
                    val e = stock[i]
                    val name = game.data.items[e.itemId]?.name ?: e.itemId
                    button(c, RectF(sx, ty, sx + 138f * s, ty + 28f * s), "$name ${e.price}金", game.player.money >= e.price, false, 11f * s) {
                        game.buyItem(e.itemId, e.price)
                    }
                    sx += 144f * s
                    if (sx > card.right - 150f * s) { sx = card.left + 16f * s; ty += 34f * s }
                }
                if (pages > 1) {
                    val py = card.bottom - 36f * s
                    button(c, RectF(card.right - 190f * s, py, card.right - 105f * s, py + 26f * s), "上页", shopPage > 0, fontSize = 11f * s) { shopPage-- }
                    button(c, RectF(card.right - 98f * s, py, card.right - 14f * s, py + 26f * s), "下页", shopPage + 1 < pages, fontSize = 11f * s) { shopPage++ }
                }
            } else if (shopMode == "sell") {
                val items = game.player.inventory.filter { it.count > 0 }
                val pageSize = 5
                val pages = max(1, (items.size + pageSize - 1) / pageSize)
                shopPage = shopPage.coerceIn(0, pages - 1)
                var sx = card.left + 16f * s
                val start = shopPage * pageSize
                for (i in start until min(start + pageSize, items.size)) {
                    val e = items[i]
                    val name = game.data.items[e.id]?.name ?: e.id
                    button(c, RectF(sx, ty, sx + 138f * s, ty + 28f * s), "卖 $name", true, false, 11f * s) { game.sellItem(e.id) }
                    sx += 144f * s
                    if (sx > card.right - 150f * s) { sx = card.left + 16f * s; ty += 34f * s }
                }
                if (pages > 1) {
                    val py = card.bottom - 36f * s
                    button(c, RectF(card.right - 190f * s, py, card.right - 105f * s, py + 26f * s), "上页", shopPage > 0, fontSize = 11f * s) { shopPage-- }
                    button(c, RectF(card.right - 98f * s, py, card.right - 14f * s, py + 26f * s), "下页", shopPage + 1 < pages, fontSize = 11f * s) { shopPage++ }
                }
            }
        }
    }

    private fun drawDeath(c: Canvas) {
        hit(RectF(0f, 0f, vw.toFloat(), vh.toFloat())) {}
        paint.color = 0xAA1E0604.toInt()
        paint.style = Paint.Style.FILL
        c.drawRect(0f, 0f, vw.toFloat(), vh.toFloat(), paint)
        val cw = 420f * s
        val ch = 270f * s
        val card = RectF(vw / 2f - cw / 2f, vh / 2f - ch / 2f, vw / 2f + cw / 2f, vh / 2f + ch / 2f)
        panelBox(c, card, 0xF0140C0A.toInt(), 0x78FF6B5C.toInt(), 16f * s)
        drawTextCenter(c, "你倒下了", card.centerX(), card.top + 22f * s, 34f * s, 0xFFFF8A7A.toInt(), true)
        drawTextCenter(c, "第 ${game.clock.day} 天 · Lv.${game.player.level} · 击败 ${game.player.stats["kills"] ?: 0} 个敌人", card.centerX(), card.top + 78f * s, 13f * s, COL_MUTED)
        val bx = card.left + 30f * s
        val bw = cw - 60f * s
        val bh = 40f * s
        var by = card.top + 116f * s
        button(c, RectF(bx, by, bx + bw, by + bh), "在营地醒来", true, true, 15f * s) { game.revive() }
        by += bh + 9f * s
        button(c, RectF(bx, by, bx + bw, by + bh), "读取自动存档", fontSize = 15f * s) {
            if (game.load("auto")) { camX = game.player.x; camY = game.player.y } else game.returnToTitle()
        }
        by += bh + 9f * s
        button(c, RectF(bx, by, bx + bw, by + bh), "返回标题", fontSize = 15f * s) { game.returnToTitle() }
    }
}
