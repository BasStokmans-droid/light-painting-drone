package com.lightpaintingdrone.bridge

import android.Manifest
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.Outline
import android.graphics.SurfaceTexture
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.net.wifi.WifiManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.Gravity
import android.view.MotionEvent
import android.view.TextureView
import android.view.View
import android.view.ViewGroup
import android.view.ViewOutlineProvider
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import dji.sdk.camera.VideoFeeder
import dji.sdk.codec.DJICodecManager
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

private const val MATCH = ViewGroup.LayoutParams.MATCH_PARENT
private const val WRAP = ViewGroup.LayoutParams.WRAP_CONTENT
private const val NO_VALUE = "—"

/**
 * The ground station screen: live camera, telemetry, link status, log and controls.
 * Everything shown as a reading comes from the drone. Without a value it shows a dash, never a placeholder number.
 */
class MainActivity : AppCompatActivity() {

    private lateinit var drone: DroneLink
    private var server: UdpServer? = null
    private val light = LightLink(LightLink.DEFAULT_HOST, ::log)
    private val main = Handler(Looper.getMainLooper())

    private lateinit var subtitle: TextView
    private lateinit var flightPill: LinearLayout
    private lateinit var flightDot: View
    private lateinit var flightText: TextView
    private lateinit var dronePill: LinkPill
    private lateinit var controllerPill: LinkPill
    private lateinit var pcPill: LinkPill
    private lateinit var battery: BatteryView
    private lateinit var batteryText: TextView
    private lateinit var gpsText: TextView
    private lateinit var liveBadge: LinearLayout
    private lateinit var waitingText: TextView
    private lateinit var altitudeValue: TextView
    private lateinit var speedValue: TextView
    private lateinit var headingValue: TextView
    private lateinit var satellitesValue: TextView
    private lateinit var logView: TextView
    private lateinit var logScroll: ScrollView
    private lateinit var logDot: View
    private lateinit var logState: TextView
    private lateinit var controlDot: View
    private lateinit var controlText: TextView

    // Live camera: DJI sends compressed video; the codec manager decodes it onto the TextureView.
    private var codec: DJICodecManager? = null
    private var videoAttached = false
    @Volatile private var lastVideoAt = 0L
    private val videoListener = VideoFeeder.VideoDataListener { data, size ->
        lastVideoAt = System.currentTimeMillis()
        codec?.sendDataToDecoder(data, size)
    }
    private val surfaceListener = object : TextureView.SurfaceTextureListener {
        override fun onSurfaceTextureAvailable(surface: SurfaceTexture, width: Int, height: Int) {
            codec = DJICodecManager(this@MainActivity, surface, width, height)
        }
        override fun onSurfaceTextureSizeChanged(surface: SurfaceTexture, width: Int, height: Int) {}
        override fun onSurfaceTextureDestroyed(surface: SurfaceTexture): Boolean {
            codec?.cleanSurface()
            codec = null
            return false
        }
        override fun onSurfaceTextureUpdated(surface: SurfaceTexture) {}
    }

    /** Hooks the decoder onto the drone's main video feed once the drone is connected. */
    private fun attachVideo() {
        if (videoAttached || !drone.status.connected) return
        val feed = VideoFeeder.getInstance()?.primaryVideoFeed ?: return
        feed.addVideoDataListener(videoListener)
        videoAttached = true
        log("Camera feed connected.")
    }

    private val permissions = arrayOf(
        Manifest.permission.ACCESS_FINE_LOCATION,
        Manifest.permission.ACCESS_COARSE_LOCATION,
        Manifest.permission.READ_PHONE_STATE,
        Manifest.permission.READ_EXTERNAL_STORAGE,
        Manifest.permission.WRITE_EXTERNAL_STORAGE,
    )

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        @Suppress("DEPRECATION")
        window.decorView.systemUiVisibility = View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or
            View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or
            View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
        setContentView(buildLayout())

        drone = DroneLink(::log)
        server = UdpServer(drone, ::log).also { it.start() }
        light.start()
        log("Listening for the laptop on ${wifiAddress()}:${UdpServer.PORT}")

        val missing = permissions.filter {
            ActivityCompat.checkSelfPermission(this, it) != PackageManager.PERMISSION_GRANTED
        }
        if (missing.isEmpty()) drone.register(this)
        else ActivityCompat.requestPermissions(this, missing.toTypedArray(), 1)

        main.post(refresh)
    }

    override fun onRequestPermissionsResult(code: Int, perms: Array<out String>, results: IntArray) {
        super.onRequestPermissionsResult(code, perms, results)
        drone.register(this)
    }

    override fun onDestroy() {
        if (videoAttached) VideoFeeder.getInstance()?.primaryVideoFeed?.removeVideoDataListener(videoListener)
        codec?.cleanSurface()
        server?.close()
        light.close()
        super.onDestroy()
    }

    private val refresh = object : Runnable {
        override fun run() {
            attachVideo()
            if (!drone.status.connected) videoAttached = false
            render(drone.status)
            main.postDelayed(this, 200)
        }
    }

    private fun render(s: DroneLink.Status) {
        val now = System.currentTimeMillis()
        val packetAt = server?.lastPacketAt ?: 0L
        val pcLinked = packetAt > 0 && now - packetAt < PC_LINK_TIMEOUT_MS
        val videoLive = lastVideoAt > 0 && now - lastVideoAt < VIDEO_TIMEOUT_MS

        subtitle.text = "LPD Bridge  ·  ${wifiAddress()}:${UdpServer.PORT}"
        dronePill.set(s.connected, if (s.connected) "Linked" else "Waiting")
        controllerPill.set(s.controllerLinked, if (s.controllerLinked) "Linked" else "Waiting")
        pcPill.set(pcLinked, if (pcLinked) "Linked" else "Waiting")

        val (state, tint, wash) = when {
            !s.connected -> Triple("Not Connected", Palette.muted, Palette.pill)
            s.flying -> Triple("In Flight", Palette.blue, Palette.blueWash)
            else -> Triple("On Ground", Palette.green, Color.rgb(226, 247, 232))
        }
        flightText.text = state
        flightText.setTextColor(tint)
        (flightDot.background as GradientDrawable).setColor(tint)
        (flightPill.background as GradientDrawable).setColor(wash)

        battery.percent = s.batteryPercent
        batteryText.text = if (s.batteryPercent >= 0) "${s.batteryPercent}%" else NO_VALUE
        gpsText.text = if (s.satellites >= 0) "GPS ${s.satellites}" else "GPS $NO_VALUE"

        liveBadge.visibility = if (videoLive) View.VISIBLE else View.GONE
        waitingText.visibility = if (videoLive) View.GONE else View.VISIBLE

        altitudeValue.text = reading(s.altitudeM, "m", s.connected)
        speedValue.text = reading(s.speedMps, "m/s", s.connected)
        headingValue.text = if (s.connected && !s.headingDeg.isNaN()) "${s.headingDeg.toInt()}°" else NO_VALUE
        satellitesValue.text = if (s.satellites >= 0) "${s.satellites} SAT" else NO_VALUE

        val allLinked = s.connected && s.controllerLinked && pcLinked && videoLive
        val (message, color) = when {
            s.lastError.isNotEmpty() -> s.lastError to Palette.red
            s.warnings.isNotEmpty() -> s.warnings to Palette.amber
            allLinked -> "All systems connected" to Palette.green
            else -> "Waiting for links" to Palette.consoleMuted
        }
        logState.text = message
        logState.setTextColor(color)
        (logDot.background as GradientDrawable).setColor(color)

        controlText.text = if (s.virtualStick) "Code steers the drone" else "Remote steers the drone"
        (controlDot.background as GradientDrawable).setColor(if (s.virtualStick) Palette.blue else Palette.green)
    }

    private fun reading(value: Float, unit: String, valid: Boolean) =
        if (valid && !value.isNaN()) String.format(Locale.ROOT, "%.1f %s", value, unit) else NO_VALUE

    private fun log(message: String) {
        android.util.Log.i("LPDBridge", message)  // readable from the laptop with `adb logcat -s LPDBridge`
        val time = SimpleDateFormat("HH:mm:ss", Locale.ROOT).format(Date())
        main.post {
            logView.append("[$time]  $message\n")
            logScroll.post { logScroll.fullScroll(ScrollView.FOCUS_DOWN) }
        }
    }

    @Suppress("DEPRECATION")
    private fun wifiAddress(): String {
        val ip = (applicationContext.getSystemService(WIFI_SERVICE) as WifiManager).connectionInfo.ipAddress
        return if (ip == 0) "no WiFi" else "${ip and 0xff}.${ip shr 8 and 0xff}.${ip shr 16 and 0xff}.${ip shr 24 and 0xff}"
    }

    private fun notBuiltYet(name: String) = Toast.makeText(this, "$name is not built yet", Toast.LENGTH_SHORT).show()

    // ---------------------------------------------------------------- layout

    private fun buildLayout(): View {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            background = GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(Palette.pageTop, Palette.pageBottom))
            setPadding(dp(14), dp(14), dp(14), dp(14))
        }
        root.addView(topBar(), LinearLayout.LayoutParams(MATCH, WRAP))

        val body = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        val left = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        left.addView(cameraCard(), LinearLayout.LayoutParams(MATCH, 0, 1f))
        left.addView(logCard(), LinearLayout.LayoutParams(MATCH, dp(168)).apply { topMargin = dp(12) })
        body.addView(left, LinearLayout.LayoutParams(0, MATCH, 1f))
        body.addView(controlsPanel(), LinearLayout.LayoutParams(dp(330), MATCH).apply { marginStart = dp(12) })
        root.addView(body, LinearLayout.LayoutParams(MATCH, 0, 1f).apply { topMargin = dp(12) })
        return root
    }

    private fun card(radius: Int = 24) = rounded(Palette.card, dp(radius), Palette.cardEdge, dp(1))

    private fun LinearLayout.gap(size: Int) = addView(View(context), LinearLayout.LayoutParams(dp(size), dp(size)))

    private fun LinearLayout.spring() = addView(View(context), LinearLayout.LayoutParams(0, 1, 1f))

    private fun divider(vertical: Boolean, color: Int = Palette.rule) = View(this).apply {
        setBackgroundColor(color)
        layoutParams = if (vertical) LinearLayout.LayoutParams(dp(1), dp(28)) else LinearLayout.LayoutParams(MATCH, dp(1))
    }

    private fun topBar() = LinearLayout(this).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
        background = card(26)
        setPadding(dp(22), dp(11), dp(22), dp(11))

        addView(IconView(context, Icon.DRONE), LinearLayout.LayoutParams(dp(36), dp(36)))
        val title = LinearLayout(context).apply {
            orientation = LinearLayout.VERTICAL
            addView(label("Flight", 21f, bold = true))
            subtitle = label("LPD Bridge", 13f, Palette.muted)
            addView(subtitle, LinearLayout.LayoutParams(WRAP, WRAP).apply { topMargin = dp(2) })
        }
        addView(title, LinearLayout.LayoutParams(WRAP, WRAP).apply { marginStart = dp(14) })
        gap(20)
        addView(divider(vertical = true))
        gap(20)

        flightDot = dot(Palette.muted, 10)
        flightText = label("Not Connected", 15f, Palette.muted, bold = true)
        flightPill = LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            background = rounded(Palette.pill, dp(20))
            setPadding(dp(14), dp(8), dp(16), dp(8))
            addView(flightDot)
            addView(flightText, LinearLayout.LayoutParams(WRAP, WRAP).apply { marginStart = dp(8) })
        }
        addView(flightPill)
        spring()

        dronePill = LinkPill(context, Icon.DRONE, "Drone")
        controllerPill = LinkPill(context, Icon.GAMEPAD, "Controller")
        pcPill = LinkPill(context, Icon.LAPTOP, "PC")
        addView(dronePill)
        gap(10)
        addView(controllerPill)
        gap(10)
        addView(pcPill)
        gap(20)
        addView(divider(vertical = true))
        gap(20)

        battery = BatteryView(context)
        addView(battery, LinearLayout.LayoutParams(dp(38), dp(19)))
        gap(8)
        batteryText = label(NO_VALUE, 17f, bold = true)
        addView(batteryText)
        gap(16)
        addView(divider(vertical = true))
        gap(16)
        addView(IconView(context, Icon.GPS), LinearLayout.LayoutParams(dp(22), dp(22)))
        gap(8)
        gpsText = label("GPS", 15f)
        addView(gpsText)
    }

    private fun cameraCard() = FrameLayout(this).apply {
        setBackgroundColor(Color.rgb(16, 21, 30))
        clipToOutline = true
        outlineProvider = object : ViewOutlineProvider() {
            override fun getOutline(view: View, outline: Outline) =
                outline.setRoundRect(0, 0, view.width, view.height, dp(24).toFloat())
        }

        addView(TextureView(context).apply { surfaceTextureListener = surfaceListener },
            FrameLayout.LayoutParams(MATCH, MATCH))

        waitingText = label("Waiting for camera", 18f, Palette.consoleMuted)
        addView(waitingText, FrameLayout.LayoutParams(WRAP, WRAP, Gravity.CENTER))

        liveBadge = LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            background = rounded(Color.argb(190, 18, 22, 30), dp(18))
            setPadding(dp(14), dp(8), dp(16), dp(8))
            visibility = View.GONE
            addView(dot(Palette.red, 10))
            addView(label("LIVE", 14f, Color.WHITE, bold = true),
                LinearLayout.LayoutParams(WRAP, WRAP).apply { marginStart = dp(8) })
        }
        addView(liveBadge, FrameLayout.LayoutParams(WRAP, WRAP, Gravity.TOP or Gravity.START).apply { setMargins(dp(20), dp(20), 0, 0) })

        addView(Reticle(context), FrameLayout.LayoutParams(dp(110), dp(110), Gravity.CENTER))

        val bar = LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            background = rounded(Color.argb(150, 24, 32, 44), dp(26), Color.argb(70, 255, 255, 255), dp(1))
            setPadding(dp(8), dp(12), dp(8), dp(12))
        }
        altitudeValue = reading(bar, "Altitude")
        bar.addView(divider(vertical = true, color = Color.argb(70, 255, 255, 255)))
        speedValue = reading(bar, "Speed")
        bar.addView(divider(vertical = true, color = Color.argb(70, 255, 255, 255)))
        headingValue = reading(bar, "Heading")
        bar.addView(divider(vertical = true, color = Color.argb(70, 255, 255, 255)))
        satellitesValue = reading(bar, "GPS")
        addView(bar, FrameLayout.LayoutParams(MATCH, WRAP, Gravity.BOTTOM).apply { setMargins(dp(60), 0, dp(60), dp(20)) })
    }

    private fun reading(parent: LinearLayout, name: String): TextView {
        val value = label(NO_VALUE, 25f, Color.WHITE, bold = true)
        parent.addView(LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(26), 0, dp(10), 0)
            addView(label(name, 13f, Color.argb(215, 255, 255, 255)))
            addView(value, LinearLayout.LayoutParams(WRAP, WRAP).apply { topMargin = dp(4) })
        }, LinearLayout.LayoutParams(0, WRAP, 1f))
        return value
    }

    private fun logCard() = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        background = rounded(Palette.console, dp(22))
        setPadding(dp(24), dp(14), dp(24), dp(12))

        val header = LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            addView(label("Connection Log", 17f, Color.WHITE, bold = true))
            spring()
            logDot = dot(Palette.consoleMuted)
            addView(logDot)
            gap(8)
            logState = label("Waiting for links", 14f, Palette.consoleMuted).apply { maxLines = 1 }
            addView(logState)
        }
        addView(header)
        addView(divider(vertical = false, color = Color.argb(45, 255, 255, 255)),
            LinearLayout.LayoutParams(MATCH, dp(1)).apply { setMargins(0, dp(10), 0, dp(8)) })
        logView = TextView(context).apply {
            typeface = Typeface.MONOSPACE
            textSize = 14f
            setTextColor(Palette.consoleText)
            setLineSpacing(dp(3).toFloat(), 1f)
        }
        logScroll = ScrollView(context).apply { addView(logView) }
        addView(logScroll, LinearLayout.LayoutParams(MATCH, 0, 1f))
    }

    private fun controlsPanel() = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        background = card()
        setPadding(dp(22), dp(18), dp(22), dp(18))

        val header = LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            addView(label("Controls", 25f, bold = true))
            spring()
            addView(IconView(context, Icon.MORE, Palette.muted).apply {
                background = rounded(Palette.pill, dp(17))
                setPadding(dp(6), dp(6), dp(6), dp(6))
                setOnClickListener { notBuiltYet("This menu") }
            }, LinearLayout.LayoutParams(dp(34), dp(34)))
        }
        addView(header)

        addView(buttonRow(
            controlButton("Land", Icon.LAND) { drone.land() },
            controlButton("Stop", Icon.STOP, danger = true) { drone.stop() },
        ), LinearLayout.LayoutParams(MATCH, dp(92)).apply { topMargin = dp(14) })
        addView(buttonRow(
            controlButton("Remote Takeover", Icon.GAMEPAD) { drone.setVirtualStick(false) },
            controlButton("Calibrate", Icon.COMPASS, available = false) { notBuiltYet("Calibrate") },
        ), LinearLayout.LayoutParams(MATCH, dp(92)).apply { topMargin = dp(10) })

        addView(divider(vertical = false), LinearLayout.LayoutParams(MATCH, dp(1)).apply { setMargins(0, dp(16), 0, dp(14)) })
        addView(label("Drone Lights", 20f, bold = true))

        lateinit var wheel: ColorWheel
        val swatch = View(context).apply { background = rounded(Color.TRANSPARENT, dp(14)) }
        val hex = label("", 14f).apply {
            gravity = Gravity.CENTER
            background = rounded(Color.WHITE, dp(10), Palette.rule, dp(1))
            setPadding(dp(4), dp(8), dp(4), dp(8))
        }
        fun show(color: Int) {
            (swatch.background as GradientDrawable).setColor(color)
            hex.text = String.format("#%06X", color and 0xFFFFFF)
        }
        val toggle = Toggle(context, on = true) { on ->
            wheel.isEnabled = on
            wheel.alpha = if (on) 1f else 0.35f
            swatch.alpha = wheel.alpha
            if (on) sendToLight(wheel.color) else light.off()
        }
        addView(LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            addView(label("RGB Lights", 15f))
            spring()
            addView(toggle, LinearLayout.LayoutParams(dp(50), dp(28)))
        }, LinearLayout.LayoutParams(MATCH, WRAP).apply { topMargin = dp(10) })

        wheel = ColorWheel(context) { color ->
            show(color)
            sendToLight(color)
        }
        show(wheel.color)
        addView(LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            addView(wheel, LinearLayout.LayoutParams(0, MATCH, 1f))
            addView(LinearLayout(context).apply {
                orientation = LinearLayout.VERTICAL
                gravity = Gravity.CENTER_HORIZONTAL
                addView(swatch, LinearLayout.LayoutParams(dp(56), dp(56)))
                addView(hex, LinearLayout.LayoutParams(dp(92), WRAP).apply { topMargin = dp(12) })
            }, LinearLayout.LayoutParams(WRAP, WRAP).apply { marginStart = dp(12) })
        }, LinearLayout.LayoutParams(MATCH, 0, 1f).apply { topMargin = dp(8) })
        addView(label("Sends to the light at ${LightLink.DEFAULT_HOST}", 12f, Palette.muted).apply { gravity = Gravity.CENTER },
            LinearLayout.LayoutParams(MATCH, WRAP).apply { topMargin = dp(6) })

        addView(divider(vertical = false), LinearLayout.LayoutParams(MATCH, dp(1)).apply { setMargins(0, dp(12), 0, dp(12)) })
        controlDot = dot(Palette.green)
        controlText = label("Remote steers the drone", 15f)
        addView(LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            addView(controlDot)
            addView(controlText, LinearLayout.LayoutParams(WRAP, WRAP).apply { marginStart = dp(10) })
        })
    }

    private fun sendToLight(color: Int) = light.set(Color.red(color), Color.green(color), Color.blue(color))

    private fun buttonRow(a: View, b: View) = LinearLayout(this).apply {
        orientation = LinearLayout.HORIZONTAL
        addView(a, LinearLayout.LayoutParams(0, MATCH, 1f))
        addView(b, LinearLayout.LayoutParams(0, MATCH, 1f).apply { marginStart = dp(10) })
    }

    private fun controlButton(
        name: String,
        icon: Icon,
        danger: Boolean = false,
        available: Boolean = true,
        action: () -> Unit,
    ) = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        gravity = Gravity.CENTER
        val top = if (danger) Color.rgb(246, 84, 76) else Color.rgb(250, 251, 253)
        val bottom = if (danger) Color.rgb(218, 44, 40) else Color.rgb(230, 233, 239)
        background = GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(top, bottom)).apply {
            cornerRadius = dp(18).toFloat()
            if (!danger) setStroke(dp(1), Palette.rule)
        }
        val tint = if (danger) Color.WHITE else Palette.ink
        addView(IconView(context, icon, tint), LinearLayout.LayoutParams(dp(30), dp(30)))
        addView(label(name, 14f, tint, bold = true).apply { gravity = Gravity.CENTER },
            LinearLayout.LayoutParams(WRAP, WRAP).apply { topMargin = dp(5) })
        alpha = if (available) 1f else 0.5f
        isClickable = true
        setOnTouchListener { view, event ->
            when (event.action) {
                MotionEvent.ACTION_DOWN -> view.animate().scaleX(0.96f).scaleY(0.96f).setDuration(70).start()
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> view.animate().scaleX(1f).scaleY(1f).setDuration(110).start()
            }
            false
        }
        setOnClickListener { action() }
    }

    private companion object {
        const val PC_LINK_TIMEOUT_MS = 3000L
        const val VIDEO_TIMEOUT_MS = 1000L
    }
}

/** The framing corners and centre cross on the camera image. */
private class Reticle(context: android.content.Context) : View(context) {
    private val paint = android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(235, 255, 255, 255)
        strokeWidth = context.dp(2).toFloat()
        style = android.graphics.Paint.Style.STROKE
        strokeCap = android.graphics.Paint.Cap.ROUND
    }

    override fun onDraw(canvas: android.graphics.Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        val inset = paint.strokeWidth
        val arm = w * 0.2f
        for ((x, dx) in listOf(inset to arm, w - inset to -arm)) {
            for ((y, dy) in listOf(inset to arm, h - inset to -arm)) {
                canvas.drawLine(x, y, x + dx, y, paint)
                canvas.drawLine(x, y, x, y + dy, paint)
            }
        }
        val cross = w * 0.1f
        canvas.drawLine(w / 2 - cross, h / 2, w / 2 + cross, h / 2, paint)
        canvas.drawLine(w / 2, h / 2 - cross, w / 2, h / 2 + cross, paint)
    }
}
