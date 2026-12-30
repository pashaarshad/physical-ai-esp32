  /*
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>

// =====================================
// AP SMART LED - PRO EDITION (PROJECT 03)
// =====================================

// External LED connected to GPIO 18
#define LED_PIN 18

// AP Wi-Fi settings (OPEN NETWORK)
const char* AP_NAME = "AP Smart LED";

// Optional home Wi-Fi credentials (leave empty for AP-only)
const char* HOME_SSID = "";
const char* HOME_PASSWORD = "";

// Web server on port 80
WebServer server(80);

// LED state & parameters
bool ledPower = true;
bool ledState = false;
int brightness = 75;          // 0 - 100 %
int speedMs = 500;            // 50 - 2000 ms
int currentDuty = 0;          // 0 - 255 PWM
String ledMode = "blink";     // on | off | blink | breathe | strobe

// Timing & effects state
unsigned long previousEffectTime = 0;
unsigned long breatheStartTime = 0;
uint8_t strobeStep = 0;

// Auto-off timer (0 = disabled)
unsigned long autoOffDurationMs = 0;
unsigned long autoOffStartMs = 0;

// PWM settings (ESP32 Arduino Core 3.x)
const int PWM_FREQUENCY = 5000;
const int PWM_RESOLUTION = 8;

// =====================================
// LED HARDWARE CONTROL
// =====================================

int maxDutyFromBrightness() {
  return map(constrain(brightness, 0, 100), 0, 100, 0, 255);
}

void writePwm(int duty) {
  currentDuty = constrain(duty, 0, 255);
  ledcWrite(LED_PIN, currentDuty);
  ledState = (currentDuty > 0);
}

void applyLED() {
  if (!ledPower || ledMode == "off") {
    writePwm(0);
    return;
  }

  if (ledMode == "on") {
    writePwm(maxDutyFromBrightness());
    return;
  }

  if (ledMode == "blink") {
    writePwm(ledState ? maxDutyFromBrightness() : 0);
    return;
  }
}

void updateLED() {
  unsigned long now = millis();

  // Check auto-off timer
  if (autoOffDurationMs > 0 && (now - autoOffStartMs >= autoOffDurationMs)) {
    autoOffDurationMs = 0;
    ledPower = false;
    ledMode = "off";
    writePwm(0);
    return;
  }

  if (!ledPower || ledMode == "off" || ledMode == "on") {
    return;
  }

  if (ledMode == "blink") {
    if (now - previousEffectTime >= (unsigned long)speedMs) {
      previousEffectTime = now;
      ledState = !ledState;
      writePwm(ledState ? maxDutyFromBrightness() : 0);
    }
    return;
  }

  if (ledMode == "breathe") {
    // Full breath cycle scales with speedMs (4x speedMs for smooth curve)
    unsigned long cycleMs = max((unsigned long)speedMs * 4UL, 600UL);
    float progress = (float)((now - breatheStartTime) % cycleMs) / (float)cycleMs;
    float wave = (sinf(progress * 2.0f * PI - (PI / 2.0f)) + 1.0f) * 0.5f;
    int duty = (int)roundf(wave * (float)maxDutyFromBrightness());
    writePwm(duty);
    return;
  }

  if (ledMode == "strobe") {
    // Double-flash pattern: ON-OFF-ON-PAUSE
    unsigned long stepDelay = (strobeStep == 3)
      ? (unsigned long)max(speedMs, 200)
      : (unsigned long)constrain(speedMs / 6, 40, 120);

    if (now - previousEffectTime >= stepDelay) {
      previousEffectTime = now;
      strobeStep = (strobeStep + 1) % 4;
      bool flashOn = (strobeStep == 0 || strobeStep == 2);
      writePwm(flashOn ? maxDutyFromBrightness() : 0);
    }
  }
}

// =====================================
// JSON TELEMETRY API
// =====================================

void sendState() {
  unsigned long remainingSec = 0;
  if (autoOffDurationMs > 0) {
    unsigned long elapsed = millis() - autoOffStartMs;
    if (elapsed < autoOffDurationMs) {
      remainingSec = (autoOffDurationMs - elapsed + 999) / 1000;
    }
  }

  String json = "{";
  json += "\"power\":" + String(ledPower ? "true" : "false");
  json += ",\"ledState\":" + String(ledState ? "true" : "false");
  json += ",\"mode\":\"" + ledMode + "\"";
  json += ",\"brightness\":" + String(brightness);
  json += ",\"speed\":" + String(speedMs);
  json += ",\"duty\":" + String(currentDuty);
  json += ",\"timerRemaining\":" + String(remainingSec);
  json += ",\"uptimeSec\":" + String(millis() / 1000);
  json += ",\"clients\":" + String(WiFi.softAPgetStationNum());
  json += ",\"freeHeapKb\":" + String(ESP.getFreeHeap() / 1024);
  json += ",\"chip\":\"" + String(ESP.getChipModel()) + "\"";
  json += ",\"apIP\":\"" + WiFi.softAPIP().toString() + "\"";
  json += ",\"homeConnected\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false");
  json += ",\"homeIP\":\"" + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("—")) + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

// =====================================
// WEB DASHBOARD (OFFLINE-READY SPA)
// =====================================

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>AP Smart LED — ESP32 Studio</title>
<style>
  :root {
    --bg: #070b14;
    --surface: rgba(17, 24, 39, 0.78);
    --surface-solid: #111827;
    --border: rgba(148, 163, 184, 0.14);
    --text: #f8fafc;
    --muted: #94a3b8;
    --accent: #38bdf8;
    --green: #22c55e;
    --amber: #f59e0b;
    --red: #ef4444;
    --purple: #a855f7;
    --glow: rgba(56, 189, 248, 0.18);
  }

  * { box-sizing: border-box; margin: 0; padding: 0; }

  body {
    min-height: 100vh;
    background:
      radial-gradient(circle at 15% 10%, var(--glow), transparent 42%),
      radial-gradient(circle at 85% 90%, rgba(168, 85, 247, 0.10), transparent 45%),
      var(--bg);
    color: var(--text);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Inter, sans-serif;
    padding: 20px 16px 40px;
    line-height: 1.5;
    transition: background 0.4s ease;
  }

  .app {
    max-width: 920px;
    margin: 0 auto;
  }

  
  .topbar {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 12px;
    flex-wrap: wrap;
    margin-bottom: 20px;
    padding: 14px 18px;
    background: var(--surface);
    backdrop-filter: blur(12px);
    border: 1px solid var(--border);
    border-radius: 16px;
  }

  .brand {
    display: flex;
    align-items: center;
    gap: 12px;
  }

  .brand-icon {
    width: 40px;
    height: 40px;
    border-radius: 12px;
    background: linear-gradient(135deg, #0ea5e9, #6366f1);
    display: grid;
    place-items: center;
    box-shadow: 0 6px 20px rgba(14, 165, 233, 0.35);
  }

  .brand h1 {
    font-size: 1.1rem;
    font-weight: 700;
    letter-spacing: -0.02em;
  }

  .brand p {
    font-size: 0.78rem;
    color: var(--muted);
  }

  .pill {
    display: inline-flex;
    align-items: center;
    gap: 8px;
    padding: 6px 12px;
    border-radius: 999px;
    font-size: 0.78rem;
    font-weight: 600;
    background: rgba(34, 197, 94, 0.12);
    color: #4ade80;
    border: 1px solid rgba(34, 197, 94, 0.25);
  }

  .pill.offline {
    background: rgba(239, 68, 68, 0.12);
    color: #f87171;
    border-color: rgba(239, 68, 68, 0.25);
  }

  .dot {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    background: currentColor;
    box-shadow: 0 0 8px currentColor;
  }


  .grid {
    display: grid;
    grid-template-columns: repeat(12, 1fr);
    gap: 16px;
  }

  .col-5 { grid-column: span 5; }
  .col-7 { grid-column: span 7; }
  .col-6 { grid-column: span 6; }
  .col-12 { grid-column: span 12; }

  @media (max-width: 760px) {
    .col-5, .col-7, .col-6 { grid-column: span 12; }
  }

  .card {
    background: var(--surface);
    backdrop-filter: blur(12px);
    border: 1px solid var(--border);
    border-radius: 18px;
    padding: 20px;
  }

  .card-title {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 0.82rem;
    font-weight: 700;
    text-transform: uppercase;
    letter-spacing: 0.06em;
    color: var(--muted);
    margin-bottom: 16px;
  }

  .badge {
    font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
    font-size: 0.78rem;
    color: var(--accent);
    background: rgba(56, 189, 248, 0.12);
    padding: 3px 9px;
    border-radius: 8px;
  }


  .visualizer-wrap {
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    padding: 14px 0 8px;
  }

  .orb {
    width: 132px;
    height: 132px;
    border-radius: 50%;
    background: radial-gradient(circle at 35% 30%, #334155, #0f172a);
    border: 2px solid rgba(148, 163, 184, 0.22);
    display: grid;
    place-items: center;
    transition: all 0.2s ease;
    position: relative;
  }

  .orb.lit {
    background: radial-gradient(circle at 35% 30%, #fef08a, #22c55e 65%, #15803d);
    border-color: rgba(74, 222, 128, 0.8);
    box-shadow: 0 0 38px rgba(34, 197, 94, 0.48), inset 0 0 20px rgba(255,255,255,0.45);
  }

  .state-label {
    margin-top: 14px;
    font-size: 1.35rem;
    font-weight: 800;
    letter-spacing: 0.04em;
  }

  .sub-meta {
    font-size: 0.82rem;
    color: var(--muted);
    margin-top: 4px;
    font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
  }

  .power-row {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 10px;
    margin-top: 18px;
    width: 100%;
  }

     Buttons & Mode Pills 
  button {
    font-family: inherit;
    border: none;
    cursor: pointer;
    transition: transform 0.1s ease, filter 0.15s ease, background 0.2s ease;
  }

  button:active { transform: scale(0.97); }

  .btn {
    padding: 12px 14px;
    border-radius: 12px;
    font-weight: 700;
    font-size: 0.88rem;
    color: #fff;
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 8px;
  }

  .btn-on { background: linear-gradient(135deg, #16a34a, #15803d); }
  .btn-off { background: linear-gradient(135deg, #dc2626, #b91c1c); }

  .mode-grid {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 10px;
  }

  .mode-btn {
    padding: 13px 12px;
    border-radius: 12px;
    background: rgba(30, 41, 59, 0.75);
    border: 1px solid var(--border);
    color: var(--text);
    text-align: left;
    display: flex;
    flex-direction: column;
    gap: 3px;
  }

  .mode-btn strong { font-size: 0.9rem; }
  .mode-btn span { font-size: 0.75rem; color: var(--muted); }

  .mode-btn.active {
    background: rgba(56, 189, 248, 0.15);
    border-color: var(--accent);
    box-shadow: 0 0 0 1px rgba(56, 189, 248, 0.35);
  }

     Sliders  
  .slider-wrap { margin: 8px 0 14px; }

  input[type="range"] {
    width: 100%;
    height: 8px;
    border-radius: 999px;
    background: #1e293b;
    outline: none;
    accent-color: var(--accent);
    cursor: pointer;
  }

  .quick-pills {
    display: flex;
    gap: 8px;
    flex-wrap: wrap;
  }

  .chip {
    padding: 6px 11px;
    border-radius: 999px;
    font-size: 0.76rem;
    font-weight: 600;
    background: rgba(30, 41, 59, 0.9);
    border: 1px solid var(--border);
    color: var(--muted);
  }

  .chip:hover, .chip.active {
    color: var(--text);
    border-color: var(--accent);
    background: rgba(56, 189, 248, 0.14);
  }

     Presets & Timer  
  .preset-grid {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 8px;
  }

  .preset-btn {
    padding: 10px 12px;
    border-radius: 11px;
    background: rgba(30, 41, 59, 0.7);
    border: 1px solid var(--border);
    color: var(--text);
    font-size: 0.82rem;
    font-weight: 600;
    text-align: left;
  }

  .preset-btn:hover { border-color: var(--purple); }

     Telemetry & Log  
  .stats {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 10px;
  }

  @media (max-width: 560px) {
    .stats { grid-template-columns: repeat(2, 1fr); }
  }

  .stat-box {
    background: rgba(15, 23, 42, 0.65);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 10px 12px;
  }

  .stat-box small {
    display: block;
    font-size: 0.72rem;
    color: var(--muted);
  }

  .stat-box strong {
    font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
    font-size: 0.95rem;
    color: var(--text);
  }

  .log-box {
    margin-top: 14px;
    background: #050811;
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 10px 12px;
    font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
    font-size: 0.76rem;
    color: #94a3b8;
    max-height: 120px;
    overflow-y: auto;
  }

  .log-box div { padding: 2px 0; }
  .log-ok { color: #4ade80; }
  .log-err { color: #f87171; }

  .toast {
    position: fixed;
    bottom: 18px;
    right: 18px;
    background: #0f172a;
    color: #f8fafc;
    border: 1px solid var(--accent);
    padding: 10px 14px;
    border-radius: 12px;
    font-size: 0.82rem;
    font-weight: 600;
    opacity: 0;
    transform: translateY(10px);
    pointer-events: none;
    transition: all 0.2s ease;
    box-shadow: 0 10px 25px rgba(0,0,0,0.45);
  }

  .toast.show { opacity: 1; transform: translateY(0); }
</style>
</head>
<body>
<div class="app">

  <header class="topbar">
    <div class="brand">
      <div class="brand-icon">
        <svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="white" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">
          <path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z"/>
        </svg>
      </div>
      <div>
        <h1>AP Smart LED Studio</h1>
        <p>Physical AI ESP32 &bull; GPIO 18 PWM Controller</p>
      </div>
    </div>
    <div class="pill" id="connPill">
      <span class="dot"></span>
      <span id="connText">Connecting...</span>
    </div>
  </header>

  <div class="grid">

    <!-- Visualizer & Master Power -->
    <section class="card col-5">
      <div class="card-title">
        <span>Live Output</span>
        <span class="badge" id="pwmBadge">PWM 0 / 255</span>
      </div>
      <div class="visualizer-wrap">
        <div class="orb" id="orb">
          <svg width="46" height="46" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
            <path d="M9 18h6"/><path d="M10 22h4"/>
            <path d="M15.09 14c.18-.98.65-1.74 1.41-2.5A4.65 4.65 0 0 0 18 8 6 6 0 0 0 6 8c0 1 .23 2.23 1.5 3.5A4.61 4.61 0 0 1 8.91 14"/>
          </svg>
        </div>
        <div class="state-label" id="stateLabel">BLINK</div>
        <div class="sub-meta" id="timerMeta">Timer: Off</div>
        <div class="power-row">
          <button class="btn btn-on" onclick="sendControl({action:'on'})">TURN ON</button>
          <button class="btn btn-off" onclick="sendControl({action:'off'})">TURN OFF</button>
        </div>
      </div>
    </section>

    <!-- Lighting Modes -->
    <section class="card col-7">
      <div class="card-title">
        <span>Lighting Modes</span>
        <span class="badge">Keys: 1-4 / Space</span>
      </div>
      <div class="mode-grid">
        <button class="mode-btn" id="mode-on" onclick="sendControl({action:'on'})">
          <strong>Constant On</strong>
          <span>Solid PWM brightness</span>
        </button>
        <button class="mode-btn" id="mode-blink" onclick="sendControl({action:'blink'})">
          <strong>Blink</strong>
          <span>Crisp square-wave pulse</span>
        </button>
        <button class="mode-btn" id="mode-breathe" onclick="sendControl({action:'breathe'})">
          <strong>Breathe</strong>
          <span>Smooth sine-wave fade</span>
        </button>
        <button class="mode-btn" id="mode-strobe" onclick="sendControl({action:'strobe'})">
          <strong>Strobe</strong>
          <span>Double-pulse alert beacon</span>
        </button>
      </div>

      <div class="card-title" style="margin-top:18px; margin-bottom:10px;">
        <span>Quick Presets</span>
      </div>
      <div class="preset-grid">
        <button class="preset-btn" onclick="applyPreset('breathe', 20, 900)">Nightlight (20% Breathe)</button>
        <button class="preset-btn" onclick="applyPreset('on', 100, 500)">Work Light (100% Solid)</button>
        <button class="preset-btn" onclick="applyPreset('blink', 80, 250)">Beacon (250ms Blink)</button>
        <button class="preset-btn" onclick="applyPreset('strobe', 100, 600)">Alert (Double Strobe)</button>
      </div>
    </section>

    <!-- Brightness -->
    <section class="card col-6">
      <div class="card-title">
        <span>Brightness</span>
        <span class="badge" id="brightnessVal">75%</span>
      </div>
      <div class="slider-wrap">
        <input type="range" id="brightness" min="0" max="100" value="75"
          oninput="previewBrightness(this.value)"
          onmousedown="dragging=true" ontouchstart="dragging=true"
          onchange="dragging=false; sendControl({action:'brightness', brightness:this.value})">
      </div>
      <div class="quick-pills">
        <button class="chip" onclick="setQuickBrightness(10)">10%</button>
        <button class="chip" onclick="setQuickBrightness(25)">25%</button>
        <button class="chip" onclick="setQuickBrightness(50)">50%</button>
        <button class="chip" onclick="setQuickBrightness(75)">75%</button>
        <button class="chip" onclick="setQuickBrightness(100)">100%</button>
      </div>
    </section>

    <!-- Effect Speed & Timer -->
    <section class="card col-6">
      <div class="card-title">
        <span>Effect Speed</span>
        <span class="badge" id="speedVal">500 ms</span>
      </div>
      <div class="slider-wrap">
        <input type="range" id="speed" min="50" max="2000" step="50" value="500"
          oninput="previewSpeed(this.value)"
          onmousedown="dragging=true" ontouchstart="dragging=true"
          onchange="dragging=false; sendControl({action:'speed', speed:this.value})">
      </div>
      <div class="card-title" style="margin-top:10px; margin-bottom:8px;">
        <span>Auto-Off Timer</span>
      </div>
      <div class="quick-pills">
        <button class="chip" onclick="sendControl({action:'timer', timer:0})">Off</button>
        <button class="chip" onclick="sendControl({action:'timer', timer:10})">10s</button>
        <button class="chip" onclick="sendControl({action:'timer', timer:30})">30s</button>
        <button class="chip" onclick="sendControl({action:'timer', timer:60})">1m</button>
        <button class="chip" onclick="sendControl({action:'timer', timer:300})">5m</button>
      </div>
    </section>

    <!-- Telemetry & Console -->
    <section class="card col-12">
      <div class="card-title">
        <span>ESP32 Telemetry &amp; Console</span>
        <span class="badge" id="latencyBadge">RTT -- ms</span>
      </div>
      <div class="stats">
        <div class="stat-box"><small>AP IP Address</small><strong id="apIP">192.168.4.1</strong></div>
        <div class="stat-box"><small>Home Wi-Fi</small><strong id="homeWiFi">Checking...</strong></div>
        <div class="stat-box"><small>Connected Clients</small><strong id="clients">0</strong></div>
        <div class="stat-box"><small>ESP32 Uptime</small><strong id="uptime">00:00:00</strong></div>
        <div class="stat-box"><small>Free Heap</small><strong id="heap">-- KB</strong></div>
        <div class="stat-box"><small>Chip</small><strong id="chip">ESP32</strong></div>
      </div>
      <div class="log-box" id="logBox"></div>
    </section>

  </div>
</div>

<div class="toast" id="toast"></div>

<script>
let dragging = false;
let currentMode = "blink";

const $ = (id) => document.getElementById(id);

function showToast(msg) {
  const t = $("toast");
  t.textContent = msg;
  t.classList.add("show");
  clearTimeout(t._timer);
  t._timer = setTimeout(() => t.classList.remove("show"), 1800);
}

function addLog(msg, ok = true) {
  const box = $("logBox");
  const now = new Date().toLocaleTimeString([], { hour12: false });
  const line = document.createElement("div");
  line.className = ok ? "log-ok" : "log-err";
  line.textContent = `[${now}] ${msg}`;
  box.prepend(line);
  while (box.children.length > 25) box.removeChild(box.lastChild);
}

function formatUptime(sec) {
  const h = String(Math.floor(sec / 3600)).padStart(2, "0");
  const m = String(Math.floor((sec % 3600) / 60)).padStart(2, "0");
  const s = String(sec % 60).padStart(2, "0");
  return `${h}:${m}:${s}`;
}

function previewBrightness(val) {
  $("brightnessVal").textContent = val + "%";
}

function previewSpeed(val) {
  $("speedVal").textContent = val + " ms";
}

function setQuickBrightness(val) {
  $("brightness").value = val;
  previewBrightness(val);
  sendControl({ action: "brightness", brightness: val });
}

function applyPreset(mode, brightness, speed) {
  $("brightness").value = brightness;
  $("speed").value = speed;
  previewBrightness(brightness);
  previewSpeed(speed);
  sendControl({ action: mode, brightness, speed });
  showToast(`Preset applied: ${mode.toUpperCase()}`);
}

async function sendControl(opts) {
  const params = new URLSearchParams();
  if (opts.action !== undefined) params.set("action", opts.action);
  if (opts.brightness !== undefined) params.set("brightness", opts.brightness);
  if (opts.speed !== undefined) params.set("speed", opts.speed);
  if (opts.timer !== undefined) params.set("timer", opts.timer);

  const t0 = performance.now();
  try {
    const res = await fetch("/api/control?" + params.toString());
    if (!res.ok) throw new Error("HTTP " + res.status);
    await res.json();
    const rtt = Math.round(performance.now() - t0);
    $("latencyBadge").textContent = `RTT ${rtt} ms`;
    addLog(`CMD ${opts.action || "update"} (${rtt} ms)`);
    await refresh();
  } catch (err) {
    addLog(`Error: ${err.message}`, false);
    setConnection(false);
  }
}

function setConnection(online) {
  const pill = $("connPill");
  pill.classList.toggle("offline", !online);
  $("connText").textContent = online ? "Connected" : "Offline";
}

async function refresh() {
  try {
    const res = await fetch("/api/state");
    if (!res.ok) throw new Error("Offline");
    const d = await res.json();

    currentMode = d.mode;
    setConnection(true);

    if (!dragging) {
      $("brightness").value = d.brightness;
      $("speed").value = d.speed;
      $("brightnessVal").textContent = d.brightness + "%";
      $("speedVal").textContent = d.speed + " ms";
    }

    $("pwmBadge").textContent = `PWM ${d.duty} / 255`;
    $("stateLabel").textContent = d.mode.toUpperCase();
    $("orb").classList.toggle("lit", d.ledState);

    const glowAlpha = d.ledState ? Math.max(0.12, (d.duty / 255) * 0.35) : 0.06;
    document.documentElement.style.setProperty("--glow", `rgba(34, 197, 94, ${glowAlpha.toFixed(2)})`);

    ["on", "blink", "breathe", "strobe"].forEach(m => {
      $("mode-" + m).classList.toggle("active", d.mode === m);
    });

    $("timerMeta").textContent = d.timerRemaining > 0
      ? `Auto-off in ${d.timerRemaining}s`
      : "Timer: Off";

    $("apIP").textContent = d.apIP;
    $("homeWiFi").textContent = d.homeConnected ? d.homeIP : "AP Only";
    $("clients").textContent = d.clients;
    $("uptime").textContent = formatUptime(d.uptimeSec);
    $("heap").textContent = d.freeHeapKb + " KB";
    $("chip").textContent = d.chip;
  } catch {
    setConnection(false);
  }
}

// Keyboard shortcuts for desktop control
document.addEventListener("keydown", (e) => {
  if (e.target.tagName === "INPUT") return;
  if (e.code === "Space") {
    e.preventDefault();
    sendControl({ action: currentMode === "off" ? "on" : "off" });
  } else if (e.key === "1") sendControl({ action: "on" });
  else if (e.key === "2") sendControl({ action: "blink" });
  else if (e.key === "3") sendControl({ action: "breathe" });
  else if (e.key === "4") sendControl({ action: "strobe" });
});

addLog("Dashboard initialized");
refresh();
setInterval(refresh, 500);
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
    brightness = constrain(server.arg("brightness").toInt(), 0, 100);
  }

  if (server.hasArg("speed")) {
    speedMs = constrain(server.arg("speed").toInt(), 50, 2000);
  }

  if (server.hasArg("timer")) {
    long sec = constrain(server.arg("timer").toInt(), 0, 3600);
    autoOffDurationMs = (unsigned long)sec * 1000UL;
    autoOffStartMs = millis();
  }

  if (action == "on") {
    ledPower = true;
    ledMode = "on";
    ledState = true;
  } else if (action == "off") {
    ledPower = false;
    ledMode = "off";
    ledState = false;
    autoOffDurationMs = 0;
  } else if (action == "blink") {
    ledPower = true;
    ledMode = "blink";
    ledState = true;
    previousEffectTime = millis();
  } else if (action == "breathe") {
    ledPower = true;
    ledMode = "breathe";
    breatheStartTime = millis();
  } else if (action == "strobe") {
    ledPower = true;
    ledMode = "strobe";
    strobeStep = 0;
    previousEffectTime = millis();
    writePwm(maxDutyFromBrightness());
  }

  applyLED();
  server.send(200, "application/json", "{\"success\":true}");
}

// =====================================
// SETUP & MAIN LOOP
// =====================================

void setup() {
  Serial.begin(115200);

  ledcAttach(LED_PIN, PWM_FREQUENCY, PWM_RESOLUTION);

  ledPower = true;
  ledMode = "blink";
  ledState = true;
  previousEffectTime = millis();
  applyLED();

  WiFi.mode(WIFI_AP_STA);
  bool apStarted = WiFi.softAP(AP_NAME);

  Serial.println("\n==========================");
  Serial.println("AP SMART LED - PRO EDITION");
  Serial.println("==========================");
  if (apStarted) {
    Serial.print("Network: ");
    Serial.println(AP_NAME);
    Serial.print("Dashboard IP: ");
    Serial.println(WiFi.softAPIP());
  }

  if (strlen(HOME_SSID) > 0) {
    WiFi.begin(HOME_SSID, HOME_PASSWORD);
    Serial.println("Connecting to home Wi-Fi...");
  }

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", PAGE);
  });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/control", HTTP_GET, handleControl);

  server.begin();
  Serial.println("Web server started on port 80");
}

void loop() {
  server.handleClient();
  updateLED();
}


*/
 