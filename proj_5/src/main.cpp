/**
 * ESP32 + ST7796 480x320 + LVGL 8.4
 * Giao diện kiểu App Launcher (giống ES3C28P)
 * - Màn hình chính: lưới icon app
 * - App Settings
 * - App Smart Home
 */

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <lvgl.h>


static const uint16_t SCREEN_W = 480;
static const uint16_t SCREEN_H = 320;
#define BACKLIGHT_PIN 27

TFT_eSPI tft = TFT_eSPI();
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[SCREEN_W * 16];
static lv_color_t buf2[SCREEN_W * 16];

// Screens
static lv_obj_t *scr_launcher;
static lv_obj_t *scr_settings;
static lv_obj_t *scr_smarthome;
static lv_obj_t *scr_wifi;

// Status
static lv_obj_t *lbl_status_wifi;
static lv_obj_t *lbl_status_time;

// Smart Home widgets
static lv_obj_t *sw_light1, *sw_light2, *sw_fan, *sw_ac;
static lv_obj_t *lbl_temp;
static lv_obj_t *arc_temp;

// WiFi
static lv_obj_t *ta_ssid, *ta_pass, *kb, *lbl_wifi_msg;

static uint32_t last_tick = 0;

// ===================== DRIVER =====================
void my_flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  uint32_t w = a->x2 - a->x1 + 1, h = a->y2 - a->y1 + 1;
  tft.startWrite();
  tft.setAddrWindow(a->x1, a->y1, w, h);
  tft.pushColors((uint16_t *)&c->full, w * h, true);
  tft.endWrite();
  lv_disp_flush_ready(d);
}

void my_touch(lv_indev_drv_t *d, lv_indev_data_t *data) {
  uint16_t rx = 0, y = 0;
  if (tft.getTouch(&rx, &y)) {
    data->point.x = SCREEN_W - rx;
    data->point.y = y;
    data->state = LV_INDEV_STATE_PR;
  } else
    data->state = LV_INDEV_STATE_REL;
}

// ===================== NAV =====================
static void go_launcher(lv_event_t *e) {
  lv_scr_load_anim(scr_launcher, LV_SCR_LOAD_ANIM_FADE_ON, 180, 0, false);
}
static void go_settings(lv_event_t *e) {
  lv_scr_load_anim(scr_settings, LV_SCR_LOAD_ANIM_MOVE_LEFT, 220, 0, false);
}
static void go_smarthome(lv_event_t *e) {
  lv_scr_load_anim(scr_smarthome, LV_SCR_LOAD_ANIM_MOVE_LEFT, 220, 0, false);
}
static void go_wifi(lv_event_t *e) {
  lv_scr_load_anim(scr_wifi, LV_SCR_LOAD_ANIM_MOVE_BOTTOM, 220, 0, false);
}

static void back_wifi(lv_event_t *e) {
  lv_keyboard_set_textarea(kb, NULL);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  lv_scr_load_anim(scr_settings, LV_SCR_LOAD_ANIM_MOVE_TOP, 220, 0, false);
}

// ===================== STYLE HELPERS =====================
static lv_obj_t *make_icon_btn(lv_obj_t *parent, const char *symbol,
                               const char *name, lv_color_t bg,
                               lv_event_cb_t cb, int x, int y) {
  // Container
  lv_obj_t *cont = lv_obj_create(parent);
  lv_obj_set_size(cont, 100, 110);
  lv_obj_set_pos(cont, x, y);
  lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(cont, 0, 0);
  lv_obj_set_style_pad_all(cont, 0, 0);
  lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

  // Rounded icon button
  lv_obj_t *btn = lv_btn_create(cont);
  lv_obj_set_size(btn, 72, 72);
  lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_radius(btn, 18, 0);
  lv_obj_set_style_bg_color(btn, bg, 0);
  lv_obj_set_style_shadow_width(btn, 12, 0);
  lv_obj_set_style_shadow_color(btn, bg, 0);
  lv_obj_set_style_shadow_opa(btn, LV_OPA_40, 0);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

  lv_obj_t *sym = lv_label_create(btn);
  lv_label_set_text(sym, symbol);
  lv_obj_set_style_text_font(sym, &lv_font_montserrat_24, 0);
  lv_obj_center(sym);

  // Name under icon
  lv_obj_t *lbl = lv_label_create(cont);
  lv_label_set_text(lbl, name);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(0xE6EDF3), 0);
  lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, 0);

  return cont;
}

static lv_obj_t *make_back_btn(lv_obj_t *parent) {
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

static void style_dark_card(lv_obj_t *o) {
  lv_obj_set_style_bg_color(o, lv_color_hex(0x161B22), 0);
  lv_obj_set_style_border_color(o, lv_color_hex(0x30363D), 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_radius(o, 14, 0);
  lv_obj_set_style_pad_all(o, 12, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

// ===================== STATUS UPDATE =====================
void update_status() {
  uint32_t s = millis() / 1000;
  lv_label_set_text_fmt(lbl_status_time, "%02u:%02u", (s / 60) % 60, s % 60);

  if (WiFi.status() == WL_CONNECTED) {
    lv_label_set_text_fmt(lbl_status_wifi, LV_SYMBOL_WIFI " %s",
                          WiFi.SSID().c_str());
    lv_obj_set_style_text_color(lbl_status_wifi, lv_color_hex(0x3FB950), 0);
  } else {
    lv_label_set_text(lbl_status_wifi, LV_SYMBOL_WIFI " Off");
    lv_obj_set_style_text_color(lbl_status_wifi, lv_color_hex(0xF85149), 0);
  }

  // Fake temp for smart home
  if (lbl_temp) {
    static int t = 26;
    static int d = 1;
    t += d;
    if (t > 32 || t < 22)
      d = -d;
    lv_label_set_text_fmt(lbl_temp, "%d°C", t);
    if (arc_temp)
      lv_arc_set_value(arc_temp, t);
  }
}

// ===================== SMART HOME EVENTS =====================
static void light_event(lv_event_t *e) {
  // visual only for now
}

// ===================== WIFI =====================
static void ta_cb(lv_event_t *e) {
  lv_event_code_t c = lv_event_get_code(e);
  lv_obj_t *ta = lv_event_get_target(e);
  if (c == LV_EVENT_FOCUSED) {
    lv_keyboard_set_textarea(kb, ta);
    lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
  } else if (c == LV_EVENT_DEFOCUSED) {
    lv_keyboard_set_textarea(kb, NULL);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  }
}

static void wifi_connect(lv_event_t *e) {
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
    lv_label_set_text_fmt(lbl_wifi_msg, "OK  %s",
                          WiFi.localIP().toString().c_str());
    lv_obj_set_style_text_color(lbl_wifi_msg, lv_color_hex(0x3FB950), 0);
  } else {
    lv_label_set_text(lbl_wifi_msg, "Failed!");
    lv_obj_set_style_text_color(lbl_wifi_msg, lv_color_hex(0xF85149), 0);
  }
}

// ===================== 1. LAUNCHER SCREEN =====================
void create_launcher() {
  scr_launcher = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr_launcher, lv_color_hex(0x0D1117), 0);

  // Top status bar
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

  // Title
  lv_obj_t *title = lv_label_create(scr_launcher);
  lv_label_set_text(title, "My Apps");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(0xF0F6FC), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 42);

  // ===== ICON GRID (2 hàng x 4 cột) =====
  // Hàng 1
  make_icon_btn(scr_launcher, LV_SYMBOL_HOME, "Home", lv_color_hex(0x238636),
                go_smarthome, 30, 80);
  make_icon_btn(scr_launcher, LV_SYMBOL_SETTINGS, "Settings",
                lv_color_hex(0x1F6FEB), go_settings, 140, 80);
  make_icon_btn(scr_launcher, LV_SYMBOL_WIFI, "WiFi", lv_color_hex(0x8957E5),
                go_wifi, 250, 80);
  make_icon_btn(scr_launcher, LV_SYMBOL_CHARGE, "Battery",
                lv_color_hex(0xD29922), go_launcher, 360, 80);

  // Hàng 2
  make_icon_btn(scr_launcher, LV_SYMBOL_IMAGE, "Gallery",
                lv_color_hex(0xDA3633), go_launcher, 30, 200);
  make_icon_btn(scr_launcher, LV_SYMBOL_AUDIO, "Music", lv_color_hex(0xA371F7),
                go_launcher, 140, 200);
  make_icon_btn(scr_launcher, LV_SYMBOL_GPS, "Map", lv_color_hex(0x39D353),
                go_launcher, 250, 200);
  make_icon_btn(scr_launcher, LV_SYMBOL_DIRECTORY, "Files",
                lv_color_hex(0x58A6FF), go_launcher, 360, 200);
}

// ===================== 2. SETTINGS APP =====================

static void brightness_cb(lv_event_t *e) {
  int v = lv_slider_get_value(lv_event_get_target(e));
  analogWrite(BACKLIGHT_PIN, map(v, 10, 100, 25, 255));
}

void create_settings() {
  scr_settings = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr_settings, lv_color_hex(0x0D1117), 0);

  make_back_btn(scr_settings);

  lv_obj_t *title = lv_label_create(scr_settings);
  lv_label_set_text(title, "Settings");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

  // Card list
  lv_obj_t *card = lv_obj_create(scr_settings);
  lv_obj_set_size(card, 440, 240);
  lv_obj_align(card, LV_ALIGN_TOP_MID, 0, 50);
  style_dark_card(card);

  // Row 1 - WiFi
  lv_obj_t *row1 = lv_obj_create(card);
  lv_obj_set_size(row1, 410, 50);
  lv_obj_align(row1, LV_ALIGN_TOP_MID, 0, 5);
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
  lv_obj_set_size(row2, 410, 70);
  lv_obj_align(row2, LV_ALIGN_TOP_MID, 0, 65);
  lv_obj_set_style_bg_color(row2, lv_color_hex(0x21262D), 0);
  lv_obj_set_style_radius(row2, 10, 0);
  lv_obj_set_style_border_width(row2, 0, 0);
  lv_obj_clear_flag(row2, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *i2 = lv_label_create(row2);
  lv_label_set_text(i2, LV_SYMBOL_EYE_OPEN "   Brightness");
  lv_obj_set_style_text_font(i2, &lv_font_montserrat_16, 0);
  lv_obj_align(i2, LV_ALIGN_TOP_LEFT, 15, 8);

  lv_obj_t *sl = lv_slider_create(row2);
  lv_obj_set_size(sl, 300, 12);
  lv_obj_align(sl, LV_ALIGN_BOTTOM_MID, 0, -10);
  lv_slider_set_range(sl, 10, 100);
  lv_slider_set_value(sl, 70, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sl, lv_color_hex(0x30363D), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sl, lv_color_hex(0x58A6FF), LV_PART_INDICATOR);
  lv_obj_add_event_cb(sl, brightness_cb, LV_EVENT_VALUE_CHANGED, NULL);

  // Row 3 - About
  lv_obj_t *row3 = lv_obj_create(card);
  lv_obj_set_size(row3, 410, 50);
  lv_obj_align(row3, LV_ALIGN_TOP_MID, 0, 145);
  lv_obj_set_style_bg_color(row3, lv_color_hex(0x21262D), 0);
  lv_obj_set_style_radius(row3, 10, 0);
  lv_obj_set_style_border_width(row3, 0, 0);
  lv_obj_clear_flag(row3, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *i3 = lv_label_create(row3);
  lv_label_set_text_fmt(i3, LV_SYMBOL_SETTINGS "   %s  %uMHz",
                        ESP.getChipModel(), ESP.getCpuFreqMHz());
  lv_obj_set_style_text_font(i3, &lv_font_montserrat_14, 0);
  lv_obj_align(i3, LV_ALIGN_LEFT_MID, 15, 0);
}

// ===================== 3. SMART HOME APP =====================
void create_smarthome() {
  scr_smarthome = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr_smarthome, lv_color_hex(0x0D1117), 0);

  make_back_btn(scr_smarthome);

  lv_obj_t *title = lv_label_create(scr_smarthome);
  lv_label_set_text(title, "Smart Home");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

  // --- Temperature card ---
  lv_obj_t *card_t = lv_obj_create(scr_smarthome);
  lv_obj_set_size(card_t, 150, 160);
  lv_obj_align(card_t, LV_ALIGN_TOP_LEFT, 15, 55);
  style_dark_card(card_t);

  lv_obj_t *tl = lv_label_create(card_t);
  lv_label_set_text(tl, "Room Temp");
  lv_obj_set_style_text_font(tl, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(tl, lv_color_hex(0x8B949E), 0);
  lv_obj_align(tl, LV_ALIGN_TOP_MID, 0, 0);

  arc_temp = lv_arc_create(card_t);
  lv_obj_set_size(arc_temp, 90, 90);
  lv_obj_align(arc_temp, LV_ALIGN_CENTER, 0, 5);
  lv_arc_set_rotation(arc_temp, 135);
  lv_arc_set_bg_angles(arc_temp, 0, 270);
  lv_arc_set_range(arc_temp, 15, 40);
  lv_arc_set_value(arc_temp, 26);
  lv_obj_remove_style(arc_temp, NULL, LV_PART_KNOB);
  lv_obj_clear_flag(arc_temp, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc_temp, 10, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc_temp, 10, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc_temp, lv_color_hex(0x30363D), LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc_temp, lv_color_hex(0xF78166),
                             LV_PART_INDICATOR);

  lbl_temp = lv_label_create(card_t);
  lv_label_set_text(lbl_temp, "26°C");
  lv_obj_set_style_text_font(lbl_temp, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_color(lbl_temp, lv_color_hex(0xF78166), 0);
  lv_obj_align(lbl_temp, LV_ALIGN_BOTTOM_MID, 0, -2);

  // --- Device switches ---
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

// ===================== 4. WIFI SCREEN =====================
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

// ===================== SETUP / LOOP =====================
void setup() {
  Serial.begin(115200);
  pinMode(BACKLIGHT_PIN, OUTPUT);
  analogWrite(BACKLIGHT_PIN, 180);

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  uint16_t cal[5] = {300, 3600, 300, 3600, 1};
  tft.setTouch(cal);

  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, SCREEN_W * 16);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCREEN_W;
  disp_drv.ver_res = SCREEN_H;
  disp_drv.flush_cb = my_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touch;
  lv_indev_drv_register(&indev_drv);

  create_launcher();
  create_settings();
  create_smarthome();
  create_wifi();

  lv_scr_load(scr_launcher);
  Serial.println("Launcher ready");
}

void loop() {
  lv_timer_handler();
  delay(5);
  if (millis() - last_tick > 1000) {
    last_tick = millis();
    update_status();
  }
}