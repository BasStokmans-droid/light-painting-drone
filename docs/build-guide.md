# Build guide

From loose parts to a drone that draws in the air, in the order it was built here. Every step ends with a check, so a
problem shows up where it starts. Why things are the way they are is in the [project report](project-report.md).

> **Safety.** This flies a real drone indoors. Stand next to it with the remote in your hands, keep people and pets
> out of the space, and keep everybody out of the sensors' view: a sensor that sees nothing cannot steer. This project
> had one crash, and that was the cause. Know how to take over before you need it: **Space** gives the drone back to
> the remote.

## 1. What you need

| Part | Used here | What for |
|---|---|---|
| Drone | DJI Mini 2, with its remote | Needs a model that DJI Mobile SDK 4.18 can steer |
| Android tablet or phone | Samsung Galaxy Tab S7 FE | Runs the bridge app, plugged into the remote |
| Microcontroller | ESP32-C3 SuperMini | Switches the light and blinks the marker |
| LED strip | SK6812 RGBW, 8 LEDs | The light that draws |
| Infrared LED | From a TV remote, in a ping-pong ball | The marker the sensors follow |
| Resistors | 330 Ω for the strip, 100 Ω for the marker | Protect the data line and the LED |
| Capacitor | Across the strip's 5 V supply | Catches the strip's current peaks |
| Two sensors | Oculus Rift CV1 sensors | See only infrared: they tell where the drone is |
| Computer | Windows 11 PC with **two separate USB 3 controllers** | One sensor per controller, see step 4 |
| Lamp | Low on the floor, aimed under the drone | The drone's own camera needs to see the floor |
| WiFi | 2.4 GHz | The ESP32-C3 has no 5 GHz |

Software: Visual Studio 2022 Build Tools with C++, CMake 3.25 or newer, the Arduino IDE, Android Studio, and Node.js
for the viewer.

## 2. The light and the marker

![Breadboard wiring of the light and the marker](hardware/breadboard-ledstrip.svg)

- **Strip:** GPIO 10 → 330 Ω → DIN of the strip.
- **Marker:** GPIO 2 → 100 Ω → long leg of the infrared LED; short leg → GND. The LED goes inside the ping-pong ball,
  so it glows in every direction.
- **Ground:** the ESP and the strip share one ground. Without it nothing works, or worse, it works now and then.

Then the firmware, in [`firmware/esp32-light/`](../firmware/esp32-light/esp32-light.ino):

1. Copy `secrets.h.example` to `secrets.h` and fill in your WiFi. That file stays out of git.
2. In the Arduino IDE, install the ESP32 boards and the *Adafruit NeoPixel* library, and upload the sketch.
3. The strip blinks red while it connects and turns green when it has. The serial monitor shows its address.

**Check:** open that address in a browser on the same network, pick a colour, and the strip follows. A phone camera may
show the marker as a faint glow; the sensors in step 4 will show it clearly.

| Problem | Cause here |
|---|---|
| Strip stays dark on power alone | These LEDs only light up when they are told to |
| First LED right, the rest wrong | The 3.3 V signal is weak for a strip on 5 V; a slightly lower strip voltage helped |
| Dead on the battery, fine on USB | No shared ground: badly soldered pins |
| ESP restarts over and over | No program on it yet: hold its boot button while uploading |

Mount the strip so it shines forward, out of the drone's nose, and the ball where both sensors can see it.

## 3. The engine

From the root of the repository:

```bash
cmake --preset windows-msvc
cmake --build --preset release
build\windows-msvc\bin\Release\lpd_core_tests.exe
build\windows-msvc\bin\Release\lpd_tracking_tests.exe
```

**Check:** both test programs end with `PASSED`. Then fly a fox without a drone, and look at it in the viewer:

```bash
build\windows-msvc\bin\Release\lpd_sim.exe --show fox
cd viewer
npm install
npm run dev
```

![The simulated fox in the viewer](pictures/viewer-simulated-fox.png)

*Simulation. The dashed line is the plan, the glowing line is where the simulated drone went.*

With `--esp <address of the light>`, the simulated flight also drives the real light.

## 4. The sensors

To Windows, a Rift sensor is not a webcam. It needs another driver, and its own program to read it.

1. Plug each sensor into a USB 3 port on **its own USB controller**. Two on one controller do not fit: one picture
   freezes.
2. With [Zadig](https://zadig.akeo.ie), give *CV1 External Camera* the **libusbK** driver. WinUSB opens the sensor but
   its pictures never arrive. Check twice that the right device is selected. The Oculus software cannot use the sensor
   until you undo this in Device Manager.
3. Get libusb and build the programs, as described in
   [the sensor notes](../experiments/rift-sensor/README.md#how-to-build).
4. Run `build\rift-sensor\Release\rift_probe.exe`. It lists the sensors with their serial numbers.
5. Run `build\rift-sensor\Release\rift_view.exe` with both serial numbers.

Put one sensor in front of the drone and one at its side, both looking at the space you will fly in. Fix them well:
every measurement counts on them staying where they are.

**Check:** hold the marker in front of both sensors. Each gets a circle around the marker, and it stays there when you
walk around with it.

The tracker looks for `QQ` in the front sensor's serial number and `EE` in the side one's. Yours are different, so pass
yours with `--rift-front` and `--rift-side`.

## 5. The bridge app

1. Make an app key at [developer.dji.com](https://developer.dji.com), for the package `com.lightpaintingdrone.bridge`.
2. Put `DJI_API_KEY=your-key` in `bridge-android/secrets.properties`. That file stays out of git.
3. Fill in the address of your light in `LightLink.kt` (`DEFAULT_HOST`), for the colour wheel in the app.
4. Open `bridge-android/` in Android Studio, build it, and install it on the tablet.
5. Plug the tablet into the remote, and switch on the remote and the drone.

**Check**, with the drone on the floor (Python 3 needed):

```bash
python tools/bridge_test.py <address of the tablet> status
```

It should say that the drone is connected. The app has its own safety rules, whatever the laptop says: at most 1 m/s
sideways and 0.5 m/s up or down, and standing still when no command arrives for 0.3 s.

Give the tablet and the light a fixed address in your router. Here they once got new ones, and every command went to
nobody while everything looked fine.

## 6. Practise without the drone

The real tracker can fly a simulated drone in a copy of a room:

```bash
build\windows-msvc\bin\Release\lpd_room_sim.exe
build\windows-msvc\bin\Release\lpd_tracker.exe --rift 9770 --bridge 127.0.0.1 --on-site --path paths\square.txt
```

Start each in its own window. All keys work as in a real flight, so this is the place to learn them. While
`npm run dev` runs in `viewer/`, its page `/live.html` shows the room live.

## 7. The first real flight

Lamp on the floor, room lights on: the drone's own camera needs light to fly the speed it is asked.

Start the sensors, then the tracker, each in its own window:

```bash
build\rift-sensor\Release\rift_view.exe --send 9770 <front serial> <side serial>
build\windows-msvc\bin\Release\lpd_tracker.exe --rift 9770 --bridge <tablet> --on-site --esp <light> --path paths\square.txt --fill
```

1. **Mark the space** (once, as long as the sensors stay put). Motors off, drone in your hand. Hold it in each corner
   and press **K**: the four low corners first, then the four high ones. The screen says which one is next, and **L**
   takes the last one back. Stay some distance from the real walls.
2. **Take off** with the remote, and hover in the middle.
3. **H** sets home. **Space** gives control to the code. **Space** again takes it back.
4. **C** calibrates: the drone makes small moves around home while both sensors measure them. The screen turns green, or
   says why it was refused. If refused, try again.
5. It now holds home by itself. **V** flies an upright circle, **O** a flat one.
6. **P** flies the drawing. It first looks for the spot with the most room, and says so if it does not fit.
   **X** stops, and **R** goes on where it stopped.
7. **Space**, and land with the remote.

If the drone's nose points at the side sensor, use **N** instead of **C**: once before **Space**, to say so, and again
to calibrate. That way has its own marked space, calibration and `--path-side`.

The code gives the drone back by itself when a sensor sees nothing for 5 seconds, when the tablet stops answering, or
when you take over with the remote.

**Check:** every flight writes a log next to where you started the tracker. `lpd_flight_fit <log>` reads from it how
quickly your drone answers.

## 8. Your own drawing

A drawing is a text file, one point per line: time, place in metres from home, and colour from there on.

```
# time_s right_m forward_m up_m red green blue white
0.00  0.00 0.00 0.00   0 0 0 0
4.00  0.40 0.00 0.00   0 0 255 0
8.00  0.40 0.00 0.40   0 0 0 0
```

- `lpd_word_path HELLO > paths/hello.txt` writes a word.
- `lpd_shape_path sea > paths/sea.txt` writes one of the built-in shapes; `shape_path_main.cpp` shows how they are made.

What worked best in the air: large round lines, one colour per thing, room between the lines, and at most 15 cm/s.
Small details disappear, because the drone is a few centimetres off its line.

## 9. The photo

One long exposure of the whole drawing, on a tripod, next to the sensor the nose points at. The light only shines
forward, so that is the side to look from.
