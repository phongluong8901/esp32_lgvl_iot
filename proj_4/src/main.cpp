/*
 * ESP32 + ST7796 480x320 + LVGL 8.4
 * Dashboard 3 màn hình: Home / Setting / Power + Cài đặt WiFi (SSID + Password + Keyboard)
 * Pin:
 *   TFT   : MOSI = 13, SCLK = 14, CS = 15, DC = 2, RST = -1, BL = 27
 *   Touch : CS = 33
 */

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <lvgl.h>

// ===================== CẤU HÌNH =====================
static const uint16_t SCREEN_WIDTH = 480;
static const uint16_t SCREEN_HEIGHT = 320;
#define BACKLIGHT_PIN 27

// ===== ĐỔI SSID / PASS MẶC ĐỊNH Ở ĐÂY (hoặc nhập trên màn hình) =====
const char *DEFAULT_SSID = "Gosu";
const char *DEFAULT_PASS = "123456789";

TFT_eSPI tft = TFT_eSPI();

static lv_disp_draw_buf_t draw_buf;
#define BUF_LINES 10
static lv_color_t buf1[SCREEN_WIDTH * BUF_LINES];
static lv_color_t buf2[SCREEN_WIDTH * BUF_LINES];

// ===================== BIẾN UI =====================
static lv_obj_t *screen_home;
static lv_obj_t *screen_setting;
static lv_obj_t *screen_power;
static lv_obj_t *screen_wifi; // màn hình nhập WiFi

// Status bar (mỗi màn hình 1 bộ nhãn để luôn đồng bộ trực tiếp)
#define NUM_SCREENS 3
static lv_obj_t *label_wifi_status[NUM_SCREENS];
static lv_obj_t *label_time[NUM_SCREENS];
static lv_obj_t *label_battery[NUM_SCREENS];

// Home
static lv_obj_t *label_ssid;
static lv_obj_t *label_ip;
static lv_obj_t *label_rssi;
static lv_obj_t *label_heap;
static lv_obj_t *label_heap_pct;
static lv_obj_t *label_chip;
static lv_obj_t *label_freq;
static lv_obj_t *arc_heap;
static lv_obj_t *led_status;
static lv_obj_t *sw_main;
static lv_obj_t *label_sw_state;
static lv_obj_t *label_slider_val;

// WiFi setup
static lv_obj_t *ta_ssid;
static lv_obj_t *ta_pass;
static lv_obj_t *kb;
static lv_obj_t *label_wifi_msg;

static uint32_t last_ui_update = 0;
static int battery_percent = 80;

// ===================== FLUSH + TOUCH =====================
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

void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
  uint16_t raw_x = 0, y = 0;
  bool touched = tft.getTouch(&raw_x, &y);
  if (touched) {
    data->point.x = SCREEN_WIDTH - raw_x; // đảo X
    data->point.y = y;
    data->state = LV_INDEV_STATE_PR;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

// ===================== HELPER TẠO STYLE =====================
static void style_card(lv_obj_t *obj) {
  lv_obj_set_style_bg_color(obj, lv_color_hex(0x161B22), 0);
  lv_obj_set_style_border_color(obj, lv_color_hex(0x30363D), 0);
  lv_obj_set_style_border_width(obj, 1, 0);
  lv_obj_set_style_radius(obj, 12, 0);
  lv_obj_set_style_pad_all(obj, 12, 0);
  lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *create_btn(lv_obj_t *parent, const char *txt, lv_color_t color,
                            lv_event_cb_t cb) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_style_bg_color(btn, color, 0);
  lv_obj_set_style_radius(btn, 10, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, txt);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
  lv_obj_center(lbl);
  return btn;
}

// ===================== CẬP NHẬT THÔNG SỐ THẬT =====================
void update_system_info() {
  // Thời gian uptime
  uint32_t sec = millis() / 1000;
  char time_str[16];
  snprintf(time_str, sizeof(time_str), "%02u:%02u:%02u",
           (unsigned int)((sec / 3600) % 24),
           (unsigned int)((sec / 60) % 60), (unsigned int)(sec % 60));

  for (int i = 0; i < NUM_SCREENS; i++) {
    if (label_time[i])
      lv_label_set_text(label_time[i], time_str);
  }

  // Pin demo (thay bằng ADC nếu có)
  static int dir = -1;
  battery_percent += dir;
  if (battery_percent < 20 || battery_percent > 95)
    dir = -dir;
  const char *icon = battery_percent > 70   ? LV_SYMBOL_BATTERY_FULL
                     : battery_percent > 40 ? LV_SYMBOL_BATTERY_3
                     : battery_percent > 15 ? LV_SYMBOL_BATTERY_1
                                            : LV_SYMBOL_BATTERY_EMPTY;

  for (int i = 0; i < NUM_SCREENS; i++) {
    if (label_battery[i]) {
      lv_label_set_text_fmt(label_battery[i], "%s %d%%", icon, battery_percent);
      lv_obj_set_style_text_color(label_battery[i],
                                  battery_percent < 20 ? lv_color_hex(0xFF5252)
                                                       : lv_color_hex(0x00E676),
                                  0);
    }
  }

  // WiFi thật
  if (WiFi.status() == WL_CONNECTED) {
    for (int i = 0; i < NUM_SCREENS; i++) {
      if (label_wifi_status[i]) {
        lv_label_set_text_fmt(label_wifi_status[i], LV_SYMBOL_WIFI " %s",
                              WiFi.SSID().c_str());
        lv_obj_set_style_text_color(label_wifi_status[i], lv_color_hex(0x00E676), 0);
      }
    }

    if (label_ssid) {
      lv_label_set_text_fmt(label_ssid, "SSID: %s", WiFi.SSID().c_str());
      lv_label_set_text_fmt(label_ip, "IP  : %s",
                            WiFi.localIP().toString().c_str());
      lv_label_set_text_fmt(label_rssi, "RSSI: %d dBm", WiFi.RSSI());
    }
  } else {
    for (int i = 0; i < NUM_SCREENS; i++) {
      if (label_wifi_status[i]) {
        lv_label_set_text(label_wifi_status[i], LV_SYMBOL_WIFI " Offline");
        lv_obj_set_style_text_color(label_wifi_status[i], lv_color_hex(0xFF5252), 0);
      }
    }
    if (label_ssid) {
      lv_label_set_text(label_ssid, "SSID: Offline");
      lv_label_set_text(label_ip, "IP  : --");
      lv_label_set_text(label_rssi, "RSSI: --");
    }
  }

  // Heap thật
  if (label_heap) {
    uint32_t free_kb = ESP.getFreeHeap() / 1024;
    uint32_t total_kb = ESP.getHeapSize() / 1024;
    int pct = (free_kb * 100) / (total_kb ? total_kb : 1);
    lv_label_set_text_fmt(label_heap, "RAM: %u / %u KB", (unsigned int)free_kb,
                          (unsigned int)total_kb);
    if (arc_heap)
      lv_arc_set_value(arc_heap, pct);
    if (label_heap_pct)
      lv_label_set_text_fmt(label_heap_pct, "%d%%", pct);
  }

  if (label_chip) {
    lv_label_set_text_fmt(label_chip, "Chip: %s", ESP.getChipModel());
    lv_label_set_text_fmt(label_freq, "CPU : %u MHz",
                          (unsigned int)ESP.getCpuFreqMHz());
  }
}

// ===================== SỰ KIỆN =====================
static void slider_event_cb(lv_event_t *e) {
  int val = lv_slider_get_value(lv_event_get_target(e));
  lv_label_set_text_fmt(label_slider_val, "%d%%", val);
  analogWrite(BACKLIGHT_PIN, map(val, 0, 100, 15, 255));
}

static void switch_event_cb(lv_event_t *e) {
  bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
  if (on) {
    lv_led_on(led_status);
    lv_obj_set_style_bg_color(led_status, lv_color_hex(0x00E676), 0);
    if (label_sw_state) {
      lv_label_set_text(label_sw_state, "ON");
      lv_obj_set_style_text_color(label_sw_state, lv_color_hex(0x00E676), 0);
    }
  } else {
    lv_led_off(led_status);
    lv_obj_set_style_bg_color(led_status, lv_color_hex(0x424242), 0);
    if (label_sw_state) {
      lv_label_set_text(label_sw_state, "OFF");
      lv_obj_set_style_text_color(label_sw_state, lv_color_hex(0x8B949E), 0);
    }
  }
}

// Chuyển màn hình
static void goto_home(lv_event_t *e) {
  if (lv_scr_act() != screen_home)
    lv_scr_load_anim(screen_home, LV_SCR_LOAD_ANIM_FADE_ON, 150, 0, false);
}
static void goto_setting(lv_event_t *e) {
  if (lv_scr_act() != screen_setting)
    lv_scr_load_anim(screen_setting, LV_SCR_LOAD_ANIM_FADE_ON, 150, 0, false);
}
static void goto_power(lv_event_t *e) {
  if (lv_scr_act() != screen_power)
    lv_scr_load_anim(screen_power, LV_SCR_LOAD_ANIM_FADE_ON, 150, 0, false);
}
static void goto_wifi(lv_event_t *e) {
  lv_scr_load_anim(screen_wifi, LV_SCR_LOAD_ANIM_MOVE_BOTTOM, 250, 0, false);
}
static void back_from_wifi(lv_event_t *e) {
  if (kb)
    lv_keyboard_set_textarea(kb, NULL);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  lv_scr_load_anim(screen_setting, LV_SCR_LOAD_ANIM_MOVE_TOP, 250, 0, false);
}

// Keyboard hiện khi focus textarea
static void ta_event_cb(lv_event_t *e) {
  lv_event_code_t code = lv_event_get_code(e);
  lv_obj_t *ta = lv_event_get_target(e);
  if (code == LV_EVENT_FOCUSED) {
    lv_keyboard_set_textarea(kb, ta);
    lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
  } else if (code == LV_EVENT_DEFOCUSED) {
    lv_keyboard_set_textarea(kb, NULL);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  }
}

// Nút Connect WiFi
static void wifi_connect_cb(lv_event_t *e) {
  const char *ssid = lv_textarea_get_text(ta_ssid);
  const char *pass = lv_textarea_get_text(ta_pass);

  if (strlen(ssid) == 0) {
    lv_label_set_text(label_wifi_msg, "Nhap SSID!");
    return;
  }

  lv_label_set_text(label_wifi_msg, "Dang ket noi...");
  lv_obj_set_style_text_color(label_wifi_msg, lv_color_hex(0x58A6FF), 0);
  lv_refr_now(NULL);

  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);

  int timeout = 24;
  while (WiFi.status() != WL_CONNECTED && timeout > 0) {
    delay(500);
    timeout--;
    lv_timer_handler();
  }

  if (WiFi.status() == WL_CONNECTED) {
    lv_label_set_text_fmt(label_wifi_msg, "OK! IP: %s",
                          WiFi.localIP().toString().c_str());
    lv_obj_set_style_text_color(label_wifi_msg, lv_color_hex(0x00E676), 0);
  } else {
    lv_label_set_text(label_wifi_msg, "That bai! Kiem tra lai");
    lv_obj_set_style_text_color(label_wifi_msg, lv_color_hex(0xFF5252), 0);
  }
}

// Power actions
static void restart_cb(lv_event_t *e) { ESP.restart(); }

static void deep_sleep_cb(lv_event_t *e) {
  digitalWrite(BACKLIGHT_PIN, LOW);
  delay(200);
  esp_deep_sleep_start();
}

// ===================== TẠO STATUS BAR CHUNG =====================
static void create_status_bar(lv_obj_t *parent, int screen_idx) {
  lv_obj_t *bar = lv_obj_create(parent);
  lv_obj_set_size(bar, SCREEN_WIDTH, 34);
  lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_bg_color(bar, lv_color_hex(0x0D1117), 0);
  lv_obj_set_style_border_width(bar, 0, 0);
  lv_obj_set_style_radius(bar, 0, 0);
  lv_obj_set_style_pad_hor(bar, 12, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

  label_wifi_status[screen_idx] = lv_label_create(bar);
  lv_label_set_text(label_wifi_status[screen_idx], LV_SYMBOL_WIFI " ...");
  lv_obj_set_style_text_font(label_wifi_status[screen_idx], &lv_font_montserrat_12, 0);
  lv_obj_align(label_wifi_status[screen_idx], LV_ALIGN_LEFT_MID, 0, 0);

  label_time[screen_idx] = lv_label_create(bar);
  lv_label_set_text(label_time[screen_idx], "00:00:00");
  lv_obj_set_style_text_font(label_time[screen_idx], &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(label_time[screen_idx], lv_color_hex(0x58A6FF), 0);
  lv_obj_align(label_time[screen_idx], LV_ALIGN_CENTER, 0, 0);

  label_battery[screen_idx] = lv_label_create(bar);
  lv_label_set_text(label_battery[screen_idx], LV_SYMBOL_BATTERY_FULL " 80%");
  lv_obj_set_style_text_font(label_battery[screen_idx], &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_battery[screen_idx], lv_color_hex(0x00E676), 0);
  lv_obj_align(label_battery[screen_idx], LV_ALIGN_RIGHT_MID, 0, 0);
}

// ===================== BOTTOM NAV =====================
static void create_bottom_nav(lv_obj_t *parent, int active) {
  lv_obj_t *nav = lv_obj_create(parent);
  lv_obj_set_size(nav, SCREEN_WIDTH, 56);
  lv_obj_align(nav, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_bg_color(nav, lv_color_hex(0x161B22), 0);
  lv_obj_set_style_border_width(nav, 0, 0);
  lv_obj_set_style_radius(nav, 0, 0);
  lv_obj_set_style_pad_all(nav, 6, 0);
  lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);

  const char *txt[] = {LV_SYMBOL_HOME " Home", LV_SYMBOL_SETTINGS " Setting",
                       LV_SYMBOL_POWER " Power"};
  lv_event_cb_t cbs[] = {goto_home, goto_setting, goto_power};
  lv_color_t colors[] = {lv_color_hex(0x238636), lv_color_hex(0x1F6FEB),
                         lv_color_hex(0xDA3633)};

  for (int i = 0; i < 3; i++) {
    lv_obj_t *btn = create_btn(nav, txt[i], colors[i], cbs[i]);
    lv_obj_set_size(btn, 142, 44);
    lv_obj_align(btn, LV_ALIGN_LEFT_MID, 13 + i * 156, 0);
    if (i == active) {
      lv_obj_set_style_border_width(btn, 2, 0);
      lv_obj_set_style_border_color(btn, lv_color_hex(0xFFFFFF), 0);
    }
  }
}

// ===================== MÀN HÌNH HOME =====================
void create_home_screen() {
  screen_home = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(screen_home, lv_color_hex(0x0D1117), 0);

  create_status_bar(screen_home, 0);

  // Card trái: SYSTEM INFO (width: 224, height: 212)
  lv_obj_t *card1 = lv_obj_create(screen_home);
  lv_obj_set_size(card1, 224, 212);
  lv_obj_align(card1, LV_ALIGN_TOP_LEFT, 11, 44);
  style_card(card1);

  lv_obj_t *t1 = lv_label_create(card1);
  lv_label_set_text(t1, LV_SYMBOL_SETTINGS " SYSTEM");
  lv_obj_set_style_text_font(t1, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(t1, lv_color_hex(0x58A6FF), 0);
  lv_obj_align(t1, LV_ALIGN_TOP_LEFT, 0, 0);

  label_chip = lv_label_create(card1);
  lv_label_set_text(label_chip, "Chip: ESP32");
  lv_obj_set_style_text_font(label_chip, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_chip, lv_color_hex(0xF0F6FC), 0);
  lv_obj_align(label_chip, LV_ALIGN_TOP_LEFT, 0, 22);

  label_freq = lv_label_create(card1);
  lv_label_set_text(label_freq, "CPU : 240 MHz");
  lv_obj_set_style_text_font(label_freq, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_freq, lv_color_hex(0x8B949E), 0);
  lv_obj_align(label_freq, LV_ALIGN_TOP_LEFT, 0, 42);

  label_heap = lv_label_create(card1);
  lv_label_set_text(label_heap, "RAM: -- / -- KB");
  lv_obj_set_style_text_font(label_heap, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_heap, lv_color_hex(0x8B949E), 0);
  lv_obj_align(label_heap, LV_ALIGN_TOP_LEFT, 0, 62);

  // Vùng dưới Card 1: Vòng tròn RAM (Arc) bên trái + Switch/LED bên phải
  arc_heap = lv_arc_create(card1);
  lv_obj_set_size(arc_heap, 74, 74);
  lv_obj_align(arc_heap, LV_ALIGN_BOTTOM_LEFT, 0, -4);
  lv_arc_set_rotation(arc_heap, 135);
  lv_arc_set_bg_angles(arc_heap, 0, 270);
  lv_arc_set_range(arc_heap, 0, 100);
  lv_arc_set_value(arc_heap, 50);
  lv_obj_remove_style(arc_heap, NULL, LV_PART_KNOB);
  lv_obj_clear_flag(arc_heap, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc_heap, 8, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc_heap, 8, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc_heap, lv_color_hex(0x30363D), LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc_heap, lv_color_hex(0x58A6FF), LV_PART_INDICATOR);

  // Label phần trăm ở giữa Arc
  label_heap_pct = lv_label_create(card1);
  lv_label_set_text(label_heap_pct, "--%");
  lv_obj_set_style_text_font(label_heap_pct, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(label_heap_pct, lv_color_hex(0x58A6FF), 0);
  lv_obj_align_to(label_heap_pct, arc_heap, LV_ALIGN_CENTER, 0, 0);

  // Cụm điều khiển bên phải: LED + Switch
  lv_obj_t *lbl_ctrl = lv_label_create(card1);
  lv_label_set_text(lbl_ctrl, "Relay / LED");
  lv_obj_set_style_text_font(lbl_ctrl, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(lbl_ctrl, lv_color_hex(0x8B949E), 0);
  lv_obj_align(lbl_ctrl, LV_ALIGN_BOTTOM_RIGHT, -4, -60);

  led_status = lv_led_create(card1);
  lv_obj_set_size(led_status, 16, 16);
  lv_obj_align(led_status, LV_ALIGN_BOTTOM_RIGHT, -64, -32);
  lv_led_set_color(led_status, lv_color_hex(0x00E676));
  lv_led_on(led_status);

  label_sw_state = lv_label_create(card1);
  lv_label_set_text(label_sw_state, "ON");
  lv_obj_set_style_text_font(label_sw_state, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_sw_state, lv_color_hex(0x00E676), 0);
  lv_obj_align(label_sw_state, LV_ALIGN_BOTTOM_RIGHT, -36, -32);

  sw_main = lv_switch_create(card1);
  lv_obj_set_size(sw_main, 44, 22);
  lv_obj_align(sw_main, LV_ALIGN_BOTTOM_RIGHT, -4, -4);
  lv_obj_add_state(sw_main, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw_main, switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

  // Card phải: NETWORK & BRIGHTNESS (width: 224, height: 212)
  lv_obj_t *card2 = lv_obj_create(screen_home);
  lv_obj_set_size(card2, 224, 212);
  lv_obj_align(card2, LV_ALIGN_TOP_RIGHT, -11, 44);
  style_card(card2);

  lv_obj_t *t2 = lv_label_create(card2);
  lv_label_set_text(t2, LV_SYMBOL_WIFI " NETWORK");
  lv_obj_set_style_text_font(t2, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(t2, lv_color_hex(0x00E676), 0);
  lv_obj_align(t2, LV_ALIGN_TOP_LEFT, 0, 0);

  label_ssid = lv_label_create(card2);
  lv_label_set_text(label_ssid, "SSID: --");
  lv_obj_set_style_text_font(label_ssid, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_ssid, lv_color_hex(0xF0F6FC), 0);
  lv_obj_align(label_ssid, LV_ALIGN_TOP_LEFT, 0, 22);

  label_ip = lv_label_create(card2);
  lv_label_set_text(label_ip, "IP  : --");
  lv_obj_set_style_text_font(label_ip, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_ip, lv_color_hex(0x8B949E), 0);
  lv_obj_align(label_ip, LV_ALIGN_TOP_LEFT, 0, 42);

  label_rssi = lv_label_create(card2);
  lv_label_set_text(label_rssi, "RSSI: --");
  lv_obj_set_style_text_font(label_rssi, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_rssi, lv_color_hex(0x8B949E), 0);
  lv_obj_align(label_rssi, LV_ALIGN_TOP_LEFT, 0, 62);

  // Đường phân cách nhẹ giữa Network và Brightness
  static lv_point_t line_points[] = {{0, 0}, {200, 0}};
  lv_obj_t *line1 = lv_line_create(card2);
  lv_line_set_points(line1, line_points, 2);
  lv_obj_set_style_line_color(line1, lv_color_hex(0x30363D), 0);
  lv_obj_set_style_line_width(line1, 1, 0);
  lv_obj_align(line1, LV_ALIGN_TOP_MID, 0, 88);

  // Tiêu đề độ sáng + giá trị
  lv_obj_t *lbl_bright = lv_label_create(card2);
  lv_label_set_text(lbl_bright, LV_SYMBOL_EYE_OPEN " Brightness");
  lv_obj_set_style_text_font(lbl_bright, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(lbl_bright, lv_color_hex(0x8B949E), 0);
  lv_obj_align(lbl_bright, LV_ALIGN_TOP_LEFT, 0, 98);

  label_slider_val = lv_label_create(card2);
  lv_label_set_text(label_slider_val, "70%");
  lv_obj_set_style_text_font(label_slider_val, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(label_slider_val, lv_color_hex(0x58A6FF), 0);
  lv_obj_align(label_slider_val, LV_ALIGN_TOP_RIGHT, 0, 98);

  // Slider độ sáng
  lv_obj_t *sl = lv_slider_create(card2);
  lv_obj_set_size(sl, 200, 16);
  lv_obj_align(sl, LV_ALIGN_BOTTOM_MID, 0, -10);
  lv_slider_set_range(sl, 0, 100);
  lv_slider_set_value(sl, 70, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sl, lv_color_hex(0x21262D), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sl, lv_color_hex(0x58A6FF), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(sl, lv_color_hex(0xF0F6FC), LV_PART_KNOB);
  lv_obj_set_style_pad_all(sl, 2, LV_PART_KNOB); // Knob to hơn, dễ vuốt chạm
  lv_obj_add_event_cb(sl, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

  create_bottom_nav(screen_home, 0);
}

// ===================== MÀN HÌNH SETTING =====================
void create_setting_screen() {
  screen_setting = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(screen_setting, lv_color_hex(0x0D1117), 0);

  create_status_bar(screen_setting, 1);

  lv_obj_t *title = lv_label_create(screen_setting);
  lv_label_set_text(title, "SETTINGS");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(0xF0F6FC), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 45);

  // Nút WiFi Setup
  lv_obj_t *btn_wifi =
      create_btn(screen_setting, LV_SYMBOL_WIFI "  Cai dat WiFi",
                 lv_color_hex(0x1F6FEB), goto_wifi);
  lv_obj_set_size(btn_wifi, 280, 50);
  lv_obj_align(btn_wifi, LV_ALIGN_TOP_MID, 0, 90);

  // Thông tin hiện tại
  lv_obj_t *info = lv_label_create(screen_setting);
  lv_label_set_text(
      info, "Nhan nut tren de nhap SSID & Password\nva ket noi WiFi moi.");
  lv_obj_set_style_text_font(info, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(info, lv_color_hex(0x8B949E), 0);
  lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(info, LV_ALIGN_TOP_MID, 0, 160);

  create_bottom_nav(screen_setting, 1);
}

// ===================== MÀN HÌNH WIFI SETUP =====================
void create_wifi_screen() {
  screen_wifi = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(screen_wifi, lv_color_hex(0x0D1117), 0);

  lv_obj_t *title = lv_label_create(screen_wifi);
  lv_label_set_text(title, LV_SYMBOL_WIFI "  WiFi Setup");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

  // SSID
  lv_obj_t *lbl1 = lv_label_create(screen_wifi);
  lv_label_set_text(lbl1, "SSID:");
  lv_obj_set_style_text_font(lbl1, &lv_font_montserrat_14, 0);
  lv_obj_align(lbl1, LV_ALIGN_TOP_LEFT, 30, 50);

  ta_ssid = lv_textarea_create(screen_wifi);
  lv_obj_set_size(ta_ssid, 300, 36);
  lv_obj_align(ta_ssid, LV_ALIGN_TOP_LEFT, 100, 45);
  lv_textarea_set_one_line(ta_ssid, true);
  lv_textarea_set_max_length(ta_ssid, 32);
  lv_textarea_set_placeholder_text(ta_ssid, "Ten WiFi...");
  lv_obj_add_event_cb(ta_ssid, ta_event_cb, LV_EVENT_ALL, NULL);

  // Password
  lv_obj_t *lbl2 = lv_label_create(screen_wifi);
  lv_label_set_text(lbl2, "Pass:");
  lv_obj_set_style_text_font(lbl2, &lv_font_montserrat_14, 0);
  lv_obj_align(lbl2, LV_ALIGN_TOP_LEFT, 30, 95);

  ta_pass = lv_textarea_create(screen_wifi);
  lv_obj_set_size(ta_pass, 300, 36);
  lv_obj_align(ta_pass, LV_ALIGN_TOP_LEFT, 100, 90);
  lv_textarea_set_one_line(ta_pass, true);
  lv_textarea_set_password_mode(ta_pass, true);
  lv_textarea_set_max_length(ta_pass, 64);
  lv_textarea_set_placeholder_text(ta_pass, "Mat khau...");
  lv_obj_add_event_cb(ta_pass, ta_event_cb, LV_EVENT_ALL, NULL);

  // Nút Connect + Back
  lv_obj_t *btn_conn = create_btn(screen_wifi, "Ket noi",
                                  lv_color_hex(0x238636), wifi_connect_cb);
  lv_obj_set_size(btn_conn, 140, 40);
  lv_obj_align(btn_conn, LV_ALIGN_TOP_LEFT, 100, 145);

  lv_obj_t *btn_back = create_btn(screen_wifi, "Quay lai",
                                  lv_color_hex(0x6E7681), back_from_wifi);
  lv_obj_set_size(btn_back, 120, 40);
  lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 260, 145);

  // Thông báo
  label_wifi_msg = lv_label_create(screen_wifi);
  lv_label_set_text(label_wifi_msg, "");
  lv_obj_set_style_text_font(label_wifi_msg, &lv_font_montserrat_14, 0);
  lv_obj_align(label_wifi_msg, LV_ALIGN_TOP_MID, 0, 200);

  // Keyboard (ẩn mặc định)
  kb = lv_keyboard_create(screen_wifi);
  lv_obj_set_size(kb, SCREEN_WIDTH, 140);
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
}

// ===================== MÀN HÌNH POWER =====================
void create_power_screen() {
  screen_power = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(screen_power, lv_color_hex(0x0D1117), 0);

  create_status_bar(screen_power, 2);

  lv_obj_t *title = lv_label_create(screen_power);
  lv_label_set_text(title, "POWER");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(0xF0F6FC), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 50);

  lv_obj_t *btn_rst =
      create_btn(screen_power, LV_SYMBOL_REFRESH "  Restart ESP32",
                 lv_color_hex(0x1F6FEB), restart_cb);
  lv_obj_set_size(btn_rst, 280, 50);
  lv_obj_align(btn_rst, LV_ALIGN_TOP_MID, 0, 100);

  lv_obj_t *btn_sleep = create_btn(screen_power, LV_SYMBOL_POWER "  Deep Sleep",
                                   lv_color_hex(0xDA3633), deep_sleep_cb);
  lv_obj_set_size(btn_sleep, 280, 50);
  lv_obj_align(btn_sleep, LV_ALIGN_TOP_MID, 0, 165);

  lv_obj_t *note = lv_label_create(screen_power);
  lv_label_set_text(
      note, "Deep Sleep se tat man hinh.\nNhan nut RESET de danh thuc.");
  lv_obj_set_style_text_font(note, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(note, lv_color_hex(0x8B949E), 0);
  lv_obj_set_style_text_align(note, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(note, LV_ALIGN_TOP_MID, 0, 230);

  create_bottom_nav(screen_power, 2);
}

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println("\n=== ESP32 LVGL Multi-Screen ===");

  pinMode(BACKLIGHT_PIN, OUTPUT);
  analogWrite(BACKLIGHT_PIN, 180);

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  uint16_t calData[5] = {300, 3600, 300, 3600, 1};
  tft.setTouch(calData);

  lv_init();

  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, SCREEN_WIDTH * BUF_LINES);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCREEN_WIDTH;
  disp_drv.ver_res = SCREEN_HEIGHT;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

  // Tạo 4 màn hình
  create_home_screen();
  create_setting_screen();
  create_wifi_screen();
  create_power_screen();

  // Hiện Home trước
  lv_scr_load(screen_home);

  // Thử kết nối WiFi mặc định (nếu đã điền)
  if (strcmp(DEFAULT_SSID, "YOUR_WIFI") != 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(DEFAULT_SSID, DEFAULT_PASS);
  }

  Serial.println("Ready!");
}

// ===================== LOOP =====================
void loop() {
  lv_timer_handler();
  delay(5);

  if (millis() - last_ui_update > 1000) {
    last_ui_update = millis();
    update_system_info();
  }
}
