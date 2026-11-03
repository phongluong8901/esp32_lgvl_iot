#include <Arduino.h>
#include <TFT_eSPI.h>
#include <lvgl.h>

TFT_eSPI tft = TFT_eSPI();

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[480 * 30];

// Callback xuất hình ảnh ra màn hình
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area,
                   lv_color_t *color_p) {
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);

  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors((uint16_t *)&color_p->full, w * h, true);
  tft.endWrite();

  lv_disp_flush_ready(disp);
}

// Callback đọc cảm ứng
void my_touch_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
  uint16_t touchX = 0, touchY = 0;
  bool touched = tft.getTouch(&touchX, &touchY);

  if (touched) {
    data->point.x = touchX;
    data->point.y = touchY;
    data->state = LV_INDEV_STATE_PR;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

// Hàm hỗ trợ xóa padding và tắt thanh cuộn mặc định của LVGL
void reset_container_style(lv_obj_t *obj) {
  lv_obj_set_style_pad_all(obj, 0, 0);
  lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

// Hàm dựng giao diện khớp 100% với file YAML
void build_yaml_ui() {
  lv_obj_t *canvas_2 = lv_scr_act();
  lv_obj_set_style_bg_color(canvas_2, lv_color_hex(0x111827), 0);
  reset_container_style(canvas_2);

  // Khung màn hình chính: grid_screen
  lv_obj_t *grid_screen = lv_obj_create(canvas_2);
  lv_obj_set_pos(grid_screen, 0, 0);
  lv_obj_set_size(grid_screen, 480, 320);
  lv_obj_set_style_bg_color(grid_screen, lv_color_hex(0x08142D), 0);
  lv_obj_set_style_bg_opa(grid_screen, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(grid_screen, 0, 0);
  lv_obj_set_style_radius(grid_screen, 0, 0);
  reset_container_style(grid_screen);

  // ==========================================
  // 1. HEADER BAR (hdr_shb_bar)
  // ==========================================
  lv_obj_t *hdr_shb_bar = lv_obj_create(grid_screen);
  lv_obj_set_pos(hdr_shb_bar, 4, 4);
  lv_obj_set_size(hdr_shb_bar, 472, 36);
  lv_obj_set_style_bg_color(hdr_shb_bar, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(hdr_shb_bar, LV_OPA_90, 0);
  lv_obj_set_style_border_width(hdr_shb_bar, 0, 0);
  lv_obj_set_style_radius(hdr_shb_bar, 0, 0);
  reset_container_style(hdr_shb_bar);

  lv_obj_t *hdr_shb_title = lv_label_create(hdr_shb_bar);
  lv_obj_set_pos(hdr_shb_title, 14, 8);
  lv_obj_set_size(hdr_shb_title, 352, 20);
  lv_label_set_text(hdr_shb_title, "Component Gallery");
  lv_obj_set_style_text_color(hdr_shb_title, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(hdr_shb_title, &lv_font_montserrat_16, 0);

  lv_obj_t *hdr_shb_wifi = lv_label_create(hdr_shb_bar);
  lv_obj_set_pos(hdr_shb_wifi, 414, 10);
  lv_obj_set_size(hdr_shb_wifi, 20, 20);
  lv_label_set_text(hdr_shb_wifi, LV_SYMBOL_WIFI); // \uF1EB
  lv_obj_set_style_text_color(hdr_shb_wifi, lv_color_hex(0x10B981), 0);
  lv_obj_set_style_text_font(hdr_shb_wifi, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(hdr_shb_wifi, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *hdr_shb_batt = lv_label_create(hdr_shb_bar);
  lv_obj_set_pos(hdr_shb_batt, 438, 10);
  lv_obj_set_size(hdr_shb_batt, 20, 20);
  lv_label_set_text(hdr_shb_batt, LV_SYMBOL_BATTERY_3); // \uF241
  lv_obj_set_style_text_color(hdr_shb_batt, lv_color_hex(0x10B981), 0);
  lv_obj_set_style_text_font(hdr_shb_batt, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(hdr_shb_batt, LV_TEXT_ALIGN_CENTER, 0);

  // ==========================================
  // 2. MINI SENSOR CARD 1 - Nhiệt độ (ms1_ms_card)
  // ==========================================
  lv_obj_t *ms1_ms_card = lv_obj_create(grid_screen);
  lv_obj_set_pos(ms1_ms_card, 4, 44);
  lv_obj_set_size(ms1_ms_card, 234, 36);
  lv_obj_set_style_bg_color(ms1_ms_card, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(ms1_ms_card, 242, 0);
  lv_obj_set_style_border_width(ms1_ms_card, 1, 0);
  lv_obj_set_style_border_color(ms1_ms_card, lv_color_hex(0x162038), 0);
  lv_obj_set_style_border_opa(ms1_ms_card, 51, 0);
  lv_obj_set_style_radius(ms1_ms_card, 16, 0);
  reset_container_style(ms1_ms_card);

  lv_obj_t *ms1_ms_icon = lv_label_create(ms1_ms_card);
  lv_obj_set_pos(ms1_ms_icon, 10, 9);
  lv_obj_set_size(ms1_ms_icon, 18, 18);
  lv_label_set_text(ms1_ms_icon, LV_SYMBOL_CHARGE); // \uF0E7
  lv_obj_set_style_text_color(ms1_ms_icon, lv_color_hex(0xF59E0B), 0);
  lv_obj_set_style_text_font(ms1_ms_icon, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(ms1_ms_icon, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *ms1_ms_value = lv_label_create(ms1_ms_card);
  lv_obj_set_pos(ms1_ms_value, 34, 7);
  lv_obj_set_size(ms1_ms_value, 154, 22);
  lv_label_set_text(ms1_ms_value, "23.5");
  lv_obj_set_style_text_color(ms1_ms_value, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(ms1_ms_value, &lv_font_montserrat_18, 0);

  lv_obj_t *ms1_ms_unit = lv_label_create(ms1_ms_card);
  lv_obj_set_pos(ms1_ms_unit, 193, 11);
  lv_obj_set_size(ms1_ms_unit, 32, 14);
  lv_label_set_text(ms1_ms_unit, "°C");
  lv_obj_set_style_text_color(ms1_ms_unit, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(ms1_ms_unit, &lv_font_montserrat_10, 0);

  // ==========================================
  // 3. MINI SENSOR CARD 2 - Độ ẩm (ms2_ms_card)
  // ==========================================
  lv_obj_t *ms2_ms_card = lv_obj_create(grid_screen);
  lv_obj_set_pos(ms2_ms_card, 242, 44);
  lv_obj_set_size(ms2_ms_card, 234, 36);
  lv_obj_set_style_bg_color(ms2_ms_card, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(ms2_ms_card, 242, 0);
  lv_obj_set_style_border_width(ms2_ms_card, 1, 0);
  lv_obj_set_style_border_color(ms2_ms_card, lv_color_hex(0x162038), 0);
  lv_obj_set_style_border_opa(ms2_ms_card, 51, 0);
  lv_obj_set_style_radius(ms2_ms_card, 16, 0);
  reset_container_style(ms2_ms_card);

  lv_obj_t *ms2_ms_icon = lv_label_create(ms2_ms_card);
  lv_obj_set_pos(ms2_ms_icon, 10, 9);
  lv_obj_set_size(ms2_ms_icon, 18, 18);
  lv_label_set_text(ms2_ms_icon, LV_SYMBOL_TINT); // \uF043
  lv_obj_set_style_text_color(ms2_ms_icon, lv_color_hex(0x06B6D4), 0);
  lv_obj_set_style_text_font(ms2_ms_icon, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(ms2_ms_icon, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *ms2_ms_value = lv_label_create(ms2_ms_card);
  lv_obj_set_pos(ms2_ms_value, 34, 7);
  lv_obj_set_size(ms2_ms_value, 154, 22);
  lv_label_set_text(ms2_ms_value, "58");
  lv_obj_set_style_text_color(ms2_ms_value, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(ms2_ms_value, &lv_font_montserrat_18, 0);

  lv_obj_t *ms2_ms_unit = lv_label_create(ms2_ms_card);
  lv_obj_set_pos(ms2_ms_unit, 193, 11);
  lv_obj_set_size(ms2_ms_unit, 32, 14);
  lv_label_set_text(ms2_ms_unit, "%");
  lv_obj_set_style_text_color(ms2_ms_unit, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(ms2_ms_unit, &lv_font_montserrat_10, 0);

  // ==========================================
  // 4. INFO CARD 1 - Battery (ic1_ic_card)
  // ==========================================
  lv_obj_t *ic1_ic_card = lv_obj_create(grid_screen);
  lv_obj_set_pos(ic1_ic_card, 4, 84);
  lv_obj_set_size(ic1_ic_card, 234, 84);
  lv_obj_set_style_bg_color(ic1_ic_card, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(ic1_ic_card, 242, 0);
  lv_obj_set_style_border_width(ic1_ic_card, 1, 0);
  lv_obj_set_style_border_color(ic1_ic_card, lv_color_hex(0x162038), 0);
  lv_obj_set_style_border_opa(ic1_ic_card, 51, 0);
  lv_obj_set_style_radius(ic1_ic_card, 16, 0);
  reset_container_style(ic1_ic_card);

  lv_obj_t *ic1_ic_icon = lv_label_create(ic1_ic_card);
  lv_obj_set_pos(ic1_ic_icon, 14, 12);
  lv_obj_set_size(ic1_ic_icon, 22, 22);
  lv_label_set_text(ic1_ic_icon, LV_SYMBOL_BATTERY_3);
  lv_obj_set_style_text_color(ic1_ic_icon, lv_color_hex(0x10B981), 0);
  lv_obj_set_style_text_font(ic1_ic_icon, &lv_font_montserrat_18, 0);

  lv_obj_t *ic1_ic_label = lv_label_create(ic1_ic_card);
  lv_obj_set_pos(ic1_ic_label, 42, 13);
  lv_obj_set_size(ic1_ic_label, 180, 12);
  lv_label_set_text(ic1_ic_label, "Battery");
  lv_obj_set_style_text_color(ic1_ic_label, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(ic1_ic_label, &lv_font_montserrat_8, 0);
  lv_obj_set_style_text_align(ic1_ic_label, LV_TEXT_ALIGN_RIGHT, 0);

  lv_obj_t *ic1_ic_value = lv_label_create(ic1_ic_card);
  lv_obj_set_pos(ic1_ic_value, 12, 34);
  lv_obj_set_size(ic1_ic_value, 165, 28);
  lv_label_set_text(ic1_ic_value, "87");
  lv_obj_set_style_text_color(ic1_ic_value, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(ic1_ic_value, &lv_font_montserrat_24, 0);

  lv_obj_t *ic1_ic_unit = lv_label_create(ic1_ic_card);
  lv_obj_set_pos(ic1_ic_unit, 182, 47);
  lv_obj_set_size(ic1_ic_unit, 40, 18);
  lv_label_set_text(ic1_ic_unit, "%");
  lv_obj_set_style_text_color(ic1_ic_unit, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(ic1_ic_unit, &lv_font_montserrat_14, 0);

  static lv_point_t line1_pts[] = {{0, 0}, {210, 0}};
  lv_obj_t *ic1_ic_accent = lv_line_create(ic1_ic_card);
  lv_line_set_points(ic1_ic_accent, line1_pts, 2);
  lv_obj_set_pos(ic1_ic_accent, 12, 70);
  lv_obj_set_style_line_width(ic1_ic_accent, 2, 0);
  lv_obj_set_style_line_color(ic1_ic_accent, lv_color_hex(0x10B981), 0);
  lv_obj_set_style_line_rounded(ic1_ic_accent, true, 0);

  // ==========================================
  // 5. INFO CARD 2 - Uptime (ic2_ic_card)
  // ==========================================
  lv_obj_t *ic2_ic_card = lv_obj_create(grid_screen);
  lv_obj_set_pos(ic2_ic_card, 242, 84);
  lv_obj_set_size(ic2_ic_card, 234, 84);
  lv_obj_set_style_bg_color(ic2_ic_card, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(ic2_ic_card, 242, 0);
  lv_obj_set_style_border_width(ic2_ic_card, 1, 0);
  lv_obj_set_style_border_color(ic2_ic_card, lv_color_hex(0x162038), 0);
  lv_obj_set_style_border_opa(ic2_ic_card, 51, 0);
  lv_obj_set_style_radius(ic2_ic_card, 16, 0);
  reset_container_style(ic2_ic_card);

  lv_obj_t *ic2_ic_icon = lv_label_create(ic2_ic_card);
  lv_obj_set_pos(ic2_ic_icon, 14, 12);
  lv_obj_set_size(ic2_ic_icon, 22, 22);
  lv_label_set_text(ic2_ic_icon, LV_SYMBOL_SETTINGS); // \uF013
  lv_obj_set_style_text_color(ic2_ic_icon, lv_color_hex(0x8B5CF6), 0);
  lv_obj_set_style_text_font(ic2_ic_icon, &lv_font_montserrat_18, 0);

  lv_obj_t *ic2_ic_label = lv_label_create(ic2_ic_card);
  lv_obj_set_pos(ic2_ic_label, 42, 13);
  lv_obj_set_size(ic2_ic_label, 180, 12);
  lv_label_set_text(ic2_ic_label, "Uptime");
  lv_obj_set_style_text_color(ic2_ic_label, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(ic2_ic_label, &lv_font_montserrat_8, 0);
  lv_obj_set_style_text_align(ic2_ic_label, LV_TEXT_ALIGN_RIGHT, 0);

  lv_obj_t *ic2_ic_value = lv_label_create(ic2_ic_card);
  lv_obj_set_pos(ic2_ic_value, 12, 34);
  lv_obj_set_size(ic2_ic_value, 165, 28);
  lv_label_set_text(ic2_ic_value, "3d 14h");
  lv_obj_set_style_text_color(ic2_ic_value, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(ic2_ic_value, &lv_font_montserrat_24, 0);

  static lv_point_t line2_pts[] = {{0, 0}, {210, 0}};
  lv_obj_t *ic2_ic_accent = lv_line_create(ic2_ic_card);
  lv_line_set_points(ic2_ic_accent, line2_pts, 2);
  lv_obj_set_pos(ic2_ic_accent, 12, 70);
  lv_obj_set_style_line_width(ic2_ic_accent, 2, 0);
  lv_obj_set_style_line_color(ic2_ic_accent, lv_color_hex(0x8B5CF6), 0);
  lv_obj_set_style_line_rounded(ic2_ic_accent, true, 0);

  // ==========================================
  // 6. SWITCH CARD - Living Room (sw_rs1_card)
  // ==========================================
  lv_obj_t *sw_rs1_card = lv_obj_create(grid_screen);
  lv_obj_set_pos(sw_rs1_card, 4, 172);
  lv_obj_set_size(sw_rs1_card, 234, 56);
  lv_obj_set_style_bg_color(sw_rs1_card, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(sw_rs1_card, 242, 0);
  lv_obj_set_style_border_width(sw_rs1_card, 1, 0);
  lv_obj_set_style_border_color(sw_rs1_card, lv_color_hex(0x162038), 0);
  lv_obj_set_style_border_opa(sw_rs1_card, 51, 0);
  lv_obj_set_style_radius(sw_rs1_card, 16, 0);
  reset_container_style(sw_rs1_card);

  lv_obj_t *sw_rs1_bar = lv_bar_create(sw_rs1_card);
  lv_obj_set_pos(sw_rs1_bar, 4, 12);
  lv_obj_set_size(sw_rs1_bar, 3, 32);
  lv_bar_set_range(sw_rs1_bar, 0, 100);
  lv_bar_set_value(sw_rs1_bar, 100, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sw_rs1_bar, lv_color_hex(0x0F1929), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sw_rs1_bar, lv_color_hex(0x10B981),
                            LV_PART_INDICATOR);

  lv_obj_t *sw_rs1_led = lv_led_create(sw_rs1_card);
  lv_obj_set_pos(sw_rs1_led, 19, 24);
  lv_obj_set_size(sw_rs1_led, 8, 8);
  lv_led_set_color(sw_rs1_led, lv_color_hex(0x10B981));
  lv_led_set_brightness(sw_rs1_led, 180);

  lv_obj_t *sw_rs1_lbl_name = lv_label_create(sw_rs1_card);
  lv_obj_set_pos(sw_rs1_lbl_name, 39, 10);
  lv_obj_set_size(sw_rs1_lbl_name, 133, 18);
  lv_label_set_text(sw_rs1_lbl_name, "Living Room");
  lv_obj_set_style_text_color(sw_rs1_lbl_name, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(sw_rs1_lbl_name, &lv_font_montserrat_14, 0);

  lv_obj_t *sw_rs1_lbl_sub = lv_label_create(sw_rs1_card);
  lv_obj_set_pos(sw_rs1_lbl_sub, 39, 32);
  lv_obj_set_size(sw_rs1_lbl_sub, 133, 14);
  lv_label_set_text(sw_rs1_lbl_sub, "3 devices on");
  lv_obj_set_style_text_color(sw_rs1_lbl_sub, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(sw_rs1_lbl_sub, &lv_font_montserrat_10, 0);

  lv_obj_t *sw_rs1_sw = lv_switch_create(sw_rs1_card);
  lv_obj_set_pos(sw_rs1_sw, 174, 14);
  lv_obj_set_size(sw_rs1_sw, 48, 28);
  lv_obj_add_state(sw_rs1_sw, LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(sw_rs1_sw, lv_color_hex(0x0F1929), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sw_rs1_sw, lv_color_hex(0x10B981),
                            LV_PART_INDICATOR | LV_STATE_CHECKED);

  // ==========================================
  // 7. WIFI SIGNAL BAR CARD (mb_mb1_card)
  // ==========================================
  lv_obj_t *mb_mb1_card = lv_obj_create(grid_screen);
  lv_obj_set_pos(mb_mb1_card, 242, 172);
  lv_obj_set_size(mb_mb1_card, 234, 56);
  lv_obj_set_style_bg_color(mb_mb1_card, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(mb_mb1_card, 242, 0);
  lv_obj_set_style_border_width(mb_mb1_card, 1, 0);
  lv_obj_set_style_border_color(mb_mb1_card, lv_color_hex(0x162038), 0);
  lv_obj_set_style_border_opa(mb_mb1_card, 51, 0);
  lv_obj_set_style_radius(mb_mb1_card, 16, 0);
  reset_container_style(mb_mb1_card);

  lv_obj_t *mb_mb1_lbl_name = lv_label_create(mb_mb1_card);
  lv_obj_set_pos(mb_mb1_lbl_name, 10, 10);
  lv_obj_set_size(mb_mb1_lbl_name, 168, 12);
  lv_label_set_text(mb_mb1_lbl_name, "WiFi Signal");
  lv_obj_set_style_text_color(mb_mb1_lbl_name, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(mb_mb1_lbl_name, &lv_font_montserrat_8, 0);

  lv_obj_t *mb_mb1_lbl_value = lv_label_create(mb_mb1_card);
  lv_obj_set_pos(mb_mb1_lbl_value, 182, 9);
  lv_obj_set_size(mb_mb1_lbl_value, 42, 14);
  lv_label_set_text(mb_mb1_lbl_value, "-42 dBm");
  lv_obj_set_style_text_color(mb_mb1_lbl_value, lv_color_hex(0x3B82F6), 0);
  lv_obj_set_style_text_font(mb_mb1_lbl_value, &lv_font_montserrat_8, 0);
  lv_obj_set_style_text_align(mb_mb1_lbl_value, LV_TEXT_ALIGN_RIGHT, 0);

  lv_obj_t *mb_mb1_bar = lv_bar_create(mb_mb1_card);
  lv_obj_set_pos(mb_mb1_bar, 10, 25);
  lv_obj_set_size(mb_mb1_bar, 214, 6);
  lv_bar_set_range(mb_mb1_bar, 0, 100);
  lv_bar_set_value(mb_mb1_bar, 78, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(mb_mb1_bar, lv_color_hex(0x0F1929), LV_PART_MAIN);
  lv_obj_set_style_bg_color(mb_mb1_bar, lv_color_hex(0x3B82F6),
                            LV_PART_INDICATOR);

  lv_obj_t *mb_mb1_lbl_sub = lv_label_create(mb_mb1_card);
  lv_obj_set_pos(mb_mb1_lbl_sub, 10, 35);
  lv_obj_set_size(mb_mb1_lbl_sub, 214, 10);
  lv_label_set_text(mb_mb1_lbl_sub, "Connected");
  lv_obj_set_style_text_color(mb_mb1_lbl_sub, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(mb_mb1_lbl_sub, &lv_font_montserrat_8, 0);

  // ==========================================
  // 8. DIMMER SLIDER CARD - Desk Lamp (dm_dm_card)
  // ==========================================
  lv_obj_t *dm_dm_card = lv_obj_create(grid_screen);
  lv_obj_set_pos(dm_dm_card, 4, 232);
  lv_obj_set_size(dm_dm_card, 472, 84);
  lv_obj_set_style_bg_color(dm_dm_card, lv_color_hex(0x070E1B), 0);
  lv_obj_set_style_bg_opa(dm_dm_card, 242, 0);
  lv_obj_set_style_border_width(dm_dm_card, 1, 0);
  lv_obj_set_style_border_color(dm_dm_card, lv_color_hex(0x162038), 0);
  lv_obj_set_style_border_opa(dm_dm_card, 51, 0);
  lv_obj_set_style_radius(dm_dm_card, 16, 0);
  reset_container_style(dm_dm_card);

  lv_obj_t *dm_dm_bar_accent = lv_bar_create(dm_dm_card);
  lv_obj_set_pos(dm_dm_bar_accent, 10, 10);
  lv_obj_set_size(dm_dm_bar_accent, 4, 64);
  lv_bar_set_value(dm_dm_bar_accent, 100, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(dm_dm_bar_accent, lv_color_hex(0x0F1929),
                            LV_PART_MAIN);
  lv_obj_set_style_bg_color(dm_dm_bar_accent, lv_color_hex(0xFBBF24),
                            LV_PART_INDICATOR);

  lv_obj_t *dm_dm_lbl_room = lv_label_create(dm_dm_card);
  lv_obj_set_pos(dm_dm_lbl_room, 20, 12);
  lv_obj_set_size(dm_dm_lbl_room, 356, 20);
  lv_label_set_text(dm_dm_lbl_room, "Desk Lamp");
  lv_obj_set_style_text_color(dm_dm_lbl_room, lv_color_hex(0xF1F5F9), 0);
  lv_obj_set_style_text_font(dm_dm_lbl_room, &lv_font_montserrat_16, 0);

  lv_obj_t *dm_dm_lbl_pct = lv_label_create(dm_dm_card);
  lv_obj_set_pos(dm_dm_lbl_pct, 382, 7);
  lv_obj_set_size(dm_dm_lbl_pct, 80, 28);
  lv_label_set_text(dm_dm_lbl_pct, "65%");
  lv_obj_set_style_text_color(dm_dm_lbl_pct, lv_color_hex(0xFBBF24), 0);
  lv_obj_set_style_text_font(dm_dm_lbl_pct, &lv_font_montserrat_24, 0);
  lv_obj_set_style_text_align(dm_dm_lbl_pct, LV_TEXT_ALIGN_RIGHT, 0);

  lv_obj_t *dm_dm_lbl_sub = lv_label_create(dm_dm_card);
  lv_obj_set_pos(dm_dm_lbl_sub, 20, 38);
  lv_obj_set_size(dm_dm_lbl_sub, 442, 14);
  lv_label_set_text(dm_dm_lbl_sub, "Brightness");
  lv_obj_set_style_text_color(dm_dm_lbl_sub, lv_color_hex(0x8E9FB8), 0);
  lv_obj_set_style_text_font(dm_dm_lbl_sub, &lv_font_montserrat_10, 0);

  lv_obj_t *dm_dm_slider = lv_slider_create(dm_dm_card);
  lv_obj_set_pos(dm_dm_slider, 20, 58);
  lv_obj_set_size(dm_dm_slider, 442, 16);
  lv_slider_set_range(dm_dm_slider, 0, 100);
  lv_slider_set_value(dm_dm_slider, 65, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(dm_dm_slider, lv_color_hex(0x0F1929), LV_PART_MAIN);
  lv_obj_set_style_bg_color(dm_dm_slider, lv_color_hex(0xFBBF24),
                            LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(dm_dm_slider, lv_color_hex(0xFFFFFF), LV_PART_KNOB);
  lv_obj_set_style_pad_all(dm_dm_slider, 0, LV_PART_KNOB);

  // Sự kiện kéo thanh trượt làm thay đổi số % hiển thị
  lv_obj_add_event_cb(
      dm_dm_slider,
      [](lv_event_t *e) {
        lv_obj_t *slider = lv_event_get_target(e);
        lv_obj_t *lbl = (lv_obj_t *)lv_event_get_user_data(e);
        lv_label_set_text_fmt(lbl, "%d%%", (int)lv_slider_get_value(slider));
      },
      LV_EVENT_VALUE_CHANGED, dm_dm_lbl_pct);
}

void setup() {
  Serial.begin(115200);

  tft.begin();
  tft.setRotation(1); // Landscape 480x320
  pinMode(27, OUTPUT);
  digitalWrite(27, HIGH);

  uint16_t calData[5] = {300, 3600, 300, 3600, 1};
  tft.setTouch(calData);

  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf, NULL, 480 * 30);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = 480;
  disp_drv.ver_res = 320;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touch_read;
  lv_indev_drv_register(&indev_drv);

  // Khởi tạo toàn bộ giao diện YAML
  build_yaml_ui();
}

void loop() {
  lv_timer_handler();
  delay(5);
}