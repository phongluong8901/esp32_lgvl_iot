#include "app_config.h"
#include "hw_audio.h"
#include "hw_display.h"
#include "hw_sensor.h"
#include "hw_tts.h"
#include "hw_web.h"
#include "ui_manager.h"
#include <Arduino.h>
#include <lvgl.h>
#include <time.h>
#include <sys/time.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

static uint32_t last_tick = 0;

static void time_init() {
  int hour = 0, min = 0, sec = 0;
  sscanf(__TIME__, "%d:%d:%d", &hour, &min, &sec);

  char m_str[4] = {0};
  int day = 1, year = 2026;
  sscanf(__DATE__, "%3s %d %d", m_str, &day, &year);
  const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  const char *p = strstr(months, m_str);
  int month = p ? (p - months) / 3 : 0;

  struct tm tm_info = {0};
  tm_info.tm_year = year - 1900;
  tm_info.tm_mon = month;
  tm_info.tm_mday = day;
  tm_info.tm_hour = hour;
  tm_info.tm_min = min;
  tm_info.tm_sec = sec;

  // Trừ 7 giờ UTC offset để localtime_r áp dụng GMT+7 ra chính xác giờ biên dịch
  time_t t = mktime(&tm_info) - (7 * 3600);
  struct timeval now = {.tv_sec = t, .tv_usec = 0};
  settimeofday(&now, NULL);

  // Cấu hình múi giờ Việt Nam GMT+7 và máy chủ NTP qua mạng
  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // Vô hiệu hóa bộ ngắt sụt áp khi loa phát âm thanh
  Serial.begin(115200);

  time_init();
  audio_init();
  tts_init();
  sensor_init();
  display_init();
  ui_init_all();

  // Tự động kết nối WiFi Gosu và khởi tạo Web Server
  wifi_auto_connect();
  web_init();

  play_startup_sound();
  Serial.println("System Modular Launcher Ready");
}

void loop() {
  lv_timer_handler();
  web_handle();
  tts_loop();
  delay(2);

  if (millis() - last_tick > 1500) {
    last_tick = millis();
    ui_update_periodic();
  }
}