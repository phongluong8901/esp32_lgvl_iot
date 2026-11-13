#include "hw_audio.h"
#include "hw_sensor.h"
#include "hw_tts.h"
#include "ui_manager.h"
#include <Arduino.h>


static lv_obj_t *sw_light1 = nullptr;
static lv_obj_t *sw_light2 = nullptr;
static lv_obj_t *sw_fan = nullptr;
static lv_obj_t *sw_ac = nullptr;
static lv_obj_t *lbl_temp = nullptr;
static lv_obj_t *lbl_hum = nullptr;
static lv_obj_t *arc_temp = nullptr;

static void light_event(lv_event_t *e) {
  lv_obj_t *sw = lv_event_get_target(e);
  if (lv_obj_has_state(sw, LV_STATE_CHECKED)) {
    play_beep(2300, 40);
  } else {
    play_beep(1200, 40);
  }
}

static void speak_temp_cb(lv_event_t *e) {
  SensorData d = sensor_read();
  tts_speak_temperature(d.temperature);
}

void create_smarthome() {
  scr_smarthome = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr_smarthome, lv_color_hex(0x0D1117), 0);

  make_back_btn(scr_smarthome);

  lv_obj_t *title = lv_label_create(scr_smarthome);
  lv_label_set_text(title, "Smart Home");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

  // SHT3x Sensor Card
  lv_obj_t *card_t = lv_obj_create(scr_smarthome);
  lv_obj_set_size(card_t, 155, 232);
  lv_obj_align(card_t, LV_ALIGN_TOP_LEFT, 15, 55);
  style_dark_card(card_t);

  lv_obj_t *tl = lv_label_create(card_t);
  lv_label_set_text(tl, "SHT3x Sensor");
  lv_obj_set_style_text_font(tl, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(tl, lv_color_hex(0x8B949E), 0);
  lv_obj_align(tl, LV_ALIGN_TOP_MID, 0, 0);

  arc_temp = lv_arc_create(card_t);
  lv_obj_set_size(arc_temp, 100, 100);
  lv_obj_align(arc_temp, LV_ALIGN_TOP_MID, 0, 26);
  lv_arc_set_rotation(arc_temp, 135);
  lv_arc_set_bg_angles(arc_temp, 0, 270);
  lv_arc_set_range(arc_temp, 10, 45);
  lv_arc_set_value(arc_temp, 25);
  lv_obj_remove_style(arc_temp, NULL, LV_PART_KNOB);
  lv_obj_clear_flag(arc_temp, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc_temp, 10, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc_temp, 10, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc_temp, lv_color_hex(0x30363D), LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc_temp, lv_color_hex(0xF78166),
                             LV_PART_INDICATOR);

  lbl_temp = lv_label_create(card_t);
  lv_label_set_text(lbl_temp, "25.0°C");
  lv_obj_set_style_text_font(lbl_temp, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_color(lbl_temp, lv_color_hex(0xF78166), 0);
  lv_obj_align(lbl_temp, LV_ALIGN_TOP_MID, -18, 136);

  lv_obj_t *btn_spk = lv_btn_create(card_t);
  lv_obj_set_size(btn_spk, 30, 30);
  lv_obj_align(btn_spk, LV_ALIGN_TOP_MID, 44, 131);
  lv_obj_set_style_radius(btn_spk, 15, 0);
  lv_obj_set_style_bg_color(btn_spk, lv_color_hex(0x21262D), 0);
  lv_obj_set_style_border_color(btn_spk, lv_color_hex(0x58A6FF), 0);
  lv_obj_set_style_border_width(btn_spk, 1, 0);
  lv_obj_set_style_shadow_width(btn_spk, 0, 0);
  lv_obj_add_event_cb(btn_spk, speak_temp_cb, LV_EVENT_CLICKED, NULL);

  lv_obj_t *spk_lbl = lv_label_create(btn_spk);
  lv_label_set_text(spk_lbl, LV_SYMBOL_VOLUME_MAX);
  lv_obj_set_style_text_font(spk_lbl, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(spk_lbl, lv_color_hex(0x58A6FF), 0);
  lv_obj_center(spk_lbl);

  lbl_hum = lv_label_create(card_t);
  lv_label_set_text(lbl_hum, "Hum: 60.0%");
  lv_obj_set_style_text_font(lbl_hum, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lbl_hum, lv_color_hex(0x58A6FF), 0);
  lv_obj_align(lbl_hum, LV_ALIGN_BOTTOM_MID, 0, -4);

  auto make_device = [](lv_obj_t *parent, const char *name, const char *sym,
                        lv_color_t col, int y, lv_obj_t **sw_out) {
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, 280, 52);
    lv_obj_align(row, LV_ALIGN_TOP_RIGHT, -15, y);
    lv_obj_set_style_bg_color(row, lv_color_hex(0x161B22), 0);
    lv_obj_set_style_border_color(row, lv_color_hex(0x30363D), 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_set_style_pad_hor(row, 14, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *icon = lv_label_create(row);
    lv_label_set_text(icon, sym);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(icon, col, 0);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *n = lv_label_create(row);
    lv_label_set_text(n, name);
    lv_obj_set_style_text_font(n, &lv_font_montserrat_14, 0);
    lv_obj_align(n, LV_ALIGN_LEFT_MID, 36, 0);

    *sw_out = lv_switch_create(row);
    lv_obj_align(*sw_out, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_event_cb(*sw_out, light_event, LV_EVENT_VALUE_CHANGED, NULL);
  };

  make_device(scr_smarthome, "Living Light", LV_SYMBOL_EYE_OPEN,
              lv_color_hex(0xF2CC60), 55, &sw_light1);
  make_device(scr_smarthome, "Bedroom Light", LV_SYMBOL_EYE_OPEN,
              lv_color_hex(0x58A6FF), 115, &sw_light2);
  make_device(scr_smarthome, "Ceiling Fan", LV_SYMBOL_REFRESH,
              lv_color_hex(0x3FB950), 175, &sw_fan);
  make_device(scr_smarthome, "Air Cond", LV_SYMBOL_HOME, lv_color_hex(0xA371F7),
              235, &sw_ac);
}

void update_smarthome_sensor() {
  SensorData d = sensor_read();
  if (lbl_temp && lbl_hum) {
    char buf_t[16], buf_h[20];
    snprintf(buf_t, sizeof(buf_t), "%.1f°C", d.temperature);
    snprintf(buf_h, sizeof(buf_h), "Hum: %.1f%%", d.humidity);

    lv_label_set_text(lbl_temp, buf_t);
    lv_label_set_text(lbl_hum, buf_h);

    if (arc_temp) {
      int t_val = constrain((int)round(d.temperature), 10, 45);
      lv_arc_set_value(arc_temp, t_val);
    }
  }
}

bool smarthome_get_state(int dev) {
  lv_obj_t *sw = nullptr;
  if (dev == 0) sw = sw_light1;
  else if (dev == 1) sw = sw_light2;
  else if (dev == 2) sw = sw_fan;
  else if (dev == 3) sw = sw_ac;
  if (!sw) return false;
  return lv_obj_has_state(sw, LV_STATE_CHECKED);
}

void smarthome_set_state(int dev, bool state) {
  lv_obj_t *sw = nullptr;
  if (dev == 0) sw = sw_light1;
  else if (dev == 1) sw = sw_light2;
  else if (dev == 2) sw = sw_fan;
  else if (dev == 3) sw = sw_ac;
  if (!sw) return;

  bool cur = lv_obj_has_state(sw, LV_STATE_CHECKED);
  if (cur != state) {
    if (state) {
      lv_obj_add_state(sw, LV_STATE_CHECKED);
      play_beep(2300, 40);
    } else {
      lv_obj_clear_state(sw, LV_STATE_CHECKED);
      play_beep(1200, 40);
    }
  }
}