#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

#define BACKLIGHT_PIN 27

bool btnState = false;
int sliderVal = 50;
int clickCount = 0;

void drawTestUI() {
  // 1. Nút bấm
  uint16_t btnColor = btnState ? TFT_GREEN : TFT_NAVY;
  tft.fillRoundRect(40, 40, 400, 80, 16, btnColor);
  tft.drawRoundRect(40, 40, 400, 80, 16, TFT_WHITE);

  tft.setTextColor(TFT_WHITE, btnColor);
  tft.setTextSize(2);
  tft.setCursor(70, 70);
  tft.printf("NUT BAM: %s (So lan: %d)", btnState ? "BAT" : "TAT", clickCount);

  // 2. Thanh trượt Slider
  tft.fillRoundRect(40, 180, 400, 40, 8, tft.color565(15, 25, 41));
  tft.drawRoundRect(40, 180, 400, 40, 8, TFT_DARKGREY);

  int fillW = (sliderVal * 392) / 100;
  if (fillW > 4) {
    tft.fillRoundRect(42, 182, fillW, 36, 6, TFT_YELLOW);
  }

  int knobX = 40 + fillW;
  tft.fillCircle(knobX, 200, 14, TFT_WHITE);

  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(40, 240);
  tft.printf("Gia tri Slider: %d%%      ", sliderVal);
}

void setup() {
  Serial.begin(115200);

  tft.begin();
  tft.setRotation(1); // Ngang 480x320

  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, HIGH);

  tft.fillScreen(TFT_BLACK);

  uint16_t calData[5] = {300, 3600, 300, 3600, 1};
  tft.setTouch(calData);

  drawTestUI();
}

void loop() {
  uint16_t raw_x = 0, y = 0;
  bool touched = tft.getTouch(&raw_x, &y);

  if (touched) {
    // ĐẢO NGƯỢC TRỤC X Ở ĐÂY ĐỂ KHẮC PHỤC LỖI TƯƠNG TÁC NGƯỢC
    uint16_t x = 480 - raw_x;

    // 1. Bấm nút
    if (x >= 40 && x <= 440 && y >= 40 && y <= 120) {
      btnState = !btnState;
      clickCount++;
      drawTestUI();
      delay(150);
    }
    // 2. Kéo thanh trượt
    else if (x >= 40 && x <= 440 && y >= 160 && y <= 240) {
      sliderVal = (x - 40) * 100 / 400;
      if (sliderVal < 0)
        sliderVal = 0;
      if (sliderVal > 100)
        sliderVal = 100;
      drawTestUI();
    }
  }
}