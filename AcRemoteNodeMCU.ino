/*
MIT License

Copyright (c) 2025 Pappuraj Bhottacharjee
Contact: me@pappuraj.com
LinkedIn: https://linkedin.com/in/pappuraj

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

SPDX-License-Identifier: MIT
*/

/***** ESP8266 AC Web Controller (Power button + Display fix) *****
 * - Wi-Fi AP: AC-Controller / 12345678
 * - Web UI at http://192.168.4.1
 * - Features:
 *    • Power ON/OFF button (only this changes power bit)
 *    • +/- Temperature (does NOT change power)
 *    • "Display" toggle to keep panel lit (prevents even-temp display-off quirk)
 *    • Protocol & Model dropdown (includes Galanz variants)
 *    • Single-send per action (no repeats)
 * - Uses IRac (IRremoteESP8266). Ensure library is recent.
 ******************************************************************/
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#include <IRremoteESP8266.h>
#include <IRac.h>
#include <IRutils.h>   // typeToString(), strToDecodeType()

// ===== WiFi AP config =====
const char* AP_SSID     = "AC-Controller";
const char* AP_PASSWORD = "12345678";  // >= 8 chars

// ===== IR config =====
const uint16_t kIrLed = 4;  // NodeMCU D2 = GPIO4
IRac ac(kIrLed);
ESP8266WebServer server(80);

// ===== AC state (authoritative) =====
uint8_t currentTemp = 24;
const uint8_t MIN_TEMP = 16, MAX_TEMP = 30;

bool powerOn    = true;   // ONLY the power button toggles this
bool displayOn  = true;   // Keep panel ON unless user disables

stdAc::opmode_t   mode = stdAc::opmode_t::kCool;
stdAc::fanspeed_t fan  = stdAc::fanspeed_t::kMedium;

decode_type_t currentProto = strToDecodeType("WHIRLPOOL_AC");
uint8_t       currentModel = 1;

// ---------- helpers ----------
decode_type_t toProto(const String& s) {
  return strToDecodeType(s.c_str());
}

// Send exactly once, full state, with our explicit power/display flags
void sendAcOnce() {
  ac.next.protocol = currentProto;
  ac.next.model    = currentModel;

  ac.next.celsius  = true;
  ac.next.degrees  = currentTemp;
  ac.next.mode     = mode;
  ac.next.fanspeed = fan;

  // Critical bits so it doesn't randomly turn off / blank display:
  ac.next.power    = powerOn;     // obey ONLY our power button
  ac.next.light    = displayOn;   // force panel/display per user choice

  // Everything else left untouched (beep/econo/turbo/quiet/sleep/swing/etc.)

  ac.sendAc(); // single transmission
  Serial.printf("[IR] proto=%s model=%u power=%s temp=%uC display=%s\n",
    typeToString(currentProto).c_str(),
    currentModel, powerOn ? "ON" : "OFF",
    currentTemp, displayOn ? "ON" : "OFF");
}

// ---------- UI ----------
const char* INDEX_HTML = R"HTML(
<!doctype html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"/>
<title>AC Controller</title>
<style>
  :root{--c:#2563eb}
  body{font-family:system-ui,Arial;margin:24px;text-align:center;background:#f7f7f8}
  .card{max-width:520px;margin:0 auto;padding:24px;border:1px solid #e5e7eb;border-radius:14px;background:#fff;box-shadow:0 6px 24px rgba(0,0,0,.06)}
  .row{display:flex;justify-content:center;gap:12px;flex-wrap:wrap}
  .grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;justify-items:center;margin:12px 0 8px}
  .temp{font-size:64px;margin:12px 0 4px}
  .mini{font-size:13px;color:#666}
  button{font-size:18px;padding:10px 18px;border-radius:10px;border:1px solid #c7cbd3;background:#fff;cursor:pointer}
  button.primary{background:var(--c);color:#fff;border:none}
  button.success{background:#16a34a;color:#fff;border:none}
  button.danger{background:#dc2626;color:#fff;border:none}
  select, .switch{font-size:15px;padding:8px 10px;border-radius:10px;border:1px solid #c7cbd3;background:#fff}
  .switch{display:inline-flex;align-items:center;gap:8px;padding:8px 12px}
  .switch input{transform:scale(1.3)}
</style>
</head>
<body>
  <div class="card">
    <h2>AC Controller</h2>

    <div class="grid">
      <div>
        <label for="proto">Protocol</label><br/>
        <select id="proto">
          <option>WHIRLPOOL_AC</option>
          <option>DAIKIN</option>
          <option>MITSUBISHI_AC</option>
          <option>PANASONIC_AC</option>
          <option>LG</option>
          <option>GREE</option>
          <option>TOSHIBA_AC</option>
          <option>HAIER_AC</option>
          <option>FUJITSU_AC</option>
          <option>SAMSUNG_AC</option>
          <option>GALANZ_AC</option>
          <option>GALANZ_AC_YBOFB</option>
          <option>GALANZ</option>
        </select>
      </div>
      <div>
        <label for="model">Model</label><br/>
        <select id="model">
          <option>0</option>
          <option selected>1</option>
          <option>2</option>
          <option>3</option>
        </select>
      </div>
    </div>

    <div class="row" style="margin:6px 0 8px">
      <button id="btnPower" class="danger">Power OFF</button>
      <label class="switch"><input type="checkbox" id="displayChk" checked/> Display</label>
    </div>

    <div class="temp" id="temp">--°C</div>
    <div class="row">
      <button onclick="adj(-1)">-</button>
      <button class="primary" onclick="adj(+1)">+</button>
    </div>
    <div class="mini">Range: 16–30 °C</div>
  </div>

<script>
async function fetchState(){
  const r = await fetch('/state'); const j = await r.json();
  document.getElementById('temp').textContent = j.temp + '°C';
  document.getElementById('proto').value = j.proto;
  document.getElementById('model').value = j.model;
  document.getElementById('displayChk').checked = j.display;
  const p = document.getElementById('btnPower');
  p.textContent = j.power ? 'Power ON' : 'Power OFF';
  p.className = j.power ? 'success' : 'danger';
}
async function adj(d){
  // Keep this call as-is; backend accepts both GET & POST now
  await fetch('/temp?delta='+d, {method:'POST'});
  fetchState();
}
document.getElementById('btnPower').addEventListener('click', async ()=>{
  await fetch('/power/toggle', {method:'POST'});
  fetchState();
});
document.getElementById('displayChk').addEventListener('change', async (e)=>{
  await fetch('/display?on='+(e.target.checked?'1':'0'), {method:'POST'});
  fetchState();
});
document.getElementById('proto').addEventListener('change', async (e)=>{
  const p = e.target.value;
  const m = document.getElementById('model').value;
  await fetch('/setproto', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:'proto='+encodeURIComponent(p)+'&model='+encodeURIComponent(m)});
  fetchState();
});
document.getElementById('model').addEventListener('change', async (e)=>{
  const p = document.getElementById('proto').value;
  const m = e.target.value;
  await fetch('/setproto', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:'proto='+encodeURIComponent(p)+'&model='+encodeURIComponent(m)});
  fetchState();
});
setInterval(fetchState, 2000);
fetchState();
</script>
</body>
</html>
)HTML";

// ---------- HTTP helpers ----------
void sendStateJson() {
  String json = String("{\"temp\":") + currentTemp +
                ",\"proto\":\"" + String(typeToString(currentProto).c_str()) +
                "\",\"model\":" + currentModel +
                ",\"power\":" + (powerOn ? "true" : "false") +
                ",\"display\":" + (displayOn ? "true" : "false") + "}";
  server.send(200, "application/json; charset=utf-8", json);
}

// Shared handler for GET/POST /temp
void handleTempAdjust() {
  // Accept delta from query (?delta=) or POST body (form urlencoded)
  int delta = server.hasArg("delta") ? server.arg("delta").toInt() : 0;

  Serial.printf("[HTTP][/temp] method=%s delta=%s\n",
                (server.method() == HTTP_GET ? "GET" : "POST"),
                server.hasArg("delta") ? server.arg("delta").c_str() : "<none>");

  int next = (int)currentTemp + delta;
  if (next < MIN_TEMP) next = MIN_TEMP;
  if (next > MAX_TEMP) next = MAX_TEMP;
  currentTemp = (uint8_t)next;

  // Only send IR if powered on
  if (powerOn) sendAcOnce();
  sendStateJson();
}

void setupRoutes() {
  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on("/state", HTTP_GET, []() {
    sendStateJson();
  });

  // Change protocol & model
  server.on("/setproto", HTTP_POST, []() {
    if (!server.hasArg("proto") || !server.hasArg("model")) {
      server.send(400, "text/plain; charset=utf-8", "Need proto & model");
      return;
    }
    currentProto  = toProto(server.arg("proto"));
    currentModel  = (uint8_t) server.arg("model").toInt();
    // Re-sync using current power/temp/display
    sendAcOnce();
    sendStateJson();
  });

  // Adjust temperature ±1 (clamped). Accept GET *and* POST.
  server.on("/temp", HTTP_GET,  handleTempAdjust);
  server.on("/temp", HTTP_POST, handleTempAdjust);

  // Toggle power explicitly
  server.on("/power/toggle", HTTP_POST, []() {
    powerOn = !powerOn;
    sendAcOnce();   // reflect new power state immediately
    sendStateJson();
  });

  // Set display on/off explicitly
  server.on("/display", HTTP_POST, []() {
    if (!server.hasArg("on")) {
      server.send(400, "text/plain; charset=utf-8", "Need on=1|0");
      return;
    }
    displayOn = (server.arg("on") == "1");
    if (powerOn) sendAcOnce(); // apply to AC now if powered
    sendStateJson();
  });

  server.onNotFound([]() {
    server.send(404, "text/plain; charset=utf-8", "Not found");
  });
}

void setup() {
  Serial.begin(115200);
  delay(200);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.print("[WiFi] AP IP: ");
  Serial.println(WiFi.softAPIP());

  setupRoutes();
  server.begin();
  Serial.println("[HTTP] Ready: http://192.168.4.1/");

}

void loop() {
  server.handleClient();
}

