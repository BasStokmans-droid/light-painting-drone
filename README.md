<h1 align="center">Light Painting Drone</h1>

<p align="center">
A small consumer drone that draws in the air with light. Indoors, in 3D, steered by a computer.
</p>

![A jellyfish, a fish, seaweed and waves, drawn in the air of a room with coloured light](docs/pictures/sea-photo.jpg)

<p align="center"><em>A sea, drawn by the drone in one flight on 14 December 2026.</em></p>

<div align="center">

| 122 seconds | about 2 m | 0.7 cm | 8 weeks |
|:---:|:---:|:---:|:---:|
| in one flight | wide, with real depth | typical shake of a line | from idea to this picture |

</div>

## What it does

In a light painting, the camera collects the whole path of a moving light in one picture. Here, a drone carries the light.

You give it a drawing: a text file with points, times and colours. The program finds the best place for it in the room,
flies the drone along every line, and switches the light on and off in the right colour. While it flies, two infrared
sensors follow the drone, and the program corrects its course about 30 times a second.

```mermaid
flowchart LR
    drawing["<b>Drawing</b><br/>points, times, colours"] --> engine["<b>Engine</b><br/>C++ on a laptop"]
    engine -- speed --> tablet["<b>Tablet app</b><br/>speed limits"] --> drone["<b>DJI Mini 2</b>"]
    engine -- colour --> light["<b>Light</b><br/>ESP32"]
    light --- drone
    drone -. blinking infrared marker .-> sensors["<b>2 Oculus Rift<br/>sensors</b>"] -- position --> engine
```

None of these parts were made to work together. This is the story of how they came to.

---

## 1. A drone, and three things it can't do

*20 October.* I'm Bas Stokmans, and I had one drone: a DJI Mini 2, made for holiday videos. I wanted it to paint. But it
has no light, it takes no orders from a computer, and indoors it doesn't know exactly where it is.

Everything after this day is about those three.

## 2. A light to draw with

*October.* First the light: a strip of eight LEDs, and a controller the size of a thumb that sets their colour over WiFi.

| <img src="docs/pictures/light-parts.jpg" width="330" alt="A circuit board, a capacitor, a reel of LED strip, a small battery and a controller on a white table"> | <img src="docs/pictures/light-first-build.gif" width="330" alt="Hands build the circuit on a breadboard, step by step, until the strip lights up green"> |
|:---:|:---:|
| Top to bottom: a board to solder on, a capacitor, the LED strip, the battery and the controller | From an empty breadboard to the first light |

This is how it is wired, with everything else the project needs below it:

![Wiring of the light and the marker on a breadboard](docs/hardware/breadboard-ledstrip.svg)

| Part | What it does |
|---|---|
| DJI Mini 2 with its remote | Flies |
| ESP32-C3 SuperMini | Listens on WiFi, sets the colour, blinks the marker |
| SK6812 RGBW strip, 8 LEDs | The light that draws |
| Infrared LED from a TV remote, in a ping-pong ball | The marker the sensors follow (chapter 6) |
| 330 Ω and 100 Ω resistors, a capacitor | Protect the data line and the LED, catch the strip's current peaks |
| Two Oculus Rift CV1 sensors | See where the drone is (chapter 6) |
| Android tablet | Passes the commands on to the drone (chapter 4) |
| A laptop with Windows | Runs the engine |
| A 3.7 V LiPo battery, 150 mAh | Powers the light in the air; on the bench a 5 V supply does |
| A 3D-printed box | Holds the light on the drone (below) |

It fought back. The strip stayed dark, then showed the wrong colours, then worked on USB but not on its battery. The cause
of that last one was a badly soldered pin: the two halves of the circuit had no shared ground.

| <img src="docs/pictures/light-soldering.jpg" width="400" alt="Soldering the pins of the small controller on a breadboard"> | <img src="docs/pictures/light-cat-inspection.jpg" width="400" alt="A calico cat stands over the breadboard and looks at the wiring"> |
|:---:|:---:|
| Soldering the controller's pins | Quality control |

Once it worked, a breadboard was far too big to fly. So everything moved to one small board, and got a 3D-printed box:

| <img src="docs/pictures/light-soldered.jpg" width="270" alt="The controller soldered on a small green board, with the LED strip attached"> | <img src="docs/pictures/light-on-bare-drone.jpg" width="270" alt="The small board held on the back of the drone, the strip bent around its nose"> | <img src="docs/pictures/light-in-box-on-drone.jpg" width="270" alt="The drone from the front, with a beige box on its back and eight LEDs above the camera"> |
|:---:|:---:|:---:|
| The whole light, soldered | Does it fit? | In its box, above the camera |

The box grew with the project. These are its last three versions, taken apart in a computer render:

![Versions 8, 9 and 10 of the box, taken apart, side by side](docs/pictures/box-v8-v9-v10-exploded.jpg)

**[Turn version 10 around in 3D →](docs/models/light-box-v10.stl)**

## 3. The first drawing never left the computer

*4 to 6 November.* A program that is wrong costs nothing on a screen, and a drone in the air. So before anything flew, I
built a simulated drone that reacts late and drifts, like a real one, and a 3D viewer to see what it would draw.

![A fox drawn by a simulated drone in the 3D viewer](docs/pictures/viewer-simulated-fox.png)

<p align="center"><em>Simulation. The fox was up to 34 cm off its line.</em></p>

The round corners taught the first real lesson. Correcting a mistake after it happens is always too late, so the program
also has to look ahead: it sends the speed the line needs, and corrects on top of that.

The simulated fox also drove the real LED strip. For a moment, the desk was a very small drone show.

## 4. Can code even steer this drone?

*7 to 9 November.* The whole project depended on this. A Mini 2 only talks to its remote, and the remote only to a phone or
tablet. So I built an Android app that sits in between: it takes speeds from the laptop, and passes them on to the drone.

![The tablet app: camera picture, height and speed, connection log, stop button and colour wheel](docs/pictures/tablet-app.jpg)

<p align="center"><em>The app on 8 November, the evening its colour wheel first changed the real light.</em></p>

The app is also the safety net. It never lets the drone go faster than 1 m/s, or 0.5 m/s up and down. When it hears nothing
from the laptop for 0.3 seconds, it tells the drone to hover. A mistake on the laptop can't get past that.

First the drone refused to start its motors. After a firmware update it did. Then it couldn't hold still, because the room
was too dark for the sensors in its belly. A lamp on the floor solved that, and on 9 November it moved for the first time
because a program said so.

## 5. First eyes: webcams

*9 to 19 November.* It could move, but not see. So a webcam had to find the light. Its first report was "LED found in 150
of 150 frames". It was following a chair.

![Three webcam pictures: the tracker's circle on a chair, on a lamp, and on the light](docs/pictures/webcam-chair-lamp-light.jpg)

With the lights off, it worked. On 14 November the camera steered the drone for the first time. Watch it drift away, get one
push to measure how far it moves in the picture, and then stay on the orange cross:

<img src="docs/pictures/webcam-first-hold.gif" width="100%" alt="The drone drifts away from its home point, gets one push, and is then held there by the code">

<p align="center"><em>A real flight, twice as fast.</em></p>

But a drawing has gaps, where the light is off. And with the light off, a webcam sees nothing at all.

## 6. Better eyes: two sensors from an old VR headset

*19 November to 2 December.* Motion-capture studios follow movement with infrared: cameras that see only markers, and black
everywhere else. I already had two cameras like that. They belong to an **Oculus Rift** and were made to follow a headset,
never a drone. At the start I had crossed them off as too much work.

It was. To Windows, such a sensor isn't even a camera. The people behind the open-source
[OpenHMD](https://github.com/thaytan/OpenHMD) driver had worked out how it talks, and that was my map. From there it took:

- another USB driver, because with the first one every single picture failed
- a program of its own that starts the sensor and reads its pictures, without a headset
- one USB controller per sensor, because two on the same one don't fit: one picture froze

| <img src="docs/pictures/rift-sensor-in-hand.jpg" width="270" alt="A black cylinder with a dark glass front, held in a hand, with a second one behind it"> | <img src="docs/pictures/first-picture-of-a-rift-sensor.jpg" width="270" alt="A nearly black picture with only a bright window"> | <img src="docs/pictures/infrared-light-seen-by-a-sensor.gif" width="270" alt="An infrared light flashing in a black picture"> |
|:---:|:---:|:---:|
| One of the two sensors | The first picture. Only daylight through a window gets in | An infrared light in front of a sensor. Our eyes see nothing |

Then a new problem: every light bulb glows in infrared too. So the drone got a marker that does something no lamp does. I took the LED
out of a TV remote and put it in a ping-pong ball, so it glows in all directions, and it **blinks four times a second**.

| ![A TV remote taken apart](docs/pictures/marker-1-remote.jpg) | ![The infrared LED between two fingers](docs/pictures/marker-2-led.jpg) | ![The LED next to an opened ping-pong ball](docs/pictures/marker-3-ball.jpg) |
|:---:|:---:|:---:|
| Open the remote | Take out the LED | Put it in the ball |

The program looks for that rhythm. Once it has found the ball, it predicts where it will be in the next picture and looks only
there. A spot that forgets to blink is a lamp, and is dropped. About 46 times a second, for both sensors, also when the
drawing light is off.

Today the marker has its own place on the box, so it always sits at the same spot:

| <img src="docs/pictures/box-v10-printed-led.jpg" width="400" alt="The black printed lid of the box, with the infrared LED standing in a round mount"> | <img src="docs/pictures/box-v10-printed-ball.jpg" width="400" alt="The ping-pong ball placed on the round mount of the lid"> |
|:---:|:---:|
| The infrared LED on the lid of version 10 | The ball goes over it |

**[How the sensors were brought to life, day by day →](experiments/rift-sensor/README.md)**

## 7. Into the ceiling

*3 December.* The first flight on the new eyes.

| <img src="docs/pictures/take-off.gif" width="400" alt="The drone takes off from a wooden floor, with a green light on its nose and a white ball on its back"> | <img src="docs/pictures/drone-with-light-and-marker.jpg" width="400" alt="The drone hovering with its light on and the white ball on top"> |
|:---:|:---:|
| Later that evening. Taken off by hand, with the light on its nose | The white ball on top is the marker |

It held its place. It started a circle. And then it flew towards the ceiling. This is what the program saw:

![Two sensor views. On the left the circle jumps down and away, on the right it climbs steadily](docs/pictures/climb-to-the-ceiling.gif)

<p align="center"><em>Left, the front sensor: its circle jumps to another light, far below. Right, the side sensor: the real drone is climbing.</em></p>

The front sensor had followed the wrong light. It looked too low, so the program steered up, at full speed, until I took over
with the remote. In the days after, the program learned when not to trust a sensor:

- a marker that jumps further than a drone can fly is not believed
- neither is one that is too far from home, or when the two sensors disagree about the height
- a direction that can't be trusted hovers
- when a sensor sees nothing for 5 seconds, the pilot gets the drone back

It also learned to **calibrate** itself. The drone flies small moves around its home point, out and back in every direction,
and measures what each one looks like in both sensors. If two moves don't agree, it refuses and says why.

Nine days later it flew two full circles, on average within 3 cm of the line. By its own ruler, that is, and that ruler
will come back in chapter 10.

## 8. A cube in the air

*12 December.* The program now knew where the drone was, but not where the walls were. So I showed it. I flew the drone to
the eight corners of the space where it may fly and pressed a key in each one. The program joins them into a see-through
cube, drawn straight over what the sensors see:

![Both live sensor pictures with the marked flight space drawn over them in blue, the marker circled, and lamps circled in red](docs/pictures/flight-space-live.png)

<p align="center"><em>The real sensors, on 13 December. Green and yellow: the marker. Red: another bright light, not to be trusted. The faint spots below: the marker's own light on the floor.</em></p>

It isn't a neat cube, because I flew it by hand. The first version ignored that, and used a straight box that fitted inside.
The drone kept bouncing against a wall that wasn't there. Now both sensors together work out where it is between the eight
corners, so the crooked walls themselves count. It never steers closer to them than 10 cm.

This is that same space, in real measurements, with a drawing in it:

<p align="center"><img src="docs/pictures/flight-space-turning.gif" width="720" alt="The marked flight space turning slowly, about two metres on each side, with the planned sea drawing inside"></p>

Before a flight, the program looks for the spot in this space where the drawing has the most room, and makes it as large as
will fit.

## 9. A copy of my room

*11 to 13 December.* Every real test costs a battery, and sometimes a wall. So the room got a copy: the same corners, the same
two sensors, and a simulated drone that drifts. The program that flies the real drone doesn't notice the difference. Here it
practises a sitting fox, drawn in one line:

![Left the flight space as a sensor sees it, with the planned fox; right the same room in 3D, where the simulated drone draws it](docs/pictures/simulated-room-fox.gif)

<p align="center"><em>Simulation. Left, what the program sees. Right, the same moment in 3D. About ten times
as fast.</em></p>

It works the other way around too. Every real flight writes a log, and a small program reads from it how the drone really
behaves. It answers a command after about 0.56 seconds sideways, and 0.31 seconds up and down.

## 10. The night it started to draw

*13 December, from late afternoon until one in the morning.*

In the copy, the drone wrote a whole word. In the real room, nothing happened: the router had given the tablet and the light new addresses.
Then someone stepped in front of a sensor, and the drone hit the wall. It survived. The flight after that drew six letters,
almost on top of each other.

Then the word came out too small, while the room seemed to have space left. One edge of the cube was 78 cm, the program said.
In the room, that same edge is 1.70 m. The ruler was wrong: it trusted the drone to fly exactly as far as it was asked, and
the drone flies further. Measured with both sensors together, the sides of the space were almost twice as long, and the word grew to 1.8 m.

You could read it. But every line shook, and the obvious suspects were innocent. The cause was
**politeness**. As soon as the drone was 2 cm behind, the drawing stopped to wait for it, all the way through. So I let it
wait less:

![Pace of the drawing in two flights: the word stops and goes for 202 seconds, the sea runs near full speed for 122 seconds](docs/pictures/pace-word-and-sea.svg)

At four minutes past one, it drew the sea. One flight, 122 seconds, and calm lines at last.

![The same flight, replayed line by line from the flight log, as seen by both sensors](docs/pictures/sea-flight-replay.svg)

<p align="center"><em>That flight, replayed from its log: where both sensors saw the drone, in the colour its light was told to have.</em></p>

**[Read the full story of that night →](docs/story-2026-12-13.md)**

---

## Where it stands

| Flown for real, 13 and 14 December | Time | Shake of the line, half the time below |
|---|---|---|
| A word | 102 s | 1.1 cm |
| The word with rays around it | 145 s | 2.4 cm |
| The same, 1.8 m wide | 202 s | 1.4 cm |
| **The sea, in 3D** | **122 s** | **0.7 cm** |

Shake is how much a line trembles, not how far it is from its place. For the 1.8 m word, that distance was typically 8 cm.

**Not right yet.** The light switches about 0.3 seconds too early; you can see it in the tail of the fish. And the
calibration still uses that wrong ruler, so drawings stay inside the walls, but come out stretched.

**Next.** Exact light timing, a bigger space, and these two. They are ready, but have not flown yet.

![A black hole and a water lily, as calculated](docs/pictures/next-black-hole-and-water-lily.jpg)

<p align="center"><em>Calculated, not photographed: a black hole and a water lily.</em></p>

## Everything that was built

| Program | What it does | Made with |
|---|---|---|
| [`lpd_tracker`](engine/apps/tracker_main.cpp) | Flies: checks the sensors, calibrates, holds its place, follows the drawing, switches the light | C++20, OpenCV |
| [`rift_view`](experiments/rift-sensor) | Reads both Rift sensors, finds and follows the marker | C++20, libusb |
| [`lpd_room_sim`](engine/apps/room_sim_main.cpp) | The copy of the room, to practise in | C++20 |
| [`lpd_flight_fit`](engine/apps/flight_fit_main.cpp) | Learns from a flight log how the drone behaves | C++20 |
| [`lpd_shape_path`](engine/apps/shape_path_main.cpp), [`lpd_word_path`](engine/apps/word_path_main.cpp) | Turn shapes and words into drawings | C++20 |
| [Viewer](viewer) | Shows drawings and the simulated room in 3D | TypeScript, three.js |
| [Tablet app](bridge-android) | Passes commands to the drone, guards the speed | Kotlin, DJI Mobile SDK |
| [Light](firmware/esp32-light) | Colour over WiFi, and the blinking marker | Arduino C++ |

184 automated tests check the engine, from the walls to the drift.

A drawing is just a text file, so anyone can make one:

```
# time_s right_m forward_m up_m  red green blue white
0.00     0.00    0.00      0.00  0   0     0    0
4.00     0.40    0.00      0.00  0   0     255  0
8.00     0.40    0.00      0.40  0   0     0    0
```

## Read on

- **[Build guide](docs/build-guide.md)**: from loose parts to your first drawing. The simulator needs no drone at all.
- **[Project report](docs/project-report.md)**: what works, how well, and why it was built this way.
- **[Journey log](docs/journey-log.md)**: every step, including everything that went wrong.

---

<sub>Built on [OpenCV](https://opencv.org), [libusb](https://libusb.info),
[GoogleTest](https://github.com/google/googletest), [Rerun](https://rerun.io), [three.js](https://threejs.org) and the DJI
Mobile SDK. Reading the Rift sensors is based on the open driver by Philipp Zabel and Jan Schmidt in
[OpenHMD](https://github.com/thaytan/OpenHMD) (Boost Software License 1.0).</sub>
