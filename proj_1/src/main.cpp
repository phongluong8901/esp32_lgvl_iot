#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32 3.5 inch khoi dong thanh cong!");

  // 1. Khởi tạo màn hình
  tft.begin();
  tft.setRotation(1); // Xoay ngang màn hình (Landscape)

  // 2. Bật đèn nền tối đa qua chân GPIO 27
  pinMode(27, OUTPUT);
  digitalWrite(27, HIGH);

  // 3. Vẽ giao diện test
  tft.fillScreen(TFT_BLACK);

  // Thanh tiêu đề trên cùng
  tft.fillRect(0, 0, 480, 50, TFT_NAVY);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextSize(2);
  tft.setCursor(20, 15);
  tft.print("ESP32 3.5 inch - Hardware Ready");

  // Nút bấm giả lập ở giữa
  tft.fillRoundRect(140, 180, 200, 70, 10, TFT_DARKGREEN);
  tft.drawRoundRect(140, 180, 200, 70, 10, TFT_WHITE);

  tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
  tft.setTextSize(2);
  tft.setCursor(175, 205);
  tft.print("CHAY NGON!");
}

void loop() {
  // Đọc cảm ứng và in tọa độ ra Serial Monitor khi chạm vào màn hình
  uint16_t x = 0, y = 0;
  if (tft.getTouch(&x, &y)) {
    Serial.printf("Toa do cham -> X: %d, Y: %d\n", x, y);

    // Vẽ chấm đỏ tại điểm chạm
    tft.fillCircle(x, y, 3, TFT_RED);

    delay(100); // Chống dội phím
  }
}