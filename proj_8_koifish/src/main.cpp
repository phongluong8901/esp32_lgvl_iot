#include <Arduino.h>
#include <TFT_eSPI.h>
#include <math.h>

// =======================================================
// CAU HINH PHAN CUNG ESP32-TFT 3.5" (ST7796 480x320)
// =======================================================
static constexpr int SCREEN_W = 480;
static constexpr int SCREEN_H = 320;
static constexpr int BACKLIGHT_PIN = 27;

// Che do Full-screen: 2 buffer Ping-Pong 480x32 (10 dai = 320px)
static constexpr int FULL_STRIP_H = 32;
static constexpr int FULL_STRIP_COUNT = SCREEN_H / FULL_STRIP_H;

// Che do 60FPS Turbo: Cua so ho ca 260x240 o giua, 2 buffer 260x30 (8 dai = 240px)
static constexpr int TURBO_X = 110;
static constexpr int TURBO_Y = 48;
static constexpr int TURBO_W = 260;
static constexpr int TURBO_H = 240;
static constexpr int TURBO_STRIP_H = 30;
static constexpr int TURBO_STRIP_COUNT = TURBO_H / TURBO_STRIP_H;

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite strips[2] = {TFT_eSprite(&tft), TFT_eSprite(&tft)};
static uint16_t *stripPtr[2] = {nullptr, nullptr};

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static uint16_t gKoiBgRow[SCREEN_H];
static uint16_t gLavaBgRow[SCREEN_H];

// =======================================================
// CHE DO HIEN THI & TRANG THAI CHUNG
// =======================================================
enum AmbientScene {
  SCENE_KOI = 0,
  SCENE_FIRE,
  SCENE_LAVA,
  SCENE_TURBO,
  SCENE_COUNT
};

static const char *kSceneNames[SCENE_COUNT] = {
    "HO CA KOI", "LO SUOI", "DEN LAVA", "KOI 60FPS"};

static int gScene = SCENE_KOI;
static const uint8_t kBrightnessPct[] = {30, 60, 85, 100};
static int gBrightnessIdx = 2;

static bool gTouching = false;
static float gTouchX = 240.0f, gTouchY = 160.0f;
static unsigned long gLastTouchMs = 0;

static String gToastText = "";
static unsigned long gToastUntil = 0;

// Do FPS thuc te
static int gFps = 0;
static int gFrameCounter = 0;
static unsigned long gFpsLastMs = 0;
static bool gTurboFrameDirty = true;

static void showToast(const String &msg, unsigned long ms = 1200) {
  gToastText = msg;
  gToastUntil = millis() + ms;
}

static void applyBrightness() {
  int pct = kBrightnessPct[gBrightnessIdx];
  int pwm = map(pct, 10, 100, 25, 255);
  analogWrite(BACKLIGHT_PIN, pwm);
}

static void initBackgroundLUTs() {
  for (int y = 0; y < SCREEN_H; y++) {
    float d = fabsf(y - SCREEN_H * 0.5f) / (SCREEN_H * 0.5f);
    uint8_t kr = (uint8_t)(3 + (1.0f - d) * 4);
    uint8_t kg = (uint8_t)(24 + (1.0f - d) * 20);
    uint8_t kb = (uint8_t)(36 + (1.0f - d) * 26);
    gKoiBgRow[y] = rgb565(kr, kg, kb);

    float p = (float)y / (float)SCREEN_H;
    uint8_t lr = (uint8_t)(10 + p * 24);
    uint8_t lg = (uint8_t)(5 + p * 8);
    uint8_t lb = (uint8_t)(28 + (1.0f - p) * 26);
    gLavaBgRow[y] = rgb565(lr, lg, lb);
  }
}

static void configureSpritesForScene(int scene) {
  tft.dmaWait();
  int w = (scene == SCENE_TURBO) ? TURBO_W : SCREEN_W;
  int h = (scene == SCENE_TURBO) ? TURBO_STRIP_H : FULL_STRIP_H;
  for (int i = 0; i < 2; i++) {
    strips[i].deleteSprite();
    strips[i].setColorDepth(16);
    stripPtr[i] = (uint16_t *)strips[i].createSprite(w, h);
  }
  if (scene == SCENE_TURBO) {
    gTurboFrameDirty = true;
  }
}

// =======================================================
// DU LIEU HO CA KOI (DUNG CHUNG CHO CA FULL 480x320 VA TURBO 260x240)
// =======================================================
struct KoiFish {
  float x, y, ang, speed, phase, size;
  uint16_t baseCol, markCol, accentCol, finCol;
  uint8_t pattern;
};

struct KoiFrameCache {
  int16_t segX[9], segY[9];
  int8_t segR[9];
  int16_t minY, maxY;
  int16_t fx, fy;
  int16_t flx1, fly1, flx2, fly2;
  int16_t frx1, fry1, frx2, fry2;
  int16_t tx0, ty0, tlx, tly, trx, tryy, tmx, tmy;
  int16_t ex1, ey1, ex2, ey2;
};

struct LilyCache {
  int16_t cx, cy, r;
  int16_t nx1, ny1, nx2, ny2;
  int16_t vx[7], vy[7];
  int16_t ox[8], oy[8], ix[8], iy[8];
  bool flower;
};

struct Ripple {
  float x, y, r, maxR;
  bool active;
};

struct FoodPellet {
  float x, y;
  int life;
  bool active;
};

struct SakuraPetal {
  float x, y, vx, vy, phase;
};

struct Pebble {
  int16_t x, y, rx, ry;
  uint16_t col, hiCol;
};

static constexpr int kFishCount = 8;
static KoiFish gFish[kFishCount];
static KoiFrameCache gFishCache[kFishCount];

static constexpr int kLilyCount = 5;
static LilyCache gLilies[kLilyCount];

static int16_t gCausticX[4], gCausticY[4], gCausticR[4];

static constexpr int kRippleCount = 10;
static Ripple gRipples[kRippleCount];

static constexpr int kPelletCount = 12;
static FoodPellet gPellets[kPelletCount];

static constexpr int kPetalCount = 10;
static SakuraPetal gPetals[kPetalCount];

static constexpr int kPebbleCount = 14;
static Pebble gPebbles[kPebbleCount];

static void spawnRipple(float x, float y, float maxR = 72.0f) {
  for (auto &rp : gRipples) {
    if (!rp.active) {
      rp.x = x;
      rp.y = y;
      rp.r = 4.0f;
      rp.maxR = maxR;
      rp.active = true;
      return;
    }
  }
}

static void spawnPellet(float x, float y, int maxW, int maxH) {
  for (auto &p : gPellets) {
    if (!p.active) {
      p.x = constrain(x + random(-8, 9), 18.0f, maxW - 18.0f);
      p.y = constrain(y + random(-8, 9), 18.0f, maxH - 18.0f);
      p.life = 420;
      p.active = true;
      return;
    }
  }
}

static void clearKoiTransient() {
  for (auto &rp : gRipples) rp.active = false;
  for (auto &p : gPellets) p.active = false;
}

static void initKoiPond(bool turbo) {
  int w = turbo ? TURBO_W : SCREEN_W;
  int h = turbo ? TURBO_H : SCREEN_H;
  float szScale = turbo ? 0.85f : 1.0f;

  struct KoiPreset {
    uint16_t base, mark, accent, fin;
    uint8_t pattern;
    float size, speed;
  };
  KoiPreset presets[kFishCount] = {
      {rgb565(250, 245, 238), rgb565(245, 62, 32),  rgb565(255, 110, 50),  rgb565(235, 225, 215), 0, 1.10f, 1.35f},
      {rgb565(255, 204, 42),  rgb565(255, 162, 18), rgb565(255, 240, 145), rgb565(255, 225, 110), 2, 1.04f, 1.25f},
      {rgb565(252, 250, 248), rgb565(235, 35, 35),  rgb565(225, 232, 240), rgb565(230, 235, 242), 3, 1.00f, 1.42f},
      {rgb565(248, 244, 236), rgb565(240, 58, 34),  rgb565(28, 30, 38),    rgb565(240, 236, 228), 1, 0.95f, 1.38f},
      {rgb565(34, 38, 48),    rgb565(242, 65, 36),  rgb565(245, 242, 238), rgb565(215, 215, 222), 4, 1.06f, 1.18f},
      {rgb565(255, 112, 34),  rgb565(252, 246, 238),rgb565(255, 165, 68),  rgb565(255, 195, 130), 0, 0.90f, 1.48f},
      {rgb565(225, 238, 248), rgb565(250, 252, 255),rgb565(180, 205, 225), rgb565(210, 226, 240), 2, 0.86f, 1.50f},
      {rgb565(238, 52, 42),   rgb565(255, 195, 55), rgb565(255, 245, 235), rgb565(255, 140, 105), 1, 0.94f, 1.30f},
  };

  for (int i = 0; i < kFishCount; i++) {
    gFish[i].x = random(36, w - 36);
    gFish[i].y = random(36, h - 36);
    gFish[i].ang = random(0, 360) * DEG_TO_RAD;
    gFish[i].speed = presets[i].speed * (turbo ? 0.90f : 1.0f);
    gFish[i].phase = i * 1.15f;
    gFish[i].size = presets[i].size * szScale;
    gFish[i].baseCol = presets[i].base;
    gFish[i].markCol = presets[i].mark;
    gFish[i].accentCol = presets[i].accent;
    gFish[i].finCol = presets[i].fin;
    gFish[i].pattern = presets[i].pattern;
  }

  for (int i = 0; i < kPetalCount; i++) {
    gPetals[i].x = random(0, w);
    gPetals[i].y = random(0, h);
    gPetals[i].vx = 0.22f + random(0, 16) * 0.015f;
    gPetals[i].vy = 0.08f + random(0, 10) * 0.01f;
    gPetals[i].phase = random(0, 628) * 0.01f;
  }

  const uint16_t pCols[4] = {
      rgb565(8, 42, 56), rgb565(12, 50, 64), rgb565(10, 36, 48), rgb565(15, 54, 62)};
  const uint16_t pHis[4] = {
      rgb565(14, 58, 74), rgb565(20, 68, 84), rgb565(16, 48, 64), rgb565(22, 72, 82)};
  for (int i = 0; i < kPebbleCount; i++) {
    gPebbles[i].x = 24 + (i * 37) % (w - 48);
    gPebbles[i].y = 24 + ((i * 73 + 20) % (h - 48));
    gPebbles[i].rx = (turbo ? 9 : 12) + (i % 4) * 4;
    gPebbles[i].ry = (turbo ? 6 : 8) + (i % 3) * 3;
    gPebbles[i].col = pCols[i % 4];
    gPebbles[i].hiCol = pHis[i % 4];
  }
  clearKoiTransient();
}

static void precomputeLily(LilyCache &L, int cx, int cy, int r, float rotDeg, bool flower) {
  L.cx = cx;
  L.cy = cy;
  L.r = r;
  L.flower = flower;
  float n0 = (rotDeg - 16.0f) * DEG_TO_RAD;
  float n1 = (rotDeg + 16.0f) * DEG_TO_RAD;
  L.nx1 = cx + (int16_t)(cosf(n0) * (r + 3));
  L.ny1 = cy + (int16_t)(sinf(n0) * (r + 3));
  L.nx2 = cx + (int16_t)(cosf(n1) * (r + 3));
  L.ny2 = cy + (int16_t)(sinf(n1) * (r + 3));
  for (int v = 0; v < 7; v++) {
    float va = (rotDeg + 42.0f + v * 46.0f) * DEG_TO_RAD;
    L.vx[v] = cx + (int16_t)(cosf(va) * (r - 3));
    L.vy[v] = cy + (int16_t)(sinf(va) * (r - 3));
  }
  if (flower) {
    for (int k = 0; k < 8; k++) {
      float a0 = k * (PI / 4.0f) + rotDeg * 0.01f;
      L.ox[k] = cx + (int16_t)(cosf(a0) * 8.5f);
      L.oy[k] = cy + (int16_t)(sinf(a0) * 8.5f);
      float a1 = a0 + PI / 8.0f;
      L.ix[k] = cx + (int16_t)(cosf(a1) * 5.0f);
      L.iy[k] = cy + (int16_t)(sinf(a1) * 5.0f);
    }
  }
}

static void updateKoiPond(float t, unsigned long now, bool turbo) {
  static const float kSegR[9] = {7.2f, 8.6f, 8.2f, 7.0f, 5.7f, 4.4f, 3.2f, 2.2f, 1.5f};
  const int w = turbo ? TURBO_W : SCREEN_W;
  const int h = turbo ? TURBO_H : SCREEN_H;
  const int activeFish = turbo ? 6 : kFishCount;

  for (auto &p : gPellets) {
    if (p.active && --p.life <= 0) p.active = false;
  }
  for (auto &rp : gRipples) {
    if (rp.active) {
      rp.r += turbo ? 1.35f : 1.85f;
      if (rp.r >= rp.maxR) rp.active = false;
    }
  }
  for (auto &pt : gPetals) {
    pt.x += pt.vx + sinf(t * 0.9f + pt.phase) * 0.12f;
    pt.y += pt.vy + cosf(t * 0.7f + pt.phase) * 0.10f;
    if (pt.x > w + 6) pt.x = -6;
    if (pt.y > h + 6) pt.y = -6;
  }

  for (int c = 0; c < 4; c++) {
    gCausticX[c] = (int16_t)((w * (c + 1)) / 5 + sinf(t * 0.6f + c * 1.7f) * 18);
    gCausticY[c] = (int16_t)(h * 0.5f + cosf(t * 0.5f + c * 2.1f) * (h * 0.22f));
    gCausticR[c] = (turbo ? 18 : 26) + (c % 2) * 10;
  }

  int bob1 = (int)(sinf(t * 1.25f) * 2.5f);
  int bob2 = (int)(cosf(t * 1.05f) * 2.5f);
  if (turbo) {
    precomputeLily(gLilies[0], 42, 52 + bob1, 24, 35.0f + sinf(t * 0.8f) * 5.0f, true);
    precomputeLily(gLilies[1], 216, 192 - bob1, 26, 215.0f + cosf(t * 0.7f) * 4.0f, true);
    precomputeLily(gLilies[2], 222, 54 + bob2, 16, 155.0f, false);
  } else {
    precomputeLily(gLilies[0], 56,  86 + bob1, 32, 35.0f + sinf(t * 0.8f) * 5.0f, true);
    precomputeLily(gLilies[1], 104, 58 - bob2, 18, 125.0f, false);
    precomputeLily(gLilies[2], 418, 248 - bob1, 36, 215.0f + cosf(t * 0.7f) * 4.0f, true);
    precomputeLily(gLilies[3], 368, 274 + bob2, 20, 300.0f, false);
    precomputeLily(gLilies[4], 434, 96 + bob2, 22, 165.0f + sinf(t * 0.9f) * 5.0f, false);
  }

  bool touchAttract = (now - gLastTouchMs < 2600);
  float localTX = turbo ? (gTouchX - TURBO_X) : gTouchX;
  float localTY = turbo ? (gTouchY - TURBO_Y) : gTouchY;

  for (int i = 0; i < activeFish; i++) {
    KoiFish &f = gFish[i];

    int bestPellet = -1;
    float bestD2 = 1e9f;
    for (int p = 0; p < kPelletCount; p++) {
      if (!gPellets[p].active) continue;
      float dx = gPellets[p].x - f.x;
      float dy = gPellets[p].y - f.y;
      float d2 = dx * dx + dy * dy;
      if (d2 < bestD2) {
        bestD2 = d2;
        bestPellet = p;
      }
    }

    float desiredAng = f.ang;
    bool excited = false;

    if (bestPellet >= 0 && bestD2 < 220.0f * 220.0f) {
      excited = true;
      if (bestD2 < 144.0f) {
        gPellets[bestPellet].active = false;
        spawnRipple(f.x, f.y, 40.0f);
      } else {
        desiredAng = atan2f(gPellets[bestPellet].y - f.y, gPellets[bestPellet].x - f.x);
      }
    } else if (touchAttract) {
      float dx = localTX - f.x;
      float dy = localTY - f.y;
      float d2 = dx * dx + dy * dy;
      if (d2 > 360.0f && d2 < 240.0f * 240.0f) {
        excited = true;
        desiredAng = atan2f(dy, dx);
      } else {
        desiredAng = f.ang + 0.05f;
      }
    } else {
      const float margin = turbo ? 32.0f : 46.0f;
      if (f.x < margin || f.x > w - margin || f.y < margin || f.y > h - margin) {
        desiredAng = atan2f(h * 0.5f - f.y, w * 0.5f - f.x);
      } else {
        desiredAng = f.ang + sinf(t * 0.75f + i * 1.9f) * 0.032f;
      }
    }

    float diff = fmodf(desiredAng - f.ang + 3.0f * PI, 2.0f * PI) - PI;
    float turnMax = excited ? 0.11f : 0.055f;
    f.ang += constrain(diff, -turnMax, turnMax);

    float spd = excited ? f.speed * 1.65f : f.speed;
    f.phase += (excited ? 0.30f : 0.19f) * f.speed;
    float ca = cosf(f.ang), sa = sinf(f.ang);
    f.x = constrain(f.x + ca * spd, 10.0f, w - 10.0f);
    f.y = constrain(f.y + sa * spd, 10.0f, h - 10.0f);

    KoiFrameCache &C = gFishCache[i];
    float backX = -ca, backY = -sa;
    float perpX = -backY, perpY = backX;
    int16_t minY = 9999, maxY = -9999;

    for (int s = 0; s < 9; s++) {
      float sway = sinf(f.phase - s * 0.52f) * (0.8f + s * 1.05f) * f.size;
      int16_t sx = (int16_t)(f.x + backX * (s * 4.4f * f.size) + perpX * sway);
      int16_t sy = (int16_t)(f.y + backY * (s * 4.4f * f.size) + perpY * sway);
      int8_t sr = (int8_t)max(2, (int)(kSegR[s] * f.size));
      C.segX[s] = sx;
      C.segY[s] = sy;
      C.segR[s] = sr;
      if (sy - sr < minY) minY = sy - sr;
      if (sy + sr + 10 > maxY) maxY = sy + sr + 10;
    }

    float finSwing = sinf(f.phase) * 3.5f * f.size;
    float fLen = 13.0f * f.size;
    C.fx = C.segX[1];
    C.fy = C.segY[1];
    C.flx1 = (int16_t)(C.fx + backX * 4 + perpX * (fLen + finSwing));
    C.fly1 = (int16_t)(C.fy + backY * 4 + perpY * (fLen + finSwing));
    C.flx2 = (int16_t)(C.fx + backX * (11 * f.size) + perpX * (6 * f.size));
    C.fly2 = (int16_t)(C.fy + backY * (11 * f.size) + perpY * (6 * f.size));
    C.frx1 = (int16_t)(C.fx + backX * 4 - perpX * (fLen - finSwing));
    C.fry1 = (int16_t)(C.fy + backY * 4 - perpY * (fLen - finSwing));
    C.frx2 = (int16_t)(C.fx + backX * (11 * f.size) - perpX * (6 * f.size));
    C.fry2 = (int16_t)(C.fy + backY * (11 * f.size) - perpY * (6 * f.size));

    float tailWhip = sinf(f.phase - 4.8f) * 8.0f * f.size;
    C.tx0 = C.segX[8];
    C.ty0 = C.segY[8];
    C.tlx = (int16_t)(C.tx0 + backX * (12 * f.size) + perpX * (6.5f * f.size + tailWhip));
    C.tly = (int16_t)(C.ty0 + backY * (12 * f.size) + perpY * (6.5f * f.size + tailWhip));
    C.trx = (int16_t)(C.tx0 + backX * (12 * f.size) - perpX * (6.5f * f.size - tailWhip));
    C.tryy = (int16_t)(C.ty0 + backY * (12 * f.size) - perpY * (6.5f * f.size - tailWhip));
    C.tmx = (int16_t)(C.tx0 + backX * (7 * f.size) + perpX * (tailWhip * 0.5f));
    C.tmy = (int16_t)(C.ty0 + backY * (7 * f.size) + perpY * (tailWhip * 0.5f));

    C.ex1 = (int16_t)(C.segX[0] - backX * (2.2f * f.size) + perpX * (4.2f * f.size));
    C.ey1 = (int16_t)(C.segY[0] - backY * (2.2f * f.size) + perpY * (4.2f * f.size));
    C.ex2 = (int16_t)(C.segX[0] - backX * (2.2f * f.size) - perpX * (4.2f * f.size));
    C.ey2 = (int16_t)(C.segY[0] - backY * (2.2f * f.size) - perpY * (4.2f * f.size));

    C.minY = min(minY, min(min(C.fly1, C.fry1), min(C.tly, C.tryy))) - 2;
    C.maxY = max(maxY, max(max(C.fly1, C.fry1), max(C.tly, C.tryy))) + 2;
  }
}

static void renderKoiStrip(TFT_eSprite &spr, int yOff, int stripH, int w, bool turbo) {
  const int yEnd = yOff + stripH;
  const int activeFish = turbo ? 6 : kFishCount;
  const int activeLilies = turbo ? 3 : kLilyCount;
  const int activePebbles = turbo ? 9 : kPebbleCount;
  const int activePetals = turbo ? 6 : kPetalCount;

  // 1. Nen nuoc tu LUT
  for (int row = 0; row < stripH; row++) {
    int lutY = turbo ? ((yOff + row) * SCREEN_H) / TURBO_H : (yOff + row);
    spr.drawFastHLine(0, row, w, gKoiBgRow[lutY]);
  }

  // 2. Soi cuoi
  for (int i = 0; i < activePebbles; i++) {
    const Pebble &pb = gPebbles[i];
    if (pb.y + pb.ry < yOff || pb.y - pb.ry > yEnd) continue;
    int py = pb.y - yOff;
    spr.fillEllipse(pb.x, py, pb.rx, pb.ry, pb.col);
    spr.fillEllipse(pb.x - 2, py - 2, pb.rx / 2, pb.ry / 2, pb.hiCol);
  }

  // 3. Anh nang duoi day nuoc
  uint16_t causticCol = rgb565(12, 58, 78);
  for (int c = 0; c < 4; c++) {
    if (gCausticY[c] + gCausticR[c] < yOff || gCausticY[c] - gCausticR[c] > yEnd) continue;
    spr.drawCircle(gCausticX[c], gCausticY[c] - yOff, gCausticR[c], causticCol);
  }

  // 4. Ve ca Koi
  const uint16_t shdCol = rgb565(2, 16, 26);
  const uint16_t eyeCol = rgb565(12, 16, 22);

  for (int i = 0; i < activeFish; i++) {
    const KoiFrameCache &C = gFishCache[i];
    if (C.maxY < yOff || C.minY > yEnd) continue;
    const KoiFish &f = gFish[i];

    for (int s = 0; s < 9; s++) {
      spr.fillCircle(C.segX[s] + 5, C.segY[s] + 7 - yOff, C.segR[s], shdCol);
    }

    spr.fillTriangle(C.fx, C.fy - yOff, C.flx1, C.fly1 - yOff, C.flx2, C.fly2 - yOff, f.finCol);
    spr.fillTriangle(C.fx, C.fy - yOff, C.frx1, C.fry1 - yOff, C.frx2, C.fry2 - yOff, f.finCol);
    spr.fillTriangle(C.tx0, C.ty0 - yOff, C.tlx, C.tly - yOff, C.tmx, C.tmy - yOff, f.finCol);
    spr.fillTriangle(C.tx0, C.ty0 - yOff, C.trx, C.tryy - yOff, C.tmx, C.tmy - yOff, f.finCol);

    for (int s = 8; s >= 0; s--) {
      uint16_t col = f.baseCol;
      if (f.pattern == 0) {
        if (s == 1 || s == 2 || s == 5) col = f.markCol;
      } else if (f.pattern == 1) {
        if (s == 1 || s == 2 || s == 5) col = f.markCol;
        else if (s == 4 || s == 6) col = f.accentCol;
      } else if (f.pattern == 2) {
        if (s == 2 || s == 3) col = f.accentCol;
      } else if (f.pattern == 4) {
        if (s == 1 || s == 4) col = f.markCol;
        else if (s == 2 || s == 6) col = f.accentCol;
      }
      spr.fillCircle(C.segX[s], C.segY[s] - yOff, C.segR[s], col);
    }

    if (f.pattern == 3) {
      spr.fillCircle(C.segX[0], C.segY[0] - yOff, max(2, (int)(3.4f * f.size)), f.markCol);
    }
    spr.fillCircle(C.ex1, C.ey1 - yOff, 1, eyeCol);
    spr.fillCircle(C.ex2, C.ey2 - yOff, 1, eyeCol);
  }

  // 5. Vien thuc an
  for (const auto &p : gPellets) {
    if (!p.active || p.y + 4 < yOff || p.y - 4 > yEnd) continue;
    int py = (int)p.y - yOff;
    spr.fillCircle((int)p.x, py, 3, rgb565(225, 168, 74));
    spr.drawPixel((int)p.x - 1, py - 1, rgb565(255, 235, 175));
  }

  // 6. Gon song kep
  for (const auto &rp : gRipples) {
    if (!rp.active || rp.y + rp.r + 2 < yOff || rp.y - rp.r - 2 > yEnd) continue;
    float fade = 1.0f - (rp.r / rp.maxR);
    uint16_t c1 = rgb565((uint8_t)(70 * fade), (uint8_t)(225 * fade), (uint8_t)(250 * fade));
    spr.drawCircle((int)rp.x, (int)rp.y - yOff, (int)rp.r, c1);
    if (rp.r > 12.0f) {
      float f2 = fade * 0.55f;
      uint16_t c2 = rgb565((uint8_t)(50 * f2), (uint8_t)(195 * f2), (uint8_t)(230 * f2));
      spr.drawCircle((int)rp.x, (int)rp.y - yOff, (int)(rp.r - 8.0f), c2);
    }
  }

  // 7. La sen + hoa sen
  const uint16_t veinCol = rgb565(42, 158, 90);
  const uint16_t outerPink = rgb565(235, 92, 155);
  const uint16_t innerPink = rgb565(255, 168, 208);

  for (int i = 0; i < activeLilies; i++) {
    const LilyCache &L = gLilies[i];
    if (L.cy + L.r + 12 < yOff || L.cy - L.r - 4 > yEnd) continue;
    int ly = L.cy - yOff;
    spr.fillCircle(L.cx + 5, ly + 7, L.r, rgb565(2, 18, 28));
    spr.fillCircle(L.cx, ly, L.r, rgb565(18, 108, 62));
    spr.fillCircle(L.cx, ly, L.r - 4, rgb565(24, 128, 72));
    spr.drawCircle(L.cx, ly, L.r, rgb565(64, 185, 106));
    for (int v = 0; v < 7; v++) {
      spr.drawLine(L.cx, ly, L.vx[v], L.vy[v] - yOff, veinCol);
    }
    int bgIdx = constrain(turbo ? (L.cy * SCREEN_H) / TURBO_H : L.cy, 0, SCREEN_H - 1);
    spr.fillTriangle(L.cx, ly, L.nx1, L.ny1 - yOff, L.nx2, L.ny2 - yOff, gKoiBgRow[bgIdx]);
    if (L.flower) {
      for (int k = 0; k < 8; k++) spr.fillCircle(L.ox[k], L.oy[k] - yOff, 5, outerPink);
      for (int k = 0; k < 8; k++) spr.fillCircle(L.ix[k], L.iy[k] - yOff, 4, innerPink);
      spr.fillCircle(L.cx, ly, 4, rgb565(255, 215, 50));
      spr.fillCircle(L.cx - 1, ly - 1, 2, TFT_WHITE);
    }
  }

  // 8. Canh hoa anh dao troi
  for (int i = 0; i < activePetals; i++) {
    const auto &pt = gPetals[i];
    if (pt.y + 3 < yOff || pt.y - 3 > yEnd) continue;
    spr.fillEllipse((int)pt.x, (int)pt.y - yOff, 3, 2, rgb565(255, 196, 218));
  }
}

// =======================================================
// SCENE 1: LO SUOI AM AP
// =======================================================
struct Ember {
  float x, y, vx, vy;
  int life, maxLife;
};
struct FlameCache {
  int16_t fx, sway, hRed, hOrg, hYel, hWht;
};

static constexpr int kEmberCount = 36;
static Ember gEmbers[kEmberCount];
static constexpr int kFlameCount = 15;
static FlameCache gFlames[kFlameCount];
static uint16_t gFireBgRow[SCREEN_H];
static uint16_t gFireGlowCol = 0;

static void initFireplace() {
  for (auto &e : gEmbers) e.life = 0;
}

static void updateFireplace(float t) {
  float boost = gTouching ? 1.35f : 1.0f;
  float glowPulse = 0.88f + sinf(t * 6.5f) * 0.12f;
  gFireGlowCol = rgb565((uint8_t)(52 * glowPulse), (uint8_t)(16 * glowPulse), 5);

  for (int y = 0; y < SCREEN_H; y++) {
    float heat = max(0.0f, (y - 35.0f) / 285.0f) * glowPulse;
    float h2 = heat * heat;
    uint8_t r = (uint8_t)min(255.0f, 14.0f + h2 * 78.0f * boost);
    uint8_t g = (uint8_t)min(255.0f, 5.0f + h2 * 24.0f * boost);
    uint8_t b = (uint8_t)(4.0f + heat * 6.0f);
    gFireBgRow[y] = rgb565(r, g, b);
  }

  float wind = gTouching ? constrain((gTouchX - 240.0f) * 0.14f, -26.0f, 26.0f) : 0.0f;
  for (int i = 0; i < kFlameCount; i++) {
    float fx = 92.0f + i * 21.0f;
    float cw = max(0.15f, 1.0f - fabsf(fx - 240.0f) / 165.0f);
    float w1 = sinf(t * (6.2f + (i % 4) * 1.1f) + i * 1.3f);
    float w2 = cosf(t * (4.8f + (i % 3) * 0.8f) + i * 2.1f);
    gFlames[i].fx = (int16_t)fx;
    gFlames[i].sway = (int16_t)(sinf(t * 5.0f + i * 0.9f) * 12.0f + wind * cw);
    gFlames[i].hRed = (int16_t)((58 + cw * 126 + w1 * 20) * boost);
    gFlames[i].hOrg = (int16_t)((38 + cw * 92 + w2 * 15) * boost);
    gFlames[i].hYel = (int16_t)((20 + cw * 58 + w1 * 10) * boost);
    gFlames[i].hWht = (int16_t)((10 + cw * 28 - w2 * 5) * boost);
  }

  for (auto &e : gEmbers) {
    e.x += e.vx + sinf(t * 5.5f + e.y * 0.04f) * 0.55f;
    if (gTouching) e.x += constrain((gTouchX - e.x) * 0.012f, -1.2f, 1.2f);
    e.y += e.vy * boost;
    e.life--;
    if (e.life <= 0 || e.y < 12) {
      e.x = random(95, 385);
      e.y = random(230, 272);
      e.vx = random(-12, 13) * 0.05f;
      e.vy = -(1.4f + random(0, 22) * 0.1f);
      e.maxLife = random(42, 95);
      e.life = e.maxLife;
    }
  }
}

static void renderFireplaceStrip(TFT_eSprite &spr, int yOff) {
  const int yEnd = yOff + FULL_STRIP_H;
  for (int row = 0; row < FULL_STRIP_H; row++) {
    spr.drawFastHLine(0, row, SCREEN_W, gFireBgRow[yOff + row]);
  }
  if (235 + 145 >= yOff && 235 - 145 <= yEnd) {
    spr.fillCircle(240, 235 - yOff, 145, gFireGlowCol);
  }
  const int baseY = 266 - yOff;
  if (266 >= yOff && 40 <= yEnd) {
    for (int i = 0; i < kFlameCount; i++) {
      const FlameCache &F = gFlames[i];
      if (266 - F.hRed > yEnd) continue;
      spr.fillTriangle(F.fx - 24, baseY, F.fx + 24, baseY, F.fx + F.sway, baseY - F.hRed, rgb565(215, 38, 8));
      spr.fillTriangle(F.fx - 17, baseY + 2, F.fx + 17, baseY + 2, F.fx + (F.sway * 2) / 3, baseY - F.hOrg, rgb565(255, 118, 12));
      spr.fillTriangle(F.fx - 11, baseY + 4, F.fx + 11, baseY + 4, F.fx + F.sway / 3, baseY - F.hYel, rgb565(255, 224, 82));
      spr.fillTriangle(F.fx - 6, baseY + 5, F.fx + 6, baseY + 5, F.fx + F.sway / 6, baseY - F.hWht, rgb565(255, 250, 210));
    }
  }
  int logY = 262 - yOff;
  if (262 + 38 >= yOff && 262 - 4 <= yEnd) {
    spr.fillRoundRect(92, logY + 14, 296, 22, 10, rgb565(120, 26, 8));
    spr.fillRoundRect(118, logY + 18, 244, 14, 7, rgb565(255, 92, 16));
    spr.fillRoundRect(102, logY, 175, 22, 9, rgb565(68, 28, 14));
    spr.drawRoundRect(102, logY, 175, 22, 9, rgb565(145, 58, 22));
    spr.fillRoundRect(205, logY + 4, 175, 22, 9, rgb565(56, 22, 12));
    spr.drawRoundRect(205, logY + 4, 175, 22, 9, rgb565(175, 72, 24));
    spr.drawFastHLine(132, logY + 11, 88, rgb565(255, 130, 30));
    spr.drawFastHLine(238, logY + 15, 96, rgb565(255, 115, 24));
  }
  for (const auto &e : gEmbers) {
    int ey = (int)e.y - yOff;
    if (ey < -3 || ey > FULL_STRIP_H + 3) continue;
    bool bright = (e.life * 2 > e.maxLife);
    spr.fillCircle((int)e.x, ey, bright ? 2 : 1, bright ? rgb565(255, 245, 150) : rgb565(255, 105, 24));
  }
}

// =======================================================
// SCENE 2: DEN LAVA THOI MIEN
// =======================================================
struct LavaBlob {
  float x, y, vx, vy, r;
  int16_t curRad;
  uint16_t haloCol, col, hiCol;
};
static constexpr int kBlobCount = 11;
static LavaBlob gBlobs[kBlobCount];

static void initLavaLamp() {
  const uint8_t rgb[6][3] = {
      {255, 48, 148}, {168, 52, 255}, {0, 212, 255},
      {255, 122, 36}, {42, 238, 178}, {255, 68, 212}};
  for (int i = 0; i < kBlobCount; i++) {
    int c = i % 6;
    gBlobs[i].x = random(60, SCREEN_W - 60);
    gBlobs[i].y = random(55, SCREEN_H - 55);
    gBlobs[i].vx = random(-12, 13) * 0.06f;
    gBlobs[i].vy = random(-12, 13) * 0.07f;
    gBlobs[i].r = 24.0f + (i % 4) * 11.0f;
    gBlobs[i].curRad = (int16_t)gBlobs[i].r;
    gBlobs[i].haloCol = rgb565(rgb[c][0] / 3, rgb[c][1] / 3, rgb[c][2] / 3);
    gBlobs[i].col = rgb565(rgb[c][0], rgb[c][1], rgb[c][2]);
    gBlobs[i].hiCol = rgb565(min(255, rgb[c][0] + 95),
                             min(255, rgb[c][1] + 95),
                             min(255, rgb[c][2] + 95));
  }
}

static void updateLavaLamp(float t) {
  for (auto &b : gBlobs) {
    b.x += b.vx + sinf(t * 0.75f + b.r) * 0.35f;
    b.y += b.vy + cosf(t * 0.65f + b.x * 0.015f) * 0.42f;
    if (gTouching) {
      float dx = gTouchX - b.x;
      float dy = gTouchY - b.y;
      float d2 = dx * dx + dy * dy + 220.0f;
      b.vx = constrain(b.vx + (dx / d2) * 16.0f, -3.2f, 3.2f);
      b.vy = constrain(b.vy + (dy / d2) * 16.0f, -3.2f, 3.2f);
    } else {
      b.vx *= 0.996f;
      b.vy *= 0.996f;
    }
    if (b.x < b.r + 8) { b.x = b.r + 8; b.vx = fabsf(b.vx) * 0.92f + 0.15f; }
    if (b.x > SCREEN_W - b.r - 8) { b.x = SCREEN_W - b.r - 8; b.vx = -fabsf(b.vx) * 0.92f - 0.15f; }
    if (b.y < b.r + 8) { b.y = b.r + 8; b.vy = fabsf(b.vy) * 0.92f + 0.15f; }
    if (b.y > SCREEN_H - b.r - 8) { b.y = SCREEN_H - b.r - 8; b.vy = -fabsf(b.vy) * 0.92f - 0.15f; }
    b.curRad = (int16_t)(b.r + sinf(t * 2.1f + b.x * 0.03f) * 3.5f);
  }
}

static void renderLavaStrip(TFT_eSprite &spr, int yOff) {
  const int yEnd = yOff + FULL_STRIP_H;
  for (int row = 0; row < FULL_STRIP_H; row++) {
    spr.drawFastHLine(0, row, SCREEN_W, gLavaBgRow[yOff + row]);
  }
  for (const auto &b : gBlobs) {
    int rad = b.curRad;
    if (b.y + rad + 8 < yOff || b.y - rad - 8 > yEnd) continue;
    int by = (int)b.y - yOff;
    spr.fillCircle((int)b.x, by, rad + 6, b.haloCol);
    spr.fillCircle((int)b.x, by, rad, b.col);
    spr.fillCircle((int)b.x - rad / 3, by - rad / 3, max(4, rad / 3), b.hiCol);
    spr.fillCircle((int)b.x - rad / 3 - 2, by - rad / 3 - 2, max(2, rad / 6), TFT_WHITE);
  }
}

// =======================================================
// THANH HUD TREN CUNG (4 TAB: KOI | FIRE | LAVA | 60FPS + FPS METER)
// =======================================================
static void drawTopBarOnTft() {
  uint16_t pillBg = rgb565(12, 20, 34);
  uint16_t pillBdr = rgb565(56, 86, 128);

  // Nut do sang: x=8..66, y=6..36
  tft.fillRoundRect(8, 6, 58, 30, 10, pillBg);
  tft.drawRoundRect(8, 6, 58, 30, 10, pillBdr);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(rgb565(255, 210, 72), pillBg);
  tft.drawString(String(kBrightnessPct[gBrightnessIdx]) + "%", 37, 21);

  // O hien thi FPS thuc te: x=72..144, y=6..36
  tft.fillRoundRect(72, 6, 72, 30, 10, pillBg);
  tft.drawRoundRect(72, 6, 72, 30, 10, rgb565(34, 210, 165));
  tft.setTextColor(rgb565(55, 240, 185), pillBg);
  tft.drawString(String(gFps) + " FPS", 108, 21);

  // 4 tab chon canh: x=224..472, y=6..36
  const char *labels[4] = {"KOI", "FIRE", "LAVA", "60FPS"};
  const uint16_t activeCols[4] = {
      rgb565(34, 210, 165), rgb565(255, 130, 38),
      rgb565(205, 85, 255), rgb565(0, 225, 255)};

  tft.fillRoundRect(224, 6, 248, 30, 10, pillBg);
  tft.drawRoundRect(224, 6, 248, 30, 10, pillBdr);
  for (int i = 0; i < 4; i++) {
    int bx = 226 + i * 61;
    if (gScene == i) {
      tft.fillRoundRect(bx, 8, 60, 26, 8, activeCols[i]);
      tft.setTextColor(rgb565(10, 14, 22), activeCols[i]);
    } else {
      tft.setTextColor(rgb565(165, 184, 214), pillBg);
    }
    tft.drawString(labels[i], bx + 30, 21);
  }
}

// Ve khung tinh xung quanh cua so 260x240 cho che do 60FPS (chi ve 1 lan!)
static void drawTurboStaticFrame() {
  gTurboFrameDirty = false;
  tft.fillScreen(rgb565(10, 15, 26));

  // Khung go/da Zen bao quanh ho ca 260x240
  tft.fillRoundRect(TURBO_X - 8, TURBO_Y - 6, TURBO_W + 16, TURBO_H + 12, 14, rgb565(36, 26, 20));
  tft.drawRoundRect(TURBO_X - 8, TURBO_Y - 6, TURBO_W + 16, TURBO_H + 12, 14, rgb565(165, 125, 72));
  tft.drawRect(TURBO_X - 1, TURBO_Y - 1, TURBO_W + 2, TURBO_H + 2, rgb565(30, 110, 130));

  // Hoa tiet trang tri 2 ben canh tinh
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(rgb565(110, 145, 180), rgb565(10, 15, 26));
  tft.drawString("ZEN", 52, 136);
  tft.drawString("KOI", 52, 158);
  tft.drawString("POND", 52, 180);

  tft.drawString("TURBO", 428, 136);
  tft.drawString("DMA", 428, 158);
  tft.setTextColor(rgb565(0, 225, 255), rgb565(10, 15, 26));
  tft.drawString("260x240", 428, 180);

  // Chu thich duoi day
  tft.setTextColor(rgb565(130, 158, 190), rgb565(10, 15, 26));
  tft.drawString("Cham vao ho ca de tha thuc an & gon song", 240, 306);

  drawTopBarOnTft();
}

static void renderFloatingHudFull(TFT_eSprite &spr, int yOff, unsigned long now) {
  if (yOff == 0 || yOff == FULL_STRIP_H) {
    uint16_t pillBg = rgb565(12, 20, 34);
    uint16_t pillBdr = rgb565(56, 86, 128);
    int py = 6 - yOff;

    spr.fillRoundRect(8, py, 58, 30, 10, pillBg);
    spr.drawRoundRect(8, py, 58, 30, 10, pillBdr);
    spr.setTextDatum(MC_DATUM);
    spr.setTextFont(2);
    spr.setTextColor(rgb565(255, 210, 72));
    spr.drawString(String(kBrightnessPct[gBrightnessIdx]) + "%", 37, py + 15);

    spr.fillRoundRect(72, py, 72, 30, 10, pillBg);
    spr.drawRoundRect(72, py, 72, 30, 10, rgb565(34, 210, 165));
    spr.setTextColor(rgb565(55, 240, 185));
    spr.drawString(String(gFps) + " FPS", 108, py + 15);

    const char *labels[4] = {"KOI", "FIRE", "LAVA", "60FPS"};
    const uint16_t activeCols[4] = {
        rgb565(34, 210, 165), rgb565(255, 130, 38),
        rgb565(205, 85, 255), rgb565(0, 225, 255)};

    spr.fillRoundRect(224, py, 248, 30, 10, pillBg);
    spr.drawRoundRect(224, py, 248, 30, 10, pillBdr);
    for (int i = 0; i < 4; i++) {
      int bx = 226 + i * 61;
      if (gScene == i) {
        spr.fillRoundRect(bx, py + 2, 60, 26, 8, activeCols[i]);
        spr.setTextColor(rgb565(10, 14, 22));
      } else {
        spr.setTextColor(rgb565(165, 184, 214));
      }
      spr.drawString(labels[i], bx + 30, py + 15);
    }
  }

  if (now < gToastUntil && !gToastText.isEmpty()) {
    int ty = 278 - yOff;
    if (ty > -30 && ty < FULL_STRIP_H + 4) {
      spr.fillRoundRect(156, ty, 168, 28, 12, rgb565(12, 20, 34));
      spr.drawRoundRect(156, ty, 168, 28, 12, rgb565(0, 225, 255));
      spr.setTextDatum(MC_DATUM);
      spr.setTextFont(2);
      spr.setTextColor(TFT_WHITE);
      spr.drawString(gToastText, 240, ty + 14);
    }
  }
}

// =======================================================
// XU LY CAM UNG XPT2046 NHAY HON (NGUONG 260, PHAN HOI TUC THI)
// =======================================================
static void handleTouch(unsigned long now) {
  static unsigned long lastPollMs = 0;
  static unsigned long lastUiTapMs = 0;
  static unsigned long lastRippleMs = 0;

  if (now - lastPollMs < 15) return;
  lastPollMs = now;

  uint16_t rx = 0, ry = 0;
  if (tft.getTouch(&rx, &ry, 260)) {
    int tx = constrain(SCREEN_W - (int)rx, 0, SCREEN_W - 1);
    int ty = constrain((int)ry, 0, SCREEN_H - 1);

    // Vung thanh HUD tren cung (y <= 44, rong de bam de)
    if (ty <= 44) {
      if (now - lastUiTapMs > 220) {
        if (tx >= 4 && tx <= 72) {
          gBrightnessIdx = (gBrightnessIdx + 1) % 4;
          applyBrightness();
          showToast("BRIGHT " + String(kBrightnessPct[gBrightnessIdx]) + "%");
          if (gScene == SCENE_TURBO) drawTopBarOnTft();
          lastUiTapMs = now;
        } else if (tx >= 220 && tx <= 476) {
          int idx = constrain((tx - 224) / 61, 0, 3);
          if (idx != gScene) {
            bool wasTurbo = (gScene == SCENE_TURBO);
            gScene = idx;
            bool nowTurbo = (gScene == SCENE_TURBO);
            if (wasTurbo != nowTurbo) {
              configureSpritesForScene(gScene);
              initKoiPond(nowTurbo);
            }
            showToast(kSceneNames[gScene]);
          }
          lastUiTapMs = now;
        }
      }
      gTouching = false;
      return;
    }

    gTouching = true;
    gTouchX = (float)tx;
    gTouchY = (float)ty;
    gLastTouchMs = now;

    if (gScene == SCENE_KOI && now - lastRippleMs > 120) {
      spawnRipple(gTouchX, gTouchY, 72.0f);
      spawnPellet(gTouchX, gTouchY, SCREEN_W, SCREEN_H);
      lastRippleMs = now;
    } else if (gScene == SCENE_TURBO && now - lastRippleMs > 120) {
      if (tx >= TURBO_X && tx < TURBO_X + TURBO_W && ty >= TURBO_Y && ty < TURBO_Y + TURBO_H) {
        float lx = (float)(tx - TURBO_X);
        float ly = (float)(ty - TURBO_Y);
        spawnRipple(lx, ly, 56.0f);
        spawnPellet(lx, ly, TURBO_W, TURBO_H);
        lastRippleMs = now;
      }
    }
  } else {
    gTouching = false;
  }
}

// =======================================================
// SETUP & LOOP
// =======================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  randomSeed(esp_random());

  pinMode(BACKLIGHT_PIN, OUTPUT);
  analogWriteFrequency(BACKLIGHT_PIN, 40000);
  applyBrightness();

  tft.begin();
  tft.setRotation(1);
  tft.setSwapBytes(false);
  tft.fillScreen(TFT_BLACK);
  tft.initDMA();

  uint16_t cal[5] = {300, 3600, 300, 3600, 1};
  tft.setTouch(cal);

  initBackgroundLUTs();
  configureSpritesForScene(gScene);
  initKoiPond(false);
  initFireplace();
  initLavaLamp();

  gFpsLastMs = millis();
  showToast("HO CA KOI", 1400);
  Serial.println("ESP32-TFT Koi Pond + 60FPS Turbo Tab READY!");
}

void loop() {
  unsigned long now = millis();
  float t = now * 0.001f;

  // Cap nhat bo dem FPS moi 500ms
  gFrameCounter++;
  if (now - gFpsLastMs >= 500) {
    gFps = (gFrameCounter * 1000) / (int)(now - gFpsLastMs);
    gFrameCounter = 0;
    gFpsLastMs = now;
    if (gScene == SCENE_TURBO && !gTurboFrameDirty) {
      drawTopBarOnTft();
    }
  }

  handleTouch(now);

  if (gScene == SCENE_TURBO) {
    if (gTurboFrameDirty) {
      drawTurboStaticFrame();
    }
    updateKoiPond(t, now, true);

    tft.startWrite();
    for (int s = 0; s < TURBO_STRIP_COUNT; s++) {
      int bufIdx = s & 1;
      int yOff = s * TURBO_STRIP_H;
      renderKoiStrip(strips[bufIdx], yOff, TURBO_STRIP_H, TURBO_W, true);
      tft.dmaWait();
      tft.pushImageDMA(TURBO_X, TURBO_Y + yOff, TURBO_W, TURBO_STRIP_H, stripPtr[bufIdx]);
    }
    tft.dmaWait();
    tft.endWrite();
  } else {
    switch (gScene) {
    case SCENE_KOI:  updateKoiPond(t, now, false); break;
    case SCENE_FIRE: updateFireplace(t); break;
    default:         updateLavaLamp(t); break;
    }

    tft.startWrite();
    for (int s = 0; s < FULL_STRIP_COUNT; s++) {
      int bufIdx = s & 1;
      int yOff = s * FULL_STRIP_H;

      switch (gScene) {
      case SCENE_KOI:  renderKoiStrip(strips[bufIdx], yOff, FULL_STRIP_H, SCREEN_W, false); break;
      case SCENE_FIRE: renderFireplaceStrip(strips[bufIdx], yOff); break;
      default:         renderLavaStrip(strips[bufIdx], yOff); break;
      }
      renderFloatingHudFull(strips[bufIdx], yOff, now);

      tft.dmaWait();
      tft.pushImageDMA(0, yOff, SCREEN_W, FULL_STRIP_H, stripPtr[bufIdx]);
    }
    tft.dmaWait();
    tft.endWrite();
  }
}
