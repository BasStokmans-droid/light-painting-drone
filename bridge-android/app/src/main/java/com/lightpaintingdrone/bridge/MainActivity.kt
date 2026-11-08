package com.lightpaintingdrone.bridge

import android.Manifest
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.SurfaceTexture
import android.graphics.Typeface
import android.net.wifi.WifiManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.Gravity
import android.view.TextureView
import android.view.WindowManager
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import dji.sdk.camera.VideoFeeder
import dji.sdk.codec.DJICodecManager
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/** One screen: where to send commands, the drone's status, a log, and the STOP button. */
class MainActivity : AppCompatActivity() {

    private lateinit var drone: DroneLink
    private var server: UdpServer? = null
    private lateinit var statusView: TextView
    private lateinit var logView: TextView
    private val main = Handler(Looper.getMainLooper())

    // Live camera: DJI sends compressed video; the codec manager decodes it onto the TextureView.
    private var codec: DJICodecManager? = null
    private var videoAttached = false
    private val videoListener = VideoFeeder.VideoDataListener { data, size -> codec?.sendDataToDecoder(data, size) }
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
        setContentView(buildLayout())

        drone = DroneLink(::log)
        server = UdpServer(drone, ::log).also { it.start() }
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
        super.onDestroy()
    }

    private val refresh = object : Runnable {
        override fun run() {
            attachVideo()
            if (!drone.status.connected) videoAttached = false
            val s = drone.status
            statusView.text = buildString {
                appendLine("Laptop sends to:   ${wifiAddress()}:${UdpServer.PORT}")
                appendLine("DJI registration:  ${if (s.registered) "OK" else "waiting"}")
                appendLine("Drone:             ${if (s.connected) s.product else "not connected"}")
                appendLine("Virtual Stick:     ${if (s.virtualStick) "ON (laptop steers)" else "off (remote steers)"}")
                appendLine("Flying:            ${if (s.flying) "yes" else "no"}")
                appendLine("Battery:           ${if (s.batteryPercent >= 0) "${s.batteryPercent} %" else "-"}")
                append("Last command:      ${if (s.commandAgeMs >= 0) "${s.commandAgeMs} ms ago" else "none yet"}")
                if (s.lastError.isNotEmpty()) append("\nError:             ${s.lastError}")
                if (s.warnings.isNotEmpty()) append("\nDJI warnings:      ${s.warnings}")
            }
            main.postDelayed(this, 200)
        }
    }

    private lateinit var logScroll: ScrollView

    private fun log(message: String) {
        android.util.Log.i("LPDBridge", message)  // readable from the laptop with `adb logcat -s LPDBridge`
        val time = SimpleDateFormat("HH:mm:ss", Locale.ROOT).format(Date())
        main.post {
            logView.append("$time  $message\n")
            logScroll.post { logScroll.fullScroll(ScrollView.FOCUS_DOWN) }
        }
    }

    @Suppress("DEPRECATION")
    private fun wifiAddress(): String {
        val ip = (applicationContext.getSystemService(WIFI_SERVICE) as WifiManager).connectionInfo.ipAddress
        return if (ip == 0) "no WiFi" else "${ip and 0xff}.${ip shr 8 and 0xff}.${ip shr 16 and 0xff}.${ip shr 24 and 0xff}"
    }

    private fun buildLayout(): LinearLayout {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            setBackgroundColor(Color.rgb(28, 27, 25))
            setPadding(32, 32, 32, 32)
        }
        val left = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        statusView = TextView(this).apply {
            typeface = Typeface.MONOSPACE
            textSize = 18f
            setTextColor(Color.rgb(230, 227, 220))
        }
        logView = TextView(this).apply {
            typeface = Typeface.MONOSPACE
            textSize = 13f
            setTextColor(Color.rgb(140, 135, 125))
        }
        val camera = TextureView(this).apply { surfaceTextureListener = surfaceListener }
        left.addView(camera, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 3f).apply { bottomMargin = 16 })
        left.addView(statusView)
        logScroll = ScrollView(this).apply { addView(logView) }
        left.addView(logScroll,
            LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f).apply { topMargin = 16 })
        root.addView(left, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 2f))

        val right = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
        }
        val stop = Button(this).apply {
            text = "STOP\nremote takes over"
            textSize = 28f
            setTextColor(Color.WHITE)
            setBackgroundColor(Color.rgb(200, 40, 40))
            setOnClickListener { drone.stop() }
        }
        val land = Button(this).apply {
            text = "Land"
            textSize = 20f
            setOnClickListener { drone.land() }
        }
        right.addView(stop, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 3f))
        right.addView(land, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f).apply { topMargin = 24 })
        root.addView(right, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 1f).apply { leftMargin = 32 })
        return root
    }
}
