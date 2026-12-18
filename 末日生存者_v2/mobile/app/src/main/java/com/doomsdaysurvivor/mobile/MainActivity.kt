package com.doomsdaysurvivor.mobile

import android.app.Activity
import android.app.AlertDialog
import android.os.Bundle
import android.text.InputType
import android.view.View
import android.view.WindowManager
import android.widget.EditText
import android.widget.LinearLayout

interface GameHost {
    fun requestText(title: String, initial: String, multiline: Boolean, onOk: (String) -> Unit)
}

class MainActivity : Activity(), GameHost {
    private lateinit var gameView: GameView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        hideSystemUi()
        val files = AndroidAssets.loadGameFiles(assets)
        val storage = FileSaveStorage(filesDir)
        gameView = GameView(this, files, storage, this)
        setContentView(gameView)
    }

    private fun hideSystemUi() {
        @Suppress("DEPRECATION")
        window.decorView.systemUiVisibility = (
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or
                View.SYSTEM_UI_FLAG_FULLSCREEN or
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or
                View.SYSTEM_UI_FLAG_LAYOUT_STABLE or
                View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or
                View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
            )
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hideSystemUi()
    }

    override fun onResume() {
        super.onResume()
        hideSystemUi()
        gameView.resume()
    }

    override fun onPause() {
        super.onPause()
        gameView.pause()
    }

    override fun requestText(title: String, initial: String, multiline: Boolean, onOk: (String) -> Unit) {
        runOnUiThread {
            val edit = EditText(this)
            edit.setText(initial)
            if (multiline) {
                edit.inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_MULTI_LINE
                edit.minLines = 5
                edit.gravity = android.view.Gravity.TOP or android.view.Gravity.START
            } else {
                edit.inputType = InputType.TYPE_CLASS_TEXT
                edit.setSingleLine(true)
            }
            val container = LinearLayout(this)
            container.setPadding(48, 24, 48, 8)
            container.addView(edit)
            AlertDialog.Builder(this)
                .setTitle(title)
                .setView(container)
                .setPositiveButton("确定") { _, _ -> onOk(edit.text.toString()) }
                .setNegativeButton("取消", null)
                .show()
        }
    }
}
