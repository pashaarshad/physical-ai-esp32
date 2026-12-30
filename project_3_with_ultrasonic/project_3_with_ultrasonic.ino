#include <WiFi.h>
#include <WebServer.h>

// =====================================
// PROJECT 04 - SMART OBSTACLE RADAR
// =====================================

#define LED_PIN  18   // D18 - External LED
#define TRIG_PIN 5    // D5  - HC-SR04 TRIG
#define ECHO_PIN 19   // D19 - HC-SR04 ECHO (via 1k + 2.2k divider)

const char* AP_NAME = "AP Smart LED";
WebServer server(80);

// Sensor & detection state
float distanceCm = 0.0;
float prevDistanceCm = 0.0;
unsigned long lastEchoUs = 0;
bool outOfRange = true;
bool objectDetected = false;
int detectThresholdCm = 50;   // Object detected if <= 50 cm

// LED blink timing (Default = Blink, Detected = Continuous ON)
unsigned long lastMeasureMs = 0;
unsigned long lastBlinkMs = 0;
bool ledBlinkState = false;

// =====================================
// ULTRASONIC MEASUREMENT (HC-SR04)
// =====================================

void measureDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
  lastEchoUs = duration;

  if (duration == 0) {
    outOfRange = true;
    objectDetected = false;
    return;
  }

  float rawCm = (duration * 0.0343f) / 2.0f;
  if (rawCm < 2.0f || rawCm > 400.0f) {
    outOfRange = true;
    objectDetected = false;
    return;
  }

  prevDistanceCm = distanceCm;
  distanceCm = outOfRange ? rawCm : (distanceCm * 0.55f + rawCm * 0.45f);
  outOfRange = false;
  objectDetected = (distanceCm <= (float)detectThresholdCm);
}

// =====================================
// LED STATUS ENGINE (GPIO 18)
// =====================================

void updateLED() {
  if (objectDetected) {
    // Object detected -> Continuous ON
    digitalWrite(LED_PIN, HIGH);
    return;
  }

  // Default (no object) -> Blinking to show program is running
  unsigned long now = millis();
  if (now - lastBlinkMs >= 500) {
    lastBlinkMs = now;
    ledBlinkState = !ledBlinkState;
    digitalWrite(LED_PIN, ledBlinkState ? HIGH : LOW);
  }
}

// =====================================
// JSON API
// =====================================

void sendState() {
  String motion = "STATIONARY";
  float delta = distanceCm - prevDistanceCm;
  if (!outOfRange && fabsf(delta) >= 1.5f) {
    motion = (delta < 0) ? "APPROACHING" : "MOVING AWAY";
  }

  String json = "{";
  json += "\"distanceCm\":" + String(distanceCm, 1);
  json += ",\"echoUs\":" + String(lastEchoUs);
  json += ",\"outOfRange\":" + String(outOfRange ? "true" : "false");
  json += ",\"objectDetected\":" + String(objectDetected ? "true" : "false");
  json += ",\"thresholdCm\":" + String(detectThresholdCm);
  json += ",\"motion\":\"" + motion + "\"";
  json += ",\"apIP\":\"" + WiFi.softAPIP().toString() + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

void handleControl() {
  if (server.hasArg("thresholdCm")) {
    detectThresholdCm = constrain(server.arg("thresholdCm").toInt(), 5, 200);
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

// =====================================
// FULL FRONTEND + A-Z DOCS (SKY EDITION)
// =====================================

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Project 04 — HC-SR04 Radar &amp; A-Z Docs</title>
<style>
  :root {
    --glass: rgba(255, 255, 255, 0.80);
    --glass-strong: rgba(255, 255, 255, 0.92);
    --glass-border: rgba(255, 255, 255, 0.95);
    --ink: #0f172a;
    --ink-soft: #475569;
    --accent: #0284c7;
    --shadow-3d: 0 20px 45px -15px rgba(14, 116, 144, 0.28), 0 4px 12px rgba(15, 23, 42, 0.06);
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    min-height: 100vh;
    background: linear-gradient(180deg, #0284c7 0%, #38bdf8 36%, #bae6fd 72%, #f0f9ff 100%);
    color: var(--ink);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    padding: 20px 16px 40px;
    line-height: 1.55;
    overflow-x: hidden;
    position: relative;
  }
  .sky-stage { position: fixed; inset: 0; pointer-events: none; overflow: hidden; z-index: 0; perspective: 900px; }
  .sun-glow {
    position: absolute; top: -70px; right: 8%; width: 240px; height: 240px; border-radius: 50%;
    background: radial-gradient(circle, rgba(254, 249, 195, 0.95) 0%, rgba(253, 224, 71, 0.4) 40%, rgba(255,255,255,0) 72%);
  }
  .cloud { position: absolute; background: rgba(255,255,255,0.72); border-radius: 999px; }
  .cloud::before, .cloud::after { content: ""; position: absolute; background: inherit; border-radius: 50%; }
  .c1 { width: 200px; height: 54px; top: 8%; left: -240px; animation: drift 48s linear infinite; }
  .c1::before { width: 88px; height: 88px; top: -40px; left: 30px; }
  .c1::after { width: 64px; height: 64px; top: -26px; left: 98px; }
  @keyframes drift { from { transform: translateX(0); } to { transform: translateX(calc(100vw + 340px)); } }
  .horizon-3d {
    position: absolute; bottom: -120px; left: -15%; width: 130%; height: 300px;
    background-image: linear-gradient(to right, rgba(2,132,199,0.14) 1px, transparent 1px),
                      linear-gradient(to bottom, rgba(2,132,199,0.14) 1px, transparent 1px);
    background-size: 46px 46px; transform: rotateX(72deg); transform-origin: bottom center;
  }
  .app { position: relative; z-index: 1; max-width: 960px; margin: 0 auto; }
  .topbar, .card, .footer, .docs-cta {
    background: var(--glass); backdrop-filter: blur(16px);
    border: 1px solid var(--glass-border); border-radius: 20px; box-shadow: var(--shadow-3d);
  }
  .topbar {
    background: var(--glass-strong); display: flex; justify-content: space-between; align-items: center;
    gap: 12px; flex-wrap: wrap; padding: 14px 20px; margin-bottom: 16px;
  }
  .topbar h1 { font-size: 1.12rem; font-weight: 800; }
  .topbar p { font-size: 0.78rem; color: var(--ink-soft); }
  .nav-tabs { display: inline-flex; gap: 6px; padding: 5px; background: rgba(14,165,233,0.12); border-radius: 14px; }
  .tab-btn {
    padding: 8px 14px; border: none; border-radius: 10px; font-weight: 700; font-size: 0.82rem;
    cursor: pointer; background: transparent; color: var(--ink-soft);
  }
  .tab-btn.active { background: #fff; color: var(--accent); box-shadow: 0 4px 12px rgba(2,132,199,0.2); }
  .page { display: none; }
  .page.active { display: block; }
  .grid { display: grid; grid-template-columns: repeat(12, 1fr); gap: 16px; }
  .col-5 { grid-column: span 5; }
  .col-7 { grid-column: span 7; }
  .col-6 { grid-column: span 6; }
  .col-12 { grid-column: span 12; }
  @media (max-width: 780px) { .col-5, .col-7, .col-6 { grid-column: span 12; } }
  .card { padding: 20px; }
  .card-title {
    display: flex; justify-content: space-between; align-items: center;
    font-size: 0.78rem; font-weight: 800; text-transform: uppercase;
    letter-spacing: 0.06em; color: var(--ink-soft); margin-bottom: 12px;
  }
  .badge {
    font-family: ui-monospace, monospace; font-size: 0.76rem; font-weight: 700;
    color: #0369a1; background: rgba(14,165,233,0.15); padding: 3px 10px; border-radius: 999px;
  }
  .distance-hero { display: flex; align-items: baseline; justify-content: center; gap: 8px; }
  .distance-num { font-size: 3.4rem; font-weight: 900; font-family: ui-monospace, monospace; }
  .zone-pill { display: inline-block; padding: 6px 16px; border-radius: 999px; font-size: 0.84rem; font-weight: 800; margin: 8px 0 12px; }
  .zone-safe { background: rgba(22,163,74,0.16); color: #15803d; }
  .zone-danger { background: rgba(220,38,38,0.18); color: #b91c1c; }
  .sonar-lane {
    position: relative; height: 82px; background: rgba(15,23,42,0.9);
    border-radius: 14px; overflow: hidden; display: flex; align-items: center; padding: 0 14px;
  }
  .sensor-node { width: 16px; height: 42px; border-radius: 6px; background: #38bdf8; }
  .pulse-wave {
    position: absolute; left: 22px; width: 22px; height: 22px; border-radius: 50%;
    border: 2px solid rgba(56,189,248,0.75); animation: sonar 1.6s linear infinite;
  }
  .pulse-wave.w2 { animation-delay: 0.8s; }
  @keyframes sonar { 0% { transform: translateX(0) scale(0.7); opacity: 0.95; } 100% { transform: translateX(320px) scale(2.3); opacity: 0; } }
  .object-marker {
    position: absolute; top: 14px; bottom: 14px; width: 15px; border-radius: 8px;
    background: #22c55e; transition: left 0.18s ease, background 0.2s ease;
  }
  .block-grid { display: grid; grid-template-columns: repeat(10, 1fr); gap: 8px; }
  @media (max-width: 560px) { .block-grid { grid-template-columns: repeat(5, 1fr); } }
  .d-block {
    height: 44px; border-radius: 10px; background: rgba(148,163,184,0.22);
    border: 1px solid rgba(255,255,255,0.65); display: flex; align-items: center; justify-content: center;
    font-family: ui-monospace, monospace; font-size: 0.7rem; font-weight: 800; color: var(--ink-soft);
    transition: all 0.18s ease;
  }
  .d-block.active-safe { background: #16a34a; color: #fff; transform: translateY(-3px); }
  .d-block.active-danger { background: #dc2626; color: #fff; transform: translateY(-4px); }
  .btn {
    padding: 10px 15px; border: none; border-radius: 12px; font-weight: 700;
    color: #fff; cursor: pointer; background: linear-gradient(145deg, #0ea5e9, #2563eb);
  }
  input[type="range"] { width: 100%; margin: 8px 0 12px; accent-color: var(--accent); }
  .stats { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
  .stat-box { background: rgba(255,255,255,0.68); border-radius: 12px; padding: 10px 12px; }
  .stat-box small { display: block; font-size: 0.72rem; color: var(--ink-soft); }
  .stat-box strong { font-family: ui-monospace, monospace; }
  .docs-cta {
    margin-top: 16px; display: flex; justify-content: space-between; align-items: center;
    gap: 12px; flex-wrap: wrap; padding: 16px 20px;
  }
  .wire-stage { background: #0b1220; border-radius: 16px; padding: 14px; overflow-x: auto; }
  .wire-svg { width: 100%; min-width: 640px; height: auto; display: block; }
  .wire-path { fill: none; stroke-width: 4; stroke-linecap: round; opacity: 0.85; transition: all 0.2s; }
  .wire-flow { fill: none; stroke-width: 4; stroke-dasharray: 8 14; stroke-linecap: round; animation: flowDash 1.1s linear infinite; }
  @keyframes flowDash { to { stroke-dashoffset: -22; } }
  .pin-cards { display: grid; grid-template-columns: repeat(4, 1fr); gap: 10px; margin-top: 12px; }
  @media (max-width: 720px) { .pin-cards { grid-template-columns: repeat(2, 1fr); } }
  .pin-card {
    padding: 12px; border-radius: 14px; background: rgba(255,255,255,0.75);
    border: 2px solid transparent; cursor: pointer; text-align: left;
  }
  .pin-card.selected { background: #fff; border-color: var(--accent); }
  .pin-detail {
    margin-top: 12px; padding: 12px 14px; border-radius: 12px;
    background: rgba(14,165,233,0.12); border: 1px solid rgba(14,165,233,0.28); font-size: 0.88rem;
  }
  .doc-list { padding-left: 18px; font-size: 0.9rem; }
  .doc-list li { margin-bottom: 8px; }
  .footer { margin-top: 18px; text-align: center; padding: 14px; font-size: 0.82rem; color: var(--ink-soft); font-weight: 600; }
  .footer strong { color: var(--ink); font-weight: 800; }
</style>
</head>
<body>
<div class="sky-stage" aria-hidden="true">
  <div class="sun-glow"></div><div class="cloud c1"></div><div class="horizon-3d"></div>
</div>

<div class="app">
  <header class="topbar">
    <div>
      <h1>Project 04 &mdash; Smart Obstacle Radar</h1>
      <p>HC-SR04 (D5 / D19) + Status LED (D18) &bull; Physical AI ESP32</p>
    </div>
    <nav class="nav-tabs">
      <button class="tab-btn active" id="tabRadar" onclick="switchPage('radar')">Live Radar</button>
      <button class="tab-btn" id="tabDocs" onclick="switchPage('docs')">A-Z Sensor &amp; Wiring Docs</button>
    </nav>
  </header>

  <main id="page-radar" class="page active">
    <div class="grid">
      <section class="card col-5" style="text-align:center;">
        <div class="card-title"><span>Live Distance</span><span class="badge" id="motionBadge">READY</span></div>
        <div class="distance-hero"><span class="distance-num" id="distCm">--</span><span>cm</span></div>
        <div class="zone-pill zone-safe" id="zonePill">SCANNING</div>
        <div class="sonar-lane">
          <div class="sensor-node"></div>
          <div class="pulse-wave"></div>
          <div class="pulse-wave w2"></div>
          <div class="object-marker" id="objMarker" style="left:50%;"></div>
        </div>
      </section>

      <section class="card col-7">
        <div class="card-title"><span>Proximity Grid (10 cm / Block)</span><span class="badge" id="gridSummary">0 / 20</span></div>
        <div class="block-grid" id="blockGrid"></div>
      </section>

      <section class="card col-6">
        <div class="card-title"><span>Detection Threshold</span><span class="badge" id="threshVal">50 cm</span></div>
        <input type="range" id="threshRange" min="10" max="180" value="50"
          oninput="document.getElementById('threshVal').textContent=this.value+' cm'"
          onchange="fetch('/api/control?thresholdCm='+this.value)">
        <p style="font-size:0.84rem; color:var(--ink-soft);">
          <strong>LED Behavior:</strong> Blinks when no object is detected (default). Turns <strong>Continuous ON</strong> when an object is within threshold.
        </p>
      </section>

      <section class="card col-6">
        <div class="card-title"><span>Telemetry</span><span class="badge" id="connPill">Connected</span></div>
        <div class="stats">
          <div class="stat-box"><small>Meters</small><strong id="distM">--</strong></div>
          <div class="stat-box"><small>Feet</small><strong id="distFt">--</strong></div>
          <div class="stat-box"><small>Echo Pulse</small><strong id="echoUs">--</strong></div>
          <div class="stat-box"><small>GPIO 18 LED</small><strong id="ledText">BLINKING</strong></div>
        </div>
      </section>
    </div>

    <div class="docs-cta">
      <div>
        <strong>Setup &amp; Sensor Documentation</strong>
        <p style="font-size:0.82rem; color:var(--ink-soft);">View animated wiring (VCC, GND, TRIG, ECHO, 1k&Omega; + 2.2k&Omega;) and A-Z guide.</p>
      </div>
      <button class="btn" onclick="switchPage('docs')">Open A-Z Docs &rarr;</button>
    </div>
  </main>

  <section id="page-docs" class="page">
    <div class="grid">
      <section class="card col-12">
        <div class="card-title"><span>Animated Wiring Diagram (1k&Omega; + 2.2k&Omega; + LED)</span><span class="badge">Click any pin</span></div>
        <div class="wire-stage">
          <svg class="wire-svg" viewBox="0 0 780 305">
            <rect x="28" y="34" width="180" height="240" rx="14" fill="#1e293b" stroke="#475569" stroke-width="2"/>
            <text x="118" y="62" text-anchor="middle" fill="#f8fafc" font-size="14" font-weight="bold">ESP32 DevKit V1</text>
            <circle cx="195" cy="105" r="6" fill="#ef4444"/><text x="180" y="109" text-anchor="end" fill="#fca5a5" font-size="11" font-family="monospace">VIN (5V)</text>
            <circle cx="195" cy="145" r="6" fill="#64748b"/><text x="180" y="149" text-anchor="end" fill="#cbd5e1" font-size="11" font-family="monospace">GND</text>
            <circle cx="195" cy="185" r="6" fill="#38bdf8"/><text x="180" y="189" text-anchor="end" fill="#7dd3fc" font-size="11" font-family="monospace">D5 (GPIO 5)</text>
            <circle cx="195" cy="225" r="6" fill="#22c55e"/><text x="180" y="229" text-anchor="end" fill="#86efac" font-size="11" font-family="monospace">D19 (GPIO 19)</text>
            <circle cx="195" cy="255" r="6" fill="#f59e0b"/><text x="180" y="259" text-anchor="end" fill="#fde68a" font-size="11" font-family="monospace">D18 (GPIO 18)</text>

            <path id="w-vcc" class="wire-path" stroke="#ef4444" d="M201 105 L540 105"/>
            <path class="wire-flow" stroke="#fecaca" d="M201 105 L540 105"/>
            <path id="w-gnd" class="wire-path" stroke="#94a3b8" d="M201 145 L540 145"/>
            <path class="wire-flow" stroke="#ffffff" d="M201 145 L540 145"/>
            <path id="w-trig" class="wire-path" stroke="#38bdf8" d="M201 185 L540 185"/>
            <path class="wire-flow" stroke="#e0f2fe" d="M201 185 L540 185"/>
            <path id="w-echo" class="wire-path" stroke="#22c55e" d="M540 225 L430 225 M370 225 L201 225"/>
            <path class="wire-flow" stroke="#bbf7d0" d="M540 225 L201 225"/>
            <rect x="370" y="216" width="60" height="18" rx="4" fill="#d97706" stroke="#fde68a"/>
            <text x="400" y="229" text-anchor="middle" fill="#fff" font-size="10" font-weight="bold">1k&Omega;</text>
            <path class="wire-path" stroke="#22c55e" d="M310 225 L310 145"/>
            <rect x="290" y="168" width="40" height="22" rx="4" fill="#b45309" stroke="#fde68a"/>
            <text x="310" y="183" text-anchor="middle" fill="#fff" font-size="10" font-weight="bold">2.2k&Omega;</text>

            <path class="wire-path" stroke="#f59e0b" d="M201 255 L420 255"/>
            <rect x="280" y="246" width="52" height="18" rx="4" fill="#92400e" stroke="#fde68a"/>
            <text x="306" y="259" text-anchor="middle" fill="#fff" font-size="10" font-weight="bold">220&Omega;</text>
            <circle cx="440" cy="255" r="14" fill="#22c55e" stroke="#bbf7d0" stroke-width="2"/>
            <text x="440" y="259" text-anchor="middle" fill="#052e16" font-size="10" font-weight="bold">LED</text>
            <path class="wire-path" stroke="#94a3b8" d="M440 241 L440 145"/>

            <rect x="540" y="75" width="210" height="180" rx="14" fill="#1d4ed8" stroke="#60a5fa" stroke-width="2"/>
            <circle cx="595" cy="125" r="28" fill="#cbd5e1"/><circle cx="595" cy="125" r="16" fill="#0f172a"/>
            <circle cx="695" cy="125" r="28" fill="#cbd5e1"/><circle cx="695" cy="125" r="16" fill="#0f172a"/>
            <text x="645" y="176" text-anchor="middle" fill="#fff" font-size="13" font-weight="bold">HC-SR04</text>
            <text x="556" y="109" fill="#fca5a5" font-size="11" font-family="monospace">VCC</text>
            <text x="556" y="149" fill="#e2e8f0" font-size="11" font-family="monospace">GND</text>
            <text x="556" y="189" fill="#7dd3fc" font-size="11" font-family="monospace">TRIG</text>
            <text x="556" y="229" fill="#86efac" font-size="11" font-family="monospace">ECHO</text>
          </svg>
        </div>
        <div class="pin-cards">
          <button class="pin-card selected" onclick="selectPin('vcc', this)"><strong>1. VCC &rarr; VIN</strong></button>
          <button class="pin-card" onclick="selectPin('gnd', this)"><strong>2. GND &rarr; GND</strong></button>
          <button class="pin-card" onclick="selectPin('trig', this)"><strong>3. TRIG &rarr; D5</strong></button>
          <button class="pin-card" onclick="selectPin('echo', this)"><strong>4. ECHO &rarr; D19</strong></button>
        </div>
        <div class="pin-detail" id="pinDetail"><strong>VCC &rarr; ESP32 VIN (5V):</strong> Powers the HC-SR04 ultrasonic sensor.</div>
      </section>

      <section class="card col-6">
        <div class="card-title"><span>How HC-SR04 Works</span><span class="badge">40 kHz</span></div>
        <ul class="doc-list">
          <li><strong>1. Trigger:</strong> ESP32 sends a 10 &mu;s pulse to <code>TRIG</code> (<code>D5</code>).</li>
          <li><strong>2. Ultrasonic Burst:</strong> Sensor emits 40 kHz sound waves.</li>
          <li><strong>3. Echo Return:</strong> <code>ECHO</code> (<code>D19</code>) stays HIGH for the round-trip time.</li>
          <li><strong>4. Distance:</strong> <code>(Time_&mu;s &times; 0.0343) / 2</code> cm (2–400 cm range).</li>
        </ul>
      </section>

      <section class="card col-6">
        <div class="card-title"><span>LED &amp; Hardware Logic</span><span class="badge">GPIO 18</span></div>
        <ul class="doc-list">
          <li><strong>Default (No Object):</strong> LED blinks every 500 ms to confirm the ESP32 program is alive.</li>
          <li><strong>Object Detected:</strong> LED switches to <strong>Continuous ON</strong> immediately.</li>
          <li><strong>Voltage Divider:</strong> <code>1k&Omega;</code> + <code>2.2k&Omega;</code> protects <code>D19</code> from 5V.</li>
          <li><strong>Common GND:</strong> LED, sensor, and <code>2.2k&Omega;</code> share the same <code>GND</code> rail.</li>
        </ul>
      </section>
    </div>

    <div class="docs-cta">
      <div><strong>Back to Live Sensor View</strong></div>
      <button class="btn" onclick="switchPage('radar')">&larr; Back to Live Radar</button>
    </div>
  </section>

  <footer class="footer"><strong>Arshad</strong> &bull; Creator &bull; <strong>Physical AI ESP32&trade;</strong></footer>
</div>

<script>
const $ = (id) => document.getElementById(id);
const pinInfo = {
  vcc: "<strong>VCC &rarr; ESP32 VIN (5V):</strong> Powers the HC-SR04 ultrasonic sensor.",
  gnd: "<strong>GND &rarr; Common GND Rail:</strong> Shared by HC-SR04, LED negative leg, 2.2k&Omega; resistor, and ESP32 GND.",
  trig: "<strong>TRIG &rarr; ESP32 D5 (GPIO 5):</strong> Direct wire for the 10 &mu;s trigger pulse.",
  echo: "<strong>ECHO &rarr; 1k&Omega; &rarr; D19 (with 2.2k&Omega; to GND):</strong> Safely steps 5V down for the 3.3V ESP32."
};

function switchPage(name) {
  $("page-radar").classList.toggle("active", name === "radar");
  $("page-docs").classList.toggle("active", name === "docs");
  $("tabRadar").classList.toggle("active", name === "radar");
  $("tabDocs").classList.toggle("active", name === "docs");
}

function selectPin(pin, el) {
  document.querySelectorAll(".pin-card").forEach(c => c.classList.remove("selected"));
  el.classList.add("selected");
  $("pinDetail").innerHTML = pinInfo[pin];
  ["vcc", "gnd", "trig", "echo"].forEach(p => {
    const w = $("w-" + p);
    w.style.opacity = (p === pin) ? "1" : "0.28";
    w.style.strokeWidth = (p === pin) ? "6" : "3.5";
  });
}

const grid = $("blockGrid");
for (let i = 1; i <= 20; i++) {
  const b = document.createElement("div");
  b.className = "d-block";
  b.id = "blk-" + i;
  b.textContent = (i * 10) + "cm";
  grid.appendChild(b);
}

async function refresh() {
  try {
    const res = await fetch("/api/state");
    const d = await res.json();
    $("connPill").textContent = "Connected";
    $("motionBadge").textContent = d.motion;
    $("echoUs").textContent = d.echoUs + " us";
    $("ledText").textContent = d.objectDetected ? "CONTINUOUS ON" : "BLINKING (Default)";

    if (d.outOfRange) {
      $("distCm").textContent = ">400";
      $("distM").textContent = ">4.00 m";
      $("distFt").textContent = ">13.1 ft";
      $("zonePill").className = "zone-pill zone-safe";
      $("zonePill").textContent = "NO OBJECT — LED BLINKING";
      for (let i = 1; i <= 20; i++) $("blk-" + i).className = "d-block";
      $("gridSummary").textContent = "20 / 20";
      return;
    }

    const cm = Math.round(d.distanceCm);
    $("distCm").textContent = d.distanceCm.toFixed(1);
    $("distM").textContent = (d.distanceCm / 100).toFixed(2) + " m";
    $("distFt").textContent = (d.distanceCm * 0.0328084).toFixed(2) + " ft";

    const pill = $("zonePill");
    pill.className = "zone-pill " + (d.objectDetected ? "zone-danger" : "zone-safe");
    pill.textContent = d.objectDetected ? "OBJECT DETECTED — LED ON" : "CLEAR — LED BLINKING";

    const pct = Math.min(92, Math.max(12, (cm / 200) * 85 + 8));
    const marker = $("objMarker");
    marker.style.left = pct + "%";
    marker.style.background = d.objectDetected ? "#ef4444" : "#22c55e";

    const activeBlocks = Math.min(20, Math.max(1, Math.ceil(cm / 10)));
    $("gridSummary").textContent = activeBlocks + " / 20";
    for (let i = 1; i <= 20; i++) {
      const blk = $("blk-" + i);
      blk.className = "d-block";
      if (i <= activeBlocks) blk.classList.add(d.objectDetected ? "active-danger" : "active-safe");
    }
  } catch {
    $("connPill").textContent = "Offline";
  }
}

setInterval(refresh, 200);
refresh();
</script>
</body>
</html>
)HTML";

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_NAME);

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/control", HTTP_GET, handleControl);
  server.begin();

  Serial.println("Project 04 Radar started at http://192.168.4.1");
}

void loop() {
  server.handleClient();
  if (millis() - lastMeasureMs >= 100) {
    lastMeasureMs = millis();
    measureDistance();
  }
  updateLED();
}