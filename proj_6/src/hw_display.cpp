#include "hw_display.h"
#include "app_config.h"
#include <Arduino.h>
#include <TFT_eSPI.h>

static TFT_eSPI tft = TFT_eSPI();
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[SCREEN_W * 20];

static void my_flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  uint32_t w = a->x2 - a->x1 + 1;
  uint32_t h = a->y2 - a->y1 + 1;
  tft.startWrite();
  tft.setAddrWindow(a->x1, a->y1, w, h);
  tft.pushColors((uint16_t *)&c->full, w * h, true);
  tft.endWrite();
  lv_disp_flush_ready(d);
}

static void my_touch(lv_indev_drv_t *d, lv_indev_data_t *data) {
  uint16_t rx = 0, y = 0;
  if (tft.getTouch(&rx, &y)) {
    data->point.x = SCREEN_W - rx;
    data->point.y = y;
    data->state = LV_INDEV_STATE_PR;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

static int current_backlight = 85;

void display_set_backlight(int percent) {
  current_backlight = percent;
  int pwm = map(constrain(percent, 10, 100), 10, 100, 25, 255);
  analogWrite(BACKLIGHT_PIN, pwm);
}

int display_get_backlight() {
  return current_backlight;
}

void display_init() {
  pinMode(BACKLIGHT_PIN, OUTPUT);
  analogWriteFrequency(BACKLIGHT_PIN, 40000); // Đẩy xung PWM đèn nền lên 40kHz (siêu âm) để không lọt tiếng rít vào loa
  display_set_backlight(85);

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  uint16_t cal[5] = {300, 3600, 300, 3600, 1};
  tft.setTouch(cal);

  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf1, NULL, SCREEN_W * 20);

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
}