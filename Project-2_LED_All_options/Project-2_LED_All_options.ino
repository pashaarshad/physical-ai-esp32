#include <WiFi.h>
#include <WebServer.h>

// =====================================
// AP SMART LED - PROJECT 03
// =====================================

// External LED connected to GPIO 18
#define LED_PIN 18

// AP Wi-Fi settings (OPEN NETWORK)
const char* AP_NAME = "AP Smart LED";

// Optional home Wi-Fi credentials.
// Leave empty to use AP mode only.
const char* HOME_SSID = "";
const char* HOME_PASSWORD = "";

// Web server
WebServer server(80);

// LED settings
bool ledPower = true;
bool ledState = false;

int brightness = 75;
int blinkSpeed = 500;

String ledMode = "blink";

unsigned long previousBlinkTime = 0;

// PWM settings
const int PWM_FREQUENCY = 5000;
const int PWM_RESOLUTION = 8;

// =====================================
// LED CONTROL
// =====================================

void applyLED() {
  if (!ledPower || ledMode == "off") {
    ledState = false;
    ledcWrite(LED_PIN, 0);
    return;
  }

  if (ledMode == "on") {
    ledState = true;
    int duty = map(brightness, 0, 100, 0, 255);
    ledcWrite(LED_PIN, duty);
    return;
  }

  if (ledMode == "blink") {
    if (ledState) {
      int duty = map(brightness, 0, 100, 0, 255);
      ledcWrite(LED_PIN, duty);
    } else {
      ledcWrite(LED_PIN, 0);
    }
  }
}

// =====================================
// BLINKING ENGINE
// =====================================

void updateLED() {
  if (!ledPower || ledMode != "blink") {
    return;
  }

  unsigned long currentTime = millis();

  if (currentTime - previousBlinkTime >=
      (unsigned long)blinkSpeed) {

    previousBlinkTime = currentTime;

    ledState = !ledState;

    applyLED();
  }
}

// =====================================
// JSON STATE
// =====================================

void sendState() {
  String json = "{";

  json += "\"power\":";
  json += (ledPower ? "true" : "false");

  json += ",\"brightness\":";
  json += String(brightness);

  json += ",\"speed\":";
  json += String(blinkSpeed);

  json += ",\"mode\":\"";
  json += ledMode;
  json += "\"";

  json += ",\"ledState\":";
  json += (ledState ? "true" : "false");

  json += ",\"apIP\":\"";
  json += WiFi.softAPIP().toString();
  json += "\"";

  json += ",\"homeConnected\":";
  json += (WiFi.status() == WL_CONNECTED ? "true" : "false");

  json += "}";

  server.send(200, "application/json", json);
}

// =====================================
// DASHBOARD HTML
// =====================================

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport"
content="width=device-width, initial-scale=1">

<title>AP Smart LED</title>

<style>
* {
  box-sizing: border-box;
}

body {
  margin: 0;
  padding: 20px;
  background: #101827;
  color: white;
  font-family: Arial, sans-serif;
}

.container {
  max-width: 650px;
  margin: auto;
}

header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 10px;
}

h2 {
  margin: 10px 0;
}

.subtitle {
  color: #9caec4;
  font-size: 14px;
}

.status {
  color: #38d989;
  font-size: 13px;
}

.card {
  background: #202c40;
  padding: 20px;
  margin-top: 18px;
  border-radius: 18px;
  border: 1px solid #35445b;
}

.light {
  background: #344054;
  text-align: center;
  padding: 25px;
  font-size: 65px;
  border-radius: 8px;
}

.light.on {
  background: #159f50;
}

.state {
  text-align: center;
  font-size: 23px;
  font-weight: bold;
  margin: 15px;
}

.buttons {
  display: flex;
  gap: 10px;
  flex-wrap: wrap;
}

button {
  flex: 1;
  min-width: 100px;
  padding: 14px;
  border: none;
  border-radius: 10px;
  color: white;
  font-weight: bold;
  cursor: pointer;
  margin-top: 8px;
}

.green {
  background: #16a34a;
}

.red {
  background: #dc2626;
}

.blue {
  background: #2563eb;
}

.gray {
  background: #475569;
}

input[type=range] {
  width: 100%;
  accent-color: #22c55e;
  margin: 18px 0;
}

.value {
  color: #4ade80;
  float: right;
  font-weight: bold;
}

small {
  color: #9caec4;
}

.info {
  color: #9caec4;
  line-height: 1.8;
  overflow-wrap: anywhere;
}
</style>
</head>

<body>

<div class="container">

<header>
  <h2>⚡ AP Smart LED</h2>
  <span class="status" id="connection">
    Connected
  </span>
</header>

<p class="subtitle">
ESP32 Wi-Fi Lighting Controller
</p>

<div class="card">

  <p class="subtitle">LED POWER STATUS</p>

  <div class="light" id="light">
    💡
  </div>

  <div class="state" id="state">
    BLINKING
  </div>

  <div class="buttons">
    <button class="green"
      onclick="control('on')">
      TURN ON
    </button>

    <button class="red"
      onclick="control('off')">
      TURN OFF
    </button>
  </div>

</div>

<div class="card">

  <h3>☀️ Brightness
    <span class="value" id="brightnessValue">
      75%
    </span>
  </h3>

  <input type="range"
    min="0" max="100"
    value="75"
    id="brightness"
    oninput="setBrightness(this.value)"
    onchange="control('brightness')">

  <small>Adjust LED intensity</small>

</div>

<div class="card">

  <h3>⚡ Lighting Modes</h3>

  <div class="buttons">
    <button class="blue"
      onclick="control('blink')">
      BLINK
    </button>

    <button class="green"
      onclick="control('on')">
      CONSTANT ON
    </button>

    <button class="gray"
      onclick="control('off')">
      OFF
    </button>
  </div>

</div>

<div class="card">

  <h3>⏱️ Blinking Speed</h3>

  <p>
    <span class="value" id="speedValue">
      500 ms
    </span>
  </p>

  <input type="range"
    min="100" max="2000"
    step="50"
    value="500"
    id="speed"
    oninput="setSpeed(this.value)"
    onchange="control('speed')">

  <small>
    Lower value = Faster blinking
  </small>

</div>

<div class="card">

  <h3>📡 Wi-Fi Information</h3>

  <div class="info">
    Network: AP Smart LED<br>
    AP Address: <span id="apIP">192.168.4.1</span><br>
    Home Wi-Fi: <span id="homeWiFi">Checking...</span>
  </div>

</div>

</div>

<script>

let brightness = 75;
let speed = 500;

function setBrightness(value) {
  brightness = Number(value);
  document.getElementById("brightnessValue")
    .innerText = brightness + "%";
}

function setSpeed(value) {
  speed = Number(value);
  document.getElementById("speedValue")
    .innerText = speed + " ms";
}

async function control(action) {

  let params = new URLSearchParams();

  params.set("action", action);
  params.set("brightness", brightness);
  params.set("speed", speed);

  try {

    let response = await fetch(
      "/api/control?" + params.toString()
    );

    if (!response.ok) throw new Error("Request failed");

    await response.json();
    await refresh();

  } catch(error) {
    document.getElementById("connection")
      .innerText = "Connection error";
  }
}

async function refresh() {

  try {

    let response = await fetch("/api/state");

    if (!response.ok) throw new Error("Offline");

    let data = await response.json();

    brightness = data.brightness;
    speed = data.speed;

    document.getElementById("brightness").value =
      brightness;

    document.getElementById("speed").value =
      speed;

    document.getElementById("brightnessValue")
      .innerText = brightness + "%";

    document.getElementById("speedValue")
      .innerText = speed + " ms";

    document.getElementById("state")
      .innerText =
      data.mode === "blink" ? "BLINKING" :
      data.mode === "on" ? "ON" : "OFF";

    document.getElementById("light")
      .classList.toggle("on", data.ledState);

    document.getElementById("connection")
      .innerText = "● Connected";

    document.getElementById("apIP")
      .innerText = data.apIP;

    document.getElementById("homeWiFi")
      .innerText = data.homeConnected ?
      "Connected" : "Not connected";

  } catch(error) {

    document.getElementById("connection")
      .innerText = "● Offline";

  }
}

refresh();
setInterval(refresh, 1000);

</script>

</body>
</html>
)HTML";

// =====================================
// WEB CONTROL API
// =====================================

void handleControl() {

  String action = server.arg("action");

  if (server.hasArg("brightness")) {
    brightness = constrain(
      server.arg("brightness").toInt(),
      0, 100
    );
  }

  if (server.hasArg("speed")) {
    blinkSpeed = constrain(
      server.arg("speed").toInt(),
      100, 2000
    );
  }

  if (action == "on") {
    ledPower = true;
    ledMode = "on";
    ledState = true;
  }

  else if (action == "off") {
    ledPower = false;
    ledMode = "off";
    ledState = false;
  }

  else if (action == "blink") {
    ledPower = true;
    ledMode = "blink";
    ledState = true;
    previousBlinkTime = millis();
  }

  else if (action == "brightness" ||
           action == "speed") {
    // Keep current mode.
  }

  applyLED();

  server.send(
    200,
    "application/json",
    "{\"success\":true}"
  );
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // Configure external LED PWM
  ledcAttach(
    LED_PIN,
    PWM_FREQUENCY,
    PWM_RESOLUTION
  );

  // DEFAULT STARTUP MODE: BLINK
  ledPower = true;
  ledMode = "blink";
  ledState = true;

  previousBlinkTime = millis();

  applyLED();

  // Start both Wi-Fi modes
  WiFi.mode(WIFI_AP_STA);

  // Start password-free access point
  bool apStarted = WiFi.softAP(AP_NAME);

  Serial.println();
  Serial.println("==========================");
  Serial.println("AP SMART LED");
  Serial.println("==========================");

  if (apStarted) {
    Serial.println("AP Wi-Fi started");
    Serial.print("Network: ");
    Serial.println(AP_NAME);

    Serial.print("Dashboard IP: ");
    Serial.println(WiFi.softAPIP());
  }

  // Optional home Wi-Fi connection
  if (strlen(HOME_SSID) > 0) {

    WiFi.begin(HOME_SSID, HOME_PASSWORD);

    Serial.println("Connecting to home Wi-Fi...");
  }

  // Dashboard routes
  server.on("/", HTTP_GET, []() {
    server.send_P(
      200,
      "text/html",
      PAGE
    );
  });

  server.on("/api/state", HTTP_GET, sendState);

  server.on("/api/control", HTTP_GET, handleControl);

  server.begin();

  Serial.println("Web server started");
  Serial.println("Default LED mode: BLINK");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  server.handleClient();

  // Always execute, regardless of Wi-Fi status
  updateLED();

}

