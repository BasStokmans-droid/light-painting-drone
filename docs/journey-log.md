# Journey log

What happened, in order, including what went wrong. Newest entries at the bottom. For the overview, see the
[project report](project-report.md).

## 2026-10-20: the idea

Goal: show a drone choreography team what I can do, with the one drone I own. The idea: paint pictures in the air
with a self-built light on a DJI Mini 2. Read the job posting closely: C++ is a hard requirement, and I had never
written any. Decided the project had to be built around C++.

Rejected along the way: using Oculus Rift sensors for tracking (too much reverse engineering), and buying a
research drone (budget). Tracking will use webcams following the LED itself. (I came back to the Rift sensors
later: see 2026-11-19 to 2026-12-02.)

## October: the light

Built the light from an ESP32-C3 and an SK6812 RGBW strip.

- The strip stayed dark on power alone: addressable LEDs need data.
- The first board went into a connect/disconnect loop: it had no program on it yet.
- First LED green, the rest whitish: 3.3 V data was marginal against a 5 V supply.
- The soldering iron rested on its own cable and shorted it. After a repair, it read the wrong temperature and the
  tip gave a tingle. Inside, a resistor in the sensor circuit had burned. Lesson: stop using it, and ask of every
  system what happens when it fails.
- On battery the strip would not respond. Oddly, it only worked when a wire accidentally linked the two circuits.
  The real problem was a missing common ground through unsoldered header pins. Re-soldering fixed it.
- Colour control over WiFi: a web page and UDP on port 4210.

## 2026-11-04: the C++ toolchain and the first commit

Installed the MSVC Build Tools, set up CMake presets and GoogleTest. First program and two tests passing.

## 2026-11-05 and 06: simulator, viewer, fox

- Built the engine: shows, checks, simulated drone with delay and inertia, controller.
- Rerun 0.22 would not compile with my compiler; moved to 0.24.1. CMake 4 also needed a compatibility setting.
- First flight in simulation: the sun, worst error 28.5 cm. Too much, and the reason is visible: lag.
- Built a 3D viewer with a long-exposure light trail and a Develop mode showing only the painting.
- Added stroke-based shows and drew a fox: worst error 34.1 cm at the sharp corners. 31 tests passing.

  ![The simulated fox in the viewer](pictures/viewer-simulated-fox.png)

- Read Mueller, Schoellig and D'Andrea (2012) on learning from repetition. It describes this exact problem.
- Connected the simulator to the real light. Finding the ESP on the network took some detective work, and my first
  theory was wrong because the ESP was switched off. Then the strip turned blue on command, and the simulated fox
  drove the real LED.

## 2026-11-07: the bridge

The go/no-go question for the whole project: can code steer a Mini 2?

- Built an Android bridge on DJI Mobile SDK 4.18, running on a Galaxy Tab S7 FE.
- The build needed ConstraintLayout, and DJI had renamed its startup class in 4.18.
- Laptop to tablet to remote to drone connected: `DJI Mini 2, connected`, with live battery level.
- Ground test passed: the Mini 2 accepted Virtual Stick from code, with zero speed and the motors off.

## 2026-11-08: camera, and a blocker

- Added the drone's live camera image to the bridge app.
- Tried starting the motors from the SDK on the ground: the Mini 2 rejected it (`Undefined Error`).
- The flight test stopped itself because the drone was not airborne, as designed.
- The motors also did not start with the stick command on the remote. Cause still unknown.
- Added DJI's own diagnostics to the bridge, so the drone can report why.

## 2026-11-08: the motors start from code

After a firmware update I ran the same ground test again, standing next to the drone.

- The only warning from DJI's diagnostics was `NO SD Card`.
- The SDK accepted the motor start this time. The propellers spun at idle for about 3 s and stopped. The drone stayed
  on the ground.
- The test script sends an extra "off" as a safety net. That one returned `Undefined Error`, most likely because the
  motors were already off.
- The update is the likely fix, but it was the only thing tried, so that is not proven.
- Still not done: moving the drone from code. That needs the drone in the air.

## 2026-11-08: a real ground station screen

Redesigned the tablet app from a text status screen into a ground station: live camera, telemetry, link status,
log and controls.

- Altitude, speed, heading, satellites and the link lights come from the drone. Without a value they show a dash.
- Calibrate and the colour wheel are placeholders for now. The wheel does not reach the light yet.
- Checked on the tablet with the drone on the ground: camera, telemetry and link status all show live data.
- The Land, Stop and Remote Takeover buttons on the new screen have not been pressed in a test yet.
- Two layout bugs on the first install: clipped labels and dark bars around the screen. Both fixed.

## 2026-11-08: the colour wheel drives the light

The wheel on the tablet now sends `r g b w` over UDP to the ESP32. Tapped red on the wheel and the real strip turned
red. The address of the ESP is still fixed in the app.

The drone also reported `IMU calibration required`, a gyroscope bias error and `RC GPS error` after about 40 minutes
switched on indoors. The gyroscope warning cleared within a second after an app restart. Cause unknown; to be checked
after a cool-down, before the first flight.

## 2026-11-09: the camera finds the LED

A dark room means the Mini 2 cannot hold its position by itself, so a webcam tracker comes before the first flight.
Built `lpd_tracker` in C++ with OpenCV. It passed its 8 tests on generated images, then failed on the real camera.

- First real run: "LED found in 150 of 150 frames", but the crosshair was on a chair. Finding something bright is not
  the same as finding the LED.
- With the room lights on, a lit door merged with the strip into one shape and pulled the crosshair away from it.
- With the main lights off, the tracker followed the strip nicely when moved by hand.
- The delay test first failed: with the LED off, a hand and a shiny object still counted as LED light. Exposure -13
  with threshold 245 fixed that.
- Delay from "LED on" to "camera sees it": median 136 ms, fastest 87 ms, slowest 273 ms. 15 of 20 trials were valid;
  in the other 5 the LED was not seen within 2 s, cause unknown. This includes the WiFi trip to the ESP.
- Tested by hand only, with no drone involved.

## 2026-11-09: first flight, and the first commands from code in the air

Indoors, in a dark room. The drone warned `DARK_NEED_GPS`: too dark for its downward sensors, and no GPS indoors, so
it could not hold its position. I asked whether the SDK could override that. It cannot, and it should not: the
warning describes a physical limit, not a software rule.

- Fix: a lamp low on the floor, aimed under the drone and away from the camera. The warning cleared.
- Took off and hovered by hand with the remote. It held its position well.
- From code, in the air: the 30 cm nudge (right and back), then 50 cm left and back, both at 0.15 m/s. DJI accepted
  Virtual Stick, every step ran, and control went back to the remote each time.
- The drone moved when commanded. Not yet recorded: exactly which way and how far. That decides whether left and right are
  swapped, and must be checked before the camera correction is built.
- The battery dropped from 51% to 38% during the two code runs and the hover.
- Side effect: the tracker leaves the webcam on manual, very dark exposure, so other apps got a dark image.

## 2026-11-14: a home point for the tracker

To see whether the drone drifts, and how far a nudge really moves it, the tracker needs a fixed starting point.
Pressing H in `lpd_tracker` now saves where the LED is. An orange cross marks that spot, and a line with the offset in
pixels runs from it to the LED. With `--log FILE`, every frame is also written to a CSV file, so a flight can be
checked afterwards.

- Built step by step, with 3 new tests for the home point. All 42 engine tests pass.
- Tried by hand: the orange line followed the LED.
- First version called the offset "right" and "down". Moving the drone to its own right by hand gave a negative
  "right". The maths was correct, but the camera faces the drone and sees it mirrored, so the drone's right is the
  picture's left. Renamed the offset to x and y in the picture, and wrote down which way they grow.
- Up gives a negative y, because row 0 is the top of the image. Converting picture directions and pixels into the
  drone's directions and centimetres is the job of camera calibration, still to do.
- Not yet used in flight. The CSV log has not been checked on a real run yet.

## 2026-11-14: the tracker gives the camera back

The tracker sets the webcam to a manual, very dark exposure, and the camera driver kept that after the program ended,
so Discord got a dark image. The tracker now switches auto exposure back on when it stops.

- Stopping with Esc, the window's close button or Ctrl+C now all end the program normally, so the reset always runs.
  Before, the close button did not stop the tracker, and Ctrl+C skipped any clean-up.
- Tested: ran the tracker at exposure -13, then opened another camera app. The image looked normal again.
- Not covered: a crash, or killing the process, still leaves the camera dark.

## 2026-11-14: the tracker can steer sideways (not flown yet)

The first closed loop: the camera tells the drone where to go. Space takes control from the remote, N nudges the
drone 30 cm right, and the tracker checks how the LED moved. That gives both the direction (the camera sees the drone
mirrored) and the scale in pixels per metre. If the LED moved too little, or more up and down than sideways, it
refuses and only hovers. Otherwise it steers back to home, sideways only, at most 0.2 m/s.

- The controller is the existing proportional one from the simulator, reused.
- Simulation only so far: with 0.14 s of camera delay, the hold settles at home without swinging past it. With a
  steady draft it stops about 6 cm short (drift divided by gain), the known weakness of a P controller.
- The socket code moved into one `UdpSender`, shared by the LED link and the new link to the tablet.
- Control goes back to the remote on every normal way out: Space, Esc, the close button, Ctrl+C, or an error.
- 55 engine tests pass. Not yet tested against the tablet or the drone.
- Snag: after the CMake files changed, the build linked against stale project files. Regenerating fixed it.

## 2026-11-14: first flight with the camera in the loop

Indoors in a dark room, with the floor lamp under the drone. Taken off and landed with the remote; in between the
tracker had control. The first attempt did nothing: N was pressed without taking control with Space first, and the
log showed that no command was ever sent. The ground dry run before it had already worked: Virtual Stick on, nudge,
then "refused", which is right for a drone that cannot move.

Then 8 nudges in flight. Every one passed the check, and in every one the LED moved left in the picture when the drone
was told to go right: the mirror image, the same sign each time, and sideways rather than up or down.

- Scale from the nudges: 415 to 577 px per metre when the nudge started close to home. One nudge started 142 px off
  home while the drone was drifting, and measured only 233 px per metre. The scale assumes the drone moved the full
  30 cm it was told to; that distance is still not measured.
- Coming back: after each nudge the hold steered the drone back to within 20 px of home in 1.3 to 1.8 s, at the
  0.2 m/s cap at first. It went up to 44 px past home before settling.
- Holding: after the first 4 s, the LED stayed within 21 px left and 29 px right of home. The longest hold, 39 s,
  stayed between -10 and +24 px. It often sat 10 to 20 px to one side, the P controller's known steady offset.
- For comparison, with Virtual Stick on and zero speed (no hold), the drone drifted up to 400 px in 3 minutes.
- Once the LED was lost for about 1.5 s. The tracker sent zero speed and picked it up again.
- Sideways only. Up and down, and forward and back, were left to the drone's own hover.

## 2026-11-19: guessing where the drone is while the light is off (simulation only)

A light painting has gaps: between two strokes the LED is off, and the camera then sees nothing. Without a plan the
hold can only hover until the light is back. The tracker now guesses where the LED is in the dark. The guess starts
from the last position seen and the speed the LED was moving at, and that speed follows the commands we send, with the
drone's delay and inertia, the same model as the simulator. With `--esp`, a new key B switches the light off for 1 s.
While the drone is holding home, the hold then steers on the guess. When the LED is back, the terminal prints how far
off the guess was. An unexpected loss still means hover, and the nudge checks only ever see real camera positions.

- Simulation only. With the same model as the simulated drone the guess is almost exact, but that proves little, since
  it is the same model. The real test was a drone that is deliberately slower than assumed, with drift, a turn in the
  dark and a wobbling tracker: the guess was about 25 px off, against about 60 px for keeping the last position seen.
- That test first failed: it was meant to stay under 25 px and came out at 25.1. The assertion was then changed to
  "less than half the error of keeping the last position", which is the actual claim. The limit was changed after the
  failure, not before.
- A review caught two problems before any flight. The guess could have reached the nudge checks, and the light was
  switched back on with a single UDP packet that could get lost. Both are fixed: the guess is only used while holding,
  and the light-on command repeats until the camera sees the LED.
- Not yet run on the real camera: the webcam dropped out of Windows twice today, so the B key, the magenta circle for
  the guess and the new log columns are untested even without a drone.

## 2026-11-19: a second camera, from the side

One camera at the front can't see forward and back well. A second camera from the side sees that movement as its
own left and right. The tracker now picks cameras by part of their name, because the numbers Windows gives them can
change between restarts: the front is the UGREEN unless told otherwise, and `--side FHD` adds the second camera in
its own window, with its own exposure, threshold and home point.

- The FHD camera ignores the request for compressed video (MJPG) and only sends raw YUY2. At 1280 x 720 that gave
  5 frames a second and a stripe of garbage along the bottom of the picture. At 640 x 480 both cameras together run
  at 30 frames a second, down from 50 with the front camera alone.
- The FHD camera won't go darker than exposure -11, so it can't be set as dark as the front camera (-13).
- Which camera is which was not checked by covering a lens. The evidence is indirect: number 0 behaved like the FHD
  (raw video only) and number 1 like the UGREEN (MJPG).
- Held by hand, the side camera found the LED in 31% of the frames, against 57% for the front camera. The strip faces
  the front camera, so from the side the LEDs are seen almost edge-on. In real flights it will most likely rarely see
  the LED, so the side camera needs something else to look at (infrared, next).

## 2026-11-19: forward and back from the side camera (tests only)

With a side camera, N now nudges three times: right, up, and then forward, toward the front camera. The forward nudge
is measured in the side camera's picture, with the same check as the others, plus one extra: the front camera should
barely see the drone move sideways while it goes forward. If it saw more sideways movement than the side camera saw
forward movement, the nudge went the wrong way and the hold is refused. While holding, each direction only steers on
its own camera: losing the side view only stops forward and back, right and up keep steering.

- 72 engine tests pass, five of them new for this. Not flown, and not yet tried with the cameras: the side camera
  rarely sees the LED, so this waits for a marker it can see.

## 2026-11-19: LED first, then the drone (logic only)

Plan for tracking while the LED is out: the webcams look for the LED, and when it is out, for the drone itself, in a
dim room. The DSLR then makes the photo with lighten stacking (many short exposures, keeping the brightest value of
each pixel), so the dim room stays almost black in the final shot. To make that switch smooth, `PositionFusion`
learns where the LED sits on the drone while the camera sees both, and adds that offset to the drone's centre when the
LED is out. It only trusts the drone after 15 frames of seeing both, ignores moving things far from where the drone
was, and never learns from a candidate far from the LED.

- 7 tests, no camera involved yet. The drone detector it needs comes next.

## 2026-11-19: finding the drone itself when the LED is out (no flight yet)

In a dim room, G now has each camera learn the empty room: the average of about a second of frames, with the drone
out of the picture. After that, `MotionDetector` finds the drone as what differs from that empty room, and
`PositionFusion` lets it stand in for the LED when the LED is out, moved by the learned offset between the drone's
centre and its LED. The background stays fixed after learning; learning it all the time would slowly make a hovering
drone part of the room. While holding, the hold may steer on the drone; the nudges still only measure on the LED.
The code for the front and side cameras, which had been written twice, is now one function per camera.

- 85 engine tests pass, 6 of them for the detector, on generated pictures only. Not yet tried with the real cameras.
- Infrared, tried with a TV remote: the UGREEN showed a flicker only very close to the lens, so its filter blocks most
  infrared. At a brighter setting it also sees the painting LED and the room, so infrared would need cameras that
  block visible light. Put on hold; the dim room with drone detection works with the cameras we have.

## 2026-11-19: the side camera stayed dark

After a run with both cameras, the UGREEN was back to normal in other apps, but the FHD Camera stayed dark. OpenCV
switches auto exposure back on with two flags at once, and the FHD's driver ignores that. The tracker now remembers
each camera's exposure before it changes anything, puts that value back first, and only then asks for auto. Checked:
a second run reads back the value the first run restored. For a camera that is already stuck, `--camera-settings
NAME` opens the driver's own settings window, to switch auto exposure on by hand.

## 2026-11-19: first test of the drone detector, and why it wandered off

First try with real cameras, in a dim room, the drone held by hand. When the LED went off, the blue DRONE circle did
appear where the LED had been. But it also jumped to things in the room, and with the LED off for a long time it
wandered off the drone completely. The log showed the deeper cause: the LED finder itself was jumping between three
bright spots. At exposure -8 (needed so the cameras can see the drone in a dim room), a lamp and the LED's reflection
on the floor count as light too, and the reflection was picked as "the LED". Everything learned from that was wrong.

Fixed in four steps:
- `LedLock` decides which bright spot is the LED. Spots already bright in the empty room are lamps. Once locked onto
  the LED, the choice may only move a little per frame, so the reflection can't take over. After a dark stretch it
  takes the spot nearest to where the drone was.
- The drone detector now only counts what got darker than the empty room: the dark drone, not the floor and walls
  the LED lights up.
- The drone may stand in for the LED for at most about 2 s. Longer, and following the nearest moving thing frame
  after frame can wander off; then it's lost, which means hover.
- 93 engine tests pass, on generated pictures. Not yet tried again with the real cameras.
- Limit: if the tracker locks onto the reflection at the very start, it keeps following that. Check the orange cross
  is on the LED itself when pressing H.
- Second hand test: still on the floor. With the drone standing on the floor, the reflection is right below the LED
  (about 60 px) and the brighter of the two, so the first pick went to the reflection and the lock kept it there. The
  DRONE circle was off by the same mistake: the detector did find the drone, but the offset to the LED was learned
  from the reflection. New rule: a floor reflection is always below its light, so of two spots roughly above each
  other, the lower one is skipped (a lamp from the empty room never counts as that light). 95 tests pass, including
  the positions from this test; not yet tried again on the cameras.
- The side camera was very dark during the run: the FHD counts exposure differently, so -8 there is much darker than
  on the UGREEN. It needs its own `--side-exposure`.

## 2026-11-19: cameras back to factory settings, through Windows

Putting the exposure value back still left the FHD Camera on a fixed setting, because it ignores OpenCV's request
for auto. `lpd_tracker --reset-cameras` now asks Windows (DirectShow) for each camera's factory value of every
setting, and sets each one back, on auto wherever the camera can do auto: 10 settings on the FHD, 9 on the UGREEN.
The tracker does the same at exit. Whether exposure is really on auto afterwards can't be read through OpenCV; that
is checked by looking at the cameras in another app.

## 2026-11-19 to 2026-12-02: back to the Oculus Rift sensors, after all

At the start I had ruled out the Oculus Rift sensors as too much reverse engineering. Weeks of webcams changed
my mind. A webcam only finds the drone while the painting LED is on, and a light painting has gaps where it is off.
In a dim room the webcams mixed up the LED with its reflection and with lamps, the side camera saw the LED in only
31% of its pictures, and the detector that looked for the drone itself wandered off. Motion-capture studios solve
this with infrared: markers that only infrared cameras see, in a picture where everything else is black. The two
Rift CV1 sensors I already had are exactly such cameras. So I tried them, as a separate experiment on its own branch
(`experiment/rift-sensor`), so the tracker would not depend on it until it worked. The full day-by-day notes are in
that branch's `experiments/rift-sensor/README.md`.

Getting a picture out of them:
- To Windows a Rift sensor is not a webcam: it uses Oculus's own driver, so OpenCV can't open it. An open-source
  driver showed how it streams: 1280 x 960 grey pictures over USB 3, with a filter that blocks visible light.
- The first driver swap (WinUSB) opened the sensor, but every picture transfer failed with "the parameter is
  incorrect", a known Windows problem. With the libusbK driver instead, the first pictures came: nearly black, only
  daylight through a window showed up.
- A TV remote's infrared LED showed up bright on both sensors, also from further away. So did an ordinary light
  bulb, because a bulb gives off mostly infrared. The sensors see only infrared; the job became recognising *my*
  light among other infrared sources.

Telling the marker apart, the way Oculus does it with its LEDs: a rhythm.
- An infrared LED on the ESP32, inside a ping-pong ball so it glows in every direction, blinks 200 ms on and 50 ms
  off, four times a second. A lamp or the sun doesn't do that.
- The finder looks for a spot that swings at exactly 4 Hz for 1.5 s. A first version missed it now and then: the
  blink's overtones leaked into the check for 6 Hz. A longer window fixed that.
- Once found, a follower keeps up with it from picture to picture: predict where it will be, look only there, and at
  every expected blink check that it really went dark.
- On the real sensor the follower first got stuck on another spot and kept it forever. The bug: during a blink it
  didn't look, and counted that as a blink, so a lamp could never be caught. Now it checks, a spot that stays bright
  through 3 blinks is dropped as a lamp, and a new spot only counts ("confirmed") after 2 real blinks. A made-up
  test, the lamp trap, hides the marker next to a steady lamp: the follower lets go of the lamp within 0.73 s.
- A recorder saves the raw pictures, so a loss can be replayed picture by picture instead of guessed.

The last surprise was not in the code. With both sensors running, one picture froze. Each sensor sends about 60
MB/s on a fixed schedule, and both were on the same USB controller: the second took the first one's room. On two
different controllers both ran at about 46 pictures a second. Lesson: one sensor per USB controller.

By 2 December both sensors followed the blinking marker live. Everything from 3 December on flies on them.

## 2026-12-03: a circle around home, steered by the Rift sensors (not flown yet)

The two Oculus Rift sensors now follow the blinking IR marker (see the `experiment/rift-sensor` branch). To fly on
them, `rift_view --send PORT` reports the marker in every picture over UDP on this computer, and
`lpd_tracker --rift PORT` steers on those reports instead of on the webcams. The front sensor (serial ending QQ)
faces the drone, the side sensor (EE) looks from the side. Only a marker that is found, has proved it blinks, and
was reported in the last 0.15 s may steer; anything else means hover in that direction.

New in the flight steps: from holding home, V flies one upright circle (right and up) and O one flat circle (right
and forward, which needs the side sensor). 30 cm radius, about 24 s per lap: the speed rises over 4 s, stays at
about 9 cm/s, and falls again over 4 s, so the drone is never asked for a jump. Home is on the circle, so it starts
and ends there. Each direction flies the circle point's own speed plus a correction toward where that point is
now. If a sensor the circle needs loses the marker, the circle stops and the drone holds home. `--dry-run` goes
through all the steps without a drone.
`--rift-side none` flies on the front sensor alone: right and up only, enough for the upright circle.

Tested: 118 automated tests pass, including the circle (it ends at home, no speed jumps, never faster than the top
speed) and the circling stage. On the bench, `rift_view` and the tracker talked to each other: the tracker received
the front sensor's reports. Those stayed "searching" for the whole 15 s check, never a confirmed marker; why was not
checked. So nothing has been steered on a Rift sensor yet, and nothing has flown.

What went wrong: after the sensors were moved for the drone setup, the side sensor (EE) came up at USB 2 speed and
could not be opened. Not yet checked whether a USB 3 port fixes it.

## 2026-12-03, evening: first flight on the Rift sensors, and a climb into the ceiling

The side sensor was back at USB 3 after unplugging it and plugging it in again. Then the first flight steered by the
two Rift sensors, indoors. While flying, both sensors saw the marker in every logged frame.

- The nudge checks passed: 197 px per metre right and 312 up in the front sensor, 372 forward in the side sensor.
- Holding home worked: from about 85 cm away it was back in about 3 s, then stayed within about 10 cm sideways
  and 5 cm in height for 14 s.
- The flat circle followed its path for about 10 s, to within about 3 cm halfway round. Then the front sensor's
  marker jumped 60 px in one frame, faster than the drone can move, and was lost. The circle stopped and the drone
  held home, as designed.
- The upright circle went wrong 1 s in. The front sensor's marker jumped 40 px in one frame and then 90 px sideways,
  while the side sensor saw the drone not move at all: the front sensor was following another bright spot. That spot
  looked 25 cm below home, so the code steered up at the full 0.2 m/s. The side sensor saw the drone climb about
  1.5 m, toward the ceiling, until it was taken over with the remote.
- On a second try the up nudge did not show up as expected, so it was refused. The cause was not found.
- The drone drifted a lot in the stages where the code does not steer at all: hovering before the nudges (48 s) and
  after the refused nudge (27 s).

Changes after this flight, tests only, not flown yet:
- Space now holds home straight away (home is where the drone is, if H did not set it), as long as a calibration is
  known. C flies a calibration: 30 cm out and back in each direction, twice, measuring every move in both sensors.
  The four moves of one direction must agree, or it is refused. It is saved, so the next flight can hold from the
  start. Before the first calibration the drone only hovers.
- Three safety checks: a marker that jumps farther than the drone can move is not trusted; neither is one more than
  80 cm from home; and if the two sensors disagree on the height by more than 15 cm, neither is trusted. In each
  case those directions hover. The positions from the climb are now tests. 126 automated tests pass.
- The root cause, what the front sensor jumped to, is not known yet.

## 2026-12-03, late: the first calibration was refused, and a better order

The first try of C. The calibration flew its full 50 s and was then refused, so nothing was saved and the drone
only hovered afterwards, drifting away. Before C it had also only hovered: with no calibration yet, the code sent
zero speed and the drone held itself.

Why it was refused: nothing held the drone between the moves, and it drifted about 1 m backward and 45 cm to the
left during the calibration. That drift made every move to the left look bigger than every move to the right (75
and 119 px against about 122 px), and the check wanted all four within 30% of their average. The moves themselves
were good: paired, out with back, the drift cancels and the rounds agree (right 332 and 402 px/m, up 261 and 239,
forward 344 and 350). The front sensor also lost the marker twice for 2 to 3 s while the drone moved left, as in
the flight before.

The new order, from an idea while flying: always start from home. Right, back home, left, back home; up, back home,
down, back home; forward, back home, backward, back home. The first move of a direction is enough to fly back home
(even 20% off, the drone still gets there, only faster or slower). The two moves of a direction must agree, and their
average cancels a steady drift. Directions already measured are held at home the whole time. The result is shown on
screen, green when calibrated, red with the reason when refused. 128 automated tests pass, including a drone pushed
by a steady 2 cm/s drift and one that stops answering on the way home. Not flown yet.

## 2026-12-03, night: the calibration worked, and both circles stopped halfway

The third flight of the day, with the new calibration from home. It worked: right -270 px/m and up -318 in the
front sensor, forward -289 and up -267 in the side sensor. Then Space, and the drone held home steadily.

Both circles, upright (V) and flat (O), followed their path to within 5 to 8 cm, and both stopped after about 11 s,
halfway round. The cause was the height check, not the drone. Halfway round, the drone is 60 cm from home and that
much closer to the side sensor, so the side sensor sees heights bigger than at home. The two sensors then disagreed
by 15 cm on the height, exactly the limit, and the check refused both. Measured from this flight: the disagreement
grows from under 3 cm near home to 15 cm at 65 cm from home, about 0.23 cm for every centimetre away.

Watching the tracker window, the marker there sometimes dropped out while rift_view's own pictures showed it fine.
The log showed the front sensor's marker missing in 15.5% of the rounds while the code steered (side: 1.9%), in
gaps of up to 12 s. Comparing each gap with what the jump check allowed:
- 3 of the 12 longest gaps were the jump check. Once it had refused the marker, the drone moved away from the last
  trusted spot faster than the allowance grew (30 px/s, about 10 cm/s), so it kept refusing. Worse, after one 12 s
  gap it accepted a spot 350 px away and remembered it as the drone. The fence refused that spot, but the jump check
  had already moved there, and refused the real marker for another 11 s.
- The other 9 were most likely lost in rift_view itself, before the tracker; the log can't tell for sure. A likely
  reason: the follower drops a marker that stays bright through 3 expected blinks, as a lamp would, and ignores
  that place for 5 s. Several gaps lasted 1 to 5 s.

Changes after this flight, tests only, not flown yet:
- The height check allows for perspective: 10 cm, plus 25 cm for every metre from home sideways or forward.
- The jump check moved into the flight logic and only remembers a position that passed every check, so a wrong spot
  never becomes the place to compare with. Its allowance grows at 60 px/s (about 20 cm/s, the hold's top speed) up
  to 150 px at most, however long it waits. It starts fresh whenever Space takes control. It also checks during the
  calibration, but not while the remote flies. If the drone drifts more than 150 px while not trusted, it stays
  refused: hand back with Space and take control again with Space.
- The screen and the log say why: per sensor (marker, searching, checking the blink, not trusted and why) and the
  caution text. When a circle ends, the reason stays on screen for 15 s: done, stopped with X, or which sensor
  stopped it.
- rift_view: a confirmed marker may now miss 12 blinks in a row (3 s) instead of 3. A blink can be missed for
  other reasons than a lamp, such as a lost picture or the drone's own infrared next to the marker. A spot found
  again away from where it should be loses its confirmation and has to prove it blinks, so a lamp it slid onto
  still gets dropped. New checks: a marker missing 2, 4 or 8 of every few blinks is kept (the old rule dropped it at
  4), and one that stops blinking for good is still dropped, after 2.8 s.
- Blinking faster was considered and not done. The sensors take about 46 pictures a second; a light that blinks
  faster than that looks steadily on to them, and the blink is the only thing that tells the marker apart from
  lamps and the drone's own infrared.
- rift_view prints once a second how often each sensor lost the marker and how often as a lamp.
- 139 automated tests pass, and all rift_view checks.

## 2026-12-11: the circle in a simulated room, a flight box and paths (simulation only)

The drone and tablet were charging, so the circle went into simulation first. Nothing in this entry has flown.

The simulated room (`lpd_flight_sim`) runs the real flight code against a drone and two sensors modelled on the
flight of 3 December:
- The drone: speed commands arrive after about 0.2 s and the speed follows in about 0.35 s. On top of that come
  slow gusts of about 2 cm/s, the drift the logs showed with zero command. Both were fitted to the logged flights.
- The sensors: two pinhole cameras, with the side sensor about 2.5 m to the left and about 0.47 m above home.
  That position was fitted so the height disagreement matches what the real sensors saw during both circles. A
  tape measure would give better numbers. Picture noise and missed markers are modelled on the log as well.
- Without gusts, the simulated calibration gives the same scales as the real one: 272 px/m right, 320 up and
  288 forward.

It reproduced the error of 3 December. With the old height check, the upright circle stopped at about 12 s on
"front sensor disagreed on the height", far to the left, as the real one did at about 11 s.

It also showed what stopped most circles once that check was fixed: short marker losses, a missed blink or a lost
picture. In 20 gusty flights, only 13 of 40 circles finished. Changes:
- A loss of up to 1 s: the circle carries on at its own speed without correction. A longer loss: the circle waits
  in place and goes on when the marker is back. It stops only after 6 s without the marker.
- A circle only starts within 10 cm of home. After the height alarm, the drone hovers where it is, because both
  sensors are distrusted. The next circle would then start from that wrong place.

New on Bas's request:
- **Flight box**, like the boundary drawn for a VR headset. With the motors off, B starts recording: carry the drone
  along the edges of the space it may use, low and high, then press B again. The box is saved to
  `flight_box.txt`. From then on the code never steers closer than 15 cm to its edges. That includes the
  calibration moves. A circle or path that doesn't fit is refused. Points farther than the 80 cm fence are not
  recorded, so a stray reflection can't stretch the box.
- **Paths**: timed points from home in a text file (`paths/square.txt`, an upright 40 cm square), flown with P. A
  circle is now one kind of path. A path is refused if it asks for more than 15 cm/s, doesn't start at home, or
  needs a sensor that doesn't see the marker.

Simulation results:

| Room | Calibrations that worked | Circles and paths finished | Worst distance from the line |
|---|---|---|---|
| Calm (no gusts, noise or losses), 10 flights | 10 of 10 | 30 of 30 | 4.5 cm |
| Gusty, 40 flights | 38 of 40 | 91 of 114 | 22.7 cm |

In calm air the square was drawn to within 3 cm on average. In gusty air, the calibration itself comes out 18% off
on average in its worst direction. The circle is then flown that much bigger, and far from home the height alarm
stops it. Calibrating with 50 cm moves at 20 cm/s brought this down to 13%, and 103 of 117 finished. That isn't
the default: a 50 cm move down from home may come close to the floor, so it needs a decision first.

Caveats: the simulated drone holds home more steadily than the real one did (about 2.3 cm rms against 4.5 cm
sideways). The box edges far from home are measured with home's scales, so they can be about 10 cm off.

154 automated tests pass. They include both circles in the simulated room and the box and path checks.

## 2026-12-12: the first full circles on the real drone, and a flight box that never recorded

**Flown, indoors, on the two Rift sensors.** Both circles ran for their full 24 s and the drone went back to holding
home: first the flat one, then the upright one. No round of either circle lost a marker or distrusted a sensor.

| Circle | Distance from the line, average | At worst |
|---|---|---|
| Flat (right and forward) | 2.9 cm | 8.6 cm |
| Upright (right and up) | 2.9 cm | 7.9 cm |

These distances come from the same sensors and calibration that steered the drone, so they show how well it followed
the circle it was told to fly, not the true size of that circle. Between and after the circles it held home within
2.9 cm sideways, 1.9 cm in height and 1.6 cm forward (rms).

What went less well:
- The first calibration was refused. The left move came out almost three times as long as the right one (about 170
  against 60 pixels). It went wrong in the air, not in the check; the cause is not known. The second try worked.
- The new scales differ from those of 3 December: 15% for right and 32% for forward. The sensors or home may have
  been in another place, or the calibration varies this much. Measuring the real circle would tell.
- The front sensor (QQ) lost about a quarter of its pictures to incomplete transfers, the side sensor about 8%.
- Twice, both sensors stopped for a moment with about 500 USB errors each, not during a circle. The likely cause is
  moving the rift_view window, which pauses the program. Not fixed yet.
- A dry run before the flight was mistaken for a live one: the calibration was refused, because nothing was sent.

**The flight box from 11 December did not work, and was not used in this flight.** Reading the code again before
recording one showed three mistakes:
- It never recorded a point. Recording only ran while the code was in control, and B only started it when it wasn't.
- It was saved in metres from home, but without where home was. With another home, the whole box would shift.
- It skipped points beyond 80 cm from home, which cut off the corners that a circle needs.

Now the box is kept as the sensors see it, in pixels, and placed around the home and calibration of that moment. A
jump check skips reflections instead of the 80 cm limit. It is only right as long as the sensors are not moved.
Tests only: the new recording has not been tried with the real sensors. 155 automated tests pass.

## 2026-12-12: every flight is now data for the simulator

Why the first calibration of today's flight was refused could not be looked up: the reason was only on the screen.
Now every session with the Rift sensors, dry runs included, writes its own log file. It also holds the calibration
in use and what happened (a refused calibration and why, a circle or path that ended). It is written to disk every
second, so a crash loses little.

`lpd_flight_fit` reads those logs and works out how the drone answers commands: how late a command arrives, how
fast the speed follows, and how much the air pushes. It flies a simple drone model through the recorded commands
with every combination of delay and response, and keeps the one that moves most like the real drone. On simulated
flights it finds the values that were put in.

The flight with the two circles gives:

| Direction | Delay | Response | Together | Unexplained push | Movement explained |
|---|---|---|---|---|---|
| Right | 0.16 s | 0.40 s | 0.56 s | 2.9 cm/s | 81% |
| Up | 0.16 s | 0.15 s | 0.31 s | 1.3 cm/s | 89% |
| Forward | 0.02 s | 0.58 s | 0.60 s | 1.8 cm/s | 80% |

- The simulator uses 0.2 s and 0.35 s, 0.55 s together. That fits right and forward. Up and down reacts faster than
  the simulator says.
- Delay and response are hard to tell apart in these flights; their sum is the reliable part. The "push" also holds
  sensor noise and calibration errors, so the real gusts are weaker.
- The flights of 3 December fit much worse (1 to 80% explained). In one, the front sensor had followed a wrong spot.
- The simulator's values are unchanged: one good flight is too little to tune on. The next flights will tell.

158 automated tests pass. The new logging ran in a dry run without sensors, not in a flight yet.

## 2026-12-12: marking the flight space corner by corner

The flight box is now made by marking its eight corners, instead of carrying the drone along all its edges (B, never
used with the real sensors). Hold the drone in a corner and press K; L removes the last corner. The screen says which
corner is next: the four low ones in a round, then the same round high. Straight lines join the corners as they are
marked, and after the eighth the space is drawn see-through in both sensors, so it is visible whether it worked. The
corners don't have to form a perfect box.

- The drone still flies inside a straight box that fits within the marked corners, drawn as a thin green rectangle.
  One sensor cannot tell how far away the drone is, and a wall looks closer to the middle of the picture from far
  away. Taking the innermost corner of each wall keeps the drone inside at every distance, but costs space: a
  simulated room of 1.6 x 1.4 x 1.5 m leaves 1.15 x 0.79 x 1.09 m, before the 15 cm kept from every edge. Real 3D
  positions from both sensors together would win that back.
- The code does not take control while the corners are unfinished.

The same see-through space is also drawn over the live sensor pictures in rift_view, so it can be compared with the
real walls. K and L work in that window too.

Tested with made-up sensor messages of such a room and real key presses. Then on both real sensors: the made-up space
was drawn over the live pictures, and K marked the corner where the drone was lying. Marking a whole real room is
still to do. 160 automated tests pass.

## 2026-12-12: the drone bounced against a wall that wasn't there

**Flown:** the eight corners of the real room were marked by flying to them with the remote, then a calibration and
holding home. The square and the circles were refused, and at a second home point the drone kept drifting away and
bouncing.

Cause: the code did not use the marked room, but a straight box that fits inside it at any distance from the sensors.
The room was marked crooked, so that box was much smaller. The second home was inside the room but outside the box:
the code refused to steer towards the "wall", which was also the way home. The drone drifted until it was inside the
box, was steered home again, and was stopped at the same edge, over and over.

Now both sensors together tell where the drone is between the eight corners, so the crooked walls themselves count.
In the log of that flight this puts the drone inside the marked room in 125 of 126 sampled rounds, and the two
pictures agree within about 2 pixels.

- The screen and the log show the nearest wall and its distance.
- Home closer than 20 cm to a wall is refused, with the reason, before the code takes control.
- The backward move of that calibration was cut short by the box, which made its forward scale wrong. A move that is
  cut short now makes the calibration fail.
- H now needs both sensors, and pressing it while holding no longer looks like a jumping marker.

Tested: a simulated flight calibrates and flies the square in a crooked room with home 60 cm from a wall. The
recorded home point, replayed through the tracker, now accepts the square and steers back after drifting. Not flown
yet. In the simulated room the distances are within 12 cm near home. 162 automated tests pass.

## 2026-12-13: yesterday's flight again, in a copy of the room

**Checked on the recorded flight:** at all six moments the square or a circle was refused on 12 December, the new
code finds room for it. While holding, it places the drone inside the marked space in 3,707 of 3,726 rounds, can't
tell in 19, and never says outside.

**Simulation only, from here on.** The simulator now has a copy of the real room (`lpd_room_sim`). Where both sensors
stood and how their lenses bend was fitted to what they saw during that flight and to its calibration moves. A check
the fit was not told about: the four floor corners came out at the same height within 2 cm. The real tracker runs in
it unchanged, with the same keys, and `viewer/live.html` shows the room, the drone and its light live.

- **The old program, same flight:** it refused the square at both homes, and with a steady 2 cm/s drift it got stuck
  25 cm from home. The real flight said 24 cm.
- **The new program:** it flew the square and both circles, at least 38 cm from every wall.

New:

- **The code finds the place.** P, V and O first move home to where the path has the most room, fly there, and start.
  The path is drawn in both sensor pictures. A path that is too big is refused.
- **Walls push back.** Closer than 15 cm to a wall the drone is pushed back in, up to 15 cm/s. With a marked space the
  80 cm fence around home no longer applies.
- **Paths can switch the light**, and `lpd_word_path` writes a word as such a path.

What went wrong on the way: in the first simulated calibration the drone drifted 33 cm forward while right and up were
measured, and ended 6 cm from the front wall. Directions that are not measured yet are now held with the previous
calibration. With 2 cm/s of drift the calibration itself is still refused. The distance to a wall on the screen can
be up to 16 cm too large far from the walls, and was at most 11 cm too large within 35 cm of one.

Later that day the distance kept from the walls went from 15 to 10 cm, to leave more room for a picture. It counts
from the marked corners, where the drone itself has been, so the real wall is at least half a drone farther away.

## 2026-12-13: writing a word in the air (simulation only)

The first simulated word came out readable but sloping by 8.5°. The front sensor is rolled a little, so a move to the
right also looks like a move down. The recorded flight of 12 December shows the same. Calibration now also measures
how much each direction leaks into the others and corrects for it, and the word came out level.

Then the design: purple letters and twelve blue rays around them, with the light on as long as possible. Every time
it goes off, the drone has to find the start of the next line again. The letters now take 10 lines instead of 15; the
E goes from top right to the left, down and to the right in one line, and only then the middle bar.

- **Broken lines.** The light went on 25 times where 22 were planned, once in the corner of the E. The path was fine:
  a sensor had lost the marker for more than a second, and then the path paused in the dark. The light now stays on while the drone waits in place. The real front sensor
  does that more often than the simulated one: 7 times in 175 s on 12 December.
- **The path now waits for the drone.** It used to run on the clock, with the drone about half a second behind. Now it
  slows down from 2 cm off the line and almost stands still from 8 cm. Over 40 gusty flights that helped only a
  little: 4.7 cm off the line on average instead of 4.8, and 93 of 111 circles and paths finished instead of 87.
- **Looking ahead** (steering on where the path will be in half a second) helped just as little and was removed.
- **What does matter is the wind.** Without gusts the same word is 2.2 cm off. Letters of 32 cm show every wobble.
- A dead zone of 1 cm around home instead of 3 cm keeps the hold within 0.5 cm in calm air, where it was 3 cm.
- **The light is off unless the path asks for it.** It used to stay green, its connected colour, through the whole
  calibration, and stayed on when the remote took over halfway a path. Both cost battery and would spoil a photo.

## 2026-12-13: a new space, and words that fill it (simulation only)

The sensors moved, so the flight space was marked again by flying to its eight corners. It is about 1.3 to 1.8 m
wide and 1.5 to 2.2 m deep: more room towards the side sensor than towards the front one.

- **One corner was wrong.** The front sensor jumped to another light at the moment of K. The recording showed where
  the drone had been just before, and the corner was corrected with that. K should refuse a marker that isn't steady.
- **`--fill`** makes a path as big as fits, after the calibration, with its lines drawn as fast as before.
- **Closer to a sensor, everything looks bigger.** The tracker now corrects for that. In a test, a line of almost a
  metre towards the front sensor stays level; without the correction it ends 15 cm too high.
- **A word facing the side sensor**, with the drone's nose still towards the front one. In the copy of the new room it
  was finished and readable, and stayed at least 9 cm from the marked walls.
- **A word facing the front sensor touched the marked wall** (0 cm), while the tracker said 26 cm. Two causes: the
  space is narrower at the floor than at the ceiling, and the tracker took the middle of a wall to be in the middle
  of the picture, where a camera makes the far half look smaller. At the middle of the left wall the drone seemed to
  have 9 cm to go.
- **The fix.** After the calibration every corner knows how far it is from both sensors and counts by that, and
  `--fill` fits the path between the slanted walls as they stand. The word became smaller, 1.17 times its drawn size
  instead of 1.42, and stayed at least 12 cm from every marked wall.
- The word facing the side sensor, flown again with the fix: finished in 3.3 minutes, at least 16 cm from every marked
  wall where it was 9 cm before.

## 2026-12-13, evening: two flights, no word yet

**Nothing arrived at the drone.** In the first flight the drone seemed to hold home, but every calibration was refused
because it did not move at all. The router had given the tablet and the light new addresses, so every command went
to an address where nobody was. The drone hovered by itself and the remote still steered. The tracker said "Virtual
Stick on" without ever asking the tablet. It should check that the tablet answers.

**Then it went too far to the left.** With the right addresses the drone followed the commands, but every calibration
was refused again: 30 cm to the right came out at 50 to 90 px, 30 cm to the left at 135 to 180 px. The log shows why.
While the code steered, the drone drifted to its left by itself, about 5 cm/s, and holding home took a steady push
of 3 to 7 cm/s to the right. On 12 December that was mostly 0 to 3 cm/s. Too little light for the camera under the
drone may be the cause; that is not proven.

- The hold only reacted to how far off the drone was, so a steady drift left it about 5 cm beside home.
- **Now it learns the drift** (the I of a PID loop): as long as the drone stays off on one side, a push against it
  grows. The push also helps in the calibration moves, on a path, and when a sensor loses the marker for a moment.
- In simulation, with this drift and 30 s of hovering first: no calibration out of 100 worked before, 91 do now.
  Without any drift it costs a little: 88 instead of 95.
- The whole word in the copy of the room, with this drift: calibrated the first time, finished in 2.7 minutes, at least
  19 cm from every marked wall.
- 173 automated tests pass. Not flown yet.
- **No flying in the dark.** The drone needs its own camera to fly the speed it is asked. So the lights stay on, and
  the photo is made from a video: of every spot the brightest moment.

## 2026-12-13, late evening: a crash, and the first word in the air

**A crash.** The third flight calibrated the first time and held home within about 3 cm. Then someone stood in front
of the front sensor. Blind, the drone rose about 30 cm, both sensors lost it, and it hit the wall. It still flies.

- With the front sensor blind, the side sensor now keeps the height.
- The tracker now listens to the tablet, and gives the drone back to the remote when the pilot takes over, when the
  tablet stops answering, or when a sensor is blind for 5 s. That last one happened on the real drone and worked.

**The first word.** In the fourth flight the drone drew all six letters, and lost the sensors in the decoration
around them. By the log it was about 4 cm off its line on average, and 8 cm at worst. The drone itself was not late:
the path waits for it. The picture was still not good, for three reasons:

- **The light was late.** It was switched 0.4 s after the path on purpose, as the drone was thought to be that far
  behind. So the first 5 cm of every line was missing, and the light stayed on into the next letter.
- **The light was also asleep.** Between messages its WiFi dozes off. With a message every 0.2 s, as in this flight, it
  answered a ping after 114 ms (up to 466 ms). With one every 0.02 s: after 8 ms (one of 20 took 311 ms). The tracker
  now sends the colour every round.
- **The letters were only 4 cm apart**, less than the drone can be off. A word now has a set gap (`--gap`).

Also new: **R goes on with a path that stopped halfway**, from a little before where it stopped. Until now a lost
sensor meant starting all over. The log now also keeps how far the path was and which colour was sent.

- Twice the drone shot away by itself, at about 50 cm/s, while the code pushed the other way. The room lights had been
  dimmed for the photo, which the camera under the drone needs. Likely the cause, not proven.
- The white walls came out far too bright in the picture. Dimming is no option, so the plan is to film, and take the
  empty room out of the video afterwards. Tried on a made-up video only.
- 181 automated tests pass. The new light timing, the wider letters and R have not been flown yet.

**Why the front sensor lost the marker so often.** In the fourth flight it lost it 23 times, 42 s in all, while the
side sensor mostly still saw it. 21 of the 23 started right after one of the marker's own blinks. The marker is faint
(20 of 255 grey levels); when one picture missed it, the program took the nearest other speck within reach, found that
it did not blink, and started over. Twice it then took a blinking reflection near the floor for the drone, and the
tracker gave the drone back to the remote.

- Now it waits a few more pictures, looks only as far as a drone can get, and after a loss first searches near the
  last place.
- On made-up pictures with lost frames, a speck and a reflection: blind 41 to 94% of the time before, 0 to 9% now, 2 s
  at most, never on a wrong spot. Not flown yet.
- A quarter of the front sensor's pictures never arrive (side: 8%). That is not what caused the losses: they came as
  often in seconds with few missing pictures.

**The nose to the side sensor.** Towards the side sensor there is more room for a word, but the light only shines
forward, so the drone has to turn. With N instead of C the two sensors swap roles, with their own calibration, flight
space and path. The side sensor was taken to be on the drone's left in two places; now the sign of the calibration says
on which side it is. In simulation 39 of 40 calibrations worked, as many as the normal way, but paths came out 15 to
25% too big; the cause is not found yet. Not flown yet.

**First flights with the nose to the side sensor, and the real cause of the lost markers.** The drone held home for
about 35 s within a few centimetres, but three calibrations failed: as soon as the drone moved, a sensor lost the
marker or followed something else, and the code steered on that. The log showed where the program expected the marker
during a blink: up to 1686 px away, while the marker really moved a few. Its speed was worked out per picture, and when
two pictures arrive almost together, one pixel of noise looks like hundreds of pixels a second. The fix from earlier
this evening treated a symptom of this.

- The speed is now smoothed over time instead of per picture, and a confirmed marker never jumps to another spot.
- The made-up pictures now also arrive in pairs now and then. Before: without the marker 10 to 96% of the time. Now 0%
  in all six runs, never on a wrong spot. Not flown yet.

**It followed the light on the floor.** Picked up by hand, the drone was lost for a moment, and then both sensors
followed a patch of light on the floor below it. Whose light that is, the marker's or that of the drone's own height
sensor, is not known. Searching near the last place first, added earlier this evening, sent it there, so that rule is
gone. The marker is always above the light it throws down: of several spots that blink, the highest one now counts, and
while following, the program keeps checking twice a second. Tested on made-up pictures only, with a patch larger and
brighter than the marker.

**A light that stays on, right behind home.** On the next flight the circles no longer ran away, and the sensor the nose
points at kept the marker from takeoff on. The other sensor rejected the real marker as a lamp, seven times, always at
the same place in its picture, and then skipped that place for 5 seconds. Another calibration failed on it. An earlier
picture of that sensor shows a faint spot that stays on about 12 px from there. With such a spot next to it, the place
never goes dark, so the blinks were not seen.

- The program now keeps the darkest value of every pixel over the last seconds and takes it away. The marker blinks, so
  only lights that stay on disappear.
- On made-up pictures with a steady light next to the marker: without the marker 100% of the time before, 0% now. Not
  flown yet.

**The whole word in one go, nose to the side sensor.** With the fixed lights taken out of the picture, the calibration
passed and the drone flew the complete path: about 1.35 m wide, 102 seconds, without a hand-back. Neither sensor lost
the marker for a moment during the path. The flight took longer than the planned 71 seconds.

- P reads the path file each time, so the next design can be swapped in without losing the calibration.

**Drawings that use the depth.** From the front, a flat word does not show that the drone draws in 3D. `lpd_shape_path`
writes three drawings meant to be photographed from high up, looking down: a tree (a spiral with a star), three rings
through each other, and a knot in all colours. They are mostly round lines, because the drone overshoots corners.

- On the flown word, right and left were off by 4.0 cm (spread) and up and down by 2.3 cm. Forward and back it stayed
  within 3 cm of a smooth line 95% of the time. The side sensor sees some sideways movement as forward, so that line
  itself can be slightly slanted.
- By calculation all three fit the marked space. None has been flown yet.
- Added a butterfly: four wings in one line that crosses the body, so there is no sharp corner. Seen straight on it
  looked flat in the preview, so it hangs turned 30 degrees with its wings raised 45. Not flown yet either.

**14 December, after midnight: the word with rays flew completely too, but too small.** 145 seconds, "path done", and
the word came out only about 82 cm wide, with the letters close together. The rays around it took up width, and a new
calibration, made while the drone was drifting, measured the marked space as smaller than the one before.

- The rays now stand above and below the word over its whole width, and the dot of the i is as high as the letters.
  In the same space that gives about 97 cm, with 11 cm between the letters instead of 7. More needs a larger marked
  space.
- Added a flat fox's head in orange and white, which fills the space better than a long word. Neither has flown yet.

**The ruler was wrong.** The word kept coming out smaller than the space, and a drawing of that space showed why: an
edge that is 1.70 m in the room was 0.78 m for the program. Its ruler comes from the calibration flight, which counts
how far the drone was asked to move. It moves further: asked for 0.3 m, it went 0.45 m up and down, and about 0.6 m
the other ways.

- Checked without that flight. Both sensors saw the marker at the same moment in 1352 places, which is enough to work
  out how the two stand. They agree within about 1 pixel; the 1.70 m edge gives the scale. The marked space is about
  2 by 1.7 m at the bottom and 2 m high, not 1 by 0.8 by 1.2.
- Paths still stay inside: the walls and the path are measured with the same wrong ruler. But drawings come out
  stretched sideways, and the distances in metres earlier in this log are too small.
- The word is now 45% taller with more room between the letters, and turned 30 degrees, as the space lies at an angle.
  The fox became a whole sitting fox in one line, and narrower on paper to undo the stretching. Neither has flown yet.
- Open: take the scale from the two sensors instead of from the calibration flight.

**The bigger word flew, and a sea is ready.** The word of 1.82 m flew from start to end in 202 seconds (134 planned);
neither sensor lost the marker. After taking out the stretching of the calibration, the light was typically 8 cm from
its line, in real centimetres, and within 16 cm for 90% of the time, mostly sideways.

- That says what can be drawn: nothing small. So the next drawing is made of big round lines, one colour per thing: a
  jellyfish with three tentacles over a seabed, two cells, seaweed and a fish. About 2 m wide and 1.5 m high, with
  real depth. With the error of the last flight added on top it can still be recognised. Not flown yet.
- Looking further ahead while steering was considered. The drone is only 0.1 to 0.2 seconds behind its target, so it
  would gain little; left for later.

**Why the lines shake: the waiting (calculated, not flown yet).** The path waits for the drone as soon as that is 2 cm
behind, so during the word it ran between 22% and 98% of its speed: stop and go.

- Checked by flying the same paths again in a calculation, with the drift and bumps of the three real flights. It
  predicts 202 seconds and 1.2 to 1.4 cm of shaking for the word; really it was 202 seconds and 1.3 cm. The first version
  had up and forward swapped and gave 446 seconds. Comparing it with the real flight showed the mistake.
- With the light on, the path now waits from 6 cm and almost stops at 20 cm. That halves the shaking, with the drone
  hardly farther from its line. In the dark it waits as before, so a line still starts in the right place.
- Correcting more softly does not help: just as much shaking, and farther off. Sending only the commands of the shape
  does not work either: typically 15 to 21 cm off after 5 seconds, and 25 to 31 cm after 10.
- The guard that keeps the drone away from the walls is the same.
- The front sensor stopped sending pictures (0 per second) after two hours; starting its program again helped, at the
  second try.

**The sea was refused, twice, for 2 cm.** The drone flew to its starting point and held there, but after 20 seconds
the program said "home is 2 cm too close to the back wall". Two parts measured the walls differently: the one that
makes a drawing as big as fits looks at the slanted walls, the last check before flying at a straight box. Repeated
with the same calibration: 8.2 cm to the back wall, where 10 is needed. Now the drawing shrinks until both agree; the
sea became 4% smaller. No check was removed.

- A mistake in checking: the tests are in two programs, and for the change in the waiting only the one without its test
  had been run. Both run now, and all tests pass.

**The sea flew, smoothly.** The whole 3D drawing on the real drone, from start to finish in 122 seconds (103 planned),
with the light. Neither sensor lost the marker. The path ran at 93% of its speed most of the time, against 72% for the
word before it. Judged by eye by the pilot: much smoother than everything before. The change in the waiting works on
hardware.

![The sea, as both sensors saw it](pictures/sea-flight-as-the-sensors-saw-it.svg)

- The light was slightly off in time. The path hardly waits any more, so the drone now is about 0.3 seconds behind it,
  while the light still follows the path: it goes on and off too early. Next: make the light just as late.
- The things in the sea stand too close together. The room is the limit: the space is about 2 by 2 by 2 m.
- Next: a bigger space, with the sensors farther away, for one large drawing. First to be measured there: from how far
  the sensors still see the marker, and how exact they are at that distance.

## 2026-12-27: writing it down so someone else can build it

No flying. The documentation had fallen behind the drone: the report still counted 31 tests, called holding in all
directions "not started", and had no sensors in its diagram.

- New [build guide](build-guide.md): from the parts to the first drawing, with a check after every step. It was written
  from the code and this log. Nobody has built a second one with it yet.
- The wiring drawing is in English now, and has the infrared marker in it.
- The sea flight can now be seen without a photo: drawn from its log, as both sensors saw it.
- All 184 automated tests pass.

## 2026-12-28: a front page with pictures

The README listed what there is, but you had to read a lot before seeing what the drone does. It now opens with the photo
of the sea and tells the story in four steps, with pictures from the tests.

- Found back: a video from the evening of 3 December, with a sharp picture of the drone, its light and the marker.
- The webcam's mistakes are in it too: the circle on a chair, then on a lamp, then on the light.
- The box for the light is in it, versions 8, 9 and 10, with a 3D model to turn around.
- The sea from the flight log is a replay now, with the drone flying along.
- The long table of files and the timeline moved to the project report, the details of the box to the build guide.

That version was too thin: it left out most of what was built, and the pictures stood next to the story instead of in it.
So it became one story in ten chapters, from the first idea to the sea. Every part of the project now appears at the moment
it was needed.

- Cut from my own recordings: the take-off and the climb to the ceiling of 3 December (the screen recording still shows
  the front sensor's circle jumping away while the side sensor sees the drone rise), and an infrared light in front of a
  Rift sensor on 19 November.
- From the real flights: the flight space over the live sensor pictures, the same space in 3D with its measurements, and
  how the word stopped and went while the sea ran on, second by second from the two logs.
- New: the simulated room flying the fox, filmed in both windows. First I tried the sea, and it did not work. The program
  was told that the nose points at the side sensor, but the simulated drone always looks at the front one, so every
  calibration was refused. With the drawing turned a quarter it calibrated, but the sea came out bent and stopped at 219 s:
  the two sensors disagreed on the height by more than 20 cm, and the program gave the drone back. The cause of the
  bending was not looked into.
- Then my own phone photos of the build came in: the parts, the breadboard, the soldering, the circuit on the bare drone,
  the printed box, a Rift sensor. A clip and fourteen pictures went into the README and the build guide. The battery's label
  is readable in one of them: 3.7 V, 150 mAh. The capacitor's is not, so its value is still open.
- Not there yet: a photo of the two sensors in place in the room.

Then it was too much. The README had grown to 31 pictures, and nobody reads that in one go. Comparable projects on GitHub do it
in a few hundred words: one strong picture, one diagram, and the rest behind links.

- The README is now short, without dates or a numbers table. The first try had "Problem" and "Solution" above every part and
  read like a form, so it became a story again, only shorter. A render of the finished drone opens it.
- The ten chapters moved, unchanged, to [their own page](the-whole-story.md).
- The wiring drawing in the README has no instructions in it any more. The full one is in the build guide.
- The photo of the big word is in the README now, next to the sea: first the shaky lines, then the calm ones.
- The README had the steering before the light, while the light was built first. It now follows the real order, with photos of
  the soldering and the assembled light before the casing.
