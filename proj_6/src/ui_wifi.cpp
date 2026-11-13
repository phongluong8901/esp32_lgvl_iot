#include "app_config.h"
#include "hw_audio.h"
#include "ui_manager.h"
#include <Arduino.h>
#include <WiFi.h>


static lv_obj_t *ta_ssid = nullptr;
static lv_obj_t *ta_pass = nullptr;
static lv_obj_t *kb = nullptr;
static lv_obj_t *lbl_wifi_msg = nullptr;

static void back_wifi(lv_event_t *e) {
  play_beep(1600, 30);
  lv_keyboard_set_textarea(kb, NULL);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  lv_scr_load(scr_settings);
}

static void ta_cb(lv_event_t *e) {
  lv_event_code_t c = lv_event_get_code(e);
  lv_obj_t *ta = lv_event_get_target(e);
  if (c == LV_EVENT_FOCUSED) {
    play_beep(1800, 20);
    lv_keyboard_set_textarea(kb, ta);
    lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
  } else if (c == LV_EVENT_DEFOCUSED) {
    lv_keyboard_set_textarea(kb, NULL);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  }
}

static void wifi_connect(lv_event_t *e) {
  play_beep(2000, 40);
  const char *ssid = lv_textarea_get_text(ta_ssid);
  const char *pass = lv_textarea_get_text(ta_pass);
  if (!ssid || strlen(ssid) == 0) {
    lv_label_set_text(lbl_wifi_msg, "Nhap SSID!");
    return;
  }
  lv_label_set_text(lbl_wifi_msg, "Connecting...");
  lv_obj_set_style_text_color(lbl_wifi_msg, lv_color_hex(0x58A6FF), 0);
  lv_refr_now(NULL);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  int t = 20;
  while (WiFi.status() != WL_CONNECTED && t--) {
    delay(500);
    lv_timer_handler();
  }
  if (WiFi.status() == WL_CONNECTED) {
    configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
    play_beep(2500, 80);
    lv_label_set_text_fmt(lbl_wifi_msg, "OK %s",
                          WiFi.localIP().toString().c_str());
    lv_obj_set_style_text_color(lbl_wifi_msg, lv_color_hex(0x3FB950), 0);
  } else {
    play_beep(900, 120);
    lv_label_set_text(lbl_wifi_msg, "Failed!");
    lv_obj_set_style_text_color(lbl_wifi_msg, lv_color_hex(0xF85149), 0);
  }
}

void create_wifi() {
  scr_wifi = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr_wifi, lv_color_hex(0x0D1117), 0);

  lv_obj_t *back = lv_btn_create(scr_wifi);
  lv_obj_set_size(back, 70, 34);
  lv_obj_align(back, LV_ALIGN_TOP_LEFT, 8, 6);
  lv_obj_set_style_bg_color(back, lv_color_hex(0x30363D), 0);
  lv_obj_set_style_radius(back, 8, 0);
  lv_obj_add_event_cb(back, back_wifi, LV_EVENT_CLICKED, NULL);
  lv_obj_t *bl = lv_label_create(back);
  lv_label_set_text(bl, LV_SYMBOL_LEFT " Back");
  lv_obj_set_style_text_font(bl, &lv_font_montserrat_12, 0);
  lv_obj_center(bl);

  lv_obj_t *title = lv_label_create(scr_wifi);
  lv_label_set_text(title, LV_SYMBOL_WIFI "  WiFi");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

  lv_obj_t *l1 = lv_label_create(scr_wifi);
  lv_label_set_text(l1, "SSID");
  lv_obj_set_style_text_font(l1, &lv_font_montserrat_12, 0);
  lv_obj_align(l1, LV_ALIGN_TOP_LEFT, 30, 55);

  ta_ssid = lv_textarea_create(scr_wifi);
  lv_obj_set_size(ta_ssid, 320, 38);
  lv_obj_align(ta_ssid, LV_ALIGN_TOP_LEFT, 90, 48);
  lv_textarea_set_one_line(ta_ssid, true);
  lv_textarea_set_max_length(ta_ssid, 32);
  lv_textarea_set_placeholder_text(ta_ssid, "WiFi name");
  lv_textarea_set_text(ta_ssid, "Gosu");
  lv_obj_add_event_cb(ta_ssid, ta_cb, LV_EVENT_ALL, NULL);

  lv_obj_t *l2 = lv_label_create(scr_wifi);
  lv_label_set_text(l2, "Pass");
  lv_obj_set_style_text_font(l2, &lv_font_montserrat_12, 0);
  lv_obj_align(l2, LV_ALIGN_TOP_LEFT, 30, 105);

  ta_pass = lv_textarea_create(scr_wifi);
  lv_obj_set_size(ta_pass, 320, 38);
  lv_obj_align(ta_pass, LV_ALIGN_TOP_LEFT, 90, 98);
  lv_textarea_set_one_line(ta_pass, true);
  lv_textarea_set_password_mode(ta_pass, true);
  lv_textarea_set_max_length(ta_pass, 64);
  lv_textarea_set_placeholder_text(ta_pass, "Password");
  lv_textarea_set_text(ta_pass, "123456789");
  lv_obj_add_event_cb(ta_pass, ta_cb, LV_EVENT_ALL, NULL);

  lv_obj_t *btn = lv_btn_create(scr_wifi);
  lv_obj_set_size(btn, 160, 40);
  lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 155);
  lv_obj_set_style_bg_color(btn, lv_color_hex(0x238636), 0);
  lv_obj_set_style_radius(btn, 10, 0);
  lv_obj_add_event_cb(btn, wifi_connect, LV_EVENT_CLICKED, NULL);
  lv_obj_t *bt = lv_label_create(btn);
  lv_label_set_text(bt, "Connect");
  lv_obj_center(bt);

  lbl_wifi_msg = lv_label_create(scr_wifi);
  lv_label_set_text(lbl_wifi_msg, "");
  lv_obj_set_style_text_font(lbl_wifi_msg, &lv_font_montserrat_14, 0);
  lv_obj_align(lbl_wifi_msg, LV_ALIGN_TOP_MID, 0, 210);

  kb = lv_keyboard_create(scr_wifi);
  lv_obj_set_size(kb, SCREEN_W, 130);
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
}

void wifi_auto_connect() {
  WiFi.mode(WIFI_STA);
  WiFi.begin("Gosu", "123456789");
  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
  Serial.println("[WiFi] Connecting to Gosu in background...");
}