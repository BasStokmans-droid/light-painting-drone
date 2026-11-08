package com.lightpaintingdrone.bridge

import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetSocketAddress
import java.net.SocketAddress
import java.util.Locale

/**
 * Text commands from the laptop over UDP, one per packet:
 *   ping                          -> replies with status
 *   v <right> <forward> <up> <yaw> -> speed command (m/s, m/s, m/s, deg/s)
 *   vs on | vs off                -> Virtual Stick on or off
 *   motortest                     -> on the ground only: motors at idle for 3 s, then off
 *   motorsoff                     -> on the ground only: motors off now
 *   takeoff | land | stop
 * Status goes back to whoever sent the last command, as one line of JSON, 5 times per second.
 */
class UdpServer(private val drone: DroneLink, private val log: (String) -> Unit) {

    private val socket = DatagramSocket(null).apply {
        reuseAddress = true
        bind(InetSocketAddress(PORT))
    }
    @Volatile private var client: SocketAddress? = null
    @Volatile private var running = true
    @Volatile var lastPacketAt = 0L
        private set

    fun start() {
        Thread({ receiveLoop() }, "udp-receive").start()
        Thread({ statusLoop() }, "udp-status").start()
    }

    fun close() {
        running = false
        socket.close()
    }

    private fun receiveLoop() {
        val buffer = ByteArray(256)
        while (running) {
            val packet = DatagramPacket(buffer, buffer.size)
            try {
                socket.receive(packet)
            } catch (e: Exception) {
                if (running) log("UDP error: ${e.message}")
                continue
            }
            if (client != packet.socketAddress) log("Laptop connected: ${packet.socketAddress}")
            client = packet.socketAddress
            lastPacketAt = System.currentTimeMillis()
            handle(String(packet.data, 0, packet.length).trim())
        }
    }

    private fun handle(text: String) {
        val parts = text.lowercase(Locale.ROOT).split(" ").filter { it.isNotEmpty() }
        when (parts.firstOrNull()) {
            "ping" -> sendStatus()
            "v" -> {
                val n = parts.drop(1).mapNotNull { it.toFloatOrNull() }
                if (n.size == 4) drone.command(n[0], n[1], n[2], n[3]) else log("Bad command: $text")
            }
            "vs" -> drone.setVirtualStick(parts.getOrNull(1) == "on")
            "motortest" -> drone.motorTest()
            "motorsoff" -> drone.motorsOff()
            "takeoff" -> drone.takeOff()
            "land" -> drone.land()
            "stop" -> drone.stop()
            else -> log("Unknown command: $text")
        }
    }

    private fun statusLoop() {
        while (running) {
            sendStatus()
            Thread.sleep(200)
        }
    }

    private fun sendStatus() {
        val to = client ?: return
        val s = drone.status
        val json = """{"registered":${s.registered},"product":"${s.product}","connected":${s.connected},""" +
            """"virtual_stick":${s.virtualStick},"flying":${s.flying},"battery":${s.batteryPercent},""" +
            """"command_age_ms":${s.commandAgeMs},"error":"${s.lastError.replace("\"", "'")}",""" +
            """"warnings":"${s.warnings.replace("\"", "'")}"}"""
        val bytes = json.toByteArray()
        try {
            socket.send(DatagramPacket(bytes, bytes.size, to))
        } catch (_: Exception) {
        }
    }

    companion object {
        const val PORT = 9750
    }
}
