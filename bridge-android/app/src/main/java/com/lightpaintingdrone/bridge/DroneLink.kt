package com.lightpaintingdrone.bridge

import android.content.Context
import android.os.Handler
import android.os.Looper
import dji.common.error.DJIError
import dji.common.error.DJISDKError
import dji.common.flightcontroller.virtualstick.FlightControlData
import dji.common.flightcontroller.virtualstick.FlightCoordinateSystem
import dji.common.flightcontroller.virtualstick.RollPitchControlMode
import dji.common.flightcontroller.virtualstick.VerticalControlMode
import dji.common.flightcontroller.virtualstick.YawControlMode
import dji.sdk.base.BaseComponent
import dji.sdk.base.BaseProduct
import dji.sdk.flightcontroller.FlightController
import dji.sdk.products.Aircraft
import dji.sdk.sdkmanager.DJISDKInitEvent
import dji.sdk.sdkmanager.DJISDKManager
import kotlin.math.max
import kotlin.math.min
import kotlin.math.sqrt

/**
 * Everything that talks to the DJI SDK: registration, connection, Virtual Stick, take-off and landing.
 *
 * Safety rules live here, not on the laptop, so a bug on the laptop cannot break them:
 *  - commands are capped (MAX_* below),
 *  - the latest command is resent at 20 Hz, and after WATCHDOG_MS without a new one the speed
 *    becomes zero, so the drone hovers if WiFi drops or the laptop stops.
 */
class DroneLink(private val log: (String) -> Unit) {

    data class Status(
        val registered: Boolean = false,
        val product: String = "",
        val connected: Boolean = false,
        val virtualStick: Boolean = false,
        val flying: Boolean = false,
        val batteryPercent: Int = -1,
        val commandAgeMs: Long = -1,
        val lastError: String = "",
        val warnings: String = "",  // DJI's own diagnostics, e.g. why the motors will not start
        val controllerLinked: Boolean = false,
        val altitudeM: Float = Float.NaN,  // above the take-off point
        val speedMps: Float = Float.NaN,
        val headingDeg: Float = Float.NaN,  // 0-360, clockwise from north
        val satellites: Int = -1,
    )

    @Volatile var status = Status()
        private set

    private val main = Handler(Looper.getMainLooper())
    private var flightController: FlightController? = null

    // The command being flown: metres per second (right, forward, up) and degrees per second (yaw).
    @Volatile private var right = 0f
    @Volatile private var forward = 0f
    @Volatile private var up = 0f
    @Volatile private var yaw = 0f
    @Volatile private var lastCommandAt = 0L

    fun register(context: Context) {
        log("Registering the app with DJI...")
        DJISDKManager.getInstance().registerApp(context.applicationContext, object : DJISDKManager.SDKManagerCallback {
            override fun onRegister(error: DJIError?) {
                if (error == DJISDKError.REGISTRATION_SUCCESS) {
                    update { it.copy(registered = true, lastError = "") }
                    log("Registered. Connecting to the remote controller...")
                    DJISDKManager.getInstance().startConnectionToProduct()
                } else {
                    update { it.copy(lastError = "Registration failed: ${error?.description}") }
                    log("Registration failed: ${error?.description}")
                }
            }
            override fun onProductDisconnect() {
                flightController = null
                update { Status(registered = it.registered, lastError = it.lastError) }
                log("Drone disconnected.")
            }
            override fun onProductConnect(product: BaseProduct?) = bind(product)
            override fun onProductChanged(product: BaseProduct?) = bind(product)
            override fun onComponentChange(key: BaseProduct.ComponentKey?, old: BaseComponent?, new: BaseComponent?) {
                bind(DJISDKManager.getInstance().product)
            }
            override fun onInitProcess(event: DJISDKInitEvent?, totalProcess: Int) {}
            override fun onDatabaseDownloadProgress(current: Long, total: Long) {}
        })
        main.post(resendLoop)
    }

    private fun bind(product: BaseProduct?) {
        val aircraft = product as? Aircraft
        val fc = aircraft?.flightController
        flightController = fc
        val name = product?.model?.displayName ?: ""
        val controller = aircraft?.remoteController?.isConnected == true
        update { it.copy(connected = fc != null, product = name, controllerLinked = controller) }
        if (fc == null) return
        log("Connected: $name")
        product?.setDiagnosticsInformationCallback { list ->
            val text = list.joinToString(" | ") { d ->
                d.reason + (d.solution?.takeIf { it.isNotBlank() }?.let { " ($it)" } ?: "")
            }
            if (text != status.warnings) {
                update { it.copy(warnings = text) }
                log(if (text.isEmpty()) "DJI warnings cleared." else "DJI warning: $text")
            }
        }
        fc.setStateCallback { state ->
            val speed = sqrt(state.velocityX * state.velocityX + state.velocityY * state.velocityY + state.velocityZ * state.velocityZ)
            val heading = state.attitude?.yaw?.let { ((it + 360.0) % 360.0).toFloat() } ?: Float.NaN
            update {
                it.copy(
                    flying = state.isFlying,
                    altitudeM = state.aircraftLocation?.altitude ?: Float.NaN,
                    speedMps = speed,
                    headingDeg = heading,
                    satellites = state.satelliteCount,
                )
            }
        }
        aircraft.battery?.setStateCallback { battery ->
            update { it.copy(batteryPercent = battery.chargeRemainingInPercent) }
        }
    }

    /** Virtual Stick on: our code steers. Off: the remote controller steers again. */
    fun setVirtualStick(enabled: Boolean) {
        val fc = flightController ?: return log("No drone connected.")
        if (enabled) {
            fc.setRollPitchControlMode(RollPitchControlMode.VELOCITY)
            fc.setYawControlMode(YawControlMode.ANGULAR_VELOCITY)
            fc.setVerticalControlMode(VerticalControlMode.VELOCITY)
            fc.setRollPitchCoordinateSystem(FlightCoordinateSystem.BODY)
        }
        zero()
        fc.setVirtualStickModeEnabled(enabled) { error ->
            if (error == null) {
                update { it.copy(virtualStick = enabled, lastError = "") }
                log(if (enabled) "Virtual Stick ON: the laptop steers." else "Virtual Stick OFF: the remote steers.")
            } else {
                update { it.copy(lastError = "Virtual Stick: ${error.description}") }
                log("Virtual Stick failed: ${error.description}")
            }
        }
    }

    /** A new speed command from the laptop. Capped here, whatever the laptop sends. */
    fun command(rightMps: Float, forwardMps: Float, upMps: Float, yawDegPerS: Float) {
        right = rightMps.clamp(MAX_HORIZONTAL_MPS)
        forward = forwardMps.clamp(MAX_HORIZONTAL_MPS)
        up = upMps.clamp(MAX_VERTICAL_MPS)
        yaw = yawDegPerS.clamp(MAX_YAW_DEG_PER_S)
        lastCommandAt = System.currentTimeMillis()
    }

    fun takeOff() = flightController?.startTakeoff { e -> log(e?.let { "Take-off failed: ${it.description}" } ?: "Taking off.") }
        ?: log("No drone connected.")

    fun land() = flightController?.startLanding { e -> log(e?.let { "Landing failed: ${it.description}" } ?: "Landing.") }
        ?: log("No drone connected.")

    /**
     * Ground test: start the motors at idle (no take-off) and switch them off after [MOTOR_TEST_MS].
     * Refused while flying: switching motors off in the air would drop the drone.
     */
    fun motorTest() {
        val fc = flightController ?: return log("No drone connected.")
        if (status.flying) return log("Refused: motor test only on the ground.")
        fc.turnOnMotors { error ->
            if (error != null) return@turnOnMotors log("Motors on failed: ${error.description}")
            log("Motors on (idle). Off again in ${MOTOR_TEST_MS / 1000} s.")
            main.postDelayed({ motorsOff() }, MOTOR_TEST_MS)
        }
    }

    fun motorsOff() {
        val fc = flightController ?: return
        if (status.flying) return log("Refused: motors cannot be switched off in flight.")
        fc.turnOffMotors { error -> log(error?.let { "Motors off failed: ${it.description}" } ?: "Motors off.") }
    }

    /** Emergency: zero speed and hand control back to the remote controller. */
    fun stop() {
        zero()
        setVirtualStick(false)
    }

    private fun zero() {
        right = 0f; forward = 0f; up = 0f; yaw = 0f
    }

    // Resends the current command at 20 Hz while Virtual Stick is on; the watchdog zeroes stale ones.
    private val resendLoop = object : Runnable {
        override fun run() {
            val age = if (lastCommandAt == 0L) -1 else System.currentTimeMillis() - lastCommandAt
            if (age > WATCHDOG_MS) zero()
            update { it.copy(commandAgeMs = age) }
            val fc = flightController
            if (fc != null && status.virtualStick) {
                // DJI SDK 4.x quirk: in VELOCITY + BODY mode, "pitch" moves the aircraft sideways and
                // "roll" moves it forward. Verify with a tiny command in the first test flight.
                fc.sendVirtualStickFlightControlData(FlightControlData(right, forward, yaw, up), null)
            }
            main.postDelayed(this, RESEND_MS)
        }
    }

    private fun update(change: (Status) -> Status) {
        status = change(status)
    }

    private fun Float.clamp(limit: Float) = max(-limit, min(limit, this))

    companion object {
        const val RESEND_MS = 50L          // 20 Hz, inside DJI's recommended 5-25 Hz
        const val WATCHDOG_MS = 300L       // no command for 0.3 s means hover
        const val MAX_HORIZONTAL_MPS = 1.0f
        const val MAX_VERTICAL_MPS = 0.5f
        const val MAX_YAW_DEG_PER_S = 30f
        const val MOTOR_TEST_MS = 3000L
    }
}
