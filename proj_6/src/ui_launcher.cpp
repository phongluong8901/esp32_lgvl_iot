#include "app_config.h"
#include "ui_manager.h"
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>


static lv_obj_t *lbl_status_wifi = nullptr;
static lv_obj_t *lbl_status_time = nullptr;

void create_launcher() {
  scr_launcher = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr_launcher, lv_color_hex(0x0D1117), 0);

  lv_obj_t *bar = lv_obj_create(scr_launcher);
  lv_obj_set_size(bar, SCREEN_W, 32);
  lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_bg_color(bar, lv_color_hex(0x010409), 0);
  lv_obj_set_style_border_width(bar, 0, 0);
  lv_obj_set_style_radius(bar, 0, 0);
  lv_obj_set_style_pad_hor(bar, 12, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

  lbl_status_wifi = lv_label_create(bar);
  lv_label_set_text(lbl_status_wifi, LV_SYMBOL_WIFI " Off");
  lv_obj_set_style_text_font(lbl_status_wifi, &lv_font_montserrat_12, 0);
  lv_obj_align(lbl_status_wifi, LV_ALIGN_LEFT_MID, 0, 0);

  lbl_status_time = lv_label_create(bar);
  lv_label_set_text(lbl_status_time, "00:00");
  lv_obj_set_style_text_font(lbl_status_time, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lbl_status_time, lv_color_hex(0x58A6FF), 0);
  lv_obj_align(lbl_status_time, LV_ALIGN_RIGHT_MID, 0, 0);

  lv_obj_t *title = lv_label_create(scr_launcher);
  lv_label_set_text(title, "My Apps");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(0xF0F6FC), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 42);

  // Row 1
  make_icon_btn(scr_launcher, LV_SYMBOL_HOME, "SmartHome",
                lv_color_hex(0x238636), go_smarthome, 30, 80);
  make_icon_btn(scr_launcher, LV_SYMBOL_SETTINGS, "Settings",
                lv_color_hex(0x1F6FEB), go_settings, 140, 80);
  make_icon_btn(scr_launcher, LV_SYMBOL_WIFI, "WiFi", lv_color_hex(0x8957E5),
                go_wifi, 250, 80);
  make_icon_btn(scr_launcher, LV_SYMBOL_CHARGE, "Battery",
                lv_color_hex(0xD29922), go_launcher, 360, 80);

  // Row 2
  make_icon_btn(scr_launcher, LV_SYMBOL_IMAGE, "Gallery",
                lv_color_hex(0xDA3633), go_launcher, 30, 200);
  make_icon_btn(scr_launcher, LV_SYMBOL_AUDIO, "Music", lv_color_hex(0xA371F7),
                go_launcher, 140, 200);
  make_icon_btn(scr_launcher, LV_SYMBOL_GPS, "Map", lv_color_hex(0x39D353),
                go_launcher, 250, 200);
  make_icon_btn(scr_launcher, LV_SYMBOL_DIRECTORY, "Files",
                lv_color_hex(0x58A6FF), go_launcher, 360, 200);
}

void update_launcher_status() {
  if (!lbl_status_time || !lbl_status_wifi)
    return;

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  lv_label_set_text_fmt(lbl_status_time, "%02d:%02d", timeinfo.tm_hour,
                        timeinfo.tm_min);

  static wl_status_t last_wifi_status = WL_DISCONNECTED;
  wl_status_t cur_status = WiFi.status();
  if (cur_status != last_wifi_status) {
    last_wifi_status = cur_status;
    if (cur_status == WL_CONNECTED) {
      Serial.printf("\n[WiFi] Connected successfully! IP: %s\n",
                    WiFi.localIP().toString().c_str());
    } else {
      Serial.println("[WiFi] Disconnected or still connecting...");
    }
  }

  if (cur_status == WL_CONNECTED) {
    lv_label_set_text_fmt(lbl_status_wifi, LV_SYMBOL_WIFI " %s  |  Web: %s",
                          WiFi.SSID().c_str(),
                          WiFi.localIP().toString().c_str());
    lv_obj_set_style_text_color(lbl_status_wifi, lv_color_hex(0x3FB950), 0);
  } else {
    lv_label_set_text(lbl_status_wifi, LV_SYMBOL_WIFI " Off");
    lv_obj_set_style_text_color(lbl_status_wifi, lv_color_hex(0xF85149), 0);
  }
}