package com.lightpaintingdrone.bridge

import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress

/**
 * Sends colours to the ESP32 light as UDP text "r g b w" (port 4210).
 * A drag on the colour wheel produces many colours: only the newest is sent, at most 20 times per second.
 * UDP can lose a packet and the light sends no reply, so each final colour is sent once more shortly after.
 */
class LightLink(private val host: String, private val log: (String) -> Unit) {

    @Volatile private var wanted: String? = null
    @Volatile private var running = false

    fun start() {
        running = true
        Thread({ sendLoop() }, "light-send").start()
    }

    fun close() {
        running = false
    }

    fun set(red: Int, green: Int, blue: Int, white: Int = 0) {
        wanted = "$red $green $blue $white"
    }

    fun off() = set(0, 0, 0)

    private fun sendLoop() {
        try {
            DatagramSocket().use { socket ->
                val address = InetAddress.getByName(host)
                var sent: String? = null
                var repeatAt = 0L
                var failing = false
                while (running) {
                    val colour = wanted
                    val now = System.currentTimeMillis()
                    val isNew = colour != null && colour != sent
                    if (isNew || (repeatAt != 0L && now >= repeatAt)) {
                        repeatAt = if (isNew) now + REPEAT_AFTER_MS else 0L
                        sent = colour
                        val bytes = colour!!.toByteArray()
                        try {
                            socket.send(DatagramPacket(bytes, bytes.size, address, PORT))
                            failing = false
                        } catch (e: Exception) {
                            if (!failing) log("Light: could not send (${e.message})")
                            failing = true
                        }
                    }
                    Thread.sleep(SEND_INTERVAL_MS)
                }
            }
        } catch (e: Exception) {
            log("Light link stopped: ${e.message}")
        }
    }

    companion object {
        const val DEFAULT_HOST = "192.168.1.223"
        const val PORT = 4210
        const val SEND_INTERVAL_MS = 50L
        const val REPEAT_AFTER_MS = 250L
    }
}
