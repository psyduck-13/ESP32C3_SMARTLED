// #include <Arduino.h>
// #include <FastLED.h>

// // ================= CONFIG =================
// #define LED_PIN     4        // GPIO3 on XIAO ESP32-C3
// #define NUM_LEDS    16       // 4x4 NeoPixel board
// #define BRIGHTNESS  128      // 0-255 (safe mid-level)
// #define LED_TYPE    WS2812B
// #define COLOR_ORDER GRB
// // ==========================================

// CRGB leds[NUM_LEDS];

// void setup() {
//   // Initialize LED strip
//   FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
//   FastLED.setBrightness(BRIGHTNESS);

//   // Set all LEDs to YELLOW
//   fill_solid(leds, NUM_LEDS, CRGB::Yellow4);
//   FastLED.show();
// }

// void loop() {
//   // Nothing to do
// }



#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <FastLED.h>

// ===================== USER SETTINGS =====================
static const char* WIFI_SSID     = "UpsideDown";
static const char* WIFI_PASSWORD = "leofluffy11";

// Web UI will be available at: http://<ESP_IP>:8080/
static const uint16_t WEB_PORT = 8080;

// 4x4 WS2812/NeoPixel = 16 LEDs
static const uint16_t NUM_LEDS = 16;

// Safe default pin for XIAO ESP32-C3
static const uint8_t LED_PIN = 3;

// Most WS2812 are GRB
static const EOrder COLOR_ORDER = GRB;

static const uint8_t DEFAULT_BRIGHTNESS = 128;
// =========================================================

WebServer server(WEB_PORT);
CRGB leds[NUM_LEDS];

// State
static bool powerOn = true;
static uint8_t brightness = DEFAULT_BRIGHTNESS;
static uint8_t solidR = 255, solidG = 0, solidB = 0;

enum Effect : uint8_t {
  EFFECT_SOLID   = 0,
  EFFECT_RAINBOW = 1,
  EFFECT_CHASE   = 2,
  EFFECT_BREATH  = 3
};
static Effect effect = EFFECT_SOLID;

// Animation tick
static uint32_t lastTickMs = 0;
static const uint32_t TICK_MS = 25;

// ---------------- Embedded UI (PROGMEM) ------------------
static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>ESP32 LED Controller</title>
  <style>
    body{font-family:system-ui,-apple-system,Segoe UI,Roboto,Arial;margin:0;background:#0b0f14;color:#e6edf3}
    .wrap{max-width:760px;margin:0 auto;padding:18px}
    .card{background:#111826;border:1px solid #223044;border-radius:14px;padding:16px;margin:12px 0}
    h1{font-size:20px;margin:0 0 6px}
    .muted{color:#9fb0c0;font-size:13px}
    .row{display:flex;gap:12px;flex-wrap:wrap;align-items:center}
    .row > *{flex:1}
    label{display:block;font-size:13px;color:#9fb0c0;margin:8px 0 6px}
    input[type="range"]{width:100%}
    select,input[type="color"]{width:100%;height:42px;border-radius:10px;border:1px solid #2a3b52;background:#0b1220;color:#e6edf3;padding:6px}
    button{height:42px;border-radius:10px;border:1px solid #2a3b52;background:#0b1220;color:#e6edf3;padding:0 14px;cursor:pointer}
    button.primary{background:#1f6feb;border-color:#1f6feb}
    button:active{transform:translateY(1px)}
    .pill{display:inline-block;padding:2px 8px;border-radius:999px;background:#0b1220;border:1px solid #223044;font-size:12px;color:#9fb0c0}
    .status{display:flex;justify-content:space-between;gap:10px;flex-wrap:wrap}
    code{font-family:ui-monospace,Menlo,Consolas,monospace}
  </style>
</head>
<body>
  <div class="wrap">
    <div class="card">
      <div class="status">
        <div>
          <h1>ESP32-C3 LED Controller</h1>
          <div class="muted">Web UI embedded in firmware (no LittleFS required)</div>
        </div>
        <div class="pill" id="ipPill">IP: <code>loading...</code></div>
      </div>
    </div>

    <div class="card">
      <div class="row">
        <div>
          <label>Power</label>
          <button class="primary" id="powerBtn">Turn Off</button>
        </div>
        <div>
          <label>Effect</label>
          <select id="effectSel">
            <option value="0">Solid</option>
            <option value="1">Rainbow</option>
            <option value="2">Chase</option>
            <option value="3">Breath</option>
          </select>
        </div>
      </div>

      <div class="row">
        <div>
          <label>Color</label>
          <input type="color" id="colorPick" value="#ff0000">
        </div>
        <div>
          <label>Brightness: <span id="bVal">128</span></label>
          <input type="range" id="bright" min="0" max="255" value="128">
        </div>
      </div>

      <div class="row">
        <div>
          <label>Quick Actions</label>
          <button id="refreshBtn">Refresh State</button>
        </div>
        <div>
          <label>API Ping</label>
          <button id="pingBtn">/api/ping</button>
        </div>
      </div>

      <div class="muted" id="msg" style="margin-top:10px"></div>
    </div>
  </div>

<script>
const msg = (t)=>document.getElementById('msg').textContent=t;

function rgbToHex(r,g,b){
  return '#' + [r,g,b].map(x=>x.toString(16).padStart(2,'0')).join('');
}
function hexToRgb(hex){
  const v = hex.replace('#','');
  return {
    r: parseInt(v.slice(0,2),16),
    g: parseInt(v.slice(2,4),16),
    b: parseInt(v.slice(4,6),16),
  };
}

async function api(path){
  const res = await fetch(path, {cache:'no-store'});
  if(!res.ok) throw new Error(res.status+' '+res.statusText);
  const ct = res.headers.get('content-type')||'';
  return ct.includes('application/json') ? res.json() : res.text();
}

async function refresh(){
  const st = await api('/api/state');
  document.getElementById('powerBtn').textContent = st.power ? 'Turn Off' : 'Turn On';
  document.getElementById('effectSel').value = String(st.effect);
  document.getElementById('bright').value = st.brightness;
  document.getElementById('bVal').textContent = st.brightness;
  document.getElementById('colorPick').value = rgbToHex(st.color.r, st.color.g, st.color.b);
  document.getElementById('ipPill').innerHTML = 'IP: <code>' + location.host + '</code>';
  msg('State updated');
}

document.getElementById('powerBtn').addEventListener('click', async ()=>{
  const st = await api('/api/state');
  const on = st.power ? 0 : 1;
  await api('/api/power?on='+on);
  await refresh();
});

document.getElementById('effectSel').addEventListener('change', async (e)=>{
  await api('/api/effect?mode='+encodeURIComponent(e.target.value));
  await refresh();
});

document.getElementById('bright').addEventListener('input', (e)=>{
  document.getElementById('bVal').textContent = e.target.value;
});
document.getElementById('bright').addEventListener('change', async (e)=>{
  await api('/api/brightness?value='+encodeURIComponent(e.target.value));
  await refresh();
});

document.getElementById('colorPick').addEventListener('change', async (e)=>{
  const {r,g,b} = hexToRgb(e.target.value);
  await api(`/api/color?r=${r}&g=${g}&b=${b}`);
  await refresh();
});

document.getElementById('refreshBtn').addEventListener('click', refresh);
document.getElementById('pingBtn').addEventListener('click', async ()=>{
  const t = await api('/api/ping');
  msg('Ping: '+t);
});

refresh().catch(err=>msg('Error: '+err.message));
</script>
</body>
</html>
)HTML";

// ------------------------ LED helpers --------------------
static void showNow() {
  FastLED.setBrightness(powerOn ? brightness : 0);
  FastLED.show();
}

static void applySolid() {
  fill_solid(leds, NUM_LEDS, CRGB(solidR, solidG, solidB));
  showNow();
}

static void clearAll() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.setBrightness(0);
  FastLED.show();
}

static void effectStep() {
  if (!powerOn) { clearAll(); return; }

  switch (effect) {
    case EFFECT_SOLID:
      applySolid();
      break;

    case EFFECT_RAINBOW: {
      static uint8_t hue = 0;
      for (uint16_t i = 0; i < NUM_LEDS; i++) {
        leds[i] = CHSV(hue + (i * 8), 255, 255);
      }
      hue++;
      showNow();
      break;
    }

    case EFFECT_CHASE: {
      static uint16_t idx = 0;
      fill_solid(leds, NUM_LEDS, CRGB::Black);
      leds[idx % NUM_LEDS] = CRGB(solidR, solidG, solidB);
      idx++;
      showNow();
      break;
    }

    case EFFECT_BREATH: {
      static int16_t v = 0;
      static int8_t dir = 1;
      v += dir * 4;
      if (v >= 255) { v = 255; dir = -1; }
      if (v <= 0)   { v = 0;   dir = 1;  }

      fill_solid(leds, NUM_LEDS, CRGB(solidR, solidG, solidB));
      uint8_t scaled = (uint8_t)((brightness * (uint16_t)v) / 255);
      FastLED.setBrightness(scaled);
      FastLED.show();
      break;
    }

    default:
      effect = EFFECT_SOLID;
      applySolid();
      break;
  }
}

// ------------------------ JSON state ---------------------
static String stateJson() {
  JsonDocument doc;
  doc["power"] = powerOn;
  doc["brightness"] = brightness;
  doc["effect"] = (uint8_t)effect;

  JsonObject c = doc["color"].to<JsonObject>();
  c["r"] = solidR;
  c["g"] = solidG;
  c["b"] = solidB;

  String out;
  serializeJson(doc, out);
  return out;
}

// ------------------------ Wi-Fi --------------------------
static void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("WiFi connecting");
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi failed. Check SSID/PASS and ensure 2.4GHz network.");
  }
}

// ------------------------ Routes -------------------------
static void setupRoutes() {
  // UI
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });

  // API
  server.on("/api/ping", HTTP_GET, []() {
    server.send(200, "text/plain", "ok");
  });

  server.on("/api/state", HTTP_GET, []() {
    server.send(200, "application/json", stateJson());
  });

  // /api/power?on=1|0
  server.on("/api/power", HTTP_GET, []() {
    if (server.hasArg("on")) {
      powerOn = server.arg("on").toInt() != 0;
      effectStep();
    }
    server.send(200, "application/json", stateJson());
  });

  // /api/brightness?value=0..255
  server.on("/api/brightness", HTTP_GET, []() {
    if (server.hasArg("value")) {
      int v = constrain(server.arg("value").toInt(), 0, 255);
      brightness = (uint8_t)v;
      effectStep();
    }
    server.send(200, "application/json", stateJson());
  });

  // /api/color?r=..&g=..&b=..
  server.on("/api/color", HTTP_GET, []() {
    if (server.hasArg("r")) solidR = (uint8_t)constrain(server.arg("r").toInt(), 0, 255);
    if (server.hasArg("g")) solidG = (uint8_t)constrain(server.arg("g").toInt(), 0, 255);
    if (server.hasArg("b")) solidB = (uint8_t)constrain(server.arg("b").toInt(), 0, 255);

    effect = EFFECT_SOLID; // selecting color forces solid
    effectStep();
    server.send(200, "application/json", stateJson());
  });

  // /api/effect?mode=0..3
  server.on("/api/effect", HTTP_GET, []() {
    if (server.hasArg("mode")) {
      int m = constrain(server.arg("mode").toInt(), 0, 3);
      effect = (Effect)m;
      effectStep();
    }
    server.send(200, "application/json", stateJson());
  });

  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });
}

// ------------------------ Arduino ------------------------
void setup() {
  Serial.begin(115200);
  delay(200);

  // LEDs
  FastLED.addLeds<WS2812B, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(DEFAULT_BRIGHTNESS);
  clearAll();
  applySolid();

  connectWifi();
  setupRoutes();
  server.begin();

  Serial.print("Web UI: http://");
  Serial.print(WiFi.localIP());
  Serial.print(":");
  Serial.println(WEB_PORT);
  Serial.println("Try: /api/ping and /api/state");
}

void loop() {
  server.handleClient();

  uint32_t now = millis();
  if (now - lastTickMs >= TICK_MS) {
    lastTickMs = now;
    if (powerOn && effect != EFFECT_SOLID) {
      effectStep();
    }
  }
}



