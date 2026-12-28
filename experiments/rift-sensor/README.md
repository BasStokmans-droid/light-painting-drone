# Experiment: an Oculus Rift sensor as an infrared tracking camera

**Status:** it worked. Since December 2026 every flight is steered by two of these sensors, with a blinking infrared marker
on the drone. The programs still live in this folder; the notes below are the log of how it got there.

It started as a test, kept apart from the tracker: its own branch (`experiment/rift-sensor`, from `main`) and its own
folder. `engine/` does not depend on it: `rift_view` tells the tracker over UDP where the marker is.

## Why try it

The webcams can only find the drone while the painting LED is on, and in a dim room they confuse it with its
reflection and with lamps. Motion-capture systems avoid that with infrared: markers that only infrared cameras see,
in a picture where everything else is black. The Rift CV1 sensors are such cameras, and they are already here.

## What the sensor is

Found on this PC (Device Manager, read only, 2026-11-19):

| | |
|---|---|
| Name | Rift Sensor |
| USB IDs | vendor `0x2833` (Oculus), product `0x0211` (CV1 sensor) |
| Driver | Oculus VR's own, service `OCUSBVID`, version 1.0.20.0 |
| USB class | `0xFF`, vendor-specific (not the webcam class), so Windows' camera driver doesn't pick it up and OpenCV can't open it |

From the open-source driver (see Sources), not yet checked on this sensor:

- **Picture:** 1280 x 960, 8-bit grey, about 52 frames a second (frame interval 192000 x 100 ns = 19.2 ms).
- **Image sensor:** an onsemi AR0134, which has a global shutter: the whole picture is exposed at once, so a moving
  marker doesn't smear or bend.
- **Filter:** blocks visible light, made for the Rift's own infrared LEDs (around 850 nm).
- **USB:** a UVC-style stream on interface 1 (interface 0 is control), alternate setting 2, isochronous transfers of
  3072 bytes per packet. The stream is started with the standard UVC probe and commit requests.
- **Setup:** after the stream starts, the open driver writes the AR0134's registers through the USB bridge chip
  (an ESP770U, reached with UVC extension-unit requests that pass I2C writes through). Among them: a very short
  exposure (26 lines, about 1 ms), so only bright LEDs show up.
- **Sync:** the last setup step switches the AR0134 to "external trigger": it only exposes when the headset's radio
  tells it to. **We don't have that radio signal, so that step has to be left out**, or the sensor would wait
  forever. Whether it then runs freely is the first thing to find out.

## Plan

Each step is tried and written down here before the next one.

1. **Swap the driver (by hand: it changes a system driver).** With Zadig, give the Rift Sensor the
   libusbK driver instead of Oculus's (WinUSB was tried first; its isochronous transfers fail, see the log). Reversible: Device Manager, roll back or uninstall the device, and the
   Oculus driver comes back. While WinUSB is on it, the Oculus software can't use that sensor.
2. **A small separate program, `rift_capture`,** in this folder, using libusb (1.0.27 or newer, for isochronous
   transfers through WinUSB): find the sensor, claim the interfaces, probe/commit, start the stream, show the
   picture in an OpenCV window. First without any register writes, to see what it does by itself.
3. **The AR0134 setup without the external trigger:** exposure and gain from the open driver, but free-running.
4. **The light:** an infrared LED (from a TV remote, probably 940 nm) inside a ping-pong ball, so it shines in every
   direction and shows as one round, even blob. Check how bright it is at 1, 2 and 3 m. 940 nm may come through the
   850 nm filter weaker; that is measured, not guessed.
5. **Only if all that works:** a separate branch that lets the tracker use this camera.

## Risks

- **Isochronous USB on Windows:** works through WinUSB only since libusb 1.0.27; untried here.
- **Register writes:** wrong values could leave the sensor in an odd state until it is unplugged. Only values from
  the open driver are used, and every write is logged.
- **The trigger:** the sensor might not stream at all without the headset's sync signal.
- **USB 3:** the sensor needs a USB 3 port (USB 2 works only in a reduced mode).
- **Time:** this is days of work, not hours.

## Log

### 2026-11-19

- Sensor found on the PC: vendor-specific class, Oculus driver, so not a webcam to Windows.
- Read the open driver's code: picture format, USB stream setup, sensor setup and the trigger step (above).
- Nothing written to the sensor yet; no driver changed.
- Downloaded libusb 1.0.30 (`libusb-1.0.30.7z`, 7,484,182 bytes) from the official GitHub release. Its signature
  checked out: signed by Tormod Volden (libusb's release manager) with subkey `9C7E A949 ... AA06 3907 9EFB 61B9` of
  the key the release note names (`C681 8737 9B23 DE9E FC46 651E 2C80 FF56 C683 0A0E`), from libusb's own KEYS file.
  Unpacked into `third_party/`, which stays out of git.
- `rift_probe` (only reads the descriptors, never opens the device) confirms the layout of the open driver:

  ```
  Device 2833:0211 on bus 1, port 3, speed super (USB 3)
    interface 0, alternate setting 0: class 0xff, subclass 0x01, 1 endpoints
      endpoint 0x83 (in), interrupt, max packet 32 bytes
    interface 1, alternate setting 0: class 0xff, subclass 0x02, 0 endpoints
    interface 1, alternate setting 1: class 0xff, subclass 0x02, 1 endpoints
      endpoint 0x81 (in), isochronous, max packet 1024 bytes
    interface 1, alternate setting 2: class 0xff, subclass 0x02, 1 endpoints
      endpoint 0x81 (in), isochronous, max packet 1024 bytes
  ```

  Interface 0 is the control side (subclass 1, like a webcam's video control), interface 1 the picture stream
  (subclass 2, video streaming). 1024 bytes per packet at USB 3 speed; the open driver asks for 3072, which fits
  USB 3's bursts of up to three packets.

### 2026-11-19, later: WinUSB on the sensor, first stream attempt

- Zadig (2.9.788) put WinUSB on "CV1 External Camera (Interface 0)", USB ID 2833 0211; there was no separate
  interface 1 entry. Windows now lists it under USB devices with service WinUSB (installed by libwdi).
  (Zadig was first pointed at the wrong device by accident: an interface of the G502 mouse that had no driver.)
- `rift_capture --open-only`: opening the sensor and claiming both interfaces works.
- The UVC stream setup works. Asked for frame 4 at 19.2 ms with 3072-byte payloads; the sensor answered with frame 4
  (1280 x 960, 1,228,800 bytes), **20 ms per frame (50 a second)** and 8192-byte payloads.
- **The picture stream fails.** Every isochronous transfer comes back from Windows with error 87, "The parameter is
  incorrect": 8 at once, and also one at a time. libusb retries each one with "continue stream" off; that fails too.
  This matches a known problem with WinUSB isochronous transfers (libusb issue #1099), where the fix was the
  libusbK driver instead of WinUSB. libusb can use libusbK too. Next: put libusbK on the sensor with Zadig.
- Nothing has been written to the image sensor chip yet.

### 2026-11-19, later still: libusbK, and the first pictures

- Zadig put libusbK (v3.1.0.0) on the sensor instead of WinUSB. Windows lists it under "libusbk devices".
- `rift_capture --seconds 3`: **88 complete frames in 3 s (29 a second), 8 short frames, no errors**, 1280 x 960,
  8-bit grey. 29 is less than the 50 the sensor offered; not looked into yet.
- The pictures are nearly black (brightness 17 to about 138, average 20 out of 255): the filter keeps out visible
  light. With the contrast stretched, the only bright thing is daylight through a window (sunlight has a lot of
  infrared). Saved as `pictures/2026-11-19-first-frame-stretched.png`.
- Still nothing written to the image sensor chip: this is how it runs by itself, without the headset's sync.

![First frame, contrast stretched](pictures/2026-11-19-first-frame-stretched.png)

### 2026-11-19: the TV remote test

`rift_capture --seconds 40 --watch` printed the brightest spot twice a second while Bas pointed a TV remote at the
sensor from different distances (full output: `pictures/2026-11-19-remote-test.txt`).

- 0 to 22 s: a fixed spot at full brightness near (910, 30), creeping right by about one pixel every few seconds:
  most likely daylight. Gone after the sensor was moved around 22 to 25 s.
- 27 to 32 s: flashes at full brightness (255) around (600 to 655, 440), 1,000 to 2,400 pixels big, alternating
  with frames where it is gone: the remote close up. A remote sends quick pulses, not a steady light.
- 36.5 s: brightness 150, 3 pixels; 38 s: full brightness, 8 pixels, around (640, 545 to 570): the remote further
  away. The exact distances still have to be matched to these times.
- The rest of the picture stayed at about 57 out of 255. 1,786 complete frames in 40 s (45 a second), no errors.
- Conclusion so far: the sensor sees a TV remote's LED (most likely 940 nm) clearly, and at a distance it stays at
  full brightness, only smaller. A steady LED (not pulsed like a remote) in a ping-pong ball is the next test.

### 2026-11-19: the second sensor

- A second CV1 sensor, same name ("CV1 External Camera (Interface 0)"): the two are told apart by serial number,
  `WMTD305C4000QQ` (the first) and `WMTD305C4000EE` (the second). Windows gave the second one libusbK by itself,
  because Zadig had set it up for this type of device; no second Zadig run was needed.
- The second one was first on a USB 2 port (high speed). Moved to another USB 3 port: now each sensor is on its own
  bus (bus 1 and bus 2), so on separate USB controllers.
- `rift_usb.hpp` (shared by both programs) finds sensors by serial; `rift_probe` shows the serial, and
  `rift_capture --serial S` picks one.
- Both at the same time, two processes, 5 s: **182 and 181 complete frames (36 a second each), no errors.**

### 2026-11-19: live view of both sensors

- The streaming code moved out of `rift_capture` into `rift_stream.hpp/.cpp` (`SensorStream`), so the live
  viewer uses the same code instead of a copy.
- `rift_view`: one window, both sensors side by side at half size, drawn with plain Windows GDI (no OpenCV). Space
  cycles the boost (x1, x4, x16) to make the dark picture visible; a red circle marks the brightest spot when it is
  200 or more.
- Bas pointed the TV remote at each sensor: **the red circle follows the remote on both.**
- The left sensor also sees something else in the room that is bright in infrared, and the circle stays on that
  instead of the remote. Not looked into yet: the brightest spot alone is not enough when the room has another
  infrared source. A fix like the webcams' "empty room" (lamps are what was already bright) would fit here too.

### 2026-11-19: other infrared sources, and the marker

- Pointed at an ordinary light bulb, the sensor tracked that too. That is right, not a fault: an incandescent or
  halogen bulb gives off mostly infrared. The sensor already sees only infrared; the job is to recognise *our*
  light among other infrared sources. Plan, in order of strength:
  1. A blink code (how Oculus tells its LEDs apart): the ESP blinks the marker in a fixed rhythm that a lamp or the
     sun doesn't have, and the tracker only accepts the spot with that rhythm.
  2. What was already bright in the empty room doesn't count (as for the webcams).
  3. A short exposure (the Rift uses about 1 ms): then only a light pointing straight at the sensor stays bright.
  4. Room light from LED lamps, which give off almost no infrared, and curtains against the sun.
- Firmware for the marker (`firmware/esp32-light`, on this experiment branch): an infrared LED on GPIO 2 through a
  100 ohm resistor. UDP `ir on`, `ir off` and `ir beacon`; beacon is the default: on for 200 ms, off for 50 ms.
  **Not compiled or tried yet:** no Arduino tools on this PC were found; it is uploaded the same way as before.

### 2026-11-30: the ping-pong ball test, and GPIO 2

- The TV remote held behind a ping-pong ball: the whole ball glows, also when the remote points away from the sensor.
  The red circle in the live view did not stay on it: the ball spreads the light, so no single pixel reaches 200
  any more. The diffuser works; the viewer's "one bright pixel" rule doesn't fit a glowing ball. Next: look for
  round patches above a lower threshold instead.
- The infrared LED is wired to GPIO 2, not 4; the firmware follows. GPIO 2 is one of the ESP32-C3's start-up
  (strapping) pins. If the ESP won't start or won't take an upload with the LED attached, move it back to GPIO 4.

### 2026-12-02: the marker on the ESP, found by its rhythm, then followed

- The firmware is on the ESP (uploaded with the Arduino IDE); the ball glows in the live view on the sensor.
- `beacon_finder`: cuts each picture into 8 x 8 blocks and measures, over the last 1.5 s, how strongly each block
  swings at 4 Hz (the blink) against 2 and 6 Hz (movement, noise). A first version with a 1 s window missed the
  marker in some searches: the blink's strong overtones at 8 and 12 Hz leaked into the 6 Hz check. 1.5 s fixed it.
- **On the sensor:** the finder found the ball while it was held still, and lost it as soon as it moved. That is
  how it is built: it needs the spot to stay in the same blocks for 1.5 s.
- `marker_tracker`: once found, it follows the marker picture by picture, as the Oculus does: predict where it
  will be (last position plus speed), look only in a circle around that, take the bright spot nearest to the
  prediction. It knows when the next blink is due (every 250 ms) and doesn't look during it, so another bright
  spot can't take over then. It drops a spot that is unseen for over 0.25 s, or that never goes dark for 0.75 s
  (a lamp).
- `beacon_check` tries all of this on made-up pictures (bright bulb, moving non-blinking spot, dim and far
  markers, circles at about 800 px/s). Two failures on the way, both fixed: the search circle didn't grow when the
  marker started moving during a blink, and the follower jumped to another spot during a blink. One change to the
  test itself, said here so it's clear: the made-up marker first went from standing still to 800 px/s in no time,
  exactly during a blink. No drone can do that; it now speeds up over 1 s. All cases pass.
- **On the sensor:** the follower followed the ball at first, lost it when it moved around, then jumped to some
  other spot and stayed stuck there.

### 2026-12-02, later: why it got stuck, and recording

- The bug: during an expected blink the follower didn't look, and counted that as a blink. So "never goes dark,
  drop it" could never happen once the timing was known: a wrong spot was kept forever. The checks didn't catch
  it, because no case ever made it hold on to a steady spot.
- Fixed: during an expected blink it now looks at the marker's own spot (15 px) and checks it really went dark.
  Bright through 3 expected blinks: a lamp, dropped, and the finder skips that place for 5 s. A newly found spot
  only counts as **confirmed** after 2 real blinks at the right moments (yellow in the live view until then).
  When the marker vanishes for less than a blink lasts, it is treated as a blink, not searched for further away.
- New check, the lamp trap: the marker is hidden for 0.5 s with a steady lamp 30 px away. On the way it failed
  twice (the follower then rejected the real marker over and over, because its blink check looked in a 30 px
  circle and saw the lamp). Now: it lets go of the lamp after 0.73 s and ends up confirmed on the marker. All
  10 checks pass.
- Recording: the C key in the live view saves the raw sensor pictures (`*.rec`, not in git); `rift_replay` plays
  them through the same tracker and prints what it did with every picture. So the next loss on the real sensor
  can be looked at picture by picture instead of guessed.

### 2026-12-02, evening: one sensor froze, it was the USB ports

- With both sensors in the live view, one picture stayed frozen. A 20 s recording (`--record`) showed it: sensor
  QQ 808 pictures, sensor EE 2. Played back, QQ's recording went well (552 pictures seen, confirmed; once a spot
  was rejected).
- First guess, a stream that stops after USB errors: the code did not send a transfer out again after an error.
  Fixed (it now does, and starts the frame over), but it was not the cause: still 2 pictures.
- Measured once a second per sensor: the frozen one kept receiving about 50 pictures a second, **every one
  incomplete**, with no USB errors. Whichever sensor started first broke, the other worked; each alone was fine.
  Fewer transfers (8, 4) didn't help.
- Cause: both sensors were on the same USB controller (the PC has two). Each sends about 60 MB/s on a fixed
  schedule; the second one took the first one's room. One sensor moved back to a port on the other controller:
  EE 46 and QQ 45 complete pictures a second, both at once.
- Lesson: the two sensors must be on different USB controllers. The live view now shows USB errors per sensor and
  prints pictures, incomplete pictures and errors once a second; `--quit N` closes it by itself (force-closing it
  left both sensors refusing to start for a moment).

### 2026-12-03: more patience with a confirmed marker

- In the flights of 2026-12-03 the front sensor's marker was most likely lost in rift_view itself several times, for 1
  to 5 s (the tracker's log can't tell for sure).
  The cause is not proven (nothing logged why), but it fits the lamp rule: bright through 3 expected blinks, so
  dropped and its place skipped for 5 s. A blink can be missed for other reasons, like a lost picture or the
  drone's own infrared next to the marker.
- Changed: a **confirmed** marker may miss 12 blinks in a row (3 s) instead of 3. A spot found again away from
  where it should be loses its confirmation and has to prove it blinks again, so a lamp it slides onto still gets
  only 3. New checks: a marker missing 2, 4 or 8 of every few blinks is kept (the old rule dropped it at 4); one
  that stops blinking for good is still dropped, 2.8 s later. The lamp trap still passes (0.73 s on the lamp).
  Checks only, not tried on the sensors yet.
- Not done: blinking faster. The sensors take about 46 pictures a second; a light blinking faster than that looks
  steadily on to them, and the blink is what tells the marker apart.
- The live view now prints, once a second per sensor, how often the marker was lost and how often as a lamp.

### The marker, to build

- The infrared LED from a TV remote (most likely 940 nm). Long leg is plus.
- GPIO 2 -> 100 ohm resistor -> LED long leg; LED short leg -> GND. At 3.3 V that is about (3.3 - 1.3) / 100 = 20 mA,
  within what an ESP32-C3 pin can drive.
- Inside a ping-pong ball as a diffuser, so it shines in every direction and shows as one round, even spot. A ball
  weighs about 2.7 g.

## How to build

libusb is not in git. To get it: download `libusb-1.0.30.7z` from <https://github.com/libusb/libusb/releases/tag/v1.0.30>,
check its signature (`gpg --verify`, with the keys from libusb's `KEYS` file), and unpack it into
`experiments/rift-sensor/third_party/libusb-1.0.30/`. Then, from the repository root:

```
cmake -S experiments/rift-sensor -B build/rift-sensor
cmake --build build/rift-sensor --config Release
build\rift-sensor\Release\rift_probe.exe
build\rift-sensor\Release\rift_view.exe
```

## Sources and licence

- The open driver for the CV1 sensors: Jan Schmidt's OpenHMD fork, branch `dev-oculus-sensor`, files
  `src/drv_oculus_rift/rift-sensor-uvc.c`, `rift-sensor-ar0134.c`, `rift-sensor-esp770u.c` and
  `rift-sensor-tracker.c`: <https://github.com/thaytan/OpenHMD> (Boost Software License 1.0). Code taken or adapted
  from it keeps its licence notice and author credit.
- The same work continues in the Monado OpenXR runtime (`drivers/rift_sensor`):
  <https://monado.pages.freedesktop.org/monado/dir_ca8d936e2ce2a2aa6eff993cf8791e1a.html>
- The sensor as a webcam (background): <https://www.uploadvr.com/hackable-webcam-oculus-sensor-be-aware/>
- libusb: <https://libusb.info>
