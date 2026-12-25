#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <TFT_eSPI.h>
#include <math.h>

// =======================================================
// CAU HINH PHAN CUNG ESP32-TFT 3.5" (ST7796 480x320)
// =======================================================
static constexpr int SCREEN_W = 480;
static constexpr int SCREEN_H = 320;
static constexpr int BACKLIGHT_PIN = 27;

// Vung ve hinh tron ben trai (300x300), chia 3 dai 300x100 RGB565 (60KB RAM)
static constexpr int ARENA_X = 10;
static constexpr int ARENA_Y = 10;
static constexpr int ARENA_SIZE = 300;
static constexpr int STRIP_H = 100;
static constexpr int STRIP_COUNT = 3;
static constexpr float ARENA_CX = 150.0f;
static constexpr float ARENA_CY = 150.0f;

// Bang dieu khien cam ung ben phai (160x320)
static constexpr int SIDEBAR_X = 320;
static constexpr int SIDEBAR_W = 160;

// WiFi AP sua danh sach mon an (http://192.168.4.1)
static const char *AP_SSID = "LuckyWheel-3D";
static const char *AP_PASS = "12345678";

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite strip = TFT_eSprite(&tft);
Preferences prefs;
WebServer server(80);

// =======================================================
// BANG MAU HIEN DAI (RGB565)
// =======================================================
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static const uint16_t COL_BG        = rgb565(7, 11, 22);
static const uint16_t COL_SIDEBAR   = rgb565(12, 17, 32);
static const uint16_t COL_CARD      = rgb565(20, 28, 50);
static const uint16_t COL_CARD_BDR  = rgb565(46, 64, 102);
static const uint16_t COL_GOLD      = rgb565(255, 200, 48);
static const uint16_t COL_GOLD_DARK = rgb565(180, 122, 16);
static const uint16_t COL_CYAN      = rgb565(0, 225, 255);
static const uint16_t COL_CYAN_DARK = rgb565(0, 95, 130);
static const uint16_t COL_CORAL     = rgb565(255, 78, 106);
static const uint16_t COL_MINT      = rgb565(42, 230, 155);
static const uint16_t COL_MUTED     = rgb565(135, 152, 188);

// =======================================================
// TRANG THAI UNG DUNG CHUNG
// =======================================================
// 0 = Lucky Wheel ("Hom nay an gi?"), 1 = Circular Pong
static int gAppMode = 0;
static const uint8_t kBrightnessPct[] = {30, 60, 85, 100};
static int gBrightnessIdx = 2;
static bool gSidebarDirty = true;

static String gToastText = "";
static unsigned long gToastUntil = 0;

static void showToast(const String &msg, unsigned long ms = 1400) {
  gToastText = msg;
  gToastUntil = millis() + ms;
}

static void applyBrightness() {
  int pct = kBrightnessPct[gBrightnessIdx];
  int pwm = map(pct, 10, 100, 25, 255);
  analogWrite(BACKLIGHT_PIN, pwm);
}

// =======================================================
// HE THONG HAT HIEU UNG (CONFETTI / SPARKS)
// =======================================================
struct Particle {
  float x, y;
  float vx, vy;
  uint16_t color;
  int life;
  int maxLife;
  uint8_t size;
};

static constexpr int kMaxParticles = 28;
static Particle gParticles[kMaxParticles];

static void clearParticles() {
  for (int i = 0; i < kMaxParticles; i++) gParticles[i].life = 0;
}

static void spawnConfetti() {
  static const uint16_t palette[] = {
      rgb565(255, 75, 100),  rgb565(255, 200, 40), rgb565(45, 230, 150),
      rgb565(0, 220, 255),   rgb565(185, 105, 255), rgb565(255, 135, 45)};
  for (int i = 0; i < kMaxParticles; i++) {
    float ang = (random(0, 360)) * DEG_TO_RAD;
    float spd = 1.6f + (random(0, 36) * 0.1f);
    gParticles[i].x = ARENA_CX;
    gParticles[i].y = ARENA_CY;
    gParticles[i].vx = cosf(ang) * spd;
    gParticles[i].vy = sinf(ang) * spd - 1.2f;
    gParticles[i].color = palette[i % 6];
    gParticles[i].maxLife = 42 + random(0, 24);
    gParticles[i].life = gParticles[i].maxLife;
    gParticles[i].size = (i % 3 == 0) ? 4 : 3;
  }
}

static void spawnSparks(float x, float y, uint16_t col) {
  int spawned = 0;
  for (int i = 0; i < kMaxParticles && spawned < 12; i++) {
    if (gParticles[i].life <= 0) {
      float ang = random(0, 360) * DEG_TO_RAD;
      float spd = 1.4f + (random(0, 28) * 0.1f);
      gParticles[i].x = x;
      gParticles[i].y = y;
      gParticles[i].vx = cosf(ang) * spd;
      gParticles[i].vy = sinf(ang) * spd;
      gParticles[i].color = (spawned % 2 == 0) ? col : TFT_WHITE;
      gParticles[i].maxLife = 16 + random(0, 10);
      gParticles[i].life = gParticles[i].maxLife;
      gParticles[i].size = (spawned % 3 == 0) ? 3 : 2;
      spawned++;
    }
  }
}

static void updateParticles(float gravity) {
  for (int i = 0; i < kMaxParticles; i++) {
    if (gParticles[i].life > 0) {
      gParticles[i].x += gParticles[i].vx;
      gParticles[i].y += gParticles[i].vy;
      gParticles[i].vy += gravity;
      gParticles[i].vx *= 0.98f;
      gParticles[i].life--;
    }
  }
}

// =======================================================
// DU LIEU VONG QUAY MAY MAN (8 O, LUU NVS)
// =======================================================
static constexpr int kWheelSlices = 8;
static String gItems[kWheelSlices];
static float gWheelAngle = 0.0f; // Do (0..360)
static float gWheelVel = 0.0f;   // Do/frame
static bool gWheelSpinning = false;
static int gWinnerIdx = -1;
static unsigned long gWinnerShowUntil = 0;
static int gLastTickSlice = -1;
static float gPointerKick = 0.0f;

static bool gWheelDragging = false;
static float gLastTouchAng = 0.0f;

static uint16_t sliceColorOuter(int i) {
  static const uint8_t rgb[8][3] = {
      {235, 58, 88},   // Ruby Red
      {250, 138, 28},  // Sunset Orange
      {238, 192, 22},  // Amber Gold
      {34, 194, 122},  // Emerald
      {0, 188, 226},   // Turquoise
      {58, 118, 245},  // Royal Blue
      {158, 82, 242},  // Violet
      {236, 74, 174}   // Magenta
  };
  return rgb565(rgb[i % 8][0], rgb[i % 8][1], rgb[i % 8][2]);
}

static uint16_t sliceColorInner(int i) {
  static const uint8_t rgb[8][3] = {
      {172, 34, 62},
      {188, 92, 16},
      {178, 136, 12},
      {20, 138, 84},
      {0, 130, 166},
      {36, 78, 184},
      {110, 50, 180},
      {172, 44, 122}
  };
  return rgb565(rgb[i % 8][0], rgb[i % 8][1], rgb[i % 8][2]);
}

static int currentTopSlice() {
  float rel = fmodf(270.0f - gWheelAngle + 720.0f, 360.0f);
  return ((int)(rel / (360.0f / kWheelSlices))) % kWheelSlices;
}

static void loadWheelItems() {
  static const char *kDefaults[kWheelSlices] = {
      "PHO BO", "BUN CHA", "COM TAM", "BANH MI",
      "MI CAY", "LAU",     "PIZZA",   "GA RAN"};
  prefs.begin("proj7wheel", false);
  for (int i = 0; i < kWheelSlices; i++) {
    gItems[i] = prefs.getString(("w" + String(i)).c_str(), kDefaults[i]);
  }
}

static void spinWheel(float speed = 0.0f) {
  if (fabsf(speed) < 6.0f) {
    gWheelVel = 17.5f + (random(0, 145) * 0.1f);
  } else {
    gWheelVel = constrain(speed, -34.0f, 34.0f);
  }
  gWheelSpinning = true;
  gWinnerIdx = -1;
  gLastTickSlice = currentTopSlice();
  gSidebarDirty = true;
}

// =======================================================
// DU LIEU GAME CIRCULAR PONG
// =======================================================
static constexpr float kPongArenaR = 132.0f;
static constexpr float kPaddleHalfDeg = 22.0f;
static float gPaddleDeg = 90.0f;
static float gBallX = ARENA_CX, gBallY = ARENA_CY;
static float gBallVX = 3.0f, gBallVY = 2.4f;
static int gScore = 0;
static int gBestScore = 0;
static bool gGameOver = false;
static int gHitFlash = 0;
static constexpr int kTrailLen = 10;
static float gTrailX[kTrailLen], gTrailY[kTrailLen];

static void resetPong() {
  gBallX = ARENA_CX;
  gBallY = ARENA_CY;
  float ang = random(0, 360) * DEG_TO_RAD;
  gBallVX = cosf(ang) * 3.1f;
  gBallVY = sinf(ang) * 3.1f;
  gScore = 0;
  gGameOver = false;
  gHitFlash = 0;
  clearParticles();
  for (int i = 0; i < kTrailLen; i++) {
    gTrailX[i] = ARENA_CX;
    gTrailY[i] = ARENA_CY;
  }
  gSidebarDirty = true;
}

// Chuyen doi goc toan hoc (0=3h, 90=6h, 180=9h, 270=12h)
// sang goc TFT_eSPI drawSmoothArc (0=6h, 90=9h, 180=12h, 270=3h)
static inline uint32_t mathDegToTftArc(float deg) {
  float a = fmodf(deg - 90.0f + 720.0f, 360.0f);
  return (uint32_t)(a + 0.5f) % 360;
}

// =======================================================
// WEB SERVER SUA DANH SACH MON AN (http://192.168.4.1)
// =======================================================
static const char kWebHtml[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Lucky Wheel 3.5" - Hom nay an gi?</title>
<style>
*{box-sizing:border-box}
body{margin:0;font-family:-apple-system,system-ui,sans-serif;background:linear-gradient(160deg,#070b16,#121a30);color:#f2f6ff;min-height:100vh;padding:18px}
.box{max-width:430px;margin:0 auto;background:rgba(20,28,50,.88);border:1px solid #2e4066;border-radius:18px;padding:18px;box-shadow:0 12px 32px rgba(0,0,0,.45)}
h2{text-align:center;margin:0 0 4px;color:#ffc830;letter-spacing:.4px}
.sub{text-align:center;color:#93a4c9;font-size:12px;margin-bottom:14px}
.presets{display:flex;gap:6px;margin-bottom:12px}
.presets button{flex:1;padding:7px 4px;font-size:12px;border-radius:9px;background:#1e2b4d;color:#7ce8ff;border:1px solid #355085;margin:0}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-bottom:10px}
input{width:100%;background:#0e1528;border:1px solid #30426b;border-radius:10px;color:#fff;padding:10px;font-size:14px}
input:focus{outline:none;border-color:#00e1ff}
button{width:100%;padding:12px;border:none;border-radius:12px;font-weight:700;font-size:15px;cursor:pointer;margin-top:8px}
.save{background:linear-gradient(90deg,#00d4ff,#2ae69b);color:#04151e}
.spin{background:linear-gradient(90deg,#ffb703,#ff7b00);color:#1d1100}
.mode{background:#223055;color:#dbe7ff;border:1px solid #3b5185}
.msg{text-align:center;color:#2ae69b;font-size:13px;min-height:20px;margin-top:10px;font-weight:600}
</style></head><body><div class="box">
<h2>LUCKY WHEEL 3.5"</h2>
<div class="sub">Chinh 8 lua chon roi bam Luu (khong dau de hien dep)</div>
<div class="presets">
  <button onclick="preset(0)">An Trua</button>
  <button onclick="preset(1)">Tra Sua</button>
  <button onclick="preset(2)">An Vat</button>
</div>
<div class="grid" id="inputs"></div>
<button class="save" onclick="save()">LUU DANH SACH</button>
<button class="spin" onclick="api('/api/spin','Da bat dau quay!')">QUAY NGAY!</button>
<button class="mode" onclick="api('/api/mode','Da chuyen che do!')">DOI WHEEL / PONG</button>
<div class="msg" id="msg"></div>
</div><script>
const P=[
  ['PHO BO','BUN CHA','COM TAM','BANH MI','MI CAY','LAU','PIZZA','GA RAN'],
  ['TRA SUA','MATCHA','CAFE SUA','TRA DAO','NUOC EP','SINH TO','SODA','CA CAO'],
  ['BANH TRANG','XUC XICH','CA VIEN','NEM CHUA','KHOAI CHIEN','TOKBOKKI','BAP XAO','CHE']
];
const wrap=document.getElementById('inputs');
for(let i=0;i<8;i++){
  const el=document.createElement('input');
  el.id='w'+i; el.maxLength=10; el.placeholder='Mon '+(i+1);
  wrap.appendChild(el);
}
fetch('/api/get').then(r=>r.json()).then(d=>{
  for(let i=0;i<8;i++) document.getElementById('w'+i).value=d[i]||'';
});
function preset(idx){
  for(let i=0;i<8;i++) document.getElementById('w'+i).value=P[idx][i];
  toast('Da nap mau! Bam LUU de ap dung.');
}
function toast(t){
  const m=document.getElementById('msg'); m.innerText=t;
  setTimeout(()=>{if(m.innerText===t) m.innerText='';},2200);
}
function api(u,t){ fetch(u).then(()=>toast(t)); }
function save(){
  let q=[];
  for(let i=0;i<8;i++) q.push('w'+i+'='+encodeURIComponent((document.getElementById('w'+i).value.trim()||('MON '+(i+1))).toUpperCase()));
  fetch('/api/save?'+q.join('&')).then(()=>toast('Da luu 8 lua chon!'));
}
</script></body></html>
)rawliteral";

static void setupWebServer() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);

  server.on("/", []() { server.send_P(200, "text/html", kWebHtml); });
  server.on("/api/get", []() {
    String j = "[";
    for (int i = 0; i < kWheelSlices; i++) {
      if (i > 0) j += ",";
      j += "\"" + gItems[i] + "\"";
    }
    j += "]";
    server.send(200, "application/json", j);
  });
  server.on("/api/save", []() {
    for (int i = 0; i < kWheelSlices; i++) {
      String k = "w" + String(i);
      if (server.hasArg(k)) {
        String v = server.arg(k);
        v.trim();
        v.toUpperCase();
        if (v.length() == 0) v = "MON " + String(i + 1);
        gItems[i] = v.substring(0, 10);
        prefs.putString(k.c_str(), gItems[i]);
      }
    }
    gSidebarDirty = true;
    showToast("DA CAP NHAT!");
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/spin", []() {
    gAppMode = 0;
    spinWheel();
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/mode", []() {
    gAppMode = (gAppMode + 1) % 2;
    if (gAppMode == 1) resetPong();
    gSidebarDirty = true;
    showToast(gAppMode == 0 ? "LUCKY WHEEL" : "CIRCULAR PONG");
    server.send(200, "text/plain", "OK");
  });
  server.begin();
}

// =======================================================
// VE THANH DIEU KHIEN CAM UNG BEN PHAI (160x320)
// =======================================================
static void drawSidebar(unsigned long now) {
  gSidebarDirty = false;

  // Nen sidebar + duong chia neon
  tft.fillRect(SIDEBAR_X, 0, SIDEBAR_W, SCREEN_H, COL_SIDEBAR);
  tft.drawFastVLine(SIDEBAR_X, 0, SCREEN_H, rgb565(34, 52, 88));
  tft.drawFastVLine(SIDEBAR_X + 1, 0, SCREEN_H, rgb565(18, 28, 52));

  // --- 1. TAB CHUYEN CHE DO (y = 12..52) ---
  tft.fillRoundRect(328, 12, 144, 40, 11, COL_BG);
  tft.drawRoundRect(328, 12, 144, 40, 11, COL_CARD_BDR);

  // Tab WHEEL
  if (gAppMode == 0) {
    tft.fillRoundRect(331, 15, 68, 34, 9, COL_GOLD);
    tft.setTextColor(rgb565(25, 16, 0), COL_GOLD);
  } else {
    tft.setTextColor(COL_MUTED, COL_BG);
  }
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.drawString("WHEEL", 365, 32);

  // Tab PONG
  if (gAppMode == 1) {
    tft.fillRoundRect(401, 15, 68, 34, 9, COL_CYAN);
    tft.setTextColor(rgb565(4, 20, 30), COL_CYAN);
  } else {
    tft.setTextColor(COL_MUTED, COL_BG);
  }
  tft.drawString("PONG", 435, 32);

  // --- 2. THE THONG TIN / KET QUA (y = 62..184) ---
  bool winnerActive = (gAppMode == 0 && gWinnerIdx >= 0 && now < gWinnerShowUntil);
  uint16_t cardBg = winnerActive ? rgb565(36, 28, 14) : COL_CARD;
  uint16_t cardBdr = winnerActive ? COL_GOLD : COL_CARD_BDR;
  tft.fillRoundRect(328, 62, 144, 122, 14, cardBg);
  tft.drawRoundRect(328, 62, 144, 122, 14, cardBdr);

  if (gAppMode == 0) {
    if (winnerActive) {
      tft.drawRoundRect(329, 63, 142, 120, 13, COL_GOLD);
      tft.setTextFont(2);
      tft.setTextColor(COL_CYAN, cardBg);
      tft.drawString("HOM NAY AN:", 400, 84);

      tft.setTextFont(4);
      tft.setTextColor(COL_GOLD, cardBg);
      String wName = gItems[gWinnerIdx];
      if (wName.length() > 8) {
        tft.setTextFont(2);
      }
      tft.drawString(wName, 400, 122);

      tft.fillRoundRect(354, 148, 92, 24, 8, COL_MINT);
      tft.setTextFont(2);
      tft.setTextColor(rgb565(6, 28, 18), COL_MINT);
      tft.drawString("CHOT DON!", 400, 160);
    } else {
      tft.setTextFont(2);
      tft.setTextColor(COL_GOLD, cardBg);
      tft.drawString("HOM NAY AN GI?", 400, 80);

      tft.drawFastHLine(340, 94, 120, rgb565(42, 58, 92));

      tft.setTextFont(1);
      tft.setTextColor(COL_CYAN, cardBg);
      tft.drawString("SUA MON QUA WI-FI:", 400, 108);

      tft.setTextColor(TFT_WHITE, cardBg);
      tft.drawString(AP_SSID, 400, 124);
      tft.setTextColor(COL_MUTED, cardBg);
      tft.drawString("Pass: 12345678", 400, 138);
      tft.setTextColor(COL_MINT, cardBg);
      tft.drawString("http://192.168.4.1", 400, 154);

      tft.setTextColor(COL_MUTED, cardBg);
      tft.drawString("Vuot vong de quay", 400, 171);
    }
  } else {
    // PONG HUD
    tft.setTextFont(2);
    tft.setTextColor(COL_MUTED, cardBg);
    tft.drawString("SCORE", 364, 78);
    tft.drawString("BEST", 436, 78);

    tft.setTextFont(4);
    tft.setTextColor(COL_CYAN, cardBg);
    tft.drawString(String(gScore), 364, 106);

    tft.setTextColor(COL_GOLD, cardBg);
    tft.drawString(String(gBestScore), 436, 106);

    tft.drawFastHLine(340, 130, 120, rgb565(42, 58, 92));

    // Thanh toc do bong
    float spd = sqrtf(gBallVX * gBallVX + gBallVY * gBallVY);
    int barW = constrain((int)((spd - 2.5f) / 4.2f * 116.0f), 8, 116);
    tft.setTextFont(1);
    tft.setTextColor(COL_MUTED, cardBg);
    tft.drawString("BALL SPEED", 400, 144);
    tft.fillRoundRect(342, 156, 116, 12, 6, COL_BG);
    uint16_t spdCol = (spd > 5.2f) ? COL_CORAL : (spd > 4.0f ? COL_GOLD : COL_MINT);
    tft.fillRoundRect(342, 156, barW, 12, 6, spdCol);
  }

  // --- 3. NUT HANH DONG CHINH (y = 194..248) ---
  if (gAppMode == 0) {
    uint16_t btnCol = gWheelSpinning ? rgb565(70, 62, 42) : COL_GOLD;
    uint16_t btnShd = gWheelSpinning ? rgb565(45, 40, 28) : COL_GOLD_DARK;
    tft.fillRoundRect(328, 198, 144, 52, 14, btnShd);
    tft.fillRoundRect(328, 194, 144, 48, 14, btnCol);
    tft.setTextFont(4);
    tft.setTextColor(gWheelSpinning ? COL_MUTED : rgb565(24, 14, 0), btnCol);
    tft.drawString(gWheelSpinning ? "..." : "SPIN!", 400, 219);
  } else {
    uint16_t btnCol = gGameOver ? COL_CORAL : COL_CYAN;
    uint16_t btnShd = gGameOver ? rgb565(155, 32, 54) : COL_CYAN_DARK;
    tft.fillRoundRect(328, 198, 144, 52, 14, btnShd);
    tft.fillRoundRect(328, 194, 144, 48, 14, btnCol);
    tft.setTextFont(2);
    tft.setTextColor(gGameOver ? TFT_WHITE : rgb565(4, 22, 30), btnCol);
    tft.drawString(gGameOver ? "PLAY AGAIN" : "NEW GAME", 400, 219);
  }

  // --- 4. NUT DO SANG (y = 260..308) ---
  int pct = kBrightnessPct[gBrightnessIdx];
  tft.fillRoundRect(328, 260, 144, 48, 12, COL_CARD);
  tft.drawRoundRect(328, 260, 144, 48, 12, COL_CARD_BDR);

  tft.setTextFont(2);
  tft.setTextColor(TFT_WHITE, COL_CARD);
  tft.drawString("BRIGHT " + String(pct) + "%", 400, 275);

  // Thanh muc do sang
  tft.fillRoundRect(342, 290, 116, 10, 5, COL_BG);
  int bFill = map(pct, 0, 100, 10, 116);
  tft.fillRoundRect(342, 290, bFill, 10, 5, COL_GOLD);
}

// =======================================================
// CAP NHAT & VE LUCKY WHEEL (3 DAI 300x100, 16-BIT)
// =======================================================
static void updateWheelPhysics(unsigned long now) {
  if (gWheelSpinning) {
    gWheelAngle = fmodf(gWheelAngle + gWheelVel + 360.0f, 360.0f);
    gWheelVel *= 0.983f;

    int topSlice = currentTopSlice();
    if (topSlice != gLastTickSlice) {
      gLastTickSlice = topSlice;
      gPointerKick = (gWheelVel >= 0.0f) ? 1.0f : -1.0f;
    }

    if (fabsf(gWheelVel) < 0.07f) {
      gWheelVel = 0.0f;
      gWheelSpinning = false;
      gWinnerIdx = currentTopSlice();
      gWinnerShowUntil = now + 5000;
      spawnConfetti();
      gSidebarDirty = true;
    }
  } else if (gWinnerIdx >= 0 && now >= gWinnerShowUntil) {
    gWinnerIdx = -1;
    gSidebarDirty = true;
  }

  gPointerKick *= 0.78f;
  updateParticles(0.08f);
}

static void renderWheelStrip(int yOff, unsigned long now) {
  strip.fillSprite(COL_BG);

  const float cx = ARENA_CX;
  const float cy = ARENA_CY - yOff;
  const float sliceDeg = 360.0f / kWheelSlices;
  const float outerR = 128.0f;
  const float innerShadeR = 64.0f;
  const int subSteps = 4; // 11.25 deg / sub-triangle -> vien tron cuc muot

  // 1. Vong bezel kim loai toi ben ngoai
  strip.fillSmoothCircle((int)cx, (int)cy, 144, rgb565(20, 26, 44), COL_BG);
  strip.drawSmoothCircle((int)cx, (int)cy, 144, COL_GOLD_DARK, COL_BG);
  strip.drawSmoothCircle((int)cx, (int)cy, 143, COL_GOLD, rgb565(20, 26, 44));

  // 2. Ve 8 mieng banh 2 tong mau (outer + inner depth)
  for (int i = 0; i < kWheelSlices; i++) {
    float a0 = gWheelAngle + i * sliceDeg;
    uint16_t colOut = sliceColorOuter(i);
    uint16_t colIn  = sliceColorInner(i);

    // Highlight mieng thang cuoc
    if (gWinnerIdx == i && now < gWinnerShowUntil && ((now / 180) % 2 == 0)) {
      colOut = COL_GOLD;
    }

    for (int s = 0; s < subSteps; s++) {
      float t0 = (a0 + (sliceDeg * s) / subSteps) * DEG_TO_RAD;
      float t1 = (a0 + (sliceDeg * (s + 1)) / subSteps) * DEG_TO_RAD;

      int x1 = (int)(cx + cosf(t0) * outerR);
      int y1 = (int)(cy + sinf(t0) * outerR);
      int x2 = (int)(cx + cosf(t1) * outerR);
      int y2 = (int)(cy + sinf(t1) * outerR);
      strip.fillTriangle((int)cx, (int)cy, x1, y1, x2, y2, colOut);

      int ix1 = (int)(cx + cosf(t0) * innerShadeR);
      int iy1 = (int)(cy + sinf(t0) * innerShadeR);
      int ix2 = (int)(cx + cosf(t1) * innerShadeR);
      int iy2 = (int)(cy + sinf(t1) * innerShadeR);
      strip.fillTriangle((int)cx, (int)cy, ix1, iy1, ix2, iy2, colIn);
    }
  }

  // 3. Duong chia mieng + ten mon an
  strip.setTextDatum(MC_DATUM);
  strip.setTextFont(2);
  for (int i = 0; i < kWheelSlices; i++) {
    float a0 = gWheelAngle + i * sliceDeg;
    float rad = a0 * DEG_TO_RAD;
    int x0 = (int)(cx + cosf(rad) * 30.0f);
    int y0 = (int)(cy + sinf(rad) * 30.0f);
    int x1 = (int)(cx + cosf(rad) * outerR);
    int y1 = (int)(cy + sinf(rad) * outerR);
    strip.drawLine(x0, y0, x1, y1, rgb565(245, 240, 220));

    // Peg vang nho o vien moi mieng
    int px = (int)(cx + cosf(rad) * (outerR - 2.0f));
    int py = (int)(cy + sinf(rad) * (outerR - 2.0f));
    strip.fillCircle(px, py, 3, COL_GOLD);

    // Ten mon co bong den cho de doc
    float mid = (a0 + sliceDeg * 0.5f) * DEG_TO_RAD;
    int tx = (int)(cx + cosf(mid) * 86.0f);
    int ty = (int)(cy + sinf(mid) * 86.0f);
    String label = gItems[i].substring(0, 8);
    strip.setTextColor(rgb565(18, 18, 26));
    strip.drawString(label, tx + 1, ty + 1);
    strip.setTextColor(TFT_WHITE);
    strip.drawString(label, tx, ty);
  }

  // 4. Vien trong + 16 den LED nhap nhay tren bezel
  strip.drawSmoothCircle((int)cx, (int)cy, (int)outerR, COL_GOLD, rgb565(20, 26, 44));
  int ledPhase = (int)(now / (gWheelSpinning ? 90 : 320)) % 2;
  for (int b = 0; b < 16; b++) {
    float ba = (b * 22.5f) * DEG_TO_RAD;
    int bx = (int)(cx + cosf(ba) * 136.0f);
    int by = (int)(cy + sinf(ba) * 136.0f);
    bool lit = ((b + ledPhase) % 2 == 0);
    if (lit) {
      strip.fillCircle(bx, by, 3, COL_GOLD);
      strip.drawPixel(bx - 1, by - 1, TFT_WHITE);
    } else {
      strip.fillCircle(bx, by, 2, rgb565(75, 62, 36));
    }
  }

  // 5. Nut SPIN 3D o giua
  strip.fillSmoothCircle((int)cx + 2, (int)cy + 3, 30, rgb565(10, 12, 22), rgb565(30, 30, 40));
  strip.fillSmoothCircle((int)cx, (int)cy, 30, COL_GOLD, rgb565(30, 30, 40));
  strip.fillSmoothCircle((int)cx, (int)cy, 26, rgb565(18, 24, 42), COL_GOLD);
  if (!gWheelSpinning && ((now / 450) % 2 == 0)) {
    strip.drawSmoothCircle((int)cx, (int)cy, 24, COL_CYAN, rgb565(18, 24, 42));
  }
  strip.setTextDatum(MC_DATUM);
  strip.setTextFont(2);
  strip.setTextColor(COL_GOLD);
  strip.drawString(gWheelSpinning ? "..." : "SPIN", (int)cx, (int)cy);

  // 6. Kim chi 12h co hieu ung lac nhe khi qua peg
  int tipX = (int)(cx + gPointerKick * 6.0f);
  int tipY = (int)(cy - 115.0f);
  int topY = (int)(cy - 147.0f);
  strip.fillTriangle(tipX, tipY, (int)cx - 12, topY, (int)cx + 12, topY, COL_CORAL);
  strip.drawTriangle(tipX, tipY, (int)cx - 12, topY, (int)cx + 12, topY, COL_GOLD);
  strip.fillCircle((int)cx, topY + 5, 4, COL_GOLD);

  // 7. Hat confetti bay
  for (int i = 0; i < kMaxParticles; i++) {
    if (gParticles[i].life > 0) {
      int px = (int)gParticles[i].x;
      int py = (int)gParticles[i].y - yOff;
      if (py >= -6 && py <= STRIP_H + 6) {
        strip.fillRect(px, py, gParticles[i].size, gParticles[i].size, gParticles[i].color);
      }
    }
  }

  // 8. Banner ket qua noi bat tren vong quay
  if (gWinnerIdx >= 0 && now < gWinnerShowUntil) {
    int bx = 38;
    int by = 112 - yOff;
    strip.fillSmoothRoundRect(bx, by, 224, 76, 16, rgb565(14, 18, 34), COL_BG);
    strip.drawSmoothRoundRect(bx, by, 16, 15, 224, 76, COL_GOLD, rgb565(14, 18, 34));
    strip.setTextDatum(MC_DATUM);
    strip.setTextFont(2);
    strip.setTextColor(COL_CYAN);
    strip.drawString("HOM NAY AN:", (int)cx, by + 20);
    strip.setTextFont(4);
    strip.setTextColor(COL_GOLD);
    strip.drawString(gItems[gWinnerIdx], (int)cx, by + 50);
  }

  // 9. Toast thong bao
  if (now < gToastUntil && !gToastText.isEmpty()) {
    int ty = 262 - yOff;
    strip.fillSmoothRoundRect(65, ty, 170, 28, 12, rgb565(14, 22, 40), COL_BG);
    strip.drawSmoothRoundRect(65, ty, 12, 11, 170, 28, COL_CYAN, rgb565(14, 22, 40));
    strip.setTextDatum(MC_DATUM);
    strip.setTextFont(2);
    strip.setTextColor(TFT_WHITE);
    strip.drawString(gToastText, (int)cx, ty + 14);
  }
}

// =======================================================
// CAP NHAT & VE CIRCULAR PONG (3 DAI 300x100, 16-BIT)
// =======================================================
static void updatePongPhysics() {
  if (gHitFlash > 0) gHitFlash--;
  updateParticles(0.0f);

  if (gGameOver) return;

  for (int i = kTrailLen - 1; i > 0; i--) {
    gTrailX[i] = gTrailX[i - 1];
    gTrailY[i] = gTrailY[i - 1];
  }
  gTrailX[0] = gBallX;
  gTrailY[0] = gBallY;

  gBallX += gBallVX;
  gBallY += gBallVY;

  float dx = gBallX - ARENA_CX;
  float dy = gBallY - ARENA_CY;
  float dist = sqrtf(dx * dx + dy * dy);

  if (dist >= kPongArenaR - 8.0f) {
    float ballDeg = atan2f(dy, dx) * RAD_TO_DEG;
    if (ballDeg < 0) ballDeg += 360.0f;
    float diff = fmodf(ballDeg - gPaddleDeg + 540.0f, 360.0f) - 180.0f;

    if (fabsf(diff) <= kPaddleHalfDeg + 6.0f) {
      float nx = dx / dist, ny = dy / dist;
      float dot = gBallVX * nx + gBallVY * ny;
      gBallVX -= 2.0f * dot * nx;
      gBallVY -= 2.0f * dot * ny;

      float spin = (diff / kPaddleHalfDeg) * 0.42f;
      float spd = min(6.6f, sqrtf(gBallVX * gBallVX + gBallVY * gBallVY) * 1.045f);
      float newAng = atan2f(gBallVY, gBallVX) + spin;
      gBallVX = cosf(newAng) * spd;
      gBallVY = sinf(newAng) * spd;
      gBallX = ARENA_CX + nx * (kPongArenaR - 10.0f);
      gBallY = ARENA_CY + ny * (kPongArenaR - 10.0f);

      gScore++;
      gHitFlash = 6;
      spawnSparks(gBallX, gBallY, COL_CYAN);
      if (gScore > gBestScore) {
        gBestScore = gScore;
        prefs.putInt("best", gBestScore);
      }
      gSidebarDirty = true;
    } else if (dist > kPongArenaR + 7.0f) {
      gGameOver = true;
      spawnSparks(gBallX, gBallY, COL_CORAL);
      gSidebarDirty = true;
    }
  }
}

static void renderPongStrip(int yOff, unsigned long now) {
  strip.fillSprite(COL_BG);

  const int cx = (int)ARENA_CX;
  const int cy = (int)ARENA_CY - yOff;

  // 1. Nen radar tron + luoi nhe
  uint16_t ringCol = (gHitFlash > 0) ? rgb565(30, 145, 195) : rgb565(26, 44, 76);
  strip.drawSmoothCircle(cx, cy, (int)kPongArenaR + 4, ringCol, COL_BG);
  strip.drawSmoothCircle(cx, cy, 88, rgb565(14, 24, 44), COL_BG);
  strip.drawSmoothCircle(cx, cy, 42, rgb565(18, 30, 54), COL_BG);
  strip.drawFastHLine(cx - 120, cy, 240, rgb565(12, 20, 38));
  strip.drawFastVLine(cx, cy - 120, 240, rgb565(12, 20, 38));

  // 2. Diem so mo lon o giua san
  strip.setTextDatum(MC_DATUM);
  strip.setTextFont(6);
  strip.setTextColor((gHitFlash > 0) ? COL_CYAN : rgb565(34, 56, 92));
  strip.drawString(String(gScore), cx, cy);

  // 3. Thanh truot (paddle) neon 2 lop co dau bo tron
  uint32_t aStart = mathDegToTftArc(gPaddleDeg - kPaddleHalfDeg);
  uint32_t aEnd   = mathDegToTftArc(gPaddleDeg + kPaddleHalfDeg);
  strip.drawSmoothArc(cx, cy, (int)kPongArenaR + 7, (int)kPongArenaR - 4,
                      aStart, aEnd, COL_CYAN_DARK, COL_BG, true);
  strip.drawSmoothArc(cx, cy, (int)kPongArenaR + 5, (int)kPongArenaR - 2,
                      aStart, aEnd, COL_CYAN, COL_CYAN_DARK, true);

  // 4. Duoi sao choi + qua bong plasma
  for (int i = kTrailLen - 1; i >= 0; i--) {
    int r = max(2, 7 - i / 2);
    uint8_t k = (uint8_t)(220 - i * 20);
    uint16_t tCol = rgb565(k / 3, k, 255 - i * 16);
    strip.fillCircle((int)gTrailX[i], (int)gTrailY[i] - yOff, r, tCol);
  }
  strip.fillSmoothCircle((int)gBallX, (int)gBallY - yOff, 8, COL_GOLD, COL_BG);
  strip.fillCircle((int)gBallX - 2, (int)gBallY - yOff - 2, 3, TFT_WHITE);

  // 5. Tia lua khi do trung bong
  for (int i = 0; i < kMaxParticles; i++) {
    if (gParticles[i].life > 0) {
      int px = (int)gParticles[i].x;
      int py = (int)gParticles[i].y - yOff;
      if (py >= -4 && py <= STRIP_H + 4) {
        strip.fillCircle(px, py, gParticles[i].size, gParticles[i].color);
      }
    }
  }

  // 6. Overlay Game Over
  if (gGameOver) {
    int bx = 46;
    int by = 108 - yOff;
    strip.fillSmoothRoundRect(bx, by, 208, 84, 16, rgb565(26, 14, 28), COL_BG);
    strip.drawSmoothRoundRect(bx, by, 16, 15, 208, 84, COL_CORAL, rgb565(26, 14, 28));
    strip.setTextDatum(MC_DATUM);
    strip.setTextFont(4);
    strip.setTextColor(COL_CORAL);
    strip.drawString("GAME OVER", cx, by + 28);
    strip.setTextFont(2);
    strip.setTextColor(TFT_WHITE);
    strip.drawString("BEST: " + String(gBestScore) + "  (Cham de choi)", cx, by + 60);
  }

  // 7. Toast thong bao
  if (now < gToastUntil && !gToastText.isEmpty()) {
    int ty = 262 - yOff;
    strip.fillSmoothRoundRect(65, ty, 170, 28, 12, rgb565(14, 22, 40), COL_BG);
    strip.drawSmoothRoundRect(65, ty, 12, 11, 170, 28, COL_CYAN, rgb565(14, 22, 40));
    strip.setTextDatum(MC_DATUM);
    strip.setTextFont(2);
    strip.setTextColor(TFT_WHITE);
    strip.drawString(gToastText, cx, ty + 14);
  }
}

// =======================================================
// XU LY CAM UNG XPT2046 (MAN HINH 480x320)
// =======================================================
static void handleTouch(unsigned long now) {
  static unsigned long lastUiTapMs = 0;

  uint16_t rx = 0, ry = 0;
  if (tft.getTouch(&rx, &ry)) {
    int tx = constrain(SCREEN_W - (int)rx, 0, SCREEN_W - 1);
    int ty = constrain((int)ry, 0, SCREEN_H - 1);

    // 1. Cham vao thanh dieu khien ben phai (x >= 320)
    if (tx >= SIDEBAR_X) {
      gWheelDragging = false;
      if (now - lastUiTapMs > 240) {
        // Tab WHEEL / PONG (y = 12..52)
        if (ty >= 10 && ty <= 56) {
          if (tx < 400 && gAppMode != 0) {
            gAppMode = 0;
            gSidebarDirty = true;
            showToast("LUCKY WHEEL");
            lastUiTapMs = now;
          } else if (tx >= 400 && gAppMode != 1) {
            gAppMode = 1;
            resetPong();
            showToast("CIRCULAR PONG");
            lastUiTapMs = now;
          }
        }
        // Nut hanh dong chinh (y = 192..252)
        else if (ty >= 190 && ty <= 254) {
          if (gAppMode == 0) {
            if (!gWheelSpinning) spinWheel();
          } else {
            resetPong();
          }
          lastUiTapMs = now;
        }
        // Nut do sang (y = 258..312)
        else if (ty >= 256 && ty <= 314) {
          gBrightnessIdx = (gBrightnessIdx + 1) % 4;
          applyBrightness();
          gSidebarDirty = true;
          showToast("BRIGHT " + String(kBrightnessPct[gBrightnessIdx]) + "%");
          lastUiTapMs = now;
        }
      }
      return;
    }

    // 2. Cham vao vung vong tron ben trai (x < 320)
    float dx = (float)tx - (ARENA_X + ARENA_CX);
    float dy = (float)ty - (ARENA_Y + ARENA_CY);
    float ang = atan2f(dy, dx) * RAD_TO_DEG;
    if (ang < 0) ang += 360.0f;

    if (gAppMode == 0) {
      float dist = sqrtf(dx * dx + dy * dy);
      if (dist < 38.0f && !gWheelSpinning && (now - lastUiTapMs > 300)) {
        spinWheel();
        lastUiTapMs = now;
      } else if (dist >= 38.0f && dist <= 150.0f) {
        if (!gWheelDragging) {
          gWheelDragging = true;
          gLastTouchAng = ang;
          gWheelSpinning = false;
          if (gWinnerIdx >= 0) {
            gWinnerIdx = -1;
            gSidebarDirty = true;
          }
        } else {
          float delta = fmodf(ang - gLastTouchAng + 540.0f, 360.0f) - 180.0f;
          gWheelAngle = fmodf(gWheelAngle + delta + 360.0f, 360.0f);
          gWheelVel = delta * 1.45f;
          gLastTouchAng = ang;
        }
      }
    } else {
      if (gGameOver) {
        if (now - lastUiTapMs > 300) {
          resetPong();
          lastUiTapMs = now;
        }
      } else {
        float diff = fmodf(ang - gPaddleDeg + 540.0f, 360.0f) - 180.0f;
        gPaddleDeg = fmodf(gPaddleDeg + diff * 0.48f + 360.0f, 360.0f);
      }
    }
  } else {
    if (gWheelDragging) {
      gWheelDragging = false;
      if (fabsf(gWheelVel) > 2.2f) {
        spinWheel(gWheelVel * 1.85f);
      }
    }
  }
}

// =======================================================
// SETUP & LOOP
// =======================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  randomSeed(esp_random());

  // Den nen PWM 40kHz (tranh re loa tren bo CYD)
  pinMode(BACKLIGHT_PIN, OUTPUT);
  analogWriteFrequency(BACKLIGHT_PIN, 40000);
  applyBrightness();

  tft.begin();
  tft.setRotation(1); // 480x320 ngang
  tft.fillScreen(COL_BG);

  // Hieu chuan cam ung chuan bo esp32-tft 3.5"
  uint16_t cal[5] = {300, 3600, 300, 3600, 1};
  tft.setTouch(cal);

  // Cap phat 1 dai sprite 300x100 RGB565 (60KB) truoc khi bat WiFi
  strip.setColorDepth(16);
  strip.createSprite(ARENA_SIZE, STRIP_H);

  loadWheelItems();
  gBestScore = prefs.getInt("best", 0);
  resetPong();
  setupWebServer();

  drawSidebar(millis());
  showToast("LUCKY WHEEL 3.5", 1500);
  Serial.println("ESP32-TFT Lucky Wheel & Circular Pong READY!");
}

void loop() {
  unsigned long now = millis();
  server.handleClient();
  handleTouch(now);

  if (gAppMode == 0) {
    updateWheelPhysics(now);
  } else {
    updatePongPhysics();
  }

  // Ve 3 dai 300x100 lien mach khong nhay hinh
  for (int s = 0; s < STRIP_COUNT; s++) {
    int yOff = s * STRIP_H;
    if (gAppMode == 0) {
      renderWheelStrip(yOff, now);
    } else {
      renderPongStrip(yOff, now);
    }
    strip.pushSprite(ARENA_X, ARENA_Y + yOff);
  }

  if (gSidebarDirty) {
    drawSidebar(now);
  }

  unsigned long elapsed = millis() - now;
  if (elapsed < 16) delay(16 - elapsed);
}
