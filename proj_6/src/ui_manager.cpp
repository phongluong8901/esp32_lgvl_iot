#include "ui_manager.h"
#include "hw_audio.h"

lv_obj_t *scr_launcher = nullptr;
lv_obj_t *scr_settings = nullptr;
lv_obj_t *scr_smarthome = nullptr;
lv_obj_t *scr_wifi = nullptr;

void go_launcher(lv_event_t *e) {
  play_beep(1600, 30);
  lv_scr_load(scr_launcher);
}

void go_settings(lv_event_t *e) {
  play_beep(2000, 30);
  lv_scr_load(scr_settings);
}

void go_smarthome(lv_event_t *e) {
  play_beep(2000, 30);
  lv_scr_load(scr_smarthome);
}

void go_wifi(lv_event_t *e) {
  play_beep(2000, 30);
  lv_scr_load(scr_wifi);
}

lv_obj_t *make_icon_btn(lv_obj_t *parent, const char *symbol, const char *name,
                        lv_color_t bg, lv_event_cb_t cb, int x, int y) {
  lv_obj_t *cont = lv_obj_create(parent);
  lv_obj_set_size(cont, 100, 110);
  lv_obj_set_pos(cont, x, y);
  lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(cont, 0, 0);
  lv_obj_set_style_pad_all(cont, 0, 0);
  lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *btn = lv_btn_create(cont);
  lv_obj_set_size(btn, 72, 72);
  lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_radius(btn, 18, 0);
  lv_obj_set_style_bg_color(btn, bg, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

  lv_obj_t *sym = lv_label_create(btn);
  lv_label_set_text(sym, symbol);
  lv_obj_set_style_text_font(sym, &lv_font_montserrat_24, 0);
  lv_obj_center(sym);

  lv_obj_t *lbl = lv_label_create(cont);
  lv_label_set_text(lbl, name);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(0xE6EDF3), 0);
  lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, 0);

  return cont;
}

lv_obj_t *make_back_btn(lv_obj_t *parent) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_size(btn, 70, 34);
  lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 8, 6);
  lv_obj_set_style_bg_color(btn, lv_color_hex(0x30363D), 0);
  lv_obj_set_style_radius(btn, 8, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_add_event_cb(btn, go_launcher, LV_EVENT_CLICKED, NULL);

  lv_obj_t *l = lv_label_create(btn);
  lv_label_set_text(l, LV_SYMBOL_LEFT " Back");
  lv_obj_set_style_text_font(l, &lv_font_montserrat_12, 0);
  lv_obj_center(l);
  return btn;
}

void style_dark_card(lv_obj_t *o) {
  lv_obj_set_style_bg_color(o, lv_color_hex(0x161B22), 0);
  lv_obj_set_style_border_color(o, lv_color_hex(0x30363D), 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_radius(o, 14, 0);
  lv_obj_set_style_pad_all(o, 12, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

void ui_init_all() {
  create_launcher();
  create_settings();
  create_smarthome();
  create_wifi();

  lv_scr_load(scr_launcher);
  ui_update_periodic();
}

void ui_update_periodic() {
  update_launcher_status();
  update_smarthome_sensor();
}