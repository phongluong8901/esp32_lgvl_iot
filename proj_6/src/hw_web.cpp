#include "hw_web.h"
#include "hw_audio.h"
#include "hw_display.h"
#include "hw_sensor.h"
#include "ui_manager.h"
#include <Arduino.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>

static WebServer server(80);
static bool server_started = false;

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Smart Home</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
    body { background-color: #0d1117; color: #f0f6fc; display: flex; justify-content: center; padding: 20px; }
    .container { width: 100%; max-width: 520px; display: flex; flex-direction: column; gap: 16px; }
    .header { display: flex; justify-content: space-between; align-items: center; padding-bottom: 8px; border-bottom: 1px solid #30363d; }
    .header h1 { font-size: 1.3rem; color: #58a6ff; }
    .time-badge { font-size: 0.9rem; background: #21262d; padding: 4px 10px; border-radius: 12px; color: #3fb950; font-weight: bold; }
    .card { background: #161b22; border: 1px solid #30363d; border-radius: 12px; padding: 16px; }
    .card-title { font-size: 0.85rem; text-transform: uppercase; letter-spacing: 0.5px; color: #8b949e; margin-bottom: 12px; }
    .sensor-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
    .sensor-box { background: #21262d; border-radius: 10px; padding: 14px; text-align: center; }
    .sensor-box.temp .val { color: #f78166; }
    .sensor-box.hum .val { color: #58a6ff; }
    .sensor-box .val { font-size: 1.8rem; font-weight: bold; margin: 4px 0; }
    .sensor-box .lbl { font-size: 0.8rem; color: #8b949e; }
    .device-list { display: flex; flex-direction: column; gap: 10px; }
    .device-row { display: flex; justify-content: space-between; align-items: center; background: #21262d; padding: 12px 14px; border-radius: 10px; }
    .device-name { font-size: 0.95rem; font-weight: 500; display: flex; align-items: center; gap: 8px; }
    .switch { position: relative; display: inline-block; width: 48px; height: 26px; }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider-toggle { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #30363d; transition: .3s; border-radius: 26px; }
    .slider-toggle:before { position: absolute; content: ""; height: 20px; width: 20px; left: 3px; bottom: 3px; background-color: white; transition: .3s; border-radius: 50%; }
    input:checked + .slider-toggle { background-color: #238636; }
    input:checked + .slider-toggle:before { transform: translateX(22px); }
    .control-row { margin-bottom: 12px; }
    .control-row:last-child { margin-bottom: 0; }
    .control-label { display: flex; justify-content: space-between; font-size: 0.9rem; margin-bottom: 6px; }
    input[type=range] { width: 100%; accent-color: #58a6ff; }
    .btn-voice { width: 100%; margin-top: 12px; padding: 10px; background: #21262d; border: 1px solid #58a6ff; border-radius: 8px; color: #58a6ff; font-weight: 600; cursor: pointer; transition: 0.2s; font-size: 0.9rem; }
    .btn-voice:active { background: #1f6feb; color: white; }
  </style>
</head>
<body>
  <div class="container">
    <div class="header">
      <h1>ESP32 Hub</h1>
      <div class="time-badge" id="clock">--:--</div>
    </div>

    <!-- SHT3x Sensor -->
    <div class="card">
      <div class="card-title">Cảm biến nhiệt độ &amp; độ ẩm</div>
      <div class="sensor-grid">
        <div class="sensor-box temp">
          <div class="lbl">Nhiệt độ</div>
          <div class="val" id="temp">--°C</div>
        </div>
        <div class="sensor-box hum">
          <div class="lbl">Độ ẩm</div>
          <div class="val" id="hum">--%</div>
        </div>
      </div>
      <button class="btn-voice" onclick="speakTempVoice()">🔊 Nghe đọc nhiệt độ (Tiếng Việt)</button>
    </div>

    <!-- Smart Home Controls -->
    <div class="card">
      <div class="card-title">Điều khiển thiết bị</div>
      <div class="device-list">
        <div class="device-row">
          <span class="device-name">💡 Đèn phòng khách</span>
          <label class="switch"><input type="checkbox" id="dev0" onchange="toggleDev(0)"><span class="slider-toggle"></span></label>
        </div>
        <div class="device-row">
          <span class="device-name">💡 Đèn phòng ngủ</span>
          <label class="switch"><input type="checkbox" id="dev1" onchange="toggleDev(1)"><span class="slider-toggle"></span></label>
        </div>
        <div class="device-row">
          <span class="device-name">🌀 Quạt trần</span>
          <label class="switch"><input type="checkbox" id="dev2" onchange="toggleDev(2)"><span class="slider-toggle"></span></label>
        </div>
        <div class="device-row">
          <span class="device-name">❄️ Điều hòa</span>
          <label class="switch"><input type="checkbox" id="dev3" onchange="toggleDev(3)"><span class="slider-toggle"></span></label>
        </div>
      </div>
    </div>

    <!-- System Slider Controls -->
    <div class="card">
      <div class="card-title">Cài đặt hệ thống</div>
      <div class="control-row">
        <div class="control-label"><span>🔊 Âm lượng loa</span><span id="vol-lbl">80%</span></div>
        <input type="range" id="vol-slider" min="0" max="100" value="80" oninput="setVol(this.value)">
      </div>
      <div class="control-row" style="margin-top:14px;">
        <div class="control-label"><span>☀️ Độ sáng màn hình</span><span id="bri-lbl">85%</span></div>
        <input type="range" id="bri-slider" min="10" max="100" value="85" oninput="setBri(this.value)">
      </div>
    </div>
  </div>

  <script>
    let isUserSliding = false;

    function refreshData() {
      fetch('/api/data')
        .then(res => res.json())
        .then(d => {
          document.getElementById('temp').innerText = d.temp.toFixed(1) + '°C';
          document.getElementById('hum').innerText = d.hum.toFixed(1) + '%';
          document.getElementById('clock').innerText = d.time;

          document.getElementById('dev0').checked = d.dev0;
          document.getElementById('dev1').checked = d.dev1;
          document.getElementById('dev2').checked = d.dev2;
          document.getElementById('dev3').checked = d.dev3;

          if (!isUserSliding) {
            document.getElementById('vol-slider').value = d.volume;
            document.getElementById('vol-lbl').innerText = d.volume + '%';
            document.getElementById('bri-slider').value = d.brightness;
            document.getElementById('bri-lbl').innerText = d.brightness + '%';
          }
        }).catch(e => console.log(e));
    }

    function toggleDev(id) {
      const state = document.getElementById('dev' + id).checked ? 1 : 0;
      fetch(`/api/toggle?dev=${id}&state=${state}`).then(() => refreshData());
    }

    let volTimeout, briTimeout;
    function setVol(val) {
      isUserSliding = true;
      document.getElementById('vol-lbl').innerText = val + '%';
      clearTimeout(volTimeout);
      volTimeout = setTimeout(() => {
        fetch(`/api/set?volume=${val}`).then(() => { isUserSliding = false; });
      }, 150);
    }

    function setBri(val) {
      isUserSliding = true;
      document.getElementById('bri-lbl').innerText = val + '%';
      clearTimeout(briTimeout);
      briTimeout = setTimeout(() => {
        fetch(`/api/set?brightness=${val}`).then(() => { isUserSliding = false; });
      }, 150);
    }

    function speakTempVoice() {
      const tempStr = document.getElementById('temp').innerText.replace('°C', '').trim();
      const humStr = document.getElementById('hum').innerText.replace('%', '').trim();
      const text = `Nhiệt độ hiện tại là ${tempStr} độ C. Độ ẩm ${humStr} phần trăm.`;
      const url = `https://translate.google.com/translate_tts?ie=UTF-8&q=${encodeURIComponent(text)}&tl=vi&client=tw-ob`;
      const a = new Audio(url);
      a.play().catch(() => {
        const msg = new SpeechSynthesisUtterance(text);
        msg.lang = 'vi-VN';
        window.speechSynthesis.speak(msg);
      });
    }

    setInterval(refreshData, 1500);
    refreshData();
  </script>
</body>
</html>
)rawliteral";

static void handle_root() {
  server.send_P(200, "text/html", INDEX_HTML);
}

static void handle_api_data() {
  SensorData d = sensor_read();

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  char time_buf[16];
  snprintf(time_buf, sizeof(time_buf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);

  char json[256];
  snprintf(json, sizeof(json),
           "{\"temp\":%.1f,\"hum\":%.1f,\"time\":\"%s\",\"dev0\":%s,\"dev1\":%s,\"dev2\":%s,\"dev3\":%s,\"volume\":%u,\"brightness\":%d}",
           d.temperature, d.humidity, time_buf,
           smarthome_get_state(0) ? "true" : "false",
           smarthome_get_state(1) ? "true" : "false",
           smarthome_get_state(2) ? "true" : "false",
           smarthome_get_state(3) ? "true" : "false",
           audio_get_volume(), display_get_backlight());

  server.send(200, "application/json", json);
}

static void handle_api_toggle() {
  if (server.hasArg("dev") && server.hasArg("state")) {
    int dev = server.arg("dev").toInt();
    bool state = server.arg("state").toInt() == 1;
    smarthome_set_state(dev, state);
  }
  server.send(200, "text/plain", "OK");
}

static void handle_api_set() {
  if (server.hasArg("volume")) {
    audio_set_volume(server.arg("volume").toInt());
  }
  if (server.hasArg("brightness")) {
    display_set_backlight(server.arg("brightness").toInt());
  }
  server.send(200, "text/plain", "OK");
}

void web_init() {
  server.on("/", handle_root);
  server.on("/api/data", handle_api_data);
  server.on("/api/toggle", handle_api_toggle);
  server.on("/api/set", handle_api_set);
}

void web_handle() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!server_started) {
      server.begin();
      server_started = true;
      if (MDNS.begin("esp32")) {
        MDNS.addService("http", "tcp", 80);
      }
      Serial.println();
      Serial.println("=======================================================");
      Serial.printf("  [WiFi] Da ket noi: %s\n", WiFi.SSID().c_str());
      Serial.printf("  [IP Address] %s\n", WiFi.localIP().toString().c_str());
      Serial.printf("  >>> LINK WEB: http://%s\n", WiFi.localIP().toString().c_str());
      Serial.println("  >>> HOAC LINK: http://esp32.local");
      Serial.println("=======================================================");
      Serial.println();
    }
    server.handleClient();
  }
}

