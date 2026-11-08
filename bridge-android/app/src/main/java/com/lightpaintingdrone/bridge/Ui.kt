package com.lightpaintingdrone.bridge

import android.animation.ValueAnimator
import android.annotation.SuppressLint
import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RadialGradient
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.SweepGradient
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.widget.LinearLayout
import android.widget.TextView
import androidx.core.graphics.PathParser
import kotlin.math.atan2
import kotlin.math.cos
import kotlin.math.min
import kotlin.math.sin

/** The small visual toolkit of the ground station: colours, icons, status pills, toggle and colour wheel. */
object Palette {
    val ink = Color.rgb(22, 26, 33)
    val muted = Color.rgb(110, 118, 130)
    val card = Color.rgb(250, 251, 253)
    val cardEdge = Color.rgb(232, 236, 242)
    val pill = Color.rgb(241, 244, 248)
    val rule = Color.rgb(224, 228, 235)
    val green = Color.rgb(52, 199, 89)
    val amber = Color.rgb(255, 159, 10)
    val red = Color.rgb(235, 64, 58)
    val blue = Color.rgb(0, 113, 227)
    val blueWash = Color.rgb(219, 235, 253)
    val console = Color.rgb(30, 35, 44)
    val consoleText = Color.rgb(137, 232, 148)
    val consoleMuted = Color.rgb(150, 158, 170)
    val pageTop = Color.rgb(226, 234, 245)
    val pageBottom = Color.rgb(241, 244, 249)
}

fun Context.dp(value: Number): Int = (value.toFloat() * resources.displayMetrics.density + 0.5f).toInt()

fun rounded(color: Int, radius: Int, edge: Int = 0, edgeWidth: Int = 0) = GradientDrawable().apply {
    setColor(color)
    cornerRadius = radius.toFloat()
    if (edgeWidth > 0) setStroke(edgeWidth, edge)
}

fun Context.label(text: String, size: Float, color: Int = Palette.ink, bold: Boolean = false) = TextView(this).apply {
    this.text = text
    textSize = size
    setTextColor(color)
    typeface = if (bold) Typeface.create("sans-serif", Typeface.BOLD) else Typeface.create("sans-serif", Typeface.NORMAL)
    includeFontPadding = false
}

fun Context.dot(color: Int, size: Int = 9) = View(this).apply {
    background = rounded(color, dp(size))
    layoutParams = LinearLayout.LayoutParams(dp(size), dp(size))
}

/** Line icons drawn on a 24 x 24 grid. */
enum class Icon(val path: String, val filled: Boolean = false, val weight: Float = 1.7f) {
    DRONE("M9.5 9h5v6h-5z M9.5 9L7.5 7.5 M14.5 9L16.5 7.5 M9.5 15L7.5 16.5 M14.5 15L16.5 16.5 " +
        "M2 5.5a3.5 3.5 0 1 0 7 0a3.5 3.5 0 1 0 -7 0 M15 5.5a3.5 3.5 0 1 0 7 0a3.5 3.5 0 1 0 -7 0 " +
        "M2 18.5a3.5 3.5 0 1 0 7 0a3.5 3.5 0 1 0 -7 0 M15 18.5a3.5 3.5 0 1 0 7 0a3.5 3.5 0 1 0 -7 0"),
    GAMEPAD("M7 7h10a5 5 0 0 1 5 5v3a3 3 0 0 1 -5.4 1.8L15 15H9l-1.6 1.8A3 3 0 0 1 2 15v-3a5 5 0 0 1 5 -5z " +
        "M7 10v4 M5 12h4 M16 11h0.01 M18 13h0.01"),
    LAPTOP("M5 5h14a1 1 0 0 1 1 1v10H4V6a1 1 0 0 1 1 -1z M2 19h20"),
    GPS("M21 3L3 11l8 2l2 8z"),
    LAND("M12 3v12 M7 10l5 5l5 -5 M4 20h16", weight = 2f),
    STOP("M8 6h8a2 2 0 0 1 2 2v8a2 2 0 0 1 -2 2H8a2 2 0 0 1 -2 -2V8a2 2 0 0 1 2 -2z", filled = true),
    COMPASS("M3 12a9 9 0 1 0 18 0a9 9 0 1 0 -18 0 M15.5 8.5l-2 5l-5 2l2 -5z"),
    MORE("M5 12h0.01 M12 12h0.01 M19 12h0.01", weight = 2.8f),
}

class IconView(context: Context, private val icon: Icon, color: Int = Palette.ink) : View(context) {
    private val shape: Path = PathParser.createPathFromPathData(icon.path)
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        this.color = color
        style = if (icon.filled) Paint.Style.FILL else Paint.Style.STROKE
        strokeWidth = icon.weight
        strokeCap = Paint.Cap.ROUND
        strokeJoin = Paint.Join.ROUND
    }

    override fun onDraw(canvas: Canvas) {
        val scale = min(width, height) / 24f
        canvas.save()
        canvas.translate((width - 24 * scale) / 2, (height - 24 * scale) / 2)
        canvas.scale(scale, scale)
        canvas.drawPath(shape, paint)
        canvas.restore()
    }
}

/** A device in the top bar: icon, green or grey dot, name and state. */
class LinkPill(context: Context, icon: Icon, name: String) : LinearLayout(context) {
    private val light = context.dot(Palette.muted)
    private val state = context.label("Waiting", 12f, Palette.muted)

    init {
        orientation = HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
        background = rounded(Palette.pill, context.dp(26))
        setPadding(context.dp(16), context.dp(9), context.dp(20), context.dp(9))
        addView(IconView(context, icon), LayoutParams(context.dp(26), context.dp(26)))
        addView(light, LayoutParams(context.dp(9), context.dp(9)).apply { marginStart = context.dp(10) })
        val text = LinearLayout(context).apply {
            orientation = VERTICAL
            addView(context.label(name, 14f), LayoutParams(LayoutParams.WRAP_CONTENT, LayoutParams.WRAP_CONTENT))
            addView(state, LayoutParams(LayoutParams.WRAP_CONTENT, LayoutParams.WRAP_CONTENT).apply { topMargin = context.dp(2) })
        }
        addView(text, LayoutParams(LayoutParams.WRAP_CONTENT, LayoutParams.WRAP_CONTENT).apply { marginStart = context.dp(9) })
    }

    fun set(linked: Boolean, text: String) {
        (light.background as GradientDrawable).setColor(if (linked) Palette.green else Palette.muted)
        state.text = text
    }
}

class BatteryView(context: Context) : View(context) {
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    var percent = -1
        set(value) {
            if (field != value) { field = value; invalidate() }
        }

    override fun onDraw(canvas: Canvas) {
        val h = height.toFloat()
        val w = width - h * 0.14f
        val r = h * 0.24f
        paint.style = Paint.Style.STROKE
        paint.strokeWidth = h * 0.09f
        paint.color = Palette.ink
        val inset = paint.strokeWidth / 2
        canvas.drawRoundRect(RectF(inset, inset, w - inset, h - inset), r, r, paint)
        paint.style = Paint.Style.FILL
        canvas.drawRoundRect(RectF(w + h * 0.03f, h * 0.32f, width.toFloat(), h * 0.68f), h * 0.08f, h * 0.08f, paint)
        if (percent < 0) return
        paint.color = when {
            percent <= 15 -> Palette.red
            percent <= 30 -> Palette.amber
            else -> Palette.green
        }
        val pad = h * 0.2f
        canvas.drawRoundRect(RectF(pad, pad, pad + (w - 2 * pad) * percent / 100f, h - pad), r / 2, r / 2, paint)
    }
}

class Toggle(context: Context, var on: Boolean, private val changed: (Boolean) -> Unit) : View(context) {
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private var position = if (on) 1f else 0f

    init {
        setOnClickListener {
            on = !on
            ValueAnimator.ofFloat(position, if (on) 1f else 0f).apply {
                duration = 160
                addUpdateListener { position = it.animatedValue as Float; invalidate() }
                start()
            }
            changed(on)
        }
    }

    override fun onDraw(canvas: Canvas) {
        val h = height.toFloat()
        paint.color = blend(Palette.rule, Palette.green, position)
        canvas.drawRoundRect(RectF(0f, 0f, width.toFloat(), h), h / 2, h / 2, paint)
        paint.color = Color.WHITE
        val r = h / 2 - context.dp(2)
        canvas.drawCircle(h / 2 + (width - h) * position, h / 2, r, paint)
    }

    private fun blend(a: Int, b: Int, t: Float) = Color.rgb(
        (Color.red(a) + (Color.red(b) - Color.red(a)) * t).toInt(),
        (Color.green(a) + (Color.green(b) - Color.green(a)) * t).toInt(),
        (Color.blue(a) + (Color.blue(b) - Color.blue(a)) * t).toInt(),
    )
}

/** Hue ring around a glowing disc. Drag the ring to pick a colour. */
class ColorWheel(context: Context, private val changed: (Int) -> Unit) : View(context) {
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private var hue = 190f
    private val ring get() = context.dp(15).toFloat()

    val color: Int get() = Color.HSVToColor(floatArrayOf(hue, 0.78f, 0.9f))

    @SuppressLint("ClickableViewAccessibility")
    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (!isEnabled) return false
        if (event.action == MotionEvent.ACTION_DOWN || event.action == MotionEvent.ACTION_MOVE) {
            parent.requestDisallowInterceptTouchEvent(true)
            val degrees = Math.toDegrees(atan2((event.y - height / 2f).toDouble(), (event.x - width / 2f).toDouble())).toFloat()
            hue = (degrees + 360f) % 360f
            changed(color)
            invalidate()
        }
        return true
    }

    override fun onDraw(canvas: Canvas) {
        val cx = width / 2f
        val cy = height / 2f
        val outer = min(width, height) / 2f - context.dp(3)
        val middle = outer - ring / 2

        paint.style = Paint.Style.STROKE
        paint.strokeWidth = ring
        val rainbow = IntArray(7) { Color.HSVToColor(floatArrayOf(it * 60f, 0.9f, 1f)) }
        paint.shader = SweepGradient(cx, cy, rainbow, null)
        canvas.drawCircle(cx, cy, middle, paint)

        paint.style = Paint.Style.FILL
        val inner = outer - ring - context.dp(5)
        paint.shader = RadialGradient(cx, cy - inner * 0.35f, inner * 1.35f,
            intArrayOf(Color.HSVToColor(floatArrayOf(hue, 0.5f, 1f)), Color.HSVToColor(floatArrayOf(hue, 0.9f, 0.5f)), Color.rgb(8, 12, 18)),
            floatArrayOf(0f, 0.55f, 1f), Shader.TileMode.CLAMP)
        canvas.drawCircle(cx, cy, inner, paint)
        paint.shader = null

        val angle = Math.toRadians(hue.toDouble())
        val x = cx + middle * cos(angle).toFloat()
        val y = cy + middle * sin(angle).toFloat()
        paint.color = Color.HSVToColor(floatArrayOf(hue, 0.9f, 1f))
        canvas.drawCircle(x, y, ring * 0.62f, paint)
        paint.style = Paint.Style.STROKE
        paint.strokeWidth = context.dp(3).toFloat()
        paint.color = Color.WHITE
        canvas.drawCircle(x, y, ring * 0.62f, paint)
    }
}
