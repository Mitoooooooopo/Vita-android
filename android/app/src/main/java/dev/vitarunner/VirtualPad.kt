package dev.vitarunner

import android.content.Context
import android.graphics.*
import android.view.MotionEvent
import android.view.View

class VirtualPad(context: Context) : View(context) {
    private external fun nativeSetState(buttons: Int, touch: Int)

    private class Btn(val bit: Int, val label: String, val x: Float, val y: Float)
    private var btns = listOf<Btn>()
    private var r = 0f
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { textAlign = Paint.Align.CENTER }

    override fun onSizeChanged(w: Int, h: Int, ow: Int, oh: Int) {
        r = h * 0.075f
        val dx = r * 2.5f
        val dy = h - r * 3.2f
        val ax = w - r * 3.0f    // centre of the shape diamond
        btns = listOf(
            Btn(0x10, "▲", dx, dy - r * 1.6f), Btn(0x40, "▼", dx, dy + r * 1.6f),
            Btn(0x80, "◀", dx - r * 1.6f, dy), Btn(0x20, "▶", dx + r * 1.6f, dy),
            Btn(0x1000, "△", ax, dy - r * 1.6f),
            Btn(0x4000, "✕", ax, dy + r * 1.6f),
            Btn(0x8000, "□", ax - r * 1.6f, dy),
            Btn(0x2000, "○", ax + r * 1.6f, dy),
            Btn(0x500, "L", r * 1.5f, r * 1.5f),
            Btn(0xA00, "R", w - r * 1.5f, r * 1.5f),
            Btn(0x1, "SELECT", w / 2f - r * 1.3f, h - r * 1.3f),
            Btn(0x8, "START", w / 2f + r * 1.3f, h - r * 1.3f))
       }
       
    override fun onDraw(c: Canvas) {
        for (b in btns) {
            paint.color = 0x55FFFFFF
            c.drawCircle(b.x, b.y, r, paint)
            paint.color = Color.WHITE
            paint.textSize = r * 0.6f
            c.drawText(b.label, b.x, b.y + r * 0.2f, paint)
        }
    }

    override fun onTouchEvent(e: MotionEvent): Boolean {
        var buttons = 0
        var touch = -1
        val a = e.actionMasked
        if (a != MotionEvent.ACTION_UP && a != MotionEvent.ACTION_CANCEL) {
            for (i in 0 until e.pointerCount) {
                if (a == MotionEvent.ACTION_POINTER_UP && i == e.actionIndex) continue
                val x = e.getX(i)
                val y = e.getY(i)
                val hit = btns.firstOrNull { Math.hypot((x - it.x).toDouble(), (y - it.y).toDouble()) < r * 1.1 }
                if (hit != null) buttons = buttons or hit.bit
                else if (touch == -1) {
                    val tx = (x * 1919 / width).toInt().coerceIn(0, 1919)
                    val ty = (y * 1087 / height).toInt().coerceIn(0, 1087)
                    touch = (tx shl 16) or ty
                }
            }
        }
        nativeSetState(buttons, touch)
        return true
    }
}
