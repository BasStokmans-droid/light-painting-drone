// LED light on the drone: ESP32-C3 + SK6812 RGBW strip.
// Sets its colour from a web page (port 80) or from UDP text "r g b w" (port 4210).
// Also drives an infrared marker LED for the tracking cameras (experiment, see
// experiments/rift-sensor): UDP "ir on", "ir off" or "ir beacon" (the default: on, with a short
// off every quarter second, so the cameras can tell it apart from a lamp or the sun).
//
// Copy secrets.h.example to secrets.h and fill in your WiFi name and password.
// Wiring: GPIO 10 -> 300-330 ohm -> strip DIN; ESP GND and strip GND connected together.
//         GPIO 4 -> 100 ohm -> infrared LED long leg (+); short leg (-) -> GND.

#include <WiFi.h>
#include <WebServer.h>
#include <WiFiUdp.h>
#include <ESPmDNS.h>
#include <Adafruit_NeoPixel.h>

#include "secrets.h"

#define DATA_PIN   10
#define NUM_PIXELS 8
#define UDP_PORT   4210
#define IR_PIN     4

// The infrared marker. Beacon: on for 200 ms, off for 50 ms, over and over. Almost always visible,
// but with a rhythm nothing else in the room has.
enum IrMode { IR_OFF, IR_ON, IR_BEACON };
IrMode irMode = IR_BEACON;
const unsigned long IR_PERIOD_MS = 250;
const unsigned long IR_OFF_MS = 50;

Adafruit_NeoPixel strip(NUM_PIXELS, DATA_PIN, NEO_GRBW + NEO_KHZ800);
WebServer server(80);
WiFiUDP udp;

void setColor(int r, int g, int b, int w) {
  strip.fill(strip.Color(r, g, b, w));
  strip.show();
}

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Drone light</title></head>
<body style="font-family:sans-serif;text-align:center">
<h2>Drone light</h2>
<input type="color" id="c" value="#00ff00" style="width:200px;height:200px">
<p>White <input type="range" id="w" min="0" max="255" value="0"></p>
<script>
function send(){
  const h=document.getElementById('c').value;
  const r=parseInt(h.substr(1,2),16), g=parseInt(h.substr(3,2),16), b=parseInt(h.substr(5,2),16);
  const w=document.getElementById('w').value;
  fetch(`/set?r=${r}&g=${g}&b=${b}&w=${w}`);
}
document.getElementById('c').addEventListener('input', send);
document.getElementById('w').addEventListener('input', send);
</script></body></html>
)rawliteral";

void updateIr() {
  bool on = irMode == IR_ON ||
            (irMode == IR_BEACON && millis() % IR_PERIOD_MS >= IR_OFF_MS);
  digitalWrite(IR_PIN, on ? HIGH : LOW);
}

void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleSet() {
  setColor(server.arg("r").toInt(), server.arg("g").toInt(),
           server.arg("b").toInt(), server.arg("w").toInt());
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN, OUTPUT);
  digitalWrite(IR_PIN, LOW);
  strip.begin();
  strip.setBrightness(40);
  setColor(0, 0, 0, 0);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // lower power is more stable on the SuperMini's small antenna

  // Blink red while connecting: visible feedback without a PC.
  while (WiFi.status() != WL_CONNECTED) {
    updateIr();
    setColor(40, 0, 0, 0); delay(250);
    setColor(0, 0, 0, 0);  delay(250);
    Serial.print(".");
  }

  setColor(0, 80, 0, 0);  // green = connected
  Serial.println();
  Serial.print("Connected! IP: ");
  Serial.println(WiFi.localIP());

  MDNS.begin("dronelight");
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();
  udp.begin(UDP_PORT);
}

void loop() {
  server.handleClient();
  updateIr();

  int size = udp.parsePacket();
  if (size) {
    char buf[32];
    int len = udp.read(buf, sizeof(buf) - 1);
    buf[len] = 0;
    int r, g, b, w;
    if (strcmp(buf, "ir on") == 0) {
      irMode = IR_ON;
    } else if (strcmp(buf, "ir off") == 0) {
      irMode = IR_OFF;
    } else if (strcmp(buf, "ir beacon") == 0) {
      irMode = IR_BEACON;
    } else if (sscanf(buf, "%d %d %d %d", &r, &g, &b, &w) == 4) {
      setColor(r, g, b, w);
    }
  }
}
