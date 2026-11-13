#include "hw_audio.h"
#include "hw_display.h"
#include "hw_sensor.h"
#include "ui_manager.h"
#include <Arduino.h>


static void brightness_cb(lv_event_t *e) {
  static uint32_t last_beep = 0;
  int v = lv_slider_get_value(lv_event_get_target(e));
  display_set_backlight(v);
  if (millis() - last_beep > 60) {
    play_beep(800 + v * 12, 8, 70);
    last_beep = millis();
  }
}

static void volume_cb(lv_event_t *e) {
  static uint32_t last_beep = 0;
  int v = lv_slider_get_value(lv_event_get_target(e));
  audio_set_volume(v);
  if (millis() - last_beep > 80) {
    play_beep(1500, 15);
    last_beep = millis();
  }
}

void create_settings() {
  scr_settings = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr_settings, lv_color_hex(0x0D1117), 0);

  make_back_btn(scr_settings);

  lv_obj_t *title = lv_label_create(scr_settings);
  lv_label_set_text(title, "Settings");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

  lv_obj_t *card = lv_obj_create(scr_settings);
  lv_obj_set_size(card, 440, 248);
  lv_obj_align(card, LV_ALIGN_TOP_MID, 0, 48);
  style_dark_card(card);

  // Row 1 - WiFi
  lv_obj_t *row1 = lv_obj_create(card);
  lv_obj_set_size(row1, 410, 46);
  lv_obj_align(row1, LV_ALIGN_TOP_MID, 0, 4);
  lv_obj_set_style_bg_color(row1, lv_color_hex(0x21262D), 0);
  lv_obj_set_style_radius(row1, 10, 0);
  lv_obj_set_style_border_width(row1, 0, 0);
  lv_obj_clear_flag(row1, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(row1, go_wifi, LV_EVENT_CLICKED, NULL);

  lv_obj_t *i1 = lv_label_create(row1);
  lv_label_set_text(i1, LV_SYMBOL_WIFI "   WiFi Setup");
  lv_obj_set_style_text_font(i1, &lv_font_montserrat_16, 0);
  lv_obj_align(i1, LV_ALIGN_LEFT_MID, 15, 0);

  lv_obj_t *a1 = lv_label_create(row1);
  lv_label_set_text(a1, LV_SYMBOL_RIGHT);
  lv_obj_align(a1, LV_ALIGN_RIGHT_MID, -10, 0);

  // Row 2 - Brightness
  lv_obj_t *row2 = lv_obj_create(card);
  lv_obj_set_size(row2, 410, 56);
  lv_obj_align(row2, LV_ALIGN_TOP_MID, 0, 56);
  lv_obj_set_style_bg_color(row2, lv_color_hex(0x21262D), 0);
  lv_obj_set_style_radius(row2, 10, 0);
  lv_obj_set_style_border_width(row2, 0, 0);
  lv_obj_clear_flag(row2, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *i2 = lv_label_create(row2);
  lv_label_set_text(i2, LV_SYMBOL_EYE_OPEN "   Brightness");
  lv_obj_set_style_text_font(i2, &lv_font_montserrat_14, 0);
  lv_obj_align(i2, LV_ALIGN_TOP_LEFT, 15, 4);

  lv_obj_t *sl = lv_slider_create(row2);
  lv_obj_set_size(sl, 370, 10);
  lv_obj_align(sl, LV_ALIGN_BOTTOM_MID, 0, -8);
  lv_slider_set_range(sl, 10, 100);
  lv_slider_set_value(sl, 85, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sl, lv_color_hex(0x30363D), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sl, lv_color_hex(0x58A6FF), LV_PART_INDICATOR);
  lv_obj_add_event_cb(sl, brightness_cb, LV_EVENT_VALUE_CHANGED, NULL);

  // Row 3 - Speaker Volume
  lv_obj_t *row_vol = lv_obj_create(card);
  lv_obj_set_size(row_vol, 410, 56);
  lv_obj_align(row_vol, LV_ALIGN_TOP_MID, 0, 118);
  lv_obj_set_style_bg_color(row_vol, lv_color_hex(0x21262D), 0);
  lv_obj_set_style_radius(row_vol, 10, 0);
  lv_obj_set_style_border_width(row_vol, 0, 0);
  lv_obj_clear_flag(row_vol, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *iv = lv_label_create(row_vol);
  lv_label_set_text(iv, LV_SYMBOL_VOLUME_MAX "   Speaker Volume");
  lv_obj_set_style_text_font(iv, &lv_font_montserrat_14, 0);
  lv_obj_align(iv, LV_ALIGN_TOP_LEFT, 15, 4);

  lv_obj_t *sl_vol = lv_slider_create(row_vol);
  lv_obj_set_size(sl_vol, 370, 10);
  lv_obj_align(sl_vol, LV_ALIGN_BOTTOM_MID, 0, -8);
  lv_slider_set_range(sl_vol, 0, 100);
  lv_slider_set_value(sl_vol, audio_get_volume(), LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sl_vol, lv_color_hex(0x30363D), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sl_vol, lv_color_hex(0x3FB950), LV_PART_INDICATOR);
  lv_obj_add_event_cb(sl_vol, volume_cb, LV_EVENT_VALUE_CHANGED, NULL);

  // Row 4 - About / Info
  lv_obj_t *row3 = lv_obj_create(card);
  lv_obj_set_size(row3, 410, 44);
  lv_obj_align(row3, LV_ALIGN_TOP_MID, 0, 180);
  lv_obj_set_style_bg_color(row3, lv_color_hex(0x21262D), 0);
  lv_obj_set_style_radius(row3, 10, 0);
  lv_obj_set_style_border_width(row3, 0, 0);
  lv_obj_clear_flag(row3, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *i3 = lv_label_create(row3);
  lv_label_set_text_fmt(i3, LV_SYMBOL_SETTINGS "  %s %luMHz | SHT3x: %s",
                        ESP.getChipModel(), (unsigned long)ESP.getCpuFreqMHz(),
                        sensor_is_connected() ? "OK" : "N/A");
  lv_obj_set_style_text_font(i3, &lv_font_montserrat_12, 0);
  lv_obj_align(i3, LV_ALIGN_LEFT_MID, 15, 0);
}