#include "hw_sensor.h"
#include "app_config.h"
#include <Arduino.h>
#include <Wire.h>

static bool sht_found = false;
static uint8_t sht_addr = 0x44;
static SensorData last_data = {25.0f, 60.0f, false};
static uint32_t last_scan_time = 0;

static void try_detect_sensor() {
  for (uint8_t addr : {0x44, 0x45}) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      sht_addr = addr;
      sht_found = true;
      Serial.printf("[SHT3x] Found sensor at 0x%02X\n", sht_addr);
      return;
    }
  }

  // Quét I2C để chẩn đoán nếu không thấy SHT3x
  Serial.println("[SHT3x] Not found at 0x44/0x45. Scanning I2C bus...");
  int found_cnt = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf(" -> [I2C] Detected device at 0x%02X\n", a);
      found_cnt++;
    }
  }
  if (found_cnt == 0) {
    Serial.println(" -> [I2C] No devices found on SDA(21)/SCL(22). Check wiring or power.");
  }
}

void sensor_init() {
  Wire.begin(I2C_SDA, I2C_SCL);
  try_detect_sensor();
}

bool sensor_is_connected() { return sht_found; }

SensorData sensor_read() {
  if (!sht_found) {
    if (millis() - last_scan_time > 3000) {
      last_scan_time = millis();
      try_detect_sensor();
    }
    return last_data;
  }

  Wire.beginTransmission(sht_addr);
  Wire.write(0x24);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) {
    sht_found = false;
    return last_data;
  }

  delay(15);

  Wire.requestFrom(sht_addr, (uint8_t)6);
  if (Wire.available() == 6) {
    uint16_t rawT = (Wire.read() << 8) | Wire.read();
    Wire.read(); // CRC
    uint16_t rawH = (Wire.read() << 8) | Wire.read();
    Wire.read(); // CRC

    last_data.temperature = -45.0f + 175.0f * ((float)rawT / 65535.0f);
    last_data.humidity = 100.0f * ((float)rawH / 65535.0f);
    last_data.valid = true;
  }
  return last_data;
}