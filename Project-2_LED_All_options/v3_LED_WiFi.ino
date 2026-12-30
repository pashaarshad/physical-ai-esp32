/*
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>

// =====================================
// AP SMART LED - V3 SKY EDITION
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
    unsigned long cycleMs = max((unsigned long)speedMs * 4UL, 600UL);
    float progress = (float)((now - breatheStartTime) % cycleMs) / (float)cycleMs;
    float wave = (sinf(progress * 2.0f * PI - (PI / 2.0f)) + 1.0f) * 0.5f;
    int duty = (int)roundf(wave * (float)maxDutyFromBrightness());
    writePwm(duty);
    return;
  }

  if (ledMode == "strobe") {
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
// WEB DASHBOARD (V3 SKY EDITION)
// =====================================

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>AP Smart LED — Physical AI ESP32 (V3)</title>
<style>
  :root {
    --sky-top: #0284c7;
    --sky-mid: #38bdf8;
    --sky-low: #bae6fd;
    --sky-horizon: #f0f9ff;
    --glass: rgba(255, 255, 255, 0.74);
    --glass-strong: rgba(255, 255, 255, 0.88);
    --glass-border: rgba(255, 255, 255, 0.92);
    --ink: #0f172a;
    --ink-soft: #475569;
    --accent: #0284c7;
    --accent-2: #2563eb;
    --shadow-3d: 0 20px 45px -15px rgba(14, 116, 144, 0.28), 0 4px 12px rgba(15, 23, 42, 0.06);
  }

  * { box-sizing: border-box; margin: 0; padding: 0; }

  body {
    min-height: 100vh;
    background: linear-gradient(180deg, var(--sky-top) 0%, var(--sky-mid) 36%, var(--sky-low) 72%, var(--sky-horizon) 100%);
    color: var(--ink);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Inter, sans-serif;
    padding: 22px 16px 40px;
    line-height: 1.5;
    overflow-x: hidden;
    position: relative;
    transition: filter 0.5s ease;
  }

  body.dusk {
    background: linear-gradient(180deg, #1e3a8a 0%, #2563eb 38%, #7dd3fc 76%, #e0f2fe 100%);
  }

  .sky-stage {
    position: fixed;
    inset: 0;
    pointer-events: none;
    overflow: hidden;
    z-index: 0;
    perspective: 900px;
  }

  .sun-glow {
    position: absolute;
    top: -70px;
    right: 8%;
    width: 260px;
    height: 260px;
    border-radius: 50%;
    background: radial-gradient(circle, rgba(254, 249, 195, 0.95) 0%, rgba(253, 224, 71, 0.45) 38%, rgba(255, 255, 255, 0) 72%);
    filter: blur(2px);
    transition: opacity 0.4s ease, transform 0.4s ease;
  }

  body.dusk .sun-glow {
    opacity: 0.25;
    transform: translateY(30px) scale(0.85);
  }

  .cloud {
    position: absolute;
    background: rgba(255, 255, 255, 0.72);
    border-radius: 999px;
    filter: blur(1px);
    box-shadow: 0 12px 28px rgba(14, 165, 233, 0.14), inset 0 -6px 12px rgba(186, 230, 253, 0.6);
  }

  .cloud::before, .cloud::after {
    content: "";
    position: absolute;
    background: inherit;
    border-radius: 50%;
  }

  .c1 { width: 210px; height: 58px; top: 9%; left: -240px; animation: drift 46s linear infinite; }
  .c1::before { width: 92px; height: 92px; top: -42px; left: 32px; }
  .c1::after { width: 68px; height: 68px; top: -28px; left: 102px; }

  .c2 { width: 170px; height: 46px; top: 22%; left: -200px; opacity: 0.62; animation: drift 62s linear infinite 12s; }
  .c2::before { width: 72px; height: 72px; top: -34px; left: 26px; }
  .c2::after { width: 56px; height: 56px; top: -22px; left: 84px; }

  .c3 { width: 260px; height: 68px; top: 38%; left: -300px; opacity: 0.48; animation: drift 74s linear infinite 24s; }
  .c3::before { width: 112px; height: 112px; top: -50px; left: 42px; }
  .c3::after { width: 84px; height: 84px; top: -34px; left: 132px; }

  @keyframes drift {
    from { transform: translateX(0); }
    to { transform: translateX(calc(100vw + 360px)); }
  }

  .horizon-3d {
    position: absolute;
    bottom: -120px;
    left: -15%;
    width: 130%;
    height: 320px;
    background-image:
      linear-gradient(to right, rgba(2, 132, 199, 0.14) 1px, transparent 1px),
      linear-gradient(to bottom, rgba(2, 132, 199, 0.14) 1px, transparent 1px);
    background-size: 46px 46px;
    transform: rotateX(72deg);
    transform-origin: bottom center;
    mask-image: linear-gradient(to top, rgba(0,0,0,0.65), transparent 85%);
    -webkit-mask-image: linear-gradient(to top, rgba(0,0,0,0.65), transparent 85%);
  }

  .app { position: relative; z-index: 1; max-width: 940px; margin: 0 auto; }

  .topbar {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 12px;
    flex-wrap: wrap;
    margin-bottom: 20px;
    padding: 15px 20px;
    background: var(--glass-strong);
    backdrop-filter: blur(18px);
    -webkit-backdrop-filter: blur(18px);
    border: 1px solid var(--glass-border);
    border-radius: 20px;
    box-shadow: var(--shadow-3d);
  }

  .brand { display: flex; align-items: center; gap: 13px; }

  .brand-icon {
    width: 44px;
    height: 44px;
    border-radius: 14px;
    background: linear-gradient(145deg, #0ea5e9, #2563eb);
    display: grid;
    place-items: center;
    box-shadow: 0 10px 20px -6px rgba(37, 99, 235, 0.55), inset 0 2px 3px rgba(255,255,255,0.45);
  }

  .brand h1 { font-size: 1.15rem; font-weight: 800; letter-spacing: -0.02em; color: var(--ink); }
  .brand p { font-size: 0.78rem; color: var(--ink-soft); font-weight: 500; }

  .pill {
    display: inline-flex;
    align-items: center;
    gap: 8px;
    padding: 7px 14px;
    border-radius: 999px;
    font-size: 0.78rem;
    font-weight: 700;
    background: rgba(22, 163, 74, 0.12);
    color: #15803d;
    border: 1px solid rgba(22, 163, 74, 0.25);
  }

  .pill.offline {
    background: rgba(220, 38, 38, 0.12);
    color: #b91c1c;
    border-color: rgba(220, 38, 38, 0.25);
  }

  .dot { width: 8px; height: 8px; border-radius: 50%; background: currentColor; box-shadow: 0 0 8px currentColor; }

  .grid { display: grid; grid-template-columns: repeat(12, 1fr); gap: 18px; }
  .col-5 { grid-column: span 5; }
  .col-7 { grid-column: span 7; }
  .col-6 { grid-column: span 6; }
  .col-12 { grid-column: span 12; }

  @media (max-width: 760px) { .col-5, .col-7, .col-6 { grid-column: span 12; } }

  .card {
    background: var(--glass);
    backdrop-filter: blur(18px);
    -webkit-backdrop-filter: blur(18px);
    border: 1px solid var(--glass-border);
    border-radius: 22px;
    padding: 20px;
    box-shadow: var(--shadow-3d);
    transition: transform 0.22s ease, box-shadow 0.22s ease;
  }

  .card:hover {
    transform: translateY(-3px);
    box-shadow: 0 26px 50px -16px rgba(14, 116, 144, 0.34), 0 6px 16px rgba(15, 23, 42, 0.08);
  }

  .card-title {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 0.78rem;
    font-weight: 800;
    text-transform: uppercase;
    letter-spacing: 0.07em;
    color: var(--ink-soft);
    margin-bottom: 16px;
  }

  .badge {
    font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
    font-size: 0.76rem;
    font-weight: 700;
    color: #0369a1;
    background: rgba(14, 165, 233, 0.14);
    border: 1px solid rgba(14, 165, 233, 0.24);
    padding: 3px 10px;
    border-radius: 999px;
  }

  .visualizer-wrap { display: flex; flex-direction: column; align-items: center; padding: 10px 0 4px; }
  .orb-stage { position: relative; width: 148px; height: 148px; display: grid; place-items: center; }
  .orb-ring {
    position: absolute;
    inset: 0;
    border-radius: 50%;
    border: 2px dashed rgba(2, 132, 199, 0.28);
    animation: spinSlow 18s linear infinite;
  }

  @keyframes spinSlow { from { transform: rotate(0deg); } to { transform: rotate(360deg); } }

  .orb {
    width: 122px;
    height: 122px;
    border-radius: 50%;
    background: radial-gradient(circle at 32% 28%, #f8fafc, #cbd5e1 62%, #94a3b8 100%);
    border: 2px solid rgba(255, 255, 255, 0.9);
    color: #475569;
    display: grid;
    place-items: center;
    box-shadow: 0 18px 30px -10px rgba(15, 23, 42, 0.28), inset 0 -10px 18px rgba(15, 23, 42, 0.18);
    transition: all 0.22s ease;
  }

  .orb.lit {
    background: radial-gradient(circle at 32% 28%, #ffffff, #fef08a 38%, #22c55e 82%, #15803d 100%);
    color: #14532d;
    box-shadow: 0 0 45px rgba(34, 197, 94, 0.55), 0 18px 32px -8px rgba(22, 163, 74, 0.45), inset 0 2px 12px rgba(255,255,255,0.9);
    transform: scale(1.04);
  }

  .state-label { margin-top: 14px; font-size: 1.35rem; font-weight: 800; letter-spacing: 0.04em; color: var(--ink); }
  .sub-meta { font-size: 0.82rem; color: var(--ink-soft); margin-top: 3px; font-family: ui-monospace, SFMono-Regular, Menlo, monospace; font-weight: 600; }
  .power-row { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-top: 18px; width: 100%; }

  button { font-family: inherit; border: none; cursor: pointer; transition: transform 0.12s ease, box-shadow 0.18s ease, background 0.2s ease; }
  button:active { transform: scale(0.97); }

  .btn {
    padding: 12px 14px;
    border-radius: 14px;
    font-weight: 700;
    font-size: 0.86rem;
    color: #fff;
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 8px;
  }

  .btn-on { background: linear-gradient(145deg, #22c55e, #16a34a); box-shadow: 0 10px 20px -8px rgba(22, 163, 74, 0.6), inset 0 1px 1px rgba(255,255,255,0.4); }
  .btn-off { background: linear-gradient(145deg, #ef4444, #dc2626); box-shadow: 0 10px 20px -8px rgba(220, 38, 38, 0.55), inset 0 1px 1px rgba(255,255,255,0.35); }

  .mode-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }

  .mode-btn {
    padding: 13px 14px;
    border-radius: 14px;
    background: rgba(255, 255, 255, 0.65);
    border: 1px solid rgba(148, 163, 184, 0.28);
    color: var(--ink);
    text-align: left;
    display: flex;
    flex-direction: column;
    gap: 2px;
    box-shadow: 0 4px 10px rgba(15, 23, 42, 0.04);
  }

  .mode-btn strong { font-size: 0.92rem; }
  .mode-btn span { font-size: 0.75rem; color: var(--ink-soft); }

  .mode-btn.active {
    background: linear-gradient(145deg, rgba(14, 165, 233, 0.16), rgba(37, 99, 235, 0.12));
    border-color: var(--accent);
    box-shadow: 0 8px 18px -6px rgba(2, 132, 199, 0.3), inset 0 1px 0 rgba(255,255,255,0.8);
  }

  .preset-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 8px; }

  .preset-btn {
    padding: 10px 12px;
    border-radius: 12px;
    background: rgba(255, 255, 255, 0.65);
    border: 1px solid rgba(148, 163, 184, 0.28);
    color: var(--ink);
    font-size: 0.82rem;
    font-weight: 600;
    text-align: left;
  }

  .preset-btn:hover { border-color: var(--accent-2); background: rgba(255, 255, 255, 0.9); }

  .slider-wrap { margin: 8px 0 14px; }

  input[type="range"] {
    width: 100%;
    height: 8px;
    border-radius: 999px;
    background: rgba(148, 163, 184, 0.3);
    outline: none;
    accent-color: var(--accent);
    cursor: pointer;
  }

  .quick-pills { display: flex; gap: 8px; flex-wrap: wrap; }

  .chip {
    padding: 6px 12px;
    border-radius: 999px;
    font-size: 0.76rem;
    font-weight: 700;
    background: rgba(255, 255, 255, 0.72);
    border: 1px solid rgba(148, 163, 184, 0.3);
    color: var(--ink-soft);
  }

  .chip:hover { color: var(--accent); border-color: var(--accent); background: #fff; }

  .stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
  @media (max-width: 560px) { .stats { grid-template-columns: repeat(2, 1fr); } }

  .stat-box {
    background: rgba(255, 255, 255, 0.68);
    border: 1px solid rgba(255, 255, 255, 0.9);
    border-radius: 14px;
    padding: 11px 13px;
  }

  .stat-box small { display: block; font-size: 0.72rem; color: var(--ink-soft); font-weight: 600; }
  .stat-box strong { font-family: ui-monospace, SFMono-Regular, Menlo, monospace; font-size: 0.95rem; color: var(--ink); }

  .log-box {
    margin-top: 14px;
    background: rgba(15, 23, 42, 0.9);
    border: 1px solid rgba(255, 255, 255, 0.35);
    border-radius: 14px;
    padding: 11px 13px;
    font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
    font-size: 0.76rem;
    color: #cbd5e1;
    max-height: 115px;
    overflow-y: auto;
  }

  .log-box div { padding: 2px 0; }
  .log-ok { color: #4ade80; }
  .log-err { color: #f87171; }

  .footer {
    margin-top: 22px;
    text-align: center;
    padding: 14px 18px;
    background: var(--glass);
    backdrop-filter: blur(14px);
    border: 1px solid var(--glass-border);
    border-radius: 16px;
    box-shadow: var(--shadow-3d);
    font-size: 0.82rem;
    color: var(--ink-soft);
    font-weight: 600;
  }

  .footer strong { color: var(--ink); font-weight: 800; }

  .toast {
    position: fixed;
    bottom: 18px;
    right: 18px;
    background: #0f172a;
    color: #f8fafc;
    padding: 10px 15px;
    border-radius: 12px;
    font-size: 0.82rem;
    font-weight: 600;
    opacity: 0;
    transform: translateY(10px);
    pointer-events: none;
    transition: all 0.2s ease;
    box-shadow: 0 12px 28px rgba(15, 23, 42, 0.35);
    z-index: 10;
  }

  .toast.show { opacity: 1; transform: translateY(0); }
</style>
</head>
<body>
<div class="sky-stage" aria-hidden="true">
  <div class="sun-glow"></div>
  <div class="cloud c1"></div>
  <div class="cloud c2"></div>
  <div class="cloud c3"></div>
  <div class="horizon-3d"></div>
</div>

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
        <p>Physical AI ESP32 &bull; V3 Sky Edition</p>
      </div>
    </div>
    <div class="pill" id="connPill">
      <span class="dot"></span>
      <span id="connText">Connecting...</span>
    </div>
  </header>

  <div class="grid">
    <section class="card col-5">
      <div class="card-title">
        <span>Live Output</span>
        <span class="badge" id="pwmBadge">PWM 0 / 255</span>
      </div>
      <div class="visualizer-wrap">
        <div class="orb-stage">
          <div class="orb-ring"></div>
          <div class="orb" id="orb">
            <svg width="44" height="44" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round">
              <path d="M9 18h6"/><path d="M10 22h4"/>
              <path d="M15.09 14c.18-.98.65-1.74 1.41-2.5A4.65 4.65 0 0 0 18 8 6 6 0 0 0 6 8c0 1 .23 2.23 1.5 3.5A4.61 4.61 0 0 1 8.91 14"/>
            </svg>
          </div>
        </div>
        <div class="state-label" id="stateLabel">BLINK</div>
        <div class="sub-meta" id="timerMeta">Timer: Off</div>
        <div class="power-row">
          <button class="btn btn-on" onclick="sendControl({action:'on'})">TURN ON</button>
          <button class="btn btn-off" onclick="sendControl({action:'off'})">TURN OFF</button>
        </div>
      </div>
    </section>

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

  <footer class="footer">
    <strong>Arshad</strong> &bull; Creator &bull; <strong>Physical AI ESP32&trade;</strong>
  </footer>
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

function previewBrightness(val) { $("brightnessVal").textContent = val + "%"; }
function previewSpeed(val) { $("speedVal").textContent = val + " ms"; }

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
    document.body.classList.toggle("dusk", !d.power || d.mode === "off");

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

addLog("V3 Sky Studio initialized");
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
  Serial.println("AP SMART LED - V3 SKY");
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
}*/